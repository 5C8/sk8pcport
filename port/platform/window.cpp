// window.cpp - the game window (sk8pc/window.h) on top of the RHI's window layer.
//
// The rhi::Window (port/rhi, Win32 now; SDL / Android later) is the only window implementation;
// this file adds what the game needs around it: one listener that feeds the input layer and
// fans events out to further listeners, the close handler, borderless full screen, an atomic
// copy of the client size for the render thread, and the message wait of the main thread.
#include "sk8pc/window.h"
#include "sk8pc/input.h"
#include "sk8pc/log.h"
#include "sk8pc/options.h"

#include <rhi/rhi_window.h>

#include <atomic>
#include <string.h>
#include <mutex>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#else
#include <thread>
#include <windows.h>   // the compat layer's waits (port/compat/win32)
#if defined(SK8_HAVE_SDL3)
// Linux: the window is an SDL3 window (port/rhi/src/platform/window_sdl3.cpp). SDL's headers must not see the
// game's MSVC identity (docs/linux_port.md).
#pragma push_macro("_MSC_VER")
#undef _MSC_VER
#include <SDL3/SDL.h>
#pragma pop_macro("_MSC_VER")
#endif
#endif

namespace sk8pc {

namespace {

rhi::Window* gWindow = nullptr;
std::atomic<unsigned> gWidth{0}, gHeight{0}, gGeneration{0};
std::atomic<bool> gFocused{false};
std::atomic<bool> gCloseRequested{false};
bool gFullscreen = false;
void (*gCloseHandler)(void*) = nullptr;
void* gCloseContext = nullptr;
std::vector<rhi::WindowListener*> gListeners;
bool gDown[256];

#if defined(_WIN32)
DWORD gWindowThread = 0;
LONG_PTR gSavedStyle = 0;
RECT gSavedRect = {0, 0, 0, 0};

HWND Hwnd()
{
    return gWindow ? (HWND)gWindow->native().handle : NULL;
}

#else
std::thread::id gWindowThread;
#endif

class Listener : public rhi::WindowListener
{
public:
    void OnWindowEvent(const rhi::WindowEvent& e) override
    {
        switch (e.type)
        {
            case rhi::WindowEventType::kClose:
                if (!gCloseRequested.exchange(true))
                {
                    Log("[sk8pc] window closed: exit requested\n");
                    if (gCloseHandler)
                        gCloseHandler(gCloseContext);
                }
                break;
            case rhi::WindowEventType::kResize:
                if (e.a > 0 && e.b > 0)
                {
                    gWidth = (unsigned)e.a;
                    gHeight = (unsigned)e.b;
                    gGeneration.fetch_add(1);
                }
                break;
            case rhi::WindowEventType::kFocus:
                gFocused = e.a != 0;
                InputOnFocus(e.a != 0);
                if (!e.a)
                    for (bool& d : gDown)
                        d = false;
                break;
            case rhi::WindowEventType::kKey:
            {
                const int vk = e.a & 0xFF;
                const bool down = e.b != 0;
                const bool repeat = down && gDown[vk];
                gDown[vk] = down;
#if defined(_WIN32)
                // Alt+Enter: full screen on / off (not passed to the game).
                if (down && !repeat && vk == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000))
                {
                    SetGameWindowFullscreen(!gFullscreen);
                    break;
                }
#else
                // Alt+Enter (the SDL window reports VK codes: 0x12 = Alt, 0x0D = Enter)
                if (down && !repeat && vk == 0x0D && gDown[0x12])
                {
                    SetGameWindowFullscreen(!gFullscreen);
                    break;
                }
#endif
                InputOnKey(vk, down, repeat);
                break;
            }
            case rhi::WindowEventType::kChar:
                // The typed text (keyboard layout, dead keys, AltGr, IME): keystrokes of their own.
                InputOnChar((uint16_t)e.a, e.b != 0);
                break;
            default:
                break;
        }
        for (rhi::WindowListener* l : gListeners)
            l->OnWindowEvent(e);
    }
};

Listener gListener;

} // namespace

bool CreateGameWindow(const GameWindowDesc& desc)
{
    rhi::WindowDesc wd;
    wd.title = desc.title ? desc.title : "Skate";
    wd.width = desc.width;
    wd.height = desc.height;
    wd.resizable = true;
    wd.visible = true;
#if !defined(_WIN32) && defined(SK8_HAVE_SDL3)
    // TEST ONLY --offscreen: SDL's offscreen video driver (no window on any display; Vulkan presents to a headless
    // surface, screenshots still work: RE_PC_SCREENSHOT). The X11 / Wayland window cannot be put off the desktop.
    if (desc.offscreen)
    {
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
        Log("[sk8pc] window: TEST --offscreen (SDL offscreen video driver)\n");
    }
#endif
    gWindow = rhi::CreatePlatformWindow(wd);
    if (!gWindow)
    {
        Log("[sk8pc] window: the platform has no window implementation or creation failed\n");
        return false;
    }
#if defined(_WIN32)
    gWindowThread = GetCurrentThreadId();
#else
    gWindowThread = std::this_thread::get_id();
#endif
    gWindow->SetListener(&gListener);
    unsigned w = 0, h = 0;
    gWindow->GetClientSize(&w, &h);
    gWidth = w;
    gHeight = h;
    gGeneration = 1;
#if defined(_WIN32)
    if (desc.activate)
    {
        ShowWindow(Hwnd(), SW_SHOW);
        SetForegroundWindow(Hwnd());
        gFocused = GetForegroundWindow() == Hwnd();
    }
    if (desc.offscreen)
    {
        // TEST ONLY: out of the user's way (automated / debugger runs); not minimized, so the swap
        // chain keeps its size and PrintWindow can still capture it.
        SetWindowPos(Hwnd(), HWND_BOTTOM, -20000, -20000, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
        Log("[sk8pc] window: TEST --offscreen (placed outside the desktop)\n");
    }
#endif
    if (desc.fullscreen)
        SetGameWindowFullscreen(true);
    Logf("[sk8pc] window: %ux%u%s\n", gWidth.load(), gHeight.load(), gFullscreen ? " full screen" : "");
    return true;
}

void DestroyGameWindow()
{
    if (!gWindow)
        return;
    gWindow->SetListener(nullptr);
    delete gWindow;
    gWindow = nullptr;
}

rhi::Window* GetGameWindow()
{
    return gWindow;
}

bool IsWindowThread()
{
#if defined(_WIN32)
    return gWindow && GetCurrentThreadId() == gWindowThread;
#else
    return gWindow && std::this_thread::get_id() == gWindowThread;
#endif
}

// RequestGameWindowFullscreen from another thread: -1 none, 0 windowed, 1 full screen.
std::atomic<int> gFullscreenRequest{-1};

bool PumpWindowMessages()
{
    if (!gWindow || !IsWindowThread())
        return !gCloseRequested;
    const int request = gFullscreenRequest.exchange(-1);
    if (request >= 0)
        SetGameWindowFullscreen(request != 0);
    gWindow->PumpEvents();
    return !gCloseRequested;
}

bool WaitPumpingMessages(void* handle, unsigned timeoutMs)
{
#if defined(_WIN32)
    if (!IsWindowThread())
        return WaitForSingleObject((HANDLE)handle, timeoutMs == ~0u ? INFINITE : timeoutMs) == WAIT_OBJECT_0;
    const ULONGLONG start = GetTickCount64();
    for (;;)
    {
        DWORD wait = INFINITE;
        if (timeoutMs != ~0u)
        {
            const ULONGLONG spent = GetTickCount64() - start;
            if (spent >= timeoutMs)
                return false;
            wait = (DWORD)(timeoutMs - spent);
        }
        const DWORD r = MsgWaitForMultipleObjectsEx(1, (HANDLE*)&handle, wait, QS_ALLINPUT,
                                                    MWMO_INPUTAVAILABLE);
        if (r == WAIT_OBJECT_0)
            return true;
        if (r == WAIT_OBJECT_0 + 1)
        {
            gWindow->PumpEvents();
            continue;
        }
        if (r == WAIT_TIMEOUT)
            return false;
        return false;   // WAIT_FAILED
    }
#else
    // Linux: the handle is a compat event / object; pump the window between short waits.
    if (!IsWindowThread())
        return WaitForSingleObject((HANDLE)handle, timeoutMs == ~0u ? INFINITE : timeoutMs) == WAIT_OBJECT_0;
    const ULONGLONG start = GetTickCount64();
    for (;;)
    {
        DWORD wait = 4;
        if (timeoutMs != ~0u)
        {
            const ULONGLONG spent = GetTickCount64() - start;
            if (spent >= timeoutMs)
                return false;
            if (timeoutMs - spent < wait)
                wait = (DWORD)(timeoutMs - spent);
        }
        if (WaitForSingleObject((HANDLE)handle, wait) == WAIT_OBJECT_0)
            return true;
        gWindow->PumpEvents();
    }
#endif
}

void SetCloseHandler(void (*handler)(void*), void* context)
{
    gCloseHandler = handler;
    gCloseContext = context;
}

bool IsCloseRequested()
{
    return gCloseRequested;
}

void AddWindowListener(rhi::WindowListener* listener)
{
    if (listener)
        gListeners.push_back(listener);
}

void RemoveWindowListener(rhi::WindowListener* listener)
{
    for (size_t i = 0; i < gListeners.size(); ++i)
        if (gListeners[i] == listener)
        {
            gListeners.erase(gListeners.begin() + (ptrdiff_t)i);
            return;
        }
}

void GetGameWindowSize(unsigned* width, unsigned* height, unsigned* generation)
{
    // The generation is read first: a reader that sees an unchanged generation afterwards has a
    // consistent pair.
    if (generation)
        *generation = gGeneration.load();
    if (width)
        *width = gWidth.load();
    if (height)
        *height = gHeight.load();
}

bool IsGameWindowFocused()
{
    return gFocused;
}

void GetRenderSize(unsigned* width, unsigned* height)
{
    const Options& o = GetOptions();
    double w, h;
    if (o.renderWidth != 0 && o.renderHeight != 0)
    {
        // A chosen resolution, times the render scale too.
        w = o.renderWidth * (double)o.renderScale;
        h = o.renderHeight * (double)o.renderScale;
    }
    else
    {
        unsigned cw = gWidth.load(), ch = gHeight.load();
        if (cw == 0 || ch == 0)
        {
            cw = o.width;
            ch = o.height;
        }
        w = cw * (double)o.renderScale;
        h = ch * (double)o.renderScale;
    }
    if (o.aspect > 0.0f && w > 0.0 && h > 0.0)
    {
        if (w / h > o.aspect)
            w = h * o.aspect;
        else
            h = w / o.aspect;
    }
    unsigned rw = (unsigned)(w + 0.5) & ~1u;
    unsigned rh = (unsigned)(h + 0.5) & ~1u;
    if (rw < 64)
        rw = 64;
    if (rh < 64)
        rh = 64;
    if (rw > 16384)
        rw = 16384;
    if (rh > 16384)
        rh = 16384;
    if (width)
        *width = rw;
    if (height)
        *height = rh;
}

bool IsGameWindowFullscreen()
{
    return gFullscreen;
}

void SetGameWindowFullscreen(bool fullscreen)
{
#if defined(_WIN32)
    HWND hwnd = Hwnd();
    if (!hwnd || fullscreen == gFullscreen)
        return;
    if (fullscreen)
    {
        gSavedStyle = GetWindowLongPtrW(hwnd, GWL_STYLE);
        GetWindowRect(hwnd, &gSavedRect);
        MONITORINFO mi;
        mi.cbSize = sizeof(mi);
        GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi);
        SetWindowLongPtrW(hwnd, GWL_STYLE, (gSavedStyle & ~(LONG_PTR)WS_OVERLAPPEDWINDOW) | WS_POPUP);
        SetWindowPos(hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
                     mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top,
                     SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
    }
    else
    {
        SetWindowLongPtrW(hwnd, GWL_STYLE, gSavedStyle);
        SetWindowPos(hwnd, NULL, gSavedRect.left, gSavedRect.top, gSavedRect.right - gSavedRect.left,
                     gSavedRect.bottom - gSavedRect.top, SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOOWNERZORDER);
    }
    gFullscreen = fullscreen;
    Logf("[sk8pc] window: %s\n", fullscreen ? "full screen" : "windowed");
#elif defined(SK8_HAVE_SDL3)
    // Borderless full screen on the window's display (SDL's desktop mode: no mode change), as on Windows.
    if (!gWindow || fullscreen == gFullscreen)
        return;
    SDL_Window* w = static_cast<SDL_Window*>(gWindow->native().handle);
    SDL_SetWindowFullscreenMode(w, nullptr);
    if (!SDL_SetWindowFullscreen(w, fullscreen))
    {
        Logf("[sk8pc] window: full screen %s failed: %s\n", fullscreen ? "on" : "off", SDL_GetError());
        return;
    }
    gFullscreen = fullscreen;
    Logf("[sk8pc] window: %s\n", fullscreen ? "full screen" : "windowed");
#else
    (void)fullscreen;
#endif
}

void RequestGameWindowFullscreen(bool fullscreen)
{
    if (IsWindowThread())
        SetGameWindowFullscreen(fullscreen);
    else
        gFullscreenRequest.store(fullscreen ? 1 : 0);
}

unsigned GetDisplayModes(unsigned* widths, unsigned* heights, unsigned maxCount)
{
    unsigned n = 0;
#if defined(_WIN32)
    DEVMODEW dm;
    for (DWORD i = 0;; ++i)
    {
        memset(&dm, 0, sizeof(dm));
        dm.dmSize = sizeof(dm);
        if (!EnumDisplaySettingsW(NULL, i, &dm))
            break;
        const unsigned w = dm.dmPelsWidth, h = dm.dmPelsHeight;
        if (w < 640 || h < 480)
            continue;
        unsigned at = 0;
        while (at < n && (widths[at] < w || (widths[at] == w && heights[at] < h)))
            ++at;
        if (at < n && widths[at] == w && heights[at] == h)
            continue;
        if (n == maxCount)
        {
            if (at == n)
                continue;
            --n;   // drop the largest to keep the list sorted and bounded
        }
        for (unsigned j = n; j > at; --j)
        {
            widths[j] = widths[j - 1];
            heights[j] = heights[j - 1];
        }
        widths[at] = w;
        heights[at] = h;
        ++n;
    }
#elif defined(SK8_HAVE_SDL3)
    int count = 0;
    SDL_DisplayMode** modes = SDL_GetFullscreenDisplayModes(SDL_GetPrimaryDisplay(), &count);
    for (int i = 0; modes && i < count; ++i)
    {
        const unsigned w = (unsigned)modes[i]->w, h = (unsigned)modes[i]->h;
        if (w < 640 || h < 480)
            continue;
        unsigned at = 0;
        while (at < n && (widths[at] < w || (widths[at] == w && heights[at] < h)))
            ++at;
        if (at < n && widths[at] == w && heights[at] == h)
            continue;
        if (n == maxCount)
        {
            if (at == n)
                continue;
            --n;
        }
        for (unsigned j = n; j > at; --j)
        {
            widths[j] = widths[j - 1];
            heights[j] = heights[j - 1];
        }
        widths[at] = w;
        heights[at] = h;
        ++n;
    }
    SDL_free(modes);
#else
    (void)widths;
    (void)heights;
    (void)maxCount;
#endif
    return n;
}

} // namespace sk8pc

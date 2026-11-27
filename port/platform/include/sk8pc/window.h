// sk8pc/window.h - the game window.
//
// The platform layer creates the window before AppMan runs (the renderer's Device::Start inside
// Sk8AppMan::InitBoot needs it) and owns it until shutdown.  The window itself is an rhi::Window
// (port/rhi/include/rhi/rhi_window.h): the renderer takes GetGameWindow()->native() for its swap
// chain.  Ownership and threads (docs/design_render_pc.md 6.4):
//
//   * creation, PumpWindowMessages() and every event happen on the main (simulation) thread, the
//     thread that runs AppMan::MainLoop; the execution manager pumps in Update() and while the
//     main thread sleeps in Wait();
//   * the render thread must not call into the window; it reads the client size with
//     GetGameWindowSize() (atomic) and sees a resize as a changed generation number;
//   * further listeners (e.g. the renderer) can be added with AddWindowListener(); they are
//     called on the main thread.
//
// Closing the window (WM_CLOSE, Alt+F4) calls the close handler (pcmain: AppMan::RequestExitGame
// plus the exit watchdog).  Alt+Enter toggles borderless full screen.
#ifndef SK8PC_WINDOW_H
#define SK8PC_WINDOW_H

namespace rhi {
class Window;
class WindowListener;
}

namespace sk8pc {

struct GameWindowDesc
{
    const char* title;
    unsigned width;       // client size
    unsigned height;
    bool fullscreen;      // borderless, covering the monitor
    bool activate;        // bring to the foreground
    bool offscreen;       // TEST ONLY (--offscreen): placed outside the desktop, behind every window
};

bool CreateGameWindow(const GameWindowDesc& desc);
void DestroyGameWindow();

// The window, or nullptr before CreateGameWindow / when creation failed.
rhi::Window* GetGameWindow();

// Main thread: dispatches the pending messages.  Returns false once the window was closed.
bool PumpWindowMessages();

// Main thread: waits until the (Win32 event) handle is signalled, dispatching window messages
// meanwhile.  Returns true when the handle was signalled, false on timeout (ms; ~0u = infinite).
bool WaitPumpingMessages(void* handle, unsigned timeoutMs);

// Whether the calling thread is the one that created the window.
bool IsWindowThread();

void SetCloseHandler(void (*handler)(void*), void* context);
bool IsCloseRequested();

void AddWindowListener(rhi::WindowListener* listener);
void RemoveWindowListener(rhi::WindowListener* listener);

// Any thread.  generation changes on every resize (nullptr allowed).
void GetGameWindowSize(unsigned* width, unsigned* height, unsigned* generation);
bool IsGameWindowFocused();
bool IsGameWindowFullscreen();
void SetGameWindowFullscreen(bool fullscreen);   // main thread
// Any thread: the same, at once on the window thread, else at its next PumpWindowMessages.
void RequestGameWindowFullscreen(bool fullscreen);
// The display modes of the primary monitor: distinct sizes of at least 640 x 480, ascending (by width, then
// height); at most maxCount. Returns the count.
unsigned GetDisplayModes(unsigned* widths, unsigned* heights, unsigned maxCount);

// The render size the video settings ask for (sk8pc/options.h): the render size if given (Resolution),
// else the window's client size (Resolution = WINDOW), times the render scale, cut to the largest
// rectangle of the forced aspect; even, at least 64 x 64.  It follows the settings and the window
// live: the renderer applies a change between frames (render/pc_resize.cpp).  Any thread.
void GetRenderSize(unsigned* width, unsigned* height);

} // namespace sk8pc

#endif // SK8PC_WINDOW_H

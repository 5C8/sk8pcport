// SDL3 implementation of the window layer (rhi_window.h) for non-Windows hosts (Linux: X11 / Wayland).
// The window is made with SDL_WINDOW_VULKAN; its NativeWindow is Kind::kSdl3 (handle = SDL_Window*), whose Vulkan
// surface the Vulkan back end gets from SDL_Vulkan_CreateSurface. Key events carry Windows virtual-key codes, as
// the Win32 window's do, so the input layer (Alt+Enter, the keyboard path of text fields) is the same.
#include <rhi/rhi_window.h>

#if !defined(_WIN32) && SK8RHI_SDL3

#include <SDL3/SDL.h>

#include <atomic>
#include <mutex>

namespace rhi {

namespace {

std::once_flag gSdlInit;

// SDL keycode -> Windows virtual-key code (the subset the game and the window shortcuts use; letters and digits
// map to their ASCII upper case, as VK_A.. / VK_0..).
int32_t ToVirtualKey(SDL_Keycode k) {
  if (k >= SDLK_A && k <= SDLK_Z) return int32_t('A' + (k - SDLK_A));
  if (k >= SDLK_0 && k <= SDLK_9) return int32_t('0' + (k - SDLK_0));
  if (k >= SDLK_F1 && k <= SDLK_F12) return 0x70 + int32_t(k - SDLK_F1);
  switch (k) {
    case SDLK_BACKSPACE: return 0x08;
    case SDLK_TAB: return 0x09;
    case SDLK_RETURN:
    case SDLK_KP_ENTER: return 0x0D;
    case SDLK_LSHIFT:
    case SDLK_RSHIFT: return 0x10;
    case SDLK_LCTRL:
    case SDLK_RCTRL: return 0x11;
    case SDLK_LALT:
    case SDLK_RALT: return 0x12;
    case SDLK_PAUSE: return 0x13;
    case SDLK_CAPSLOCK: return 0x14;
    case SDLK_ESCAPE: return 0x1B;
    case SDLK_SPACE: return 0x20;
    case SDLK_PAGEUP: return 0x21;
    case SDLK_PAGEDOWN: return 0x22;
    case SDLK_END: return 0x23;
    case SDLK_HOME: return 0x24;
    case SDLK_LEFT: return 0x25;
    case SDLK_UP: return 0x26;
    case SDLK_RIGHT: return 0x27;
    case SDLK_DOWN: return 0x28;
    case SDLK_PRINTSCREEN: return 0x2C;
    case SDLK_INSERT: return 0x2D;
    case SDLK_DELETE: return 0x2E;
    case SDLK_LGUI: return 0x5B;
    case SDLK_RGUI: return 0x5C;
    default: return 0;
  }
}

class WindowSdl3 : public Window {
 public:
  ~WindowSdl3() override {
    if (window_ != nullptr) SDL_DestroyWindow(window_);
  }

  bool Create(const WindowDesc& desc) {
    bool ok = true;
    std::call_once(gSdlInit, [&ok] {
      SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "0");
      ok = SDL_InitSubSystem(SDL_INIT_VIDEO);
    });
    if (!ok || !SDL_WasInit(SDL_INIT_VIDEO)) {
      SDL_Log("sk8rhi: SDL video init failed: %s", SDL_GetError());
      return false;
    }
    SDL_WindowFlags flags = SDL_WINDOW_VULKAN | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (desc.resizable) flags |= SDL_WINDOW_RESIZABLE;
    if (!desc.visible) flags |= SDL_WINDOW_HIDDEN;
    window_ = SDL_CreateWindow(desc.title, int(desc.width), int(desc.height), flags);
    if (window_ == nullptr) {
      SDL_Log("sk8rhi: SDL_CreateWindow failed: %s", SDL_GetError());
      return false;
    }
    window_id_ = SDL_GetWindowID(window_);
    SDL_StartTextInput(window_);
    return true;
  }

  bool PumpEvents() override {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      // Pads are read by the input layer's own thread (port/platform/input_sdl.cpp); only window events here.
      switch (e.type) {
        case SDL_EVENT_QUIT:
          closed_ = true;
          Send(WindowEventType::kClose, 0, 0);
          break;
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
          if (e.window.windowID == window_id_) {
            closed_ = true;
            Send(WindowEventType::kClose, 0, 0);
          }
          break;
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
          if (e.window.windowID == window_id_ && e.window.data1 > 0 && e.window.data2 > 0)
            Send(WindowEventType::kResize, e.window.data1, e.window.data2);
          break;
        case SDL_EVENT_WINDOW_FOCUS_GAINED:
          if (e.window.windowID == window_id_) Send(WindowEventType::kFocus, 1, 0);
          break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
          if (e.window.windowID == window_id_) Send(WindowEventType::kFocus, 0, 0);
          break;
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP: {
          const int32_t vk = ToVirtualKey(e.key.key);
          if (vk != 0) Send(WindowEventType::kKey, vk, e.type == SDL_EVENT_KEY_DOWN ? 1 : 0);
          // Text editing keys the Win32 window delivers as WM_CHAR too (Enter, Backspace, Esc).
          if (e.type == SDL_EVENT_KEY_DOWN && (vk == 0x0D || vk == 0x08 || vk == 0x1B))
            Send(WindowEventType::kChar, vk, e.key.repeat ? 1 : 0);
          break;
        }
        case SDL_EVENT_TEXT_INPUT: {
          // UTF-8 -> UTF-16 code units, one kChar each (as WM_CHAR delivers surrogate pairs)
          const unsigned char* p = reinterpret_cast<const unsigned char*>(e.text.text);
          while (p && *p) {
            uint32_t c = *p++;
            int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
            c &= extra == 3 ? 0x07 : extra == 2 ? 0x0F : extra == 1 ? 0x1F : 0x7F;
            for (int i = 0; i < extra && (*p & 0xC0) == 0x80; ++i) c = (c << 6) | (*p++ & 0x3F);
            if (c >= 0x10000) {
              c -= 0x10000;
              Send(WindowEventType::kChar, int32_t(0xD800 + (c >> 10)), 0);
              Send(WindowEventType::kChar, int32_t(0xDC00 + (c & 0x3FF)), 0);
            } else {
              Send(WindowEventType::kChar, int32_t(c), 0);
            }
          }
          break;
        }
        case SDL_EVENT_MOUSE_MOTION:
          Send(WindowEventType::kMouseMove, int32_t(e.motion.x), int32_t(e.motion.y));
          break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP: {
          const int b = e.button.button == SDL_BUTTON_LEFT ? 0 : e.button.button == SDL_BUTTON_RIGHT ? 1 : 2;
          Send(WindowEventType::kMouseButton, b, e.type == SDL_EVENT_MOUSE_BUTTON_DOWN ? 1 : 0);
          break;
        }
        case SDL_EVENT_MOUSE_WHEEL:
          Send(WindowEventType::kMouseWheel, int32_t(e.wheel.y * 120.0f), 0);
          break;
        default:
          break;
      }
    }
    return !closed_;
  }

  void GetClientSize(uint32_t* width, uint32_t* height) const override {
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(window_, &w, &h);
    *width = uint32_t(w > 0 ? w : 0);
    *height = uint32_t(h > 0 ? h : 0);
  }

  void SetClientSize(uint32_t width, uint32_t height) override {
    SDL_SetWindowSize(window_, int(width), int(height));
  }

  NativeWindow native() const override {
    NativeWindow window;
    window.kind = NativeWindow::Kind::kSdl3;
    window.handle = window_;
    window.display = nullptr;
    return window;
  }

  void SetTitle(const char* title) override { SDL_SetWindowTitle(window_, title); }

  void SetListener(WindowListener* listener) override { listener_ = listener; }

 private:
  void Send(WindowEventType type, int32_t a, int32_t b) {
    if (listener_ == nullptr) return;
    WindowEvent event;
    event.type = type;
    event.a = a;
    event.b = b;
    listener_->OnWindowEvent(event);
  }

  SDL_Window* window_ = nullptr;
  SDL_WindowID window_id_ = 0;
  WindowListener* listener_ = nullptr;
  bool closed_ = false;
};

}  // namespace

Window* CreatePlatformWindow(const WindowDesc& desc) {
  auto* window = new WindowSdl3();
  if (!window->Create(desc)) {
    delete window;
    return nullptr;
  }
  return window;
}

}  // namespace rhi

#endif  // !_WIN32 && SK8RHI_SDL3

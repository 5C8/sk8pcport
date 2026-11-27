// Win32 implementation of the window layer (rhi_window.h).

#include <rhi/rhi_window.h>

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>

namespace rhi {
namespace {

const wchar_t kClassName[] = L"sk8rhi_window";

class WindowWin32 : public Window {
 public:
  ~WindowWin32() override {
    if (hwnd_ != nullptr) {
      SetWindowLongPtrW(hwnd_, GWLP_USERDATA, 0);
      DestroyWindow(hwnd_);
    }
  }

  bool Create(const WindowDesc& desc) {
    const HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = &WindowWin32::WndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));  // IDC_ARROW
    // The executable's icon ID 1 (sk8pc: port/sk8pc/res/sk8pc.rc) for the title bar, taskbar, Alt-Tab and the
    // Game Bar; null (the default icon) in executables without one.
    wc.hIcon = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(1), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE));
    wc.hIconSm = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(1), IMAGE_ICON,
                                               GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0));
    wc.lpszClassName = kClassName;
    RegisterClassExW(&wc);  // fails harmlessly when already registered

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    if (desc.resizable) style |= WS_THICKFRAME | WS_MAXIMIZEBOX;
    RECT rect = {0, 0, LONG(desc.width), LONG(desc.height)};
    AdjustWindowRect(&rect, style, FALSE);
    wchar_t title[256] = {};
    MultiByteToWideChar(CP_UTF8, 0, desc.title, -1, title, 255);
    hwnd_ = CreateWindowExW(0, kClassName, title, style, CW_USEDEFAULT, CW_USEDEFAULT,
                            rect.right - rect.left, rect.bottom - rect.top, nullptr, nullptr,
                            instance, nullptr);
    if (hwnd_ == nullptr) return false;
    SetWindowLongPtrW(hwnd_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    if (desc.visible) {
      // No activation: a tool or test window must not take the focus from
      // whatever the user is doing.
      ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
    }
    return true;
  }

  bool PumpEvents() override {
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
      TranslateMessage(&msg);
      DispatchMessageW(&msg);
    }
    return !closed_;
  }

  void GetClientSize(uint32_t* width, uint32_t* height) const override {
    RECT rect{};
    GetClientRect(hwnd_, &rect);
    *width = uint32_t(rect.right - rect.left);
    *height = uint32_t(rect.bottom - rect.top);
  }

  void SetClientSize(uint32_t width, uint32_t height) override {
    RECT rect = {0, 0, LONG(width), LONG(height)};
    AdjustWindowRect(&rect, DWORD(GetWindowLongW(hwnd_, GWL_STYLE)), FALSE);
    SetWindowPos(hwnd_, nullptr, 0, 0, rect.right - rect.left, rect.bottom - rect.top,
                 SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
  }

  NativeWindow native() const override {
    NativeWindow window;
    window.kind = NativeWindow::Kind::kWin32;
    window.handle = hwnd_;
    window.display = GetModuleHandleW(nullptr);
    return window;
  }

  void SetTitle(const char* title) override {
    wchar_t wide[256] = {};
    MultiByteToWideChar(CP_UTF8, 0, title, -1, wide, 255);
    SetWindowTextW(hwnd_, wide);
  }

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

  static LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam) {
    auto* self = reinterpret_cast<WindowWin32*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (self == nullptr) return DefWindowProcW(hwnd, message, wparam, lparam);
    switch (message) {
      case WM_CLOSE:
        self->closed_ = true;
        self->Send(WindowEventType::kClose, 0, 0);
        return 0;
      case WM_SIZE:
        if (wparam != SIZE_MINIMIZED) {
          self->Send(WindowEventType::kResize, LOWORD(lparam), HIWORD(lparam));
        }
        return 0;
      case WM_SETFOCUS:
        self->Send(WindowEventType::kFocus, 1, 0);
        return 0;
      case WM_KILLFOCUS:
        self->Send(WindowEventType::kFocus, 0, 0);
        return 0;
      case WM_KEYDOWN:
      case WM_SYSKEYDOWN:
        self->Send(WindowEventType::kKey, int32_t(wparam), 1);
        break;
      case WM_KEYUP:
      case WM_SYSKEYUP:
        self->Send(WindowEventType::kKey, int32_t(wparam), 0);
        break;
      case WM_CHAR:  // made by TranslateMessage (PumpEvents); IME results arrive as WM_CHAR too
        self->Send(WindowEventType::kChar, int32_t(wparam & 0xFFFF), (lparam & (1 << 30)) ? 1 : 0);
        return 0;
      case WM_MOUSEMOVE:
        self->Send(WindowEventType::kMouseMove, GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
        return 0;
      case WM_LBUTTONDOWN:
      case WM_LBUTTONUP:
        self->Send(WindowEventType::kMouseButton, 0, message == WM_LBUTTONDOWN);
        return 0;
      case WM_RBUTTONDOWN:
      case WM_RBUTTONUP:
        self->Send(WindowEventType::kMouseButton, 1, message == WM_RBUTTONDOWN);
        return 0;
      case WM_MBUTTONDOWN:
      case WM_MBUTTONUP:
        self->Send(WindowEventType::kMouseButton, 2, message == WM_MBUTTONDOWN);
        return 0;
      case WM_MOUSEWHEEL:
        self->Send(WindowEventType::kMouseWheel, GET_WHEEL_DELTA_WPARAM(wparam), 0);
        return 0;
      default:
        break;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
  }

  HWND hwnd_ = nullptr;
  WindowListener* listener_ = nullptr;
  bool closed_ = false;
};

}  // namespace

Window* CreatePlatformWindow(const WindowDesc& desc) {
  auto* window = new WindowWin32();
  if (!window->Create(desc)) {
    delete window;
    return nullptr;
  }
  return window;
}

}  // namespace rhi

#elif !SK8RHI_SDL3  // !_WIN32 without SDL3 (with it: window_sdl3.cpp)

namespace rhi {

// No window implementation on this platform without SDL3.
Window* CreatePlatformWindow(const WindowDesc&) { return nullptr; }

}  // namespace rhi

#endif

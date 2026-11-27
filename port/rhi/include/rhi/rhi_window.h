#pragma once

// Window and input layer. An interface, so that the Win32 implementation
// (src/platform/window_win32.cpp) can be joined by SDL or Android ones; the
// RHI itself only ever sees the NativeWindow a window hands out.

#include <cstdint>

#include "rhi.h"

namespace rhi {

enum class WindowEventType : uint32_t {
  kClose = 0,
  kResize,     // a, b = new client width, height
  kFocus,      // a = 1 gained, 0 lost
  kKey,        // a = platform virtual key code, b = 1 down, 0 up
  kMouseMove,  // a, b = client x, y
  kMouseButton,  // a = button (0 left, 1 right, 2 middle), b = 1 down, 0 up
  kMouseWheel,   // a = delta (120 per notch)
  kChar,         // a = typed UTF-16 code unit (layout, dead keys, IME applied), b = 1 auto-repeat
};

struct WindowEvent {
  WindowEventType type = WindowEventType::kClose;
  int32_t a = 0;
  int32_t b = 0;
};

class WindowListener {
 public:
  virtual void OnWindowEvent(const WindowEvent& event) = 0;

 protected:
  virtual ~WindowListener() = default;
};

struct WindowDesc {
  const char* title = "sk8rhi";
  uint32_t width = 1280;   // client size
  uint32_t height = 720;
  bool resizable = true;
  bool visible = true;
};

class Window {
 public:
  virtual ~Window() = default;

  // Dispatches pending events to the listener. False once the window was
  // closed.
  virtual bool PumpEvents() = 0;
  virtual void GetClientSize(uint32_t* width, uint32_t* height) const = 0;
  // Resizes the window so that its client area has this size (a kResize
  // event follows).
  virtual void SetClientSize(uint32_t width, uint32_t height) = 0;
  virtual NativeWindow native() const = 0;
  virtual void SetTitle(const char* title) = 0;
  virtual void SetListener(WindowListener* listener) = 0;
};

// The platform's window implementation; nullptr when there is none.
Window* CreatePlatformWindow(const WindowDesc& desc);

}  // namespace rhi

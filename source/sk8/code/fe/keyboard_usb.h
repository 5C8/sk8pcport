// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::USBKeyboard: USB keyboard polling and debug terminal capture.

#ifndef FE_KEYBOARD_USB_H
#define FE_KEYBOARD_USB_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>

namespace Sk8 {
namespace FE {

/// USB keyboard input (1 byte, static functions only): Init and Shutdown set mHasInited, CheckKeyboard (-1 until
/// initialised) returns the next typed Unicode character through X360_CheckKeyboard and sets capsOn from the caps lock
/// flag; the debug functions forward to the X360_* debug terminal, which collects typed characters in CaptureBuffer
/// until a newline.
class USBKeyboard
{
    static bool mHasInited;

public:
    static void Init();

    static void Shutdown();

    static int CheckKeyboard(bool &capsOn);

private:
    static void StartKeyboardDebugCapture(char *buffer, int buflen);

    static void StopKeyboardDebugCapture();

    static void DebugTerminalStart();

    static void DebugTerminalMonitor(bool was_key_pressed, _XINPUT_KEYSTROKE *keystroke);
};

} // namespace FE
} // namespace Sk8

/// Xbox 360 side of the keyboard: X360_CheckKeyboard polls the keystrokes (XInputGetKeystroke) of the four controllers,
/// X360_StartKeyboardDebugCapture makes CaptureBuffer (length CaptureBufferLength, write position CaptureBufferPos) collect
/// the typed characters (backspace erases one), X360_DebugTerminalStart captures into the 128 byte debug command line and
/// X360_DebugTerminalMonitor stops the capture at a newline.
void X360_StartKeyboardDebugCapture(char *buffer, int buflen);

void X360_StopKeyboardDebugCapture();

void X360_DebugTerminalStart();

void X360_DebugTerminalMonitor(bool was_key_pressed, _XINPUT_KEYSTROKE *keystroke);

int X360_CheckKeyboard(bool &capsOn);

extern char *CaptureBuffer;
extern char *CaptureBufferPos;
extern int CaptureBufferLength;

#endif // FE_KEYBOARD_USB_H

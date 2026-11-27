// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::USBKeyboard and its Xbox 360 side: keystroke polling of a USB keyboard and the debug terminal that
/// collects typed characters into a capture buffer.

#include "keyboard_usb.h"

#include "rw/core/stdc/string.h"
#include <xinputdefs.h>
#include <xtl.h>

/// Command line of the debug terminal (X360_DebugTerminalStart).
static char Command[128];
namespace Sk8 {
namespace FE {

bool USBKeyboard::mHasInited;

} // namespace FE
} // namespace Sk8

char *CaptureBuffer;
char *CaptureBufferPos;
int CaptureBufferLength;

// 0x83828898
/**
  \brief Starts capturing typed characters into a buffer, appending to the text already in it.
  \param buffer  The buffer (a NUL-terminated string).
  \param buflen  Its size.
*/
void X360_StartKeyboardDebugCapture(char *buffer, int buflen)
{
    CaptureBuffer = buffer;
    CaptureBufferPos = CaptureBuffer;
    while (*CaptureBufferPos != '\0') CaptureBufferPos++;
    CaptureBufferLength = buflen;
}

// 0x83828918
/**
  \brief Stops capturing typed characters.
*/
void X360_StopKeyboardDebugCapture()
{
    CaptureBuffer = NULL;
    CaptureBufferPos = NULL;
    CaptureBufferLength = 0;
}

// 0x83828950
/**
  \brief Clears the debug terminal's command line and starts capturing into it.
*/
void X360_DebugTerminalStart()
{
    rw::core::stdc::MemFill8(Command, 0, sizeof(Command));
    X360_StartKeyboardDebugCapture(Command, sizeof(Command));
}

// 0x83828990
/**
  \brief Adds a typed character to the capture buffer (backspace erases the last one) and stops the capture once
         the text ends with a newline.
  \param was_key_pressed  Whether a character was typed.
  \param keystroke        The keystroke.
*/
void X360_DebugTerminalMonitor(bool was_key_pressed, _XINPUT_KEYSTROKE *keystroke)
{
    if (was_key_pressed)
    {
        if (CaptureBufferPos != NULL && CaptureBufferPos + 1 < CaptureBuffer + CaptureBufferLength)
        {
            if (keystroke->Unicode == '\b')
            {
                if (CaptureBufferPos > CaptureBuffer)
                {
                    CaptureBufferPos--;
                    *CaptureBufferPos = '\0';
                }
            }
            else
            {
                *CaptureBufferPos = static_cast<char>(keystroke->Unicode);
                CaptureBufferPos[1] = '\0';
                CaptureBufferPos++;
            }
        }
    }

    if (CaptureBuffer != NULL)
    {
        if (CaptureBufferPos != CaptureBuffer && CaptureBufferPos[-1] == '\n')
        {
            X360_StopKeyboardDebugCapture();
        }
    }
}

// 0x83828B08
/**
  \brief Polls the keyboard keystrokes of every user and feeds the debug terminal.
  \param capsOn  Set from the caps lock state of the last key pressed or repeated.
  \return        The Unicode character of the last key pressed or repeated (0 for a key without one), -1 if none.
*/
int X360_CheckKeyboard(bool &capsOn)
{
    bool was_key_pressed = false;
    int keyCode = -1;
    _XINPUT_KEYSTROKE keystroke;

    for (DWORD i = 0; i < XUSER_MAX_COUNT; ++i)
    {
        if (XInputGetKeystroke(i, XINPUT_FLAG_KEYBOARD, &keystroke) != ERROR_EMPTY)
        {
            if ((keystroke.Flags & XINPUT_KEYSTROKE_KEYDOWN) || (keystroke.Flags & XINPUT_KEYSTROKE_REPEAT))
            {
                keyCode = 0;
                if (keystroke.Unicode != 0)
                {
                    keyCode = keystroke.Unicode;
                    was_key_pressed = true;
                }

                if (keystroke.Flags & XINPUT_KEYSTROKE_CAPSLOCK)
                {
                    capsOn = true;
                }
                else
                {
                    capsOn = false;
                }
            }
        }
    }

    X360_DebugTerminalMonitor(was_key_pressed, &keystroke);

    return keyCode;
}

namespace Sk8 {
namespace FE {

// 0x83828BF8
/**
  \brief The next typed character (see X360_CheckKeyboard), -1 before Init.
  \param capsOn  Set from the caps lock state.
*/
int USBKeyboard::CheckKeyboard(bool &capsOn)
{
    if (!mHasInited)
    {
        return -1;
    }

    return X360_CheckKeyboard(capsOn);
}

// 0x83828C40
void USBKeyboard::Init()
{
    mHasInited = true;
}

// 0x83828C58
void USBKeyboard::Shutdown()
{
    mHasInited = false;
}

// 0x83828C70
void USBKeyboard::StartKeyboardDebugCapture(char *buffer, int buflen) { X360_StartKeyboardDebugCapture(buffer, buflen); }
// 0x83828CA0
void USBKeyboard::StopKeyboardDebugCapture() { X360_StopKeyboardDebugCapture(); }
// 0x83828CC0
void USBKeyboard::DebugTerminalStart() { X360_DebugTerminalStart(); }
// 0x83828CE0
void USBKeyboard::DebugTerminalMonitor(bool was_key_pressed, _XINPUT_KEYSTROKE *keystroke) { X360_DebugTerminalMonitor(was_key_pressed, keystroke); }

} // namespace FE
} // namespace Sk8

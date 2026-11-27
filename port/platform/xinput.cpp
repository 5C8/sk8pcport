// xinput.cpp - the XInput API family on PC (declared in port/xdk_shim/xinputdefs.h).
//
// Thin adapters over sk8pc/input.h, so any code that calls XInput directly (keyboard_usb.cpp's
// debug terminal, the Xbox pad device should it be compiled) sees the PC pads and the keyboard's keystrokes.
#include <xinputdefs.h>

#include "sk8pc/input.h"

#include <string.h>

#ifndef ERROR_SUCCESS
#define ERROR_SUCCESS 0L
#endif
#ifndef ERROR_DEVICE_NOT_CONNECTED
#define ERROR_DEVICE_NOT_CONNECTED 1167L
#endif
#ifndef ERROR_EMPTY
#define ERROR_EMPTY 4306L
#endif

extern "C" DWORD WINAPI XInputGetState(DWORD dwUserIndex, PXINPUT_STATE pState)
{
    sk8pc::PadState s;
    if (!pState || !sk8pc::InputGetPad(dwUserIndex, &s))
        return ERROR_DEVICE_NOT_CONNECTED;
    pState->dwPacketNumber = s.packet;
    pState->Gamepad.wButtons = s.buttons;
    pState->Gamepad.bLeftTrigger = s.leftTrigger;
    pState->Gamepad.bRightTrigger = s.rightTrigger;
    pState->Gamepad.sThumbLX = s.thumbLX;
    pState->Gamepad.sThumbLY = s.thumbLY;
    pState->Gamepad.sThumbRX = s.thumbRX;
    pState->Gamepad.sThumbRY = s.thumbRY;
    return ERROR_SUCCESS;
}

extern "C" DWORD WINAPI XInputSetState(DWORD dwUserIndex, PXINPUT_VIBRATION pVibration)
{
    if (!pVibration)
        return ERROR_SUCCESS;
    sk8pc::InputSetVibration(dwUserIndex, pVibration->wLeftMotorSpeed, pVibration->wRightMotorSpeed);
    return ERROR_SUCCESS;
}

extern "C" DWORD WINAPI XInputGetCapabilities(DWORD dwUserIndex, DWORD /*dwFlags*/,
                                              PXINPUT_CAPABILITIES pCapabilities)
{
    sk8pc::PadState s;
    if (!pCapabilities || !sk8pc::InputGetPad(dwUserIndex, &s))
        return ERROR_DEVICE_NOT_CONNECTED;
    memset(pCapabilities, 0, sizeof(*pCapabilities));
    pCapabilities->Type = XINPUT_DEVTYPE_GAMEPAD;
    pCapabilities->SubType = XINPUT_DEVSUBTYPE_GAMEPAD;
    pCapabilities->Gamepad.wButtons = 0xF3FF;
    pCapabilities->Gamepad.bLeftTrigger = 0xFF;
    pCapabilities->Gamepad.bRightTrigger = 0xFF;
    pCapabilities->Gamepad.sThumbLX = (SHORT)0xFFC0;
    pCapabilities->Gamepad.sThumbLY = (SHORT)0xFFC0;
    pCapabilities->Gamepad.sThumbRX = (SHORT)0xFFC0;
    pCapabilities->Gamepad.sThumbRY = (SHORT)0xFFC0;
    pCapabilities->Vibration.wLeftMotorSpeed = 0xFF;
    pCapabilities->Vibration.wRightMotorSpeed = 0xFF;
    return ERROR_SUCCESS;
}

// Keyboard keystrokes only: the console also turns pad buttons into keystrokes
// (XINPUT_FLAG_GAMEPAD), which nothing in the game asks for.
extern "C" DWORD WINAPI XInputGetKeystroke(DWORD dwUserIndex, DWORD dwFlags, PXINPUT_KEYSTROKE pKeystroke)
{
    if (!pKeystroke)
        return ERROR_EMPTY;
    if (!(dwFlags & XINPUT_FLAG_KEYBOARD))
        return ERROR_EMPTY;
    sk8pc::Keystroke k;
    if (!sk8pc::InputPopKeystroke(dwUserIndex, &k))
        return ERROR_EMPTY;
    pKeystroke->VirtualKey = k.virtualKey;
    pKeystroke->Unicode = (WCHAR)k.unicode;
    pKeystroke->Flags = k.flags;
    pKeystroke->UserIndex = (BYTE)(dwUserIndex == XUSER_INDEX_ANY ? 0 : dwUserIndex);
    pKeystroke->HidCode = 0;
    return ERROR_SUCCESS;
}

// <xinputdefs.h> for the PC build (owner: platform lane): the XInput types and constants of the
// XDK.  The layouts are the ones desktop XInput 1.4 uses as well (XINPUT_STATE, XINPUT_GAMEPAD,
// XINPUT_VIBRATION, XINPUT_KEYSTROKE), so a state read from xinput1_4.dll is copied 1:1.
//
// The Windows SDK's <xinput.h> is deliberately not included: the XInput* functions the game calls
// are the platform layer's (port/platform/xinput.cpp), which merge the keyboard's virtual pad into
// user 0 and serve keyboard keystrokes to XInputGetKeystroke(XINPUT_FLAG_KEYBOARD) like the
// console's USB keyboard.  The real XInput DLL is loaded at run time by the platform layer.
#ifndef SK8_XDK_SHIM_XINPUTDEFS_H
#define SK8_XDK_SHIM_XINPUTDEFS_H

#if defined(_WIN32)
    #include <windows.h>
#else
    #include "sk8pc/win32_types.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

// User indices
#define XUSER_MAX_COUNT                 4
#define XUSER_INDEX_FOCUS               0x000000FD
#define XUSER_INDEX_NONE                0x000000FE
#define XUSER_INDEX_ANY                 0x000000FF

// XINPUT_CAPABILITIES.Type / SubType / Flags
#define XINPUT_DEVTYPE_GAMEPAD          0x01
#define XINPUT_DEVTYPE_USB_KEYBOARD     0x02
#define XINPUT_DEVSUBTYPE_UNKNOWN       0x00
#define XINPUT_DEVSUBTYPE_GAMEPAD       0x01
#define XINPUT_DEVSUBTYPE_WHEEL         0x02
#define XINPUT_DEVSUBTYPE_ARCADE_STICK  0x03
#define XINPUT_DEVSUBTYPE_FLIGHT_STICK  0x04
#define XINPUT_DEVSUBTYPE_DANCEPAD      0x05
#define XINPUT_DEVSUBTYPE_USB_KEYBOARD  0x00
#define XINPUT_DEVSUBTYPE_TEXT_INPUT    0x01
#define XINPUT_CAPS_FFB_SUPPORTED       0x0001
#define XINPUT_CAPS_WIRELESS            0x0002
#define XINPUT_CAPS_VOICE_SUPPORTED     0x0004
#define XINPUT_CAPS_PMD_SUPPORTED       0x0008

// XINPUT_GAMEPAD.wButtons
#define XINPUT_GAMEPAD_DPAD_UP          0x0001
#define XINPUT_GAMEPAD_DPAD_DOWN        0x0002
#define XINPUT_GAMEPAD_DPAD_LEFT        0x0004
#define XINPUT_GAMEPAD_DPAD_RIGHT       0x0008
#define XINPUT_GAMEPAD_START            0x0010
#define XINPUT_GAMEPAD_BACK             0x0020
#define XINPUT_GAMEPAD_LEFT_THUMB       0x0040
#define XINPUT_GAMEPAD_RIGHT_THUMB      0x0080
#define XINPUT_GAMEPAD_LEFT_SHOULDER    0x0100
#define XINPUT_GAMEPAD_RIGHT_SHOULDER   0x0200
#define XINPUT_GAMEPAD_A                0x1000
#define XINPUT_GAMEPAD_B                0x2000
#define XINPUT_GAMEPAD_X                0x4000
#define XINPUT_GAMEPAD_Y                0x8000

#define XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE  7849
#define XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE 8689
#define XINPUT_GAMEPAD_TRIGGER_THRESHOLD    30

// XINPUT_KEYSTROKE.Flags
#define XINPUT_KEYSTROKE_KEYDOWN        0x0001
#define XINPUT_KEYSTROKE_KEYUP          0x0002
#define XINPUT_KEYSTROKE_REPEAT         0x0004
#define XINPUT_KEYSTROKE_SHIFT          0x0008
#define XINPUT_KEYSTROKE_CTRL           0x0010
#define XINPUT_KEYSTROKE_ALT            0x0020
#define XINPUT_KEYSTROKE_ALTGR          0x0040
#define XINPUT_KEYSTROKE_CAPSLOCK       0x0080
#define XINPUT_KEYSTROKE_NUMLOCK        0x0100
#define XINPUT_KEYSTROKE_ROMAJI         0x0200
#define XINPUT_KEYSTROKE_HIRAGANA       0x0400
#define XINPUT_KEYSTROKE_HANGUL         0x0800
#define XINPUT_KEYSTROKE_VALIDUNICODE   0x1000
#define XINPUT_KEYSTROKE_BOPOMOFO       0x2000
#define XINPUT_KEYSTROKE_CHAJEI         0x4000
#define XINPUT_KEYSTROKE_REMOTE         0x8000

// XInputGetKeystroke dwFlags
#define XINPUT_FLAG_GAMEPAD             0x00000001
#define XINPUT_FLAG_KEYBOARD            0x00000002
#define XINPUT_FLAG_REMOTE              0x00000004
#define XINPUT_FLAG_ANYDEVICE           0x000000FF
#define XINPUT_FLAG_NO_MASQUERADE       0x10000000
#define XINPUT_FLAG_DISABLE_ABXY        0x20000000
#define XINPUT_FLAG_ANYUSER             0x40000000

// XINPUT_KEYBOARDSTATE.bModifiers
#define XINPUT_MODIFIER_LCONTROL        0xE0
#define XINPUT_MODIFIER_LSHIFT          0xE1
#define XINPUT_MODIFIER_LALT            0xE2
#define XINPUT_MODIFIER_LGUI            0xE3
#define XINPUT_MODIFIER_RCONTROL        0xE4
#define XINPUT_MODIFIER_RSHIFT          0xE5
#define XINPUT_MODIFIER_RALT            0xE6
#define XINPUT_MODIFIER_RGUI            0xE7
#define XINPUT_MAX_KEYBOARD_STATE       6

typedef struct _XINPUT_GAMEPAD
{
    WORD  wButtons;
    BYTE  bLeftTrigger;
    BYTE  bRightTrigger;
    SHORT sThumbLX;
    SHORT sThumbLY;
    SHORT sThumbRX;
    SHORT sThumbRY;
} XINPUT_GAMEPAD, *PXINPUT_GAMEPAD;

typedef struct _XINPUT_STATE
{
    DWORD          dwPacketNumber;
    XINPUT_GAMEPAD Gamepad;
} XINPUT_STATE, *PXINPUT_STATE;

typedef struct _XINPUT_VIBRATION
{
    WORD wLeftMotorSpeed;
    WORD wRightMotorSpeed;
} XINPUT_VIBRATION, *PXINPUT_VIBRATION;

typedef struct _XINPUT_CAPABILITIES
{
    BYTE             Type;
    BYTE             SubType;
    WORD             Flags;
    XINPUT_GAMEPAD   Gamepad;
    XINPUT_VIBRATION Vibration;
} XINPUT_CAPABILITIES, *PXINPUT_CAPABILITIES;

typedef struct _XINPUT_KEYSTROKE
{
    WORD  VirtualKey;
    WCHAR Unicode;
    WORD  Flags;
    BYTE  UserIndex;
    BYTE  HidCode;
} XINPUT_KEYSTROKE, *PXINPUT_KEYSTROKE;

typedef struct _XINPUT_KEYBOARDSTATE
{
    BYTE bModifiers;
    BYTE bReserved;
    BYTE HidCodes[XINPUT_MAX_KEYBOARD_STATE];
    WORD VKCodes[XINPUT_MAX_KEYBOARD_STATE];
} XINPUT_KEYBOARDSTATE, *PXINPUT_KEYBOARDSTATE;

// The XInput functions (the XDK declares them in <xbox.h>; declared here too so a file that only
// includes this header can call them).  Implemented in port/platform/xinput.cpp.
DWORD WINAPI XInputGetState(DWORD dwUserIndex, PXINPUT_STATE pState);
DWORD WINAPI XInputSetState(DWORD dwUserIndex, PXINPUT_VIBRATION pVibration);
DWORD WINAPI XInputGetCapabilities(DWORD dwUserIndex, DWORD dwFlags,
                                   PXINPUT_CAPABILITIES pCapabilities);
DWORD WINAPI XInputGetKeystroke(DWORD dwUserIndex, DWORD dwFlags, PXINPUT_KEYSTROKE pKeystroke);

#ifdef __cplusplus
}
#endif

#endif // SK8_XDK_SHIM_XINPUTDEFS_H

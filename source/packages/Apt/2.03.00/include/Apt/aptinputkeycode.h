// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The input codes Apt receives (AptInputType: keys, mouse, pad buttons, analog sticks); game
/// teams map the pad codes to their buttons.
/// Apt.lib shipped without debug info: the Skate 1 PDB file lists name this header
/// (include\Apt\aptinputkeycode.h; Apt 3.02.02 AptInputKeyCode.h). The enum is the PDB layout
/// with the 2.03 values (no gesture codes).

#ifndef APT_APTINPUTKEYCODE_H
#define APT_APTINPUTKEYCODE_H

#if defined _MSC_VER
    #pragma once
#endif

/// An input event code: ASCII keys and editing keys (AptInputType_*), the platform key codes
/// they come from (AptKeycode_*), pad buttons under each platform's names, controller
/// connection changes and the two analog sticks.
enum AptInputType
{
    AptInputType_MouseButton0 = 0,
    AptInputType_Left = 1,
    AptInputType_Right = 2,
    AptInputType_Home = 3,
    AptInputType_End = 4,
    AptInputType_Insert = 5,
    AptInputType_Delete = 6,
    AptInputType_Backspace = 8,
    AptInputType_Enter = 13,
    AptInputType_Up = 14,
    AptInputType_Down = 15,
    AptInputType_PgUp = 16,
    AptInputType_PgDn = 17,
    AptInputType_Tab = 18,
    AptInputType_Escape = 19,
    AptInputType_ASCII32 = 32,
    AptInputType_ASCII126 = 126,
    AptInputType_MouseMovement = 200,
    AptKeycode_Left = 37,
    AptKeycode_Right = 39,
    AptKeycode_Home = 36,
    AptKeycode_End = 35,
    AptKeycode_Insert = 45,
    AptKeycode_Delete = 46,
    AptKeycode_Backspace = 8,
    AptKeycode_Enter = 13,
    AptKeycode_Up = 38,
    AptKeycode_Down = 40,
    AptKeycode_PgUp = 33,
    AptKeycode_PgDn = 34,
    AptKeycode_Tab = 9,
    AptKeycode_Escape = 27,
    AptInputType_PadSelect = 300,
    AptInputType_PadBack = 300,
    AptInputType_PadStart = 301,
    AptInputType_PadCross = 302,
    AptInputType_PadA = 302,
    AptInputType_PadCircle = 303,
    AptInputType_PadB = 303,
    AptInputType_PadTriangle = 304,
    AptInputType_PadX = 304,
    AptInputType_PadSquare = 305,
    AptInputType_PadY = 305,
    AptInputType_PadL1 = 306,
    AptInputType_PadBlack = 306,
    AptInputType_PadR1 = 307,
    AptInputType_PadWhite = 307,
    AptInputType_PadZTrigger = 307,
    AptInputType_PadL2 = 308,
    AptInputType_PadL = 308,
    AptInputType_PadR2 = 309,
    AptInputType_PadR = 309,
    AptInputType_PadL3 = 310,
    AptInputType_PadR3 = 311,
    AptInputType_Connected = 400,
    AptInputType_Disconnected = 401,
    AptInputType_LeftAnalogStick = 501,
    AptInputType_RightAnalogStick = 502,
    AptInputType_NumInputs = 503,
};

#endif // APT_APTINPUTKEYCODE_H

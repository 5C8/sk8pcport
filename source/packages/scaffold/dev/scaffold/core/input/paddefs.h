// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Raw pad input record shared by the pad devices and the input device manager.

#ifndef SCAFFOLD_CORE_INPUT_PADDEFS_H
#define SCAFFOLD_CORE_INPUT_PADDEFS_H

#if defined _MSC_VER
    #pragma once
#endif

#include <string.h>

namespace InputDevices {

// The most buttons (and axes) a pad reports. cInputPad::Update asserts against it by this name (the
// binary's assert text); it has no symbol or storage in the binary, so it is an enumerator here.
enum
{
    kMaxButtons = 24
};

/// One pad's input as sampled from the hardware (cPadDevice::SampleButtons): the number of buttons
/// the device reported (0 when no pad is connected) and the value of each button or axis.
struct CacheLine
{
    int NumButtons;
    float Buttons[24];

    // 0x82A81120
    CacheLine()
    {
        memset(this, 0, sizeof(CacheLine));
    }
};

} // namespace InputDevices

#endif // SCAFFOLD_CORE_INPUT_PADDEFS_H

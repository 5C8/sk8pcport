// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cXenonPadDevice, the Xbox 360 controller implementation of cPadDevice (XInput).

#ifndef SCAFFOLD_CORE_INPUT_XENONPAD_H
#define SCAFFOLD_CORE_INPUT_XENONPAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "paddevice.h"

#include <xtl.h>            // the Win32 types xinputdefs.h uses
#include <xinputdefs.h>

/// Button slots of an Xbox 360 controller: the indices of the values cXenonPadDevice::SampleButtons
/// fills (digital buttons, the two triggers, and each stick as four directions).
enum eXenonPadButtonMap
{
    kXenonPad_DPadU = 0,
    kXenonPad_DPadD = 1,
    kXenonPad_DPadL = 2,
    kXenonPad_DPadR = 3,
    kXenonPad_Start = 4,
    kXenonPad_Back = 5,
    kXenonPad_LStick = 6,
    kXenonPad_RStick = 7,
    kXenonPad_LBumper = 8,
    kXenonPad_RBumper = 9,
    kXenonPad_LTrigger = 10,
    kXenonPad_RTrigger = 11,
    kXenonPad_A = 12,
    kXenonPad_B = 13,
    kXenonPad_X = 14,
    kXenonPad_Y = 15,
    kXenonPad_LStickR = 16,
    kXenonPad_LStickL = 17,
    kXenonPad_LStickU = 18,
    kXenonPad_LStickD = 19,
    kXenonPad_RStickR = 20,
    kXenonPad_RStickL = 21,
    kXenonPad_RStickU = 22,
    kXenonPad_RStickD = 23,
    kXenonPad_NUM = 24,
};

/// One Xbox 360 controller, read through XInput: SampleButtons maps the controller state to button
/// values, SetActuator drives its two vibration motors.
class cXenonPadDevice : public cPadDevice
{
public:
    /// A vibration motor: the speed asked for (SetActuator) and the speed last sent to the pad.
    struct tActuator
    {
        unsigned short DesiredFrequency;
        unsigned short SetFrequency;
    };

private:
    unsigned long mIndex;
    bool mIsActive;
    cXenonPadDevice::tActuator mActuators[2];
    _XINPUT_VIBRATION mInputVirbration;

public:
    cXenonPadDevice(int idx);

    virtual int SampleButtons(float values[], int max);

    virtual int NumActuators();

    virtual void SetActuator(int actuator, float frequency);

private:
    void InitDevice();

    int MapStateToButtons(_XINPUT_STATE state, float values[], int max);
};

#endif // SCAFFOLD_CORE_INPUT_XENONPAD_H

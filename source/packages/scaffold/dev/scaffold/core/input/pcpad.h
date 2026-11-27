// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cPCPadDevice, the PC implementation of cPadDevice: a controller (XInput or SDL3), read
/// through the PC platform layer (sk8pc/input.h).  The PC twin of xenonpad.h; the button slots
/// are the console's (eXenonPadButtonMap), so the game's input maps (data\state) work unchanged.

#ifndef SCAFFOLD_CORE_INPUT_PCPAD_H
#define SCAFFOLD_CORE_INPUT_PCPAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "paddevice.h"
#include "xenonpad.h"       // eXenonPadButtonMap: the button slots are the same on PC

/// One pad of the PC platform layer: SampleButtons maps its state to button values, SetActuator
/// drives the two vibration motors.
class cPCPadDevice : public cPadDevice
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
    cPCPadDevice::tActuator mActuators[2];

public:
    cPCPadDevice(int idx);

    virtual int SampleButtons(float values[], int max);

    virtual int NumActuators();

    virtual void SetActuator(int actuator, float frequency);

private:
    void InitDevice();
};

#endif // SCAFFOLD_CORE_INPUT_PCPAD_H

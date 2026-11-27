// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cPadDevice, the interface of a game pad device (the Xenon pad implements it).

#ifndef SCAFFOLD_CORE_INPUT_PADDEVICE_H
#define SCAFFOLD_CORE_INPUT_PADDEVICE_H

#if defined _MSC_VER
    #pragma once
#endif

/// A game pad device: samples its buttons as float values and drives its actuators (vibration
/// motors). Construct creates the platform's pad devices (at most 4 Xenon pads).
class cPadDevice
{
public:
    // 0x83738F28
    virtual ~cPadDevice()
    {
    }

    virtual int SampleButtons(float *, int) = 0;

    virtual int NumActuators() = 0;

    virtual void SetActuator(int, float) = 0;

    void ResetActuators();

    // 0x83738F38
    virtual bool IsIntercepted() const
    {
        return false;
    }

private:
    // The device manager creates the pads (its Init is the only caller of Construct). The PDB does
    // not record friend declarations; this one is needed for that call.
    friend class cInputDeviceMgr;

    static int Construct(cPadDevice *pads[], int maxpads);

    static void BeginPoll();
};

#endif // SCAFFOLD_CORE_INPUT_PADDEVICE_H

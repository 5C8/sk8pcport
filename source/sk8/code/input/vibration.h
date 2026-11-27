// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Input::Vibration: the rumble of one controller (pulse channels over a base rumble).

#ifndef INPUT_VIBRATION_H
#define INPUT_VIBRATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"

class cPadDevice;

namespace Sk8 {
namespace Input {

/// The rumble of one controller: kNumFreqChannels decaying pulses (low and high frequency motor strengths)
/// on top of a decaying base rumble, summed into the pad's two motors every update.
class Vibration
{
public:
    enum
    {
        kLowFrequency = 0,
        kHighFrequency = 1,
        kNumFrequency = 2,
    };

    static const unsigned int kNumFreqChannels = 4;
private:
    cPadDevice *mPadDevice;
    float mFrequencyChannels[4][2];
    float mDecayChannels[4];
    float mBaseFrequency[2];
    float mBaseDecay;
    bool mEnabled;

public:
    Vibration(cPadDevice *device);

    virtual ~Vibration();

    void SetPadDevice(cPadDevice *device)
    {
// The assert passes the line of the original header.
#line 24
        XCORE_ASSERT(device);
        mPadDevice = device;
    }

    void Rumble(float low, float high, float decay)
    {
        SetBaseRumble(low, high, decay);
    }

    void SetBaseRumble(float low, float high, float decay);

    void SetRumble(float low, float high, float decay, unsigned int channel);

    void Reset();

    void Update();

    void Render(float x, float y);

    void SetEnabledState(bool state)
    {
        mEnabled = state;
    }
};

} // namespace Input
} // namespace Sk8

void RumbleFn(void *dummy);

void RumbleHaltFn(void *dummy);

#endif // INPUT_VIBRATION_H

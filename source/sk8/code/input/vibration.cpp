// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Controller vibration: per-channel rumble pulses that decay each update, on top of a base rumble.

#include "vibration.h"

#include "main/sk8appman.h"
#include "physics/phystypes.h"
#include "render/font/font.h"
#include "render/font/fontmanager.h"
#include "rw/math/fpu/scalar.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/input/paddevice.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/util.h"

static cVarBoolRef kInputEnableVibration("Input_Hardware", "kInputEnableVibration", "Enable Vibration", true, NULL);
static cVarFloatRef kInputLow("Input_Hardware_Vibrataion_Test", "kInputLow", "Low Freq", 0.0, 0.0, 1.0, NULL);
static cVarFloatRef kInputHigh("Input_Hardware_Vibrataion_Test", "kInputHigh", "High Freq", 0.0, 0.0, 1.0, NULL);
static cVarFloatRef kInputDecay("Input_Hardware_Vibrataion_Test", "kInputDecay", "Decay", 0.0, 0.0, 10.0, NULL);
static cVarCallbackRef __RumbleFn("Input_Hardware_Vibrataion_Test", "RumbleFn", "Rumble", RumbleFn, NULL);
static cVarCallbackRef __RumbleHaltFn("Input_Hardware_Vibrataion_Test", "RumbleHaltFn", "Halt", RumbleHaltFn, NULL);

/**
  \brief Console callback: sets pad 0's base rumble from the test console variables.
*/
// 0x82A80F68
void RumbleFn(void *dummy)
{
    Sk8::SK8App->GetVibration(0)->Rumble(kInputLow, kInputHigh, kInputDecay);
}

/**
  \brief Console callback: stops pad 0's rumble.
*/
// 0x82A7ECF0
void RumbleHaltFn(void *dummy)
{
    Sk8::SK8App->GetVibration(0)->Reset();
}

namespace Sk8 {
namespace Input {

/**
  \brief Silent, enabled vibration of device.
*/
// 0x82A7ED30
Vibration::Vibration(cPadDevice *device)
    : mEnabled(true)
{
    SetPadDevice(device);
    Reset();
}

// 0x82A7B5B0
Vibration::~Vibration()
{
}

/**
  \brief Starts a rumble pulse on one channel; it decays every update (see Update).
  \param low      Low frequency motor strength, clamped to [0, 1].
  \param high     High frequency motor strength, clamped to [0, 1].
  \param decay    Decay rate per second: each update keeps 1 - decay * kUpdateTime of the strength.
  \param channel  Pulse channel, below kNumFreqChannels.
*/
// 0x82A7EE30
void Vibration::SetRumble(float low, float high, float decay, unsigned int channel)
{
    if (!kInputEnableVibration || !mEnabled)
        return;

// The assert passes the line of the original source.
#line 56
    XCORE_ASSERT_MSG(channel < kNumFreqChannels, "Vibration -- invalid frequency channel %d (%d channel availible)", channel, kNumFreqChannels);
    mFrequencyChannels[channel][kLowFrequency] = rw::math::fpu::Min(1.0f, rw::math::fpu::Max(low, 0.0f));
    mFrequencyChannels[channel][kHighFrequency] = rw::math::fpu::Min(1.0f, rw::math::fpu::Max(high, 0.0f));
    mDecayChannels[channel] = xcore::bracket(0.0f, 1.0f - decay * kUpdateTime, 1.0f);
}

/**
  \brief Sets the base rumble, the floor of the motor strengths (it decays too).
  \param low    Low frequency motor strength, clamped to [0, 1].
  \param high   High frequency motor strength, clamped to [0, 1].
  \param decay  Decay rate per second, as in SetRumble.
*/
// 0x82A7EF70
void Vibration::SetBaseRumble(float low, float high, float decay)
{
    if (!kInputEnableVibration || !mEnabled)
        return;

    mBaseFrequency[kLowFrequency] = rw::math::fpu::Min(1.0f, rw::math::fpu::Max(low, 0.0f));
    mBaseFrequency[kHighFrequency] = rw::math::fpu::Min(1.0f, rw::math::fpu::Max(high, 0.0f));
    mBaseDecay = xcore::bracket(0.0f, 1.0f - decay * kUpdateTime, 1.0f);
}

/**
  \brief Stops all rumble: clears every channel and the base, and resets the pad's motors.
*/
// 0x82A7B5C8
void Vibration::Reset()
{
    for (unsigned int channel = 0; channel < kNumFreqChannels; ++channel)
    {
        mFrequencyChannels[channel][kLowFrequency] = 0.0f;
        mFrequencyChannels[channel][kHighFrequency] = 0.0f;
        mDecayChannels[channel] = 0.0f;
    }
    mBaseFrequency[kLowFrequency] = 0.0f;
    mBaseFrequency[kHighFrequency] = 0.0f;
    mBaseDecay = 0.0f;
    mPadDevice->ResetActuators();
}

/**
  \brief Drives a two-motor pad with the sum of the channels (at least the base, at most 1), then decays the
         channels and the base. Resets everything while vibration is disabled.
*/
// 0x82A7F020
void Vibration::Update()
{
    if (!kInputEnableVibration)
    {
        Reset();
        return;
    }

    if (mPadDevice->NumActuators() != kNumFrequency)
        return;

    float low = 0.0f;
    float high = 0.0f;
    for (unsigned int channel = 0; channel < kNumFreqChannels; ++channel)
    {
        low += mFrequencyChannels[channel][kLowFrequency];
        high += mFrequencyChannels[channel][kHighFrequency];
    }
    low = rw::math::fpu::Max(low, mBaseFrequency[kLowFrequency]);
    high = rw::math::fpu::Max(high, mBaseFrequency[kHighFrequency]);
    mPadDevice->SetActuator(kLowFrequency, xcore::bracket(0.0f, low, 1.0f));
    mPadDevice->SetActuator(kHighFrequency, xcore::bracket(0.0f, high, 1.0f));

    for (unsigned int channel = 0; channel < kNumFreqChannels; ++channel)
    {
        mFrequencyChannels[channel][kLowFrequency] *= mDecayChannels[channel];
        mFrequencyChannels[channel][kHighFrequency] *= mDecayChannels[channel];
    }
    mBaseFrequency[kLowFrequency] *= mBaseDecay;
    mBaseFrequency[kHighFrequency] *= mBaseDecay;
}

/**
  \brief Prints the base rumble strengths with the debug font.
  \param x  Left, in pixels.
  \param y  Top, in pixels.
*/
// 0x82A83528
void Vibration::Render(float x, float y)
{
    SingletonHolder<Sk8::Render::cFontManager, DynamicMemorySingletonTypeTraits<Sk8::Render::cFontManager> >::Get().GetDebugFont()->Printf(
        x, y, "Low Freq: %.2f\nHigh Freq: %.2f", mBaseFrequency[kLowFrequency], mBaseFrequency[kHighFrequency]);
}

} // namespace Input
} // namespace Sk8

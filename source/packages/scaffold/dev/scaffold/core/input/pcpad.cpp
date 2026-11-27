// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cPCPadDevice: a pad of the PC platform layer (XInput or SDL3 controllers merged by its
/// input system), and cPadDevice::Construct, which creates the platform's pad devices.
/// The PC twin of xenonpad.cpp: the dead zone, the stick and trigger scaling and the button slots
/// are the console's; only where the state comes from differs (sk8pc/input.h, so that an SDL
/// backend can take over on Linux / Android).

#include "pcpad.h"

#include "rw/core/stdc/string.h"
#include "rw/math/vpu/scalar.h"
#include "scaffold/core/math/math.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"

#include "sk8pc/input.h"

#include <xinputdefs.h>

namespace {

/// Number of pads Construct creates at most (the four XInput user indices).
enum { kMaxPCPads = 4 };

// Stick dead zone, as on the console (xenonpad.cpp): a deflection up to PC_STICK_DEAD_ZONE (of a
// unit circle) reads 0, the next PC_STICK_RANGE is scaled to 0..1, shorter than
// PC_STICK_MIN_LENGTH is centered.
#define PC_STICK_DEAD_ZONE 0.25f
#define PC_STICK_RANGE 0.7f
#define PC_STICK_MIN_LENGTH 0.001f

/// The positive part of a stick axis: v when it is above 0, else 0.
inline float PCPositivePart(float v)
{
    return Math::Fsel(-v, 0.0f, v);
}

/**
  \brief Applies the dead zone to a stick deflection and stores it as four directions.
  \param thumbX, thumbY  The raw stick axes (-32768..32767).
  \param values          The four direction values: right, left, up, down.
*/
inline void PCMapStick(short thumbX, short thumbY, float *values)
{
    float x = thumbX * (1.0f / 32768.0f);
    float y = thumbY * (1.0f / 32768.0f);
    float length = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(x * x + y * y)).GetFloat();

    float scale;
    if (length < PC_STICK_MIN_LENGTH)
    {
        scale = 0.0f;
    }
    else
    {
        float scaledLength = (length - PC_STICK_DEAD_ZONE) * (1.0f / PC_STICK_RANGE);
        if (scaledLength < 0.0f)
            scaledLength = 0.0f;
        else if (scaledLength > 1.0f)
            scaledLength = 1.0f;
        scale = scaledLength / length;
    }

    x *= scale;
    y *= scale;
    values[0] = PCPositivePart(x);
    values[1] = PCPositivePart(-x);
    values[2] = PCPositivePart(y);
    values[3] = PCPositivePart(-y);
}

} // namespace

/**
  \brief Creates the device for the pad at user index idx, inactive, motors off.
  \param idx  The user index (0-3).
*/
cPCPadDevice::cPCPadDevice(int idx)
    : mIndex(idx)
    , mIsActive(false)
{
    InitDevice();
}

/**
  \brief Turns the vibration off: both motors asked for speed 0, the pad marked as running at 1
         so that the next SampleButtons sends the 0.
*/
void cPCPadDevice::InitDevice()
{
    mActuators[0].DesiredFrequency = 0;
    mActuators[0].SetFrequency = 1;
    mActuators[1].DesiredFrequency = 0;
    mActuators[1].SetFrequency = 1;
}

/**
  \brief Number of vibration motors (left and right).
*/
int cPCPadDevice::NumActuators()
{
    return 2;
}

/**
  \brief Reads the pad: sends changed motor speeds to it, then fills values with its buttons,
         triggers and sticks (see eXenonPadButtonMap).
  \param values  Receives kXenonPad_NUM button values.
  \param max     Size of values.
  \return        Number of values written; 0 when nothing is connected at this index (the device
                 is marked inactive).
*/
int cPCPadDevice::SampleButtons(float values[], int max)
{
    sk8pc::PadState state;
    if (!sk8pc::InputGetPad(mIndex, &state))
    {
        mIsActive = false;
        return 0;
    }
    mIsActive = true;

    if (mActuators[0].DesiredFrequency != mActuators[0].SetFrequency
        || mActuators[1].DesiredFrequency != mActuators[1].SetFrequency)
    {
        mActuators[0].SetFrequency = mActuators[0].DesiredFrequency;
        mActuators[1].SetFrequency = mActuators[1].DesiredFrequency;
        sk8pc::InputSetVibration(mIndex, mActuators[0].DesiredFrequency, mActuators[1].DesiredFrequency);
    }

    XCORE_ASSERT(max >= kXenonPad_NUM);

    const unsigned int b = state.buttons;
    values[kXenonPad_DPadU] = (b & XINPUT_GAMEPAD_DPAD_UP) ? 1.0f : 0.0f;
    values[kXenonPad_DPadD] = (b & XINPUT_GAMEPAD_DPAD_DOWN) ? 1.0f : 0.0f;
    values[kXenonPad_DPadL] = (b & XINPUT_GAMEPAD_DPAD_LEFT) ? 1.0f : 0.0f;
    values[kXenonPad_DPadR] = (b & XINPUT_GAMEPAD_DPAD_RIGHT) ? 1.0f : 0.0f;
    values[kXenonPad_Start] = (b & XINPUT_GAMEPAD_START) ? 1.0f : 0.0f;
    values[kXenonPad_Back] = (b & XINPUT_GAMEPAD_BACK) ? 1.0f : 0.0f;
    values[kXenonPad_LStick] = (b & XINPUT_GAMEPAD_LEFT_THUMB) ? 1.0f : 0.0f;
    values[kXenonPad_RStick] = (b & XINPUT_GAMEPAD_RIGHT_THUMB) ? 1.0f : 0.0f;
    values[kXenonPad_LBumper] = (b & XINPUT_GAMEPAD_LEFT_SHOULDER) ? 1.0f : 0.0f;
    values[kXenonPad_RBumper] = (b & XINPUT_GAMEPAD_RIGHT_SHOULDER) ? 1.0f : 0.0f;
    values[kXenonPad_LTrigger] = state.leftTrigger * (1.0f / 255.0f);
    values[kXenonPad_RTrigger] = state.rightTrigger * (1.0f / 255.0f);
    values[kXenonPad_A] = (b & XINPUT_GAMEPAD_A) ? 1.0f : 0.0f;
    values[kXenonPad_B] = (b & XINPUT_GAMEPAD_B) ? 1.0f : 0.0f;
    values[kXenonPad_X] = (b & XINPUT_GAMEPAD_X) ? 1.0f : 0.0f;
    values[kXenonPad_Y] = (b & XINPUT_GAMEPAD_Y) ? 1.0f : 0.0f;

    PCMapStick(state.thumbLX, state.thumbLY, &values[kXenonPad_LStickR]);
    PCMapStick(state.thumbRX, state.thumbRY, &values[kXenonPad_RStickR]);
    return kXenonPad_NUM;
}

/**
  \brief Sets the speed of a vibration motor; SampleButtons sends it to the pad.
  \param actuator   The motor: 0 left, 1 right.
  \param frequency  The speed, 0..1 (clamped).
*/
void cPCPadDevice::SetActuator(int actuator, float frequency)
{
    XCORE_ASSERT(actuator >= 0 && actuator < arraysize(mActuators));

    unsigned short speed;
    if (frequency == 0.0f)
    {
        speed = 0;
    }
    else
    {
        int scaled = static_cast<int>(frequency * 65535.0f);
        if (scaled < 0)
            scaled = 0;
        else if (scaled > 0xFFFF)
            scaled = 0xFFFF;
        speed = static_cast<unsigned short>(scaled);
    }

    mActuators[actuator].DesiredFrequency = speed;
}

/**
  \brief Creates the platform's pad devices: one cPCPadDevice per user index.
  \param pads     Receives the devices.
  \param maxpads  Size of pads.
  \return         Number of devices created (at most 4).
*/
int cPadDevice::Construct(cPadDevice *pads[], int maxpads)
{
    int numPads = maxpads;
    if (numPads > kMaxPCPads)
        numPads = kMaxPCPads;

    for (int i = 0; i < numPads; ++i)
        pads[i] = new (kMemCategory_System, "cPCPadDevice", EA::Allocator::MEM_PERM) cPCPadDevice(i);

    return numPads;
}

/**
  \brief Called before the devices are sampled; nothing to do for this platform.
*/
void cPadDevice::BeginPoll()
{
}

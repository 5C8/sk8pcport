// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cXenonPadDevice: an Xbox 360 controller read through XInput, and cPadDevice::Construct, which
/// creates the platform's pad devices.
///
/// The asserts pass __LINE__ and the binary has those numbers: the #line directives put them on
/// their lines of the original file.

#include "xenonpad.h"

#include "rw/core/stdc/string.h"
#include "rw/math/vpu/scalar.h"
#include "scaffold/core/math/math.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"

#include <xtl.h>
#include <xinputdefs.h>

namespace {

/// Number of pads Construct creates at most (the four XInput user indices).
enum { kMaxXenonPads = 4 };

// Stick dead zone (MapStateToButtons): a stick deflection up to STICK_DEAD_ZONE (of a unit
// circle) reads 0, and the next STICK_RANGE is scaled to 0..1. Deflections shorter than
// STICK_MIN_LENGTH are treated as centered. Macros: the binary loads them as literals (a const float
// here would be a variable).
#define STICK_DEAD_ZONE 0.25f
#define STICK_RANGE 0.7f
#define STICK_MIN_LENGTH 0.001f

/// The positive part of a stick axis: v when it is above 0, else 0.
inline float PositivePart(float v)
{
    return Math::Fsel(-v, 0.0f, v);
}

/**
  \brief Applies the dead zone to a stick deflection and stores it as four directions.
  \param thumbX, thumbY  The raw stick axes (-32768..32767).
  \param values          The four direction values: right, left, up, down.
*/
__forceinline void MapStick(short thumbX, short thumbY, float *values)
{
    float x = thumbX * (1.0f / 32768.0f);
    float y = thumbY * (1.0f / 32768.0f);
    float length = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(x * x + y * y)).GetFloat();

    // Scale the deflection so that its length runs from 0 at the dead zone edge to 1 at
    // STICK_DEAD_ZONE + STICK_RANGE, keeping its direction.
    float scale;
    if (length < STICK_MIN_LENGTH)
    {
        scale = 0.0f;
    }
    else
    {
        float scaledLength = (length - STICK_DEAD_ZONE) * (1.0f / STICK_RANGE);
        if (scaledLength < 0.0f)
            scaledLength = 0.0f;
        else if (scaledLength > 1.0f)
            scaledLength = 1.0f;
        scale = scaledLength / length;
    }

    x *= scale;
    y *= scale;
    values[0] = PositivePart(x);
    values[1] = PositivePart(-x);
    values[2] = PositivePart(y);
    values[3] = PositivePart(-y);
}

} // namespace

/**
  \brief Creates the device for the controller at XInput user index idx, inactive, motors off.
  \param idx  The XInput user index (0-3).
*/
// 0x8373E3F8
cXenonPadDevice::cXenonPadDevice(int idx)
    : mIndex(idx)
    , mIsActive(false)
{
    InitDevice();
}

/**
  \brief Turns the vibration off: both motors asked for speed 0, the pad marked as running at 1
         so that the next SampleButtons sends the 0.
*/
// 0x837390A0
void cXenonPadDevice::InitDevice()
{
    rw::core::stdc::MemFill32(&mInputVirbration, 0, sizeof(mInputVirbration));
    mActuators[0].DesiredFrequency = 0;
    mActuators[0].SetFrequency = 1;
    mActuators[1].DesiredFrequency = 0;
    mActuators[1].SetFrequency = 1;
}

/**
  \brief Number of vibration motors (left and right).
*/
// 0x837390F0
int cXenonPadDevice::NumActuators()
{
    return 2;
}

/**
  \brief Reads the controller: sends changed motor speeds to it, then fills values with its
         buttons, triggers and sticks (see eXenonPadButtonMap).
  \param values  Receives kXenonPad_NUM button values.
  \param max     Size of values.
  \return        Number of values written; 0 when the controller is not connected (the device is
                 marked inactive).
*/
// 0x8373E4C8
int cXenonPadDevice::SampleButtons(float values[], int max)
{
    XINPUT_STATE state;
    if (XInputGetState(mIndex, &state) != ERROR_SUCCESS)
    {
        mIsActive = false;
        return 0;
    }

    if (mActuators[0].DesiredFrequency != mActuators[0].SetFrequency
        || mActuators[1].DesiredFrequency != mActuators[1].SetFrequency)
    {
        mActuators[0].SetFrequency = mActuators[0].DesiredFrequency;
        mInputVirbration.wLeftMotorSpeed = mActuators[0].DesiredFrequency;
        mInputVirbration.wRightMotorSpeed = mActuators[1].DesiredFrequency;
        mActuators[1].SetFrequency = mActuators[1].DesiredFrequency;
        XInputSetState(mIndex, &mInputVirbration);
    }

    return MapStateToButtons(state, values, max);
}

/**
  \brief Sets the speed of a vibration motor; SampleButtons sends it to the controller.
  \param actuator   The motor: 0 left, 1 right.
  \param frequency  The speed, 0..1 (clamped).
*/
// 0x8373E570
void cXenonPadDevice::SetActuator(int actuator, float frequency)
{
#line 53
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
  \brief Converts an XInput state to button values: 1 or 0 for the digital buttons, 0..1 for the
         triggers, and each stick, with a dead zone, as four directions of 0..1.
  \param state   The controller state.
  \param values  Receives kXenonPad_NUM values, indexed by eXenonPadButtonMap.
  \param max     Size of values.
  \return        kXenonPad_NUM.
*/
// 0x837390F8
int cXenonPadDevice::MapStateToButtons(XINPUT_STATE state, float values[], int max)
{
#line 59
    XCORE_ASSERT(max >= kXenonPad_NUM);

    const XINPUT_GAMEPAD &pad = state.Gamepad;
    values[kXenonPad_DPadU] = (pad.wButtons & XINPUT_GAMEPAD_DPAD_UP) ? 1.0f : 0.0f;
    values[kXenonPad_DPadD] = (pad.wButtons & XINPUT_GAMEPAD_DPAD_DOWN) ? 1.0f : 0.0f;
    values[kXenonPad_DPadL] = (pad.wButtons & XINPUT_GAMEPAD_DPAD_LEFT) ? 1.0f : 0.0f;
    values[kXenonPad_DPadR] = (pad.wButtons & XINPUT_GAMEPAD_DPAD_RIGHT) ? 1.0f : 0.0f;
    values[kXenonPad_Start] = (pad.wButtons & XINPUT_GAMEPAD_START) ? 1.0f : 0.0f;
    values[kXenonPad_Back] = (pad.wButtons & XINPUT_GAMEPAD_BACK) ? 1.0f : 0.0f;
    values[kXenonPad_LStick] = (pad.wButtons & XINPUT_GAMEPAD_LEFT_THUMB) ? 1.0f : 0.0f;
    values[kXenonPad_RStick] = (pad.wButtons & XINPUT_GAMEPAD_RIGHT_THUMB) ? 1.0f : 0.0f;
    values[kXenonPad_LBumper] = (pad.wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER) ? 1.0f : 0.0f;
    values[kXenonPad_RBumper] = (pad.wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) ? 1.0f : 0.0f;
    values[kXenonPad_LTrigger] = pad.bLeftTrigger * (1.0f / 255.0f);
    values[kXenonPad_RTrigger] = pad.bRightTrigger * (1.0f / 255.0f);
    values[kXenonPad_A] = (pad.wButtons & XINPUT_GAMEPAD_A) ? 1.0f : 0.0f;
    values[kXenonPad_B] = (pad.wButtons & XINPUT_GAMEPAD_B) ? 1.0f : 0.0f;
    values[kXenonPad_X] = (pad.wButtons & XINPUT_GAMEPAD_X) ? 1.0f : 0.0f;
    values[kXenonPad_Y] = (pad.wButtons & XINPUT_GAMEPAD_Y) ? 1.0f : 0.0f;

    MapStick(pad.sThumbLX, pad.sThumbLY, &values[kXenonPad_LStickR]);
    MapStick(pad.sThumbRX, pad.sThumbRY, &values[kXenonPad_RStickR]);
    return kXenonPad_NUM;
}

/**
  \brief Creates the platform's pad devices: one cXenonPadDevice per XInput user index.
  \param pads     Receives the devices.
  \param maxpads  Size of pads.
  \return         Number of devices created (at most 4).
*/
// 0x83742880
int cPadDevice::Construct(cPadDevice *pads[], int maxpads)
{
    int numPads = maxpads;
    if (numPads > kMaxXenonPads)
        numPads = kMaxXenonPads;

    for (int i = 0; i < numPads; ++i)
        pads[i] = new (kMemCategory_System, "cXenonPadDevice", EA::Allocator::MEM_PERM) cXenonPadDevice(i);

    return numPads;
}

/**
  \brief Called before the devices are sampled; nothing to do for this platform.
*/
// 0x83739568
void cPadDevice::BeginPoll()
{
}

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SpeedWobble: the speed wobble of the board, a sine tilt that sets in above a speed threshold.

#include "speedwobble.h"

#include "debug/debugoverlay.h"
#include "scaffold/core/confman/consolevar.h"

#include <xboxmath.h>

/// The attribute collection "default" (Attrib::StringToKey("default")).
#define SPEEDWOBBLE_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

namespace Sk8 {
namespace Physics {

#line 15
static cVarBoolRef kDrawSpeedWobbleInfo("Physics_Debug", "kDrawSpeedWobbleInfo", "Draw Speed Wobble Info", false, NULL);

/**
  \brief Reads the default speed wobble attributes; no wobble.
*/
// 0x82D74048
#line 19
SpeedWobble::SpeedWobble()
    : mAttribs(SPEEDWOBBLE_COLLECTION_DEFAULT, 0)
{
    Reset();
}

/// Stops the wobble.
// 0x82D6F518
#line 24
void SpeedWobble::Reset()
{
    mTimeInSpeedWobble = 0.0f;
    mSpeedWobbleActive = false;
    mFrequency = 0.0f;
    mLastTilt = 0.0f;
    mAnglePos = 0.0f;
    mSpeedWobbleEffect = 0.0f;
    mWobbleTilt = 0.0f;
}

/**
  \brief Updates the wobble. It starts above a start speed (SpeedStart, raised with the truck tightness
         and with less crouch) and stops below it; its amplitude and frequency follow the speed above
         the start speed and the time in the wobble (point graphs). The wobble tilt is a sine of the
         accumulated phase.
  \param tilt            The steering tilt.
  \param speed           The board's speed.
  \param comToDeck       The distance of the centre of mass from the deck (the crouch).
  \param truckTightness  The truck tightness.
  \param timeDelta       The update time.
  \return                The tilt averaged with the wobble tilt while the wobble lasts, else tilt.
*/
// 0x82D7F918
#line 43
float SpeedWobble::CalculateSpeedWobble(float tilt, float speed, float comToDeck, float truckTightness, float timeDelta)
{
    const Attrib::Gen::physics_speed_wobble &attribs = mAttribs;
    const float crouch = rw::math::fpu::Clamp(1.0f - (comToDeck - attribs.CrouchMin()) / (attribs.CrouchMax() - attribs.CrouchMin()), 0.0f, 1.0f);
    const float speedStart = attribs.CrouchStartSpeedMaxAdjust() * crouch + attribs.TruckTightnessSpeedMaxAdjust() * truckTightness + attribs.SpeedStart();

    if (!mSpeedWobbleActive && speed > speedStart)
    {
        Reset();
        mSpeedWobbleActive = true;
    }

    if (mSpeedWobbleActive)
    {
        const float speedFactor = rw::math::fpu::Clamp((speed - speedStart) / attribs.SpeedRange(), 0.0f, 1.0f);
        const float timeFactor = rw::math::fpu::Clamp(mTimeInSpeedWobble / attribs.TimeMax(), 0.0f, 1.0f);
        const float frequency = attribs.MaxFrequency() * mAttribs.FrequencyVsTime().Evaluate(timeFactor) * attribs.FrequencyVsSpeed().Evaluate(speedFactor);
        mSpeedWobbleEffect = mAttribs.AmplitudeVsTime().Evaluate(timeFactor) * mAttribs.AmplitudeVsSpeed().Evaluate(speedFactor);
        mAnglePos = frequency * timeDelta * 6.2831855f + mAnglePos;  // 2 pi
        mWobbleTilt = rw::math::vpu::Sin(rw::math::vpu::VecFloat(mAnglePos)) * (mAttribs.MaxAmplitude() * mSpeedWobbleEffect);
        const float newTilt = (mWobbleTilt + tilt) * 0.5f;

        if (kDrawSpeedWobbleInfo)
        {
            SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get().DrawText2D(
                401, 601, xcore::tRGBA::kBlack, false, "speed(%f) speedStart(%f) comToDeck(%f) tilt(%f) newTilt(%f)", speed, speedStart, comToDeck, tilt, newTilt);
        }

        mTimeInSpeedWobble = mTimeInSpeedWobble + timeDelta;
        tilt = newTilt;

        if (speed < speedStart)
        {
            Reset();
        }
    }

    return tilt;
}

} // namespace Physics
} // namespace Sk8

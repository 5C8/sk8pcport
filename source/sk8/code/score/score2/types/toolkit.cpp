// (c) Electronic Arts. All Rights Reserved.

/// \file
/// score2 toolkit: the scoring meters (line timer, momentum meter) and the air period data.

#include "toolkit.h"

#include "physics/output/data/physout.h"
#include "physics/output/data/physout_physics.h"
#include "rw/math/fpu/scalar.h"

/// Collection key of the "default" scoring2_general attributes.
#define SCORING2_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

namespace Sk8 {
namespace Score {

/**
  \brief An empty meter.
  \param physOut  Physics output of the skater (the timestep the meter drains by).
*/
// 0x82F8B740
ScoringMeter::ScoringMeter(Sk8::Physics::PhysOut *physOut)
    : mScoring2_general(SCORING2_COLLECTION_DEFAULT, 0), mPhysOut(physOut), mPoints(0.0f), mJustReachedZero(false)
{
}

// 0x82F8A0E0
void ScoringMeter::Reset()
{
    mPoints = 0.0f;
    mJustReachedZero = false;
}

/// Drains the meter for one physics step by fraction (0 to 1) of GetPointsPerSecond. With
/// preventFromReachingZero a drain that would take a meter of more than one point below 1.001 is
/// undone and true returned; JustReachedZero tells whether the meter ran out on this step.
// 0x82F8A100
bool ScoringMeter::Decriment(float fraction, bool preventFromReachingZero)
{
    mJustReachedZero = false;

    // An empty meter has nothing to drain: it stays at zero without reporting that it reached it
    // again.
    if (mPoints > 0.0f)
    {
        XCORE_ASSERT(!(fraction > 1.f || fraction < 0.f));
        const float previousPoints = mPoints;
        const float pointsPerStep = GetPointsPerSecond() * GetPhysOutVar(mPhysOut, Physics, Timestep);
        mPoints -= pointsPerStep * fraction;

        if (preventFromReachingZero && mPoints < 1.001f && previousPoints > 1.000001f)
        {
            mPoints = previousPoints;
            return true;
        }

        if (mPoints <= 0.0f)
        {
            mPoints = 0.0f;
            mJustReachedZero = true;
        }
    }
    return false;
}

/**
  \brief Adds points to the meter, up to GetMaxPoints.
  \param points  Points to add.
*/
// 0x82F8B7E0
void ScoringMeter::StokeWithPoints(float points)
{
    mPoints = rw::math::fpu::Min(GetMaxPoints(), points + mPoints);
}

/// The time the meter lasts at its drain rate.
// 0x82F8A268
float ScoringMeter::GetSecondsRemaining() const
{
    const float pointsPerSecond = GetPointsPerSecond();
    XCORE_ASSERT(pointsPerSecond > 0.f);
    return mPoints / pointsPerSecond;
}

/// An empty momentum meter (the multiplier is set by Reset).
// 0x82F8B850
MomentumMeter::MomentumMeter(Sk8::Physics::PhysOut *physOut)
    : ScoringMeter(physOut)
{
}

/// Empty, multiplier 1.
// 0x82F8A300
void MomentumMeter::Reset()
{
    ScoringMeter::Reset();
    mMultiplier = 1.0f;
}

/**
  \brief Stokes the meter with the points of a sequence and raises the multiplier to the one its new
         level reaches (first, second or third multiplier point threshold).

  The multiplier only drops when the sequence was worth more than MomentumMeterMinSequenceScore.
  \param rawSequenceScore  Points of the sequence (before the multiplier).
*/
// 0x82F8B978
void MomentumMeter::EndSequence(float rawSequenceScore)
{
    StokeWithPoints(rawSequenceScore);

    const float points = GetPointsRemaining();
    float multiplier = 1.0f;

    if (points >= mScoring2_general.MomentumMeterThirdMultiplierPointThreshold())
    {
        multiplier = mScoring2_general.MomentumMeterThirdMultiplier();
    }
    else if (points >= mScoring2_general.MomentumMeterSecondMultiplierPointThreshold())
    {
        multiplier = mScoring2_general.MomentumMeterSecondMultiplier();
    }
    else if (points >= mScoring2_general.MomentumMeterFirstMultiplierPointThreshold())
    {
        multiplier = mScoring2_general.MomentumMeterFirstMultiplier();
    }

    if (multiplier > mMultiplier || rawSequenceScore > mScoring2_general.MomentumMeterMinSequenceScore())
    {
        mMultiplier = multiplier;
    }
}

/// Back to multiplier 1 at the end of a line.
// 0x82F8A330
void MomentumMeter::EndLine()
{
    mMultiplier = 1.0f;
}

// 0x82F8BA68
AirPeriodData::AirPeriodData()
{
    Reset();
}

/// No trick, no air time, nothing measured.
// 0x82F8A348
void AirPeriodData::Reset()
{
    mInitialTrick.Reset();
    mInAirFrames = 0;
    mHorizontalDistance = 0.0f;
    mHorizontalDistancePoints = 0.0f;
    mHeightToPeak = 0.0f;
    mHeightToPeakPoints = 0.0f;
    mTotalHeightGain = 0.0f;
    mTotalHeightGainPoints = 0.0f;
    mPlayerSpinPoints = 0.0f;
    mPlayerFlipPoints = 0.0f;
    mGrabTime = 0.0f;
    mPlayerSpin180Count = 0;
    mPlayerSpinRawAngleInDegrees = 0.0f;
    mPlayerNumFlips = 0;
    mTrickCount = 0;
    mJustLanded = false;
    mLandingWasSketchy = false;
    mTweakOccured = false;
    mGrabOccured = false;
    mStartedFakie = false;
    mStartedSwitched = false;
    mWipedOut = false;
}

} // namespace Score
} // namespace Sk8

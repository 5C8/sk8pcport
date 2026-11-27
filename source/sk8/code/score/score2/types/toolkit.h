// (c) Electronic Arts. All Rights Reserved.

/// \file
/// score2 toolkit: air period data and the scoring meters (line timer, momentum meter) that drain over time.

#ifndef SCORE_SCORE2_TYPES_TOOLKIT_H
#define SCORE_SCORE2_TYPES_TOOLKIT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scorable.h"
#include "generated/attribsys/classes/scoring2_general.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

} // namespace Physics

namespace Score {

/// What happened during one air period: the initial trick, distances, heights, spins, flips, grab
/// time and how it started and landed, each with its points.
struct AirPeriodData
{
    Scorable mInitialTrick;
    int mInAirFrames;
    float mHorizontalDistance;
    float mHorizontalDistancePoints;
    float mHeightToPeak;
    float mHeightToPeakPoints;
    float mTotalHeightGain;
    float mTotalHeightGainPoints;
    float mPlayerSpinPoints;
    float mPlayerFlipPoints;
    float mGrabTime;
    int mPlayerSpin180Count;
    float mPlayerSpinRawAngleInDegrees;
    int mPlayerNumFlips;
    unsigned int mTrickCount;
    bool mJustLanded;
    bool mLandingWasSketchy;
    bool mTweakOccured;
    bool mGrabOccured;
    bool mStartedFakie;
    bool mStartedSwitched;
    bool mWipedOut;

    AirPeriodData();

    void Reset();
};

/// A meter of points that drains at GetPointsPerSecond and is stoked with points up to GetMaxPoints
/// (scoring2_general tuning).
class ScoringMeter
{
protected:
    Attrib::Gen::scoring2_general mScoring2_general;
private:
    Sk8::Physics::PhysOut *mPhysOut;
    float mPoints;
    bool mJustReachedZero;

public:
    ScoringMeter(Sk8::Physics::PhysOut *physOut);

    // 0x82F895A0
    virtual ~ScoringMeter()
    {
    }

    virtual void Reset();

    bool Decriment(float fraction, bool preventFromReachingZero);

    void StokeWithPoints(float points);

    float GetSecondsRemaining() const;

    // 0x82F895C0
    float GetPointsRemaining() const
    {
        return mPoints;
    }

    // 0x82F895D0
    int GetIntPointsRemaining() const
    {
        return (int)mPoints;
    }

    // 0x82F895F0
    bool JustReachedZero() const
    {
        return mJustReachedZero;
    }

protected:
    virtual float GetPointsPerSecond() const = 0;

    virtual float GetMaxPoints() const = 0;
};

/// The meter that times a line.
// 0x82F8DB20: ~LineTimer (compiler-generated)
class LineTimer : public ScoringMeter
{
public:
    // 0x82F8DAD0
    LineTimer(Sk8::Physics::PhysOut *physOut)
        : ScoringMeter(physOut)
    {
    }

protected:
    // 0x82F8DB60
    virtual float GetPointsPerSecond() const
    {
        return mScoring2_general.LineTimerPointsPerSecond();
    }

    // 0x82F8DB70
    virtual float GetMaxPoints() const
    {
        return mScoring2_general.LineTimerMaxPoints();
    }
};

/// The momentum meter: its multiplier grows with the sequences scored while it is kept stoked.
// 0x82F8B8A0: ~MomentumMeter (compiler-generated)
class MomentumMeter : public ScoringMeter
{
    float mMultiplier;

public:
    MomentumMeter(Sk8::Physics::PhysOut *physOut);

    virtual void Reset();

    void EndSequence(float rawSequenceScore);

    void EndLine();

    // 0x82F89678
    float GetMultiplier() const
    {
        return mMultiplier;
    }

protected:
    // 0x82F8B8E0
    virtual float GetPointsPerSecond() const
    {
        return mScoring2_general.MomentumMeterPointsPerSecond();
    }

    // 0x82F8B8F0
    virtual float GetMaxPoints() const
    {
        return mScoring2_general.MomentumMeterMaxPoints();
    }
};

} // namespace Score
} // namespace Sk8

#endif // SCORE_SCORE2_TYPES_TOOLKIT_H

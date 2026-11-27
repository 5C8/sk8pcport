// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Score::ScoreModule: the score2 trick scoring of a skater.

#ifndef SCORE_SCORE2_SCOREMODULE_H
#define SCORE_SCORE2_SCOREMODULE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "generated/attribsys/classes/scoring2_general.h"
#include "generated/attribsys/classes/scoring2_states.h"
#include "physics/physdata.h"
#include "physics/output/conditioners/externaldata.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;
struct PhysOutConditionerExternalInput;

} // namespace Physics

namespace Score {

class AirCollector;
class GlobalMetrics;
class GrindCollector;
class GroundCollector;
class LineTimer;
class MomentumMeter;
class Nursary;
class OtherCollector;
class Score2DebugDraw;
class ScoreHolder;

/// Score2 trick scoring of one skater, run by PhysOutConditioner_Scoring. Update digests the external input (a reset
/// request resets the module), updates the global metrics from the physics output, lets the current collector (air, grind,
/// ground or other: CalculateFilteredPhysicsState and ManageCurrentCollector pick it from the filtered physics state) record
/// the tricks, checks for finished sequences and lines (CheckSequence, CheckLine, CheckForAirSequenceReward and
/// RewardAirSequence), runs the line timer and the momentum meter, and writes the results to the PhysOut (FillPhysOut). The
/// active multiplier is the momentum meter's while mIsMultiplierActive is set, else 1.0.
class ScoreModule
{
    Sk8::Physics::PhysOut *mPhysOut;
    Nursary *mCurrentCollector;
    AirCollector *mAirCollector;
    GrindCollector *mGrindCollector;
    GroundCollector *mGroundCollector;
    OtherCollector *mOtherCollector;
    GlobalMetrics *mGlobalMetrics;
    ScoreHolder *mScoreHolder;
    LineTimer *mLineTimer;
    MomentumMeter *mMomentumMeter;
    Sk8::Physics::eFilteredPhysicsState mFilteredPhysState;
    Attrib::Gen::scoring2_states mScoring2_states;
    Attrib::Gen::scoring2_general mScoring2_general;
    rw::math::vpu::Vector3 mPositionLastFrame;
    unsigned int mNumFramesGroundSequenceMaintainsLine;
    bool mJustEnteredWipeout;
    bool mResetSequence;
    bool mIsMultiplierActive;
    bool mSkaterHasBeenOnGround;
    Score2DebugDraw *mDebugDraw;

public:
    ScoreModule(Sk8::Physics::PhysOut *physOut);

    ~ScoreModule();

    void Update(const Sk8::Physics::PhysOutConditionerExternalInput &externalInput);

    void Reset();

private:
    void RewardAirSequence();

    void CheckForAirSequenceReward();

    Sk8::Physics::eFilteredPhysicsState CalculateFilteredPhysicsState();

    void DigestExternalInput(const Sk8::Physics::PhysOutConditionerExternalInput &externalInput);

    void ManageCurrentCollector();

    void CheckSequence();

    void CheckLine();

    void FillPhysOut();

    bool IsMultiplierActive() const;

    float GetActiveMultiplier() const;
};

} // namespace Score
} // namespace Sk8

#endif // SCORE_SCORE2_SCOREMODULE_H

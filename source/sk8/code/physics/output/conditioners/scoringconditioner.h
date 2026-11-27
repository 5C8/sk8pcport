// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOutConditioner_Scoring: the scoring conditioner of the physics output.

#ifndef PHYSICS_OUTPUT_CONDITIONERS_SCORINGCONDITIONER_H
#define PHYSICS_OUTPUT_CONDITIONERS_SCORINGCONDITIONER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysoutconditioner.h"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace Physics {

struct AnimOutTrickData;
struct PhysOut;

} // namespace Physics

namespace Score {

class ScoreManager;
class ScoreModule;

} // namespace Score

namespace Physics {

/// Conditioner that feeds the skater's tricks to the score (Score::ScoreManager and Score::ScoreModule). Update runs the
/// score module, keeps the banked point change of the frame for the audio (mScore, held for 4 more ticks), starts a score
/// update with the current trick data (AdjustTrickDataForGrinds) and calls StartTrick, NotTricking or
/// UpdateTrickMeasurements (distance, board roll, player yaw and pitch, maximum height and frame count of the trick);
/// OutputScoreInfo fills the score line and sequence events, ApplyExternalInput ends the trick sequence on request.
class PhysOutConditioner_Scoring : public IPhysOutConditioner
{
    int mScore;
    int mUpdateTick;
    Sk8::Score::ScoreManager *mScoreManager;
    AnimOutTrickData *mLastFrameTrickData;
    Sk8::Score::ScoreModule *mScoreModule;
    rw::math::vpu::Vector3 mTrickStartPos;
    rw::math::vpu::Vector3 mLastFramePos;
    float mLastFrameBoardRoll;
    float mLastFramePlayerYaw;
    float mLastFramePlayerPitch;
    float mTrickDistanceAccumulated;
    float mAccumulatedBoardRoll;
    float mAccumulatedPlayerYaw;
    float mAccumulatedPlayerPitch;
    float mTrickMaxHeight;
    int mNumFramesInThisTrick;
    bool mManualsAreTransitions;

public:
    PhysOutConditioner_Scoring(PhysOut *physOut);

    virtual ~PhysOutConditioner_Scoring();

    virtual void Update(const PhysOutConditionerExternalInput &externalInput);

    virtual void Reset();

private:
    void StartTrick(const AnimOutTrickData &trickData);

    void NotTricking();

    void UpdateTrickMeasurements();

    void OutputScoreInfo();

    void ApplyExternalInput(const PhysOutConditionerExternalInput &externalInput);

    void AdjustTrickDataForGrinds(AnimOutTrickData &trickData);

    void UpdateAudioScore();
};

// The signed difference angle1 - angle2 brought into -pi..pi.
float CalculateSmallestChangeInRadians(float angle1, float angle2);

// Draws a trick's data on the debug overlay ("%s (Wheels on ground: %d)").
void DebugDraw(const AnimOutTrickData &trickData, PhysOut *physOut);

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_CONDITIONERS_SCORINGCONDITIONER_H

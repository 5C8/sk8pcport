// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOutConditioner_Animation: the animation conditioner of the physics output.

#ifndef PHYSICS_OUTPUT_CONDITIONERS_ANIMCONDITIONER_H
#define PHYSICS_OUTPUT_CONDITIONERS_ANIMCONDITIONER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysoutconditioner.h"
#include "physics/physicspidfilter.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

} // namespace Physics

namespace util {

class DebugGraphXY;

} // namespace util

namespace Physics {

/// Conditioner for the skater's animation output (320 bytes): Update runs UpdateCurrentTrick and UpdateCompletedTrick (the
/// trick of the previous frame is kept in mPreviousFrameAnimData), UpdateAnimationTurn and UpdateBodyTilt (direction and
/// lean, each smoothed by a normal and a slow PID filter) and UpdateDeckGroundAcceleration. The two debug graphs plot the
/// turn and tilt curves and DebugDrawLean prints the lean values on the debug overlay (variables kDrawCarveInfo and
/// kDrawTiltInfo).
class PhysOutConditioner_Animation : public IPhysOutConditioner
{
    AnimOutTrickData mPreviousFrameAnimData;
    rw::math::vpu::Vector3 mLastNoseDir;
    rw::math::vpu::Vector3 mLastBodyTilt;
    float mLastAnimLean;
    float mLastActualLean;
    float mInputQuickness;
    float mLastNormalizedQuickness;
    float mLastHolding;
    float mHoldingIntegral;
    float mlastHoldingDelta;
    float mLastOutputLean;
    PIDFilter<float> mDirectionFilter;
    PIDFilter<float> mDirectionFilterSlow;
    PIDFilter<float> mLeanFilter;
    PIDFilter<float> mLeanFilterSlow;
    Sk8::util::DebugGraphXY *mDebugGraph1;
    Sk8::util::DebugGraphXY *mDebugGraph2;

public:
    PhysOutConditioner_Animation(PhysOut *physOut);

    virtual ~PhysOutConditioner_Animation();

    virtual void Update(const PhysOutConditionerExternalInput &externalInput);

    virtual void Reset();

private:
    void UpdateCompletedTrick();

    void UpdateCurrentTrick();

    void UpdateAnimationTurn();

    void UpdatePumpStrength();

    void UpdateBodyTilt();

    void UpdateDeckGroundAcceleration();

    void DebugDrawLean(float physLean, float physLeanRaw, float targetLean, float nextAnimTurn, float inputLean, float quickness, float holding);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_CONDITIONERS_ANIMCONDITIONER_H

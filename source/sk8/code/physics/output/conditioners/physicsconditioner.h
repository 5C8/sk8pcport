// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOutConditioner_Physics: the core physics conditioner of the physics output.

#ifndef PHYSICS_OUTPUT_CONDITIONERS_PHYSICSCONDITIONER_H
#define PHYSICS_OUTPUT_CONDITIONERS_PHYSICSCONDITIONER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysoutconditioner.h"
#include "physics/physdata.h"
#include "score/trickpattern.h" // Sk8::Score::EScorableID

namespace Sk8 {
namespace Physics {

struct PhysOut;

/// Conditioner of the core physics data of the PhysOut: Update smooths the centre of mass velocity
/// (mDampedSystemVelocity), measures the deck velocity from its position (UpdateEmpericalMeasurements), runs the
/// filtered physics state machine (UpdateFilteredPhysicsState, ConsiderStateChange), tracks the length of the current
/// grind, works out the foot side of the deck and the landing quality and, on stairs above a minimum speed with the
/// nose up, disallows tricks (WatchForStairs shows "No Trick On Stairs!").
class PhysOutConditioner_Physics : public IPhysOutConditioner
{
    rw::math::vpu::Vector3 mDampedSystemVelocity;
    rw::math::vpu::Vector3 mDeckPosition;
    rw::math::vpu::Vector3 mLastDeckPosition;
    rw::math::vpu::Vector3 mVelocity;
    rw::math::vpu::Vector3 mLastGrindPos;
    eFilteredPhysicsState mLastFilteredPhysicsState;
    eFilteredPhysicsState mFilteredPhysicsState;
    ePhysicsState mLastPhysicsState;
    eGrindType mGrindType;
    Sk8::Score::EScorableID mGrindScorableID;
    int mFramesSinceReset;
    int mAirCount;
    int mNonspecificCount;
    int mNonSpecificCollisionFreeCount;
    int mNonSpecificCollisionCount;
    int mFramesSinceGroundStairs;
    bool mMustChangeFilteredState;
    bool mIsGrindOnFront;
    bool mWasGrinding;
    float mCurrentGrindDist;
    float mLastGrindDist;
    float mGrindCrouch;
    Util::FastString<30> mSkatingGrindName;
    Util::FastString<30> mSkatingGrindName_Scoring;

public:
    PhysOutConditioner_Physics(PhysOut *physOut);

    virtual void Update(const PhysOutConditionerExternalInput &externalInput);

    virtual void Reset();

private:
    void UpdateFilteredPhysicsState();

    void UpdateSystemVelocity();

    void UpdateEmpericalMeasurements();

    void UpdateGrindLength();

    void ConsiderStateChange(eFilteredPhysicsState target, bool condition);

    void CalcFootSideOfDeck();

    void CalcLandingQuality();

    void WatchForStairs();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_CONDITIONERS_PHYSICSCONDITIONER_H

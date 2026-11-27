// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysicalPlayerStateChanger: chooses the skater's next physics state.

#ifndef PHYSICS_SYSTEMS_STATECHANGER_H
#define PHYSICS_SYSTEMS_STATECHANGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/physdata.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;
struct ProcessedPhysIn;
class Skateboard;
class Skeleton;

/// Decides the physics state the skater moves to next (ground, air, grind, nonspecific collision, teleporting):
/// CalcSuggestedState weighs wheel contact, collision and air frame counters against the
/// Physics_States_StateChanger tuning variables, CheckForGrind turns a possible grind into its state and
/// FillPhysOut publishes the revert and teleport flags to the physics output.
class PhysicalPlayerStateChanger
{
    const PhysOut *mPhysOut;
    const ProcessedPhysIn *mProcessedPhysIn;
    Skateboard *mSkateboard;
    Skeleton *mSkeleton;
    ePhysicsState mCurrentState;
    int mNonSpecificCollisionFreeFrames;
    int mNonSpecificCollisionFrames;
    int mSomethingCollidingFrames;
    int mTwoWheelCounter;
    int mThreeWheelCounter;
    int mPostGrindJumpCounter;
    int mAirFrames;
    int mTeleportCountdown;
    bool mRevertExitedNormally;
    bool mRequestTeleport;

public:
    PhysicalPlayerStateChanger(const PhysOut *physOut, const ProcessedPhysIn *processedPhysIn, Skateboard *skateboard, Skeleton *skeleton);

    void FillPhysOut(PhysOut *physOut_outArg) const;

    ePhysicsState CalcSuggestedState(ePhysicsState currentState);

    bool WouldPreventGrind() const;

    void TeleportReset();

private: SK8_MOD_offboard(friend struct ::Mods::OffBoard::Access;)  // MOD(offboard): private access for the mod (no members added)
    ePhysicsState CheckForGrind() const;

    bool ConditionIsInAir(bool somethingInContact) const;
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SYSTEMS_STATECHANGER_H

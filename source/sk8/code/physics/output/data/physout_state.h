// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOut_State: physics output of the physics state and its flags.

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_STATE_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_STATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/physdata.h"

namespace Sk8 {
namespace Physics {

/// Physics output of the physics state (40 bytes): update counters, the physics state and its category, the
/// teleport exit state, and flags for braking, pushing, manual, wipeout, teleport, revert and debug. Get/Set
/// accessors for every member; Reset restores the defaults.
struct PhysOut_State
{
private:
    int mUpdateCount;
    int mStateUpdateCount;
    ePhysicsState mTeleportExitState;
    ePhysicsCategory mPhysicsStateCategory;
    ePhysicsState mPhysicsState;
    bool mIsFootBraking;
    bool mIsManualBraking;
    bool mIsPhysicallyPushing;
    bool mIsGenerallyPushing;
    bool mIsGenerallyBraking;
    bool mIsWipingOut;
    bool mIsManual;
    bool mIsTeleportFinished;
    bool mHasJustTeleported;
    bool mPhysStateWantsWipeout;
    bool mPhysicsDebugSystemOn;
    bool mPhysicsRequestsWipeout;
    bool mIsReverting;
    bool mIsDebugRenderPlayer;
    bool mPhysicsRequestedTeleport;
    bool mRevertExitedNormally;
    bool mCollideWithWorldOnly;
    bool mCanLeaveWipeout;
    bool mApplyPinningOptimizations;

public:
    const int &GetUpdateCount() const;

    const int &GetStateUpdateCount() const;

    const ePhysicsState &GetTeleportExitState() const;

    const ePhysicsCategory &GetPhysicsStateCategory() const;

    const ePhysicsState &GetPhysicsState() const;

    const bool GetIsFootBraking() const;

    const bool GetIsManualBraking() const;

    const bool GetIsPhysicallyPushing() const;

    const bool GetIsGenerallyPushing() const;

    const bool GetIsGenerallyBraking() const;

    const bool GetIsWipingOut() const;

    const bool GetIsManual() const;

    const bool GetIsTeleportFinished() const;

    const bool GetHasJustTeleported() const;

    const bool GetPhysStateWantsWipeout() const;

    const bool GetPhysicsDebugSystemOn() const;

    const bool GetPhysicsRequestsWipeout() const;

    const bool GetIsReverting() const;

    const bool GetIsDebugRenderPlayer() const;

    const bool GetPhysicsRequestedTeleport() const;

    const bool GetRevertExitedNormally() const;

    const bool GetCollideWithWorldOnly() const;

    const bool GetCanLeaveWipeout() const;

    const bool GetApplyPinningOptimizations() const;

    void SetUpdateCount(const int &val);

    void SetStateUpdateCount(const int &val);

    void SetTeleportExitState(const ePhysicsState &val);

    void SetPhysicsStateCategory(const ePhysicsCategory &val);

    void SetPhysicsState(const ePhysicsState &val);

    void SetIsFootBraking(const bool &val);

    void SetIsManualBraking(const bool &val);

    void SetIsPhysicallyPushing(const bool &val);

    void SetIsGenerallyPushing(const bool &val);

    void SetIsGenerallyBraking(const bool &val);

    void SetIsWipingOut(const bool &val);

    void SetIsManual(const bool &val);

    void SetIsTeleportFinished(const bool &val);

    void SetHasJustTeleported(const bool &val);

    void SetPhysStateWantsWipeout(const bool &);

    void SetPhysicsDebugSystemOn(const bool &);

    void SetPhysicsRequestsWipeout(const bool &val);

    void SetIsReverting(const bool &val);

    void SetIsDebugRenderPlayer(const bool &val);

    void SetPhysicsRequestedTeleport(const bool &val);

    void SetRevertExitedNormally(const bool &val);

    void SetCollideWithWorldOnly(const bool &val);

    void SetCanLeaveWipeout(const bool &val);

    void SetApplyPinningOptimizations(const bool &val);

    PhysOut_State();

    void Reset();

private:
    void SetResetValues();
};

} // namespace Physics
} // namespace Sk8

// Member lists of the macro template physics/output/data/implementation.h
// (it writes the accessors, constructor, Reset and SetResetValues from them).
#define PHYSOUT_CLASS PhysOut_State
#define PHYSOUT_VALUES(X) \
    X(int, UpdateCount, 0) \
    X(int, StateUpdateCount, 0) \
    X(ePhysicsState, TeleportExitState, PHYSICS_STATE_INVALID) \
    X(ePhysicsCategory, PhysicsStateCategory, PHYSICS_CATEGORY_INVALID) \
    X(ePhysicsState, PhysicsState, PHYSICS_STATE_INVALID)
#define PHYSOUT_BOOLS(X) \
    X(bool, IsFootBraking, false) \
    X(bool, IsManualBraking, false) \
    X(bool, IsPhysicallyPushing, false) \
    X(bool, IsGenerallyPushing, false) \
    X(bool, IsGenerallyBraking, false) \
    X(bool, IsWipingOut, false) \
    X(bool, IsManual, false) \
    X(bool, IsTeleportFinished, false) \
    X(bool, HasJustTeleported, false) \
    X(bool, PhysStateWantsWipeout, false) \
    X(bool, PhysicsDebugSystemOn, false) \
    X(bool, PhysicsRequestsWipeout, false) \
    X(bool, IsReverting, false) \
    X(bool, IsDebugRenderPlayer, false) \
    X(bool, PhysicsRequestedTeleport, false) \
    X(bool, RevertExitedNormally, false) \
    X(bool, CollideWithWorldOnly, false) \
    X(bool, CanLeaveWipeout, false) \
    X(bool, ApplyPinningOptimizations, false)
#define PHYSOUT_STRUCTS(X)
#define PHYSOUT_ARRAYS(X)
#include "physics/output/data/implementation.h"

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_STATE_H

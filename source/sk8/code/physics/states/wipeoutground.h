// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_WipeoutGround: the state of a skater wiping out on the ground.

#ifndef PHYSICS_STATES_WIPEOUTGROUND_H
#define PHYSICS_STATES_WIPEOUTGROUND_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysicsstate.h"
#include "generated/attribsys/classes/physics_wipeout.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;
struct ProcessedPhysIn;
class Reckoning;
class Skateboard;
class Skeleton;
class TrajectorySelector;
class Wipeout;

} // namespace Physics

class SyncLog;

namespace Physics {

/// The ground wipeout state (PHYSICS_STATE_WIPEOUT_GROUND): the ragdoll skeleton and loose board after a fall.
class PhysState_WipeoutGround : public PhysicsState
{
    Attrib::Gen::physics_wipeout mAttributes;
    float mTimeInState;
    rw::math::vpu::Vector3 mWipeoutDirection;
    rw::math::vpu::Vector3 mWipeoutImpulse;
    bool mIsWipeoutOver;
    bool mRequestTeleport;
    bool mIsImpulseForWipeout;
    float mTimeInWipeoutOver;
    int mWipeoutImpulseFrames;
    bool mPreventManualRespawn;
    bool mResetButtonEverPressed;
    bool mHaveEverComeToRest;
    bool mEnoughTimeElapsedForUserReset;

public:
    PhysState_WipeoutGround(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector);

    virtual void Update();

    virtual void UpdatePostPhysics();

    virtual void Enter();

    virtual void Exit();

    virtual void FillPhysOut(PhysOut *physOut_outArg) const;

    virtual ePhysicsState GetType() const
    {
        return PHYSICS_STATE_WIPEOUT_GROUND;
    }

    virtual const char *GetTypeString() const
    {
        return "PHYSICS_STATE_WIPEOUT_GROUND";
    }

    virtual void GetSyncLog(Sk8::SyncLog &log) const;

private:
    void Reset();

    void UpdateWipeoutImpulse();

    void ManageRecovery();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_STATES_WIPEOUTGROUND_H

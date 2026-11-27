// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_RevertGround: the ground state that turns the board around (revert).

#ifndef PHYSICS_STATES_REVERTGROUND_H
#define PHYSICS_STATES_REVERTGROUND_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysicsstate.h"
#include "generated/attribsys/classes/physics_revert.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;
struct ProcessedPhysIn;
class Pumping;
class Reckoning;
class Skateboard;
class Skeleton;
class TrajectorySelector;
class Wipeout;

} // namespace Physics

class SyncLog;

namespace Physics {

/// The revert ground state (PHYSICS_STATE_REVERT_GROUND): spins the board around on the ground.
class PhysState_RevertGround : public PhysicsState
{
    Attrib::Gen::physics_revert mAttribs;
    Pumping *mPumping;
    rw::math::vpu::Vector3 mVelStart;
    float mRevertDirection;
    float mDirectionScalar;
    float mTimeInState;
    bool mIsReverting;
    bool mHasStarted;

public:
    PhysState_RevertGround(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector, Pumping *pumping);

    virtual void Update();

    virtual void Enter();

    virtual void Exit();

    virtual ePhysicsState GetType() const
    {
        return PHYSICS_STATE_REVERT_GROUND;
    }

    virtual const char *GetTypeString() const
    {
        return "PHYSICS_STATE_REVERT_GROUND";
    }

    virtual void GetSyncLog(Sk8::SyncLog &formal) const;

    virtual void UpdatePostPhysics();

    virtual void FillPhysOut(PhysOut *physOut_outArg) const;

private:
    void UpdateSkateboard();

    rw::math::vpu::Vector3 CalcRevertTorque();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_STATES_REVERTGROUND_H

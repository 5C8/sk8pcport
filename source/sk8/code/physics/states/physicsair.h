// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_PhysicsAir: the air state simulated by physics (no known trajectory).

#ifndef PHYSICS_STATES_PHYSICSAIR_H
#define PHYSICS_STATES_PHYSICSAIR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysicsstate.h"
#include "generated/attribsys/classes/physics_airstates.h"
#include "generated/attribsys/classes/physics_reckoning.h"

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

/// The physics air state (PHYSICS_STATE_PHYSICS_AIR): the board flies under physics while the trajectory
/// selector suggests where it lands; tracks the apex and the jump height.
class PhysState_PhysicsAir : public PhysicsState
{
    Attrib::Gen::physics_airstates mAttributes;
    Attrib::Gen::physics_reckoning mReckoningAttributes;
    rw::math::vpu::Vector3 mLandingNormal;
    float mTimeInState;
    float mStartY;
    float mMaxY;
    bool mReachedApex;
    bool mCameFromKnownAir;
    int mTrajectoryTimer;

public:
    PhysState_PhysicsAir(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector);

    virtual void Update();

    virtual void Enter();

    virtual void Exit();

    virtual rw::math::vpu::Matrix44Affine PredictFutureOfDeck() const;

    virtual ePhysicsState GetType() const
    {
        return PHYSICS_STATE_PHYSICS_AIR;
    }

    virtual const char *GetTypeString() const
    {
        return "PHYSICS_STATE_PHYSICS_AIR";
    }

    virtual void FillPhysOut(PhysOut *physOut_outArg) const;

    virtual void UpdatePostPhysics();

    virtual void GetSyncLog(Sk8::SyncLog &log) const;

    virtual void DebugDraw() const;

private:
    void UpdateSkateboard();

    void AddCOMCorrection();

    void LaunchTrajectorySelector();

    float CalculateBodySpinSpeed();

    rw::math::vpu::Vector3 CalcVelFromJump(int framesSinceJump);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_STATES_PHYSICSAIR_H

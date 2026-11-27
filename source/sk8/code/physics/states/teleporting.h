// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_Teleporting: the state that moves the skater to a reset position.

#ifndef PHYSICS_STATES_TELEPORTING_H
#define PHYSICS_STATES_TELEPORTING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysicsstate.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;
class PhysOutConditioners;
struct ProcessedPhysIn;
class Reckoning;
class Skateboard;
class Skeleton;
class TrajectorySelector;
class Wipeout;

} // namespace Physics

class SyncLog;

namespace Physics {

/// The teleporting state (PHYSICS_STATE_TELEPORTING): resets the skater and board to an external reset transform.
class PhysState_Teleporting : public PhysicsState
{
    rw::math::vpu::Matrix44Affine mResetTransform;
    PhysOutConditioners *mPhysOutConditioners;
    unsigned int mTeleportReady : 1;
    unsigned int mDataAcquired : 1;

public:
    PhysState_Teleporting(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector, PhysOutConditioners *physOutConditioners);

    virtual void Update();

    virtual void Enter();

    virtual void Exit();

    virtual rw::math::vpu::Matrix44Affine PredictFutureOfDeck() const;

    virtual ePhysicsState GetType() const
    {
        return PHYSICS_STATE_TELEPORTING;
    }

    virtual const char *GetTypeString() const
    {
        return "PHYSICS_STATE_TELEPORTING";
    }

    virtual void FillPhysOut(PhysOut *physOut_outArg) const;

    virtual void UpdatePostPhysics();

    virtual void GetSyncLog(Sk8::SyncLog &log) const;

private:
    void Reset();

    void ResetExternals();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_STATES_TELEPORTING_H

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_FollowPath: the physics state that moves the skater along a path.

#ifndef PHYSICS_STATES_FOLLOWPATH_H
#define PHYSICS_STATES_FOLLOWPATH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysicsstate.h"

namespace Sk8 {
namespace Physics {

struct ProcessedPhysIn;
class Reckoning;
class Skateboard;
class Skeleton;
class TrajectorySelector;
class Wipeout;

} // namespace Physics

class SyncLog;

namespace Physics {

/// The follow-path physics state (PHYSICS_STATE_FOLLOW_PATH).
class PhysState_FollowPath : public PhysicsState
{
public:
    // 0x82D0C218
    PhysState_FollowPath(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector)
        : PhysicsState(input, reckoning, skateboard, skeleton, wipeout, trajectorySelector)
    {
    }

    virtual void Update();

    virtual void Enter();

    virtual void Exit();

    virtual void UpdatePostPhysics();

    virtual rw::math::vpu::Matrix44Affine PredictFutureOfDeck() const;

    virtual ePhysicsState GetType() const
    {
        return PHYSICS_STATE_FOLLOW_PATH;
    }

    virtual const char *GetTypeString() const
    {
        return "PHYSICS_STATE_FOLLOW_PATH";
    }

    virtual void GetSyncLog(Sk8::SyncLog &syncLog) const
    {
    }
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_STATES_FOLLOWPATH_H

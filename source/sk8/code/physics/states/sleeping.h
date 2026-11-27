// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_Sleeping: the physics state of a skater that is not simulated (asleep).

#ifndef PHYSICS_STATES_SLEEPING_H
#define PHYSICS_STATES_SLEEPING_H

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

/// Physics state of an inactive skater: nothing is updated and nothing is logged.
class PhysState_Sleeping : public PhysicsState
{
public:
    PhysState_Sleeping(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector)
        : PhysicsState(input, reckoning, skateboard, skeleton, wipeout, trajectorySelector)
    {
    }

    virtual void Update();

    virtual void Enter();

    virtual void Exit();

    virtual ePhysicsState GetType() const
    {
        return PHYSICS_STATE_SLEEPING;
    }

    virtual const char *GetTypeString() const
    {
        return "PHYSICS_STATE_SLEEPING";
    }

    virtual void GetSyncLog(Sk8::SyncLog &formal) const
    {
    }
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_STATES_SLEEPING_H

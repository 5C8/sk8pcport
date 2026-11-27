// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_SlideGround: the physics state of a board sliding sideways on the ground (powerslide).

#ifndef PHYSICS_STATES_SLIDEGROUND_H
#define PHYSICS_STATES_SLIDEGROUND_H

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

/// Physics state of a ground slide (powerslide): steers the board towards a target speed.
class PhysState_SlideGround : public PhysicsState
{
    float mTargetSpeed;
    bool BoardIsFlipped;
    float mPushScalar;
    float mDampedTurn;

public:
    PhysState_SlideGround(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector)
        : PhysicsState(input, reckoning, skateboard, skeleton, wipeout, trajectorySelector)
        , mTargetSpeed(0.0f)
        , BoardIsFlipped(false)
    {
    }

    virtual void Update();

    virtual void Enter();

    virtual void Exit();

    virtual ePhysicsState GetType() const
    {
        return PHYSICS_STATE_SLIDE_GROUND;
    }

    virtual const char *GetTypeString() const
    {
        return "PHYSICS_STATE_SLIDE_GROUND";
    }

    virtual void GetSyncLog(Sk8::SyncLog &log) const;

    virtual void UpdatePostPhysics();

private:
    void UpdateSkateboard();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_STATES_SLIDEGROUND_H

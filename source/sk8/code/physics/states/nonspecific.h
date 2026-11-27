// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_Nonspecific: the catch-all physics state used when no specific ground, air or grind state applies.

#ifndef PHYSICS_STATES_NONSPECIFIC_H
#define PHYSICS_STATES_NONSPECIFIC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysicsstate.h"

namespace Sk8 {
namespace Physics {

class GrindJumper;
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

/// Physics state with no specific behaviour: keeps the board under the skater and handles jumps.
class PhysState_Nonspecific : public PhysicsState
{
    GrindJumper *mGrindJumper;
    bool mJumpedThisFrame;
    rw::math::vpu::Vector3 mJumpVel;

public:
    PhysState_Nonspecific(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector, GrindJumper *grindJumper)
        : PhysicsState(input, reckoning, skateboard, skeleton, wipeout, trajectorySelector)
        , mGrindJumper(grindJumper)
    {
    }

    virtual void Update();

    virtual void Enter();

    virtual void Exit();

    virtual void FillPhysOut(PhysOut *physOut_outArg) const;

    virtual rw::math::vpu::Matrix44Affine PredictFutureOfDeck() const;

    virtual ePhysicsState GetType() const
    {
        return PHYSICS_STATE_NONSPECIFIC;
    }

    virtual const char *GetTypeString() const
    {
        return "PHYSICS_STATE_NONSPECIFIC";
    }

    virtual void GetSyncLog(Sk8::SyncLog &log) const
    {
    }

private:
    void UpdateSkateboard();

    void ApplyPlayerWeight();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_STATES_NONSPECIFIC_H

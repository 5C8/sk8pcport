// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_GroundAnimation: the ground state in which an animation drives the skater and board.

#ifndef PHYSICS_STATES_GROUNDANIMATION_H
#define PHYSICS_STATES_GROUNDANIMATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysicsstate.h"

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

/// The animated ground state (PHYSICS_STATE_GROUND_ANIMATION): the skeleton follows the animation, the board
/// is pushed by the feet, braked and slid, and can jump.
class PhysState_GroundAnimation : public PhysicsState
{
    SkateboardJumpInfo mJumpInfo;
    bool mJumpedThisFrame;
    rw::math::vpu::Vector3 mJumpVel;

public:
    PhysState_GroundAnimation(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector);

    virtual void Update();

    virtual void Enter();

    virtual void Exit();

    virtual void FillPhysOut(PhysOut *physOut_outArg) const;

    virtual rw::math::vpu::Matrix44Affine PredictFutureOfDeck() const;

    virtual ePhysicsState GetType() const
    {
        return PHYSICS_STATE_GROUND_ANIMATION;
    }

    virtual const char *GetTypeString() const
    {
        return "PHYSICS_STATE_GROUND_ANIMATION";
    }

    virtual void UpdatePostPhysics();

    virtual void GetSyncLog(Sk8::SyncLog &log) const
    {
    }

private:
    void UpdateSkateboard();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_STATES_GROUNDANIMATION_H

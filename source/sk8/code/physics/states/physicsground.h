// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_PhysicsGround: the ground state simulated by physics (riding, pushing, braking, turning).

#ifndef PHYSICS_STATES_PHYSICSGROUND_H
#define PHYSICS_STATES_PHYSICSGROUND_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysicsstate.h"
#include "physics/skateboard/physicsskateboard.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;
struct ProcessedPhysIn;
class Pumping;
class Reckoning;
class Skeleton;
class TrajectorySelector;
class Wipeout;

} // namespace Physics

class SyncLog;

namespace Physics {

/// The physics ground state (PHYSICS_STATE_PHYSICS_GROUND): riding on the ground under physics.
class PhysState_PhysicsGround : public PhysicsState
{
    Pumping *mPumping;
    Skateboard::SkateboardForce mCollisionForce;
    rw::math::vpu::Vector3 mWipeoutDirection;
    rw::math::vpu::Vector3 mCollisionTorque;
    rw::math::vpu::Vector3 mHangupForce;
    rw::math::vpu::Vector3 mAntiFlipTorque;
    float mPushScalar;
    float mDampedTurn;
    float mTimeInState;
    float mCollisionTimer;
    float mTimeWallRiding;
    float mValidSpawnX;
    float mValidSpawnZ;
    SkateboardJumpInfo mJumpInfo;
    bool mExitingFromWallRide;
    bool mIsPushAccelerating;
    bool mRequestPushStop;
    bool mAntiFlipNudgePresent;
    bool mIsHuman;
    bool mPlayerProvidedControlsInThisState;
    bool mSpawnCoordinatesSet;
    bool mIsPinning;
    int mHangTimer;
    int mHangPulseCountdown;
    int mHungUpWipeoutCounter;
    int mAntiFlipFrames;

public:
    PhysState_PhysicsGround(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector, Pumping *pumping, bool isHuman);

    virtual void Update();

    virtual void Enter();

    virtual void Exit();

    virtual ePhysicsState GetType() const
    {
        return PHYSICS_STATE_PHYSICS_GROUND;
    }

    virtual const char *GetTypeString() const
    {
        return "PHYSICS_STATE_PHYSICS_GROUND";
    }

    virtual void GetSyncLog(Sk8::SyncLog &log) const;

    virtual void UpdatePostPhysics();

    virtual void FillPhysOut(PhysOut *physOut_outArg) const;

    rw::math::vpu::Matrix44Affine PredictFutureOfDeck();

private:
    void UpdateSkateboard();

    void RemoveVelIntoGroundForManual();

    void ManageHangUps();

    void ManageHalfpipeWheelCatches();

    void UpdatePredictedSkateboardPos();

    void UpdateAntiFlipNudge();

    void ConsiderPinning();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_STATES_PHYSICSGROUND_H

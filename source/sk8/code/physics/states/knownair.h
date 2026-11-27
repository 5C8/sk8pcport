// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_KnownAir: the physics state for airs along a predicted trajectory.

#ifndef PHYSICS_STATES_KNOWNAIR_H
#define PHYSICS_STATES_KNOWNAIR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysicsstate.h"
#include "generated/attribsys/classes/physics_airstates.h"
#include "generated/attribsys/classes/physics_surfaces_hash.h"
namespace Sk8 {
namespace Physics {

class GrindAirAdjust;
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

/// The known-air physics state: the skater follows a trajectory the trajectory selector predicted (apex,
/// landing position and normal), with body spin/flip and the grind air adjust toward a grind target.
class PhysState_KnownAir : public PhysicsState
{
    Attrib::Gen::physics_airstates mAttributes;
    GrindAirAdjust *mGrindAirAdjust;
    rw::math::vpu::Vector3 mLandingNormal;
    rw::math::vpu::Vector3 mLandingHeading;
    rw::math::vpu::Vector3 mApexPos;
    rw::math::vpu::Vector3 mCollPos;
    rw::math::vpu::Vector3 mStartPos;
    rw::math::vpu::Vector3 mTrajectoryError;
    float mCollSpeed;
    float mTimeInState;
    float mStartY;
    float mMaxY;
    float mComMaxY;
    float mCollTime;
    float mTimeToApex;
    float mBodyFlipSpeedTarget;
    bool mReachedApex;
    bool mLandingHeadingValid;
    bool mStartFlipped;
    bool mBodyFlipping;
    bool mGrindAirAdjustActivated;
    int mTrajIndex;

public:
    PhysState_KnownAir(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector, GrindAirAdjust *grindAirAdjust);

    virtual void Update();

    virtual void Enter();

    virtual void Exit();

    virtual rw::math::vpu::Matrix44Affine PredictFutureOfDeck() const;

    virtual ePhysicsState GetType() const
    {
        return PHYSICS_STATE_KNOWN_AIR;
    }

    virtual const char *GetTypeString() const
    {
        return "PHYSICS_STATE_KNOWN_AIR";
    }

    virtual void FillPhysOut(PhysOut *physOut_outArg) const;

    virtual void UpdatePostPhysics();

    virtual void GetSyncLog(Sk8::SyncLog &log) const;

    virtual void DebugDraw() const;

    static bool IsSuspendingSkater();

private:
    void UpdateSkateboard();

    void UpdateTrajectoryFollow();

    void RestoreVelocity();

    float CalculateBodySpinSpeed();

    float CalculateBodyFlipSpeed();

    void CalculateLandingNormal();

    void InitTrajectoryInfo();

    void CheckForUpsideDownFallingWipeout();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_STATES_KNOWNAIR_H

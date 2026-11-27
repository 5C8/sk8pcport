// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::Wipeout: decides when the skater wipes out (bails), from the wipeout triggers of
/// the current state (ground, air, grind) and wipeout requests.

#ifndef PHYSICS_SYSTEMS_PHYSICSWIPEOUT_H
#define PHYSICS_SYSTEMS_PHYSICSWIPEOUT_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Physics {

struct ProcessedPhysIn;
class Reckoning;
class Skateboard;
class Skeleton;
class TrajectorySelector;

/// The skater physics' wipeout checks: per state (eWipeoutState) a set of triggers (deck acceleration
/// or flip, bad landing, vehicle hit, off balance, awkward collisions...) raises wipeout requests by
/// WipeoutType, and the physics asks DoesPlayerRequestWipeout; an invincibility timer suppresses them.
class Wipeout
{
public:
    /// Which set of wipeout triggers is active.
    enum eWipeoutState
    {
        WIPEOUT_NOSTATE = 0,
        WIPEOUT_GROUND = 1,
        WIPEOUT_AIR = 2,
        WIPEOUT_GRIND = 3,
    };

    /// The reason of a wipeout request (kWipeoutNames has their names).
    enum WipeoutType
    {
        kWipeoutSkeletonContact = 0,
        kWipeoutSkeletonDisplacement = 1,
        kWipeoutDeckAcceleration = 2,
        kWipeoutDeckFlipped = 3,
        kWipeoutBodyFlip = 4,
        kWipeoutBadAngleLanding = 5,
        kWipeoutHeavyLanding = 6,
        kWipeoutVehicleCollision = 7,
        kWipeoutAirToHardGrind = 8,
        kWipeoutHardGrindEngagement = 9,
        kWipeoutBoardslideStopOnRail = 10,
        kWipeoutOffBalance = 11,
        kWipeoutHungUpOnRail = 12,
        kWipeoutOffBalanceGrind = 13,
        kWipeoutHardHorizontalGrind = 14,
        kWipeoutUpsideDownFalling = 15,
        kWipeoutOpposingContacts = 16,
        kWipeoutFailureToInvExit = 17,
        kWipeoutSkeletonSquashed = 18,
        kWipeoutLeaningContact = 19,
        kWipeoutDeckOpposingContacts = 20,
        kWipeoutSensitiveSkeletonColl = 21,
        kWipeoutBadSkateboard = 22,
        kNumWipeoutTypes = 23,
    };

private: SK8_MOD_offboard(friend struct ::Mods::OffBoard::Access;)  // MOD(offboard): private access for the mod (no members added)
    TrajectorySelector *mTrajectorySelector;
    Skateboard *mSkateboard;
    Skeleton *mSkeleton;
    Reckoning *mReckoning;
    const ProcessedPhysIn *mProcessedPhysIn;
    bool mWipeoutRequest[23];
    float mInvincibleTimer;
    int mDeckInContactCounter;
    float mOffBalanceTotal;
    Wipeout::eWipeoutState mWipeoutState;

public:
    // 0x82D0C2A8
    Wipeout(TrajectorySelector *trajectorySelector, Skateboard *skateboard, Skeleton *skeleton, Reckoning *reckoning, ProcessedPhysIn *processedPhysIn)
    :   mTrajectorySelector(trajectorySelector),
        mSkateboard(skateboard),
        mSkeleton(skeleton),
        mReckoning(reckoning),
        mProcessedPhysIn(processedPhysIn),
        mInvincibleTimer(0.0f),
        mDeckInContactCounter(0)
    {
        Reset();
    }

    void Reset();

    void SetState(Wipeout::eWipeoutState state);

    void InitGroundWipeoutTriggers();

    void InitAirWipeoutTriggers();

    void InitGrindWipeoutTriggers();

    // 0x82D0C318
    void SetInvincibleTime(float time)
    {
        mInvincibleTimer = time;
    }

    void CheckForAnimatedGroundWipeout();

    void CheckForGroundWipeout();

    void CheckForAirWipeout(bool useCOM);

    void CheckForGrindWipeout();

    void ClearWipeoutRequests();

    // 0x82D0C328
    void RegisterWipeoutRequest(Wipeout::WipeoutType type)
    {
        mWipeoutRequest[type] = true;
    }

    bool DoesPlayerRequestWipeout() const;

    void ClearWipeoutRequest(Wipeout::WipeoutType);

    // 0x82DBDFC8
    bool DoesPlayerRequestWipeoutOfType(Wipeout::WipeoutType type)
    {
        return mWipeoutRequest[type];
    }

private:
    void CheckForDeckAccelerationWipeout(float xzMaxAcceleration, float yMaxAcceleration);

    void CheckForDeckFlippedWipeout(float maxAngle);

    void CheckForBadLandingWipeout(bool useCOM);

    void CheckForVehicleWipeout();

    void CheckForOffBalanceWipeout();

    void CheckForAwkwardCollisionWipeout();

    void CheckForLeaningContactWipeout();

    void CheckForSensitiveCollisionWipeout();
};

extern const char *kWipeoutNames[23];

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SYSTEMS_PHYSICSWIPEOUT_H

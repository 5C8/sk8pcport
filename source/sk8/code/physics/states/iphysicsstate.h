// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Interface of the skater physics states (ground, air, grind, wipeout and others).

#ifndef PHYSICS_STATES_IPHYSICSSTATE_H
#define PHYSICS_STATES_IPHYSICSSTATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/physdata.h"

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

/// Base of the skater physics states: one state (ground, air, grind, wipeout, ...) runs the skater's
/// physics at a time through the shared processed input, reckoning, skateboard, skeleton, wipeout and
/// trajectory selector it is given. The state numbers are grouped by category in hundreds
/// (ePhysicsState vs ePhysicsCategory), which the static category tests rely on.
class PhysicsState
{
    Skateboard *mSkateboard;
    Skeleton *mSkeleton;
    Wipeout *mWipeout;
    ProcessedPhysIn *mProcessedPhysIn;
    Reckoning *mReckoning;
    TrajectorySelector *mTrajectorySelector;

public:
    PhysicsState(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector);

    // 0x82D04DC8
    virtual ~PhysicsState()
    {
    }

    virtual void Update() = 0;

    virtual void Enter() = 0;

    virtual void Exit() = 0;

    virtual rw::math::vpu::Matrix44Affine PredictFutureOfDeck() const;

    virtual ePhysicsState GetType() const = 0;

    virtual const char *GetTypeString() const = 0;

    // 0x82D04DE0
    virtual void FillPhysOut(PhysOut *physOut_outArg) const
    {
    }

    // 0x82D04DE8
    virtual void UpdatePostPhysics()
    {
    }

    virtual void GetSyncLog(Sk8::SyncLog &syncLog) const = 0;

    // 0x82D04DF0
    virtual void DebugDraw() const
    {
    }

    static bool IsGroundState(const ePhysicsState);

    static bool IsGrindState(const ePhysicsState);

    // 0x82D10FF0
    static bool IsAirState(const ePhysicsState s)
    {
        return IsStateBetweenMarkers(s, PHYSICS_CATEGORY_AIR, PHYSICS_CATEGORY_WIPEOUT);
    }

    static bool IsWipeoutState(const ePhysicsState);

    static ePhysicsCategory GetPhysicsCategory(const ePhysicsState s);

protected:
    // 0x82DBDD80
    const Skateboard *GetSkateboard() const
    {
        return mSkateboard;
    }

    // 0x82DBDD70
    Skateboard *GetSkateboard()
    {
        return mSkateboard;
    }

    const Skeleton *GetSkeleton() const;

    // 0x82DBDD90
    Skeleton *GetSkeleton()
    {
        return mSkeleton;
    }

    // 0x82DBDDB0
    const ProcessedPhysIn *GetProcessedPhysIn() const
    {
        return mProcessedPhysIn;
    }

    // 0x82DBDDA0
    ProcessedPhysIn *GetProcessedPhysIn()
    {
        return mProcessedPhysIn;
    }

    // 0x82DBDDD0
    const Reckoning *GetReckoning() const
    {
        return mReckoning;
    }

    // 0x82DBDDC0
    Reckoning *GetReckoning()
    {
        return mReckoning;
    }

    const Wipeout *GetWipeout() const;

    // 0x82DBDDE0
    Wipeout *GetWipeout()
    {
        return mWipeout;
    }

    // 0x82DBDE00
    const TrajectorySelector *GetTrajectorySelector() const
    {
        return mTrajectorySelector;
    }

    // 0x82DBDDF0
    TrajectorySelector *GetTrajectorySelector()
    {
        return mTrajectorySelector;
    }

private:
    // 0x82D04DF8
    /// True when state s lies in [c1, c2): from the first state of category c1 up to, not including,
    /// the first state of category c2.
    static bool IsStateBetweenMarkers(ePhysicsState s, ePhysicsCategory c1, ePhysicsCategory c2)
    {
        return s >= c1 && s < c2;
    }
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_STATES_IPHYSICSSTATE_H

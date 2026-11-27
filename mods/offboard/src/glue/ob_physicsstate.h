// glue/ob_physicsstate.h - the sk83 PhysicsState base (decomp physstates_base iphysicsstate.h) on top of Skate 1's.
//
// The mod's states (Biped_Ground / Biped_Air / LandingOnDeck) must BE Skate 1 physics states: Skate 1's
// PhysicalPlayerHiLOD keeps them in mPhysicsState and calls Update / Enter / Exit / FillPhysOut / GetSyncLog through
// Skate 1's vtable. This class derives from ::Sk8::Physics::PhysicsState (built with the Skate 1 objects) and gives
// the decomp code its sk83 view (MOD_DESIGN 1.7 "New classes on Skate 1 bases"):
//   * GetProcessedPhysIn / GetSkeleton / GetSkateboard / GetWipeout return the mod's views (value PPI, proxies);
//   * sk83's extra virtual slots PreUpdate (+0x4) / PostUpdate (+0xC) are new virtuals of this class only;
//     Skate 1's vtable is untouched. Update() runs PreUpdate then the state's UpdateState() (port_copy renames the
//     decomp states' Update to UpdateState), which is sk83's order (stage 3a ends in PreUpdate, 3b runs Update);
//     PostUpdate is called by hook H10b;
//   * FillPhysOut(Skate 1 PhysOut *) forwards to FillPhysOut(mod PhysOut *) of the player.
// Replaces the decomp's iphysicsstate.h in the port (glue/port_prelude.h); sk83 0x83099A30 etc. as noted there.
#pragma once

#include "physics/states/iphysicsstate.h"

namespace Sk8 { namespace Physics { class Pumping; class GrindAirAdjust; class Reckoning; class TrajectorySelector; } }

namespace Sk8 {
class SyncLog;
namespace OB {
namespace Physics {

class Biped;
class FootPlantManager;
class GrindAirAdjust;
class GrindJumper;
class HandPlantManager;
class LandingOnDeckManager;
class OffboardGroundAnalyzer;
class OffboardTrajectorySelector;
class OffBoardFeetIK;
class PlayerGrabSpline;
class SkateboardController;
class SkeletonController;
class Skateboard;
class Skeleton;
class Wipeout;
struct PhysOut;
struct ProcessedPhysIn;

/// sk83 PhysicsSystems (0x40). Skate 1 systems keep Skate 1's types; the OffBoard ones are the mod's.
struct PhysicsSystems
{
    ::Sk8::Physics::Reckoning *mReckoning;
    Wipeout *mWipeout;                                       // the mod's view of Skate 1's Wipeout
    ::Sk8::Physics::TrajectorySelector *mTrajectorySelector;
    ::Sk8::Physics::GrindAirAdjust *mGrindAirAdjust;
    FootPlantManager *mFootPlantManager;                     // sk83 on-board system: NULL in the mod
    HandPlantManager *mHandPlantManager;                     // sk83 on-board system: NULL in the mod
    PlayerGrabSpline *mPlayerGrabSpline;
    OffboardTrajectorySelector *mOffboardTrajectorySelector;
    SkateboardController *mSkateboardController;
    OffBoardFeetIK *mOffBoardFeetIK;
    LandingOnDeckManager *mLandingOnDeckManager;
    ::Sk8::Physics::Pumping *mPumping;
    OffboardGroundAnalyzer *mOffboardGroundAnalyzer;
    SkeletonController *mSkeletonController;
    GrindJumper *mGrindJumper;                               // sk83 on-board system: NULL in the mod
    Biped *mBiped;
};

/// The Skate 1 objects behind the mod's views (glue/player.cpp).
::Sk8::Physics::ProcessedPhysIn *S1Of(ProcessedPhysIn *ppi);
::Sk8::Physics::Skateboard *S1Of(Skateboard *board);
::Sk8::Physics::Skeleton *S1Of(Skeleton *skeleton);
::Sk8::Physics::Wipeout *S1Of(Wipeout *wipeout);
PhysOut *ViewOf(const ::Sk8::Physics::PhysOut *physOut);

class PhysicsState : public ::Sk8::Physics::PhysicsState
{
    Skateboard *mSkateboardOB;
    Skeleton *mSkeletonOB;
    Wipeout *mWipeoutOB;
    ProcessedPhysIn *mProcessedPhysInOB;
    ::Sk8::Physics::Reckoning *mReckoningS1;
    ::Sk8::Physics::TrajectorySelector *mTrajectorySelectorS1;
    SkeletonController *mSkeletonController;

public:
    PhysicsState(ProcessedPhysIn *input, Skateboard *skateboard, Skeleton *skeleton, const PhysicsSystems &physicsSystems);

    virtual ~PhysicsState() {}

    /// sk83 vslot 1 / 3 (0x831F4B98 default: empty).
    virtual void PreUpdate() {}
    virtual void PostUpdate() {}

    /// Skate 1's Update: sk83 stage 3a's PreUpdate, then the state's update (stage 3b).
    virtual void Update() final
    {
        PreUpdate();
        UpdateState();
    }
    virtual void UpdateState() = 0;

    /// Skate 1's FillPhysOut, forwarded to the mod's PhysOut view of the same player.
    virtual void FillPhysOut(::Sk8::Physics::PhysOut *physOut_outArg) const final
    {
        FillPhysOut(ViewOf(physOut_outArg));
    }
    virtual void FillPhysOut(PhysOut *physOut_outArg) const {}

    /// Skate 1's sync log (PcPhysTrace / SyncLog): the mod's states log nothing into Skate 1's format (sk83's
    /// GetSyncLog takes the decomp's SyncLog view and is not called by Skate 1).
    virtual void GetSyncLog(::Sk8::SyncLog &) const {}

    static ePhysicsCategory GetPhysicsCategory(const ePhysicsState s);

    static bool IsOffBoardState(const ePhysicsState s)
    {
        return s >= 800 && s < 900;
    }

protected:
    const Skateboard *GetSkateboard() const { return mSkateboardOB; }
    Skateboard *GetSkateboard() { return mSkateboardOB; }
    const Skeleton *GetSkeleton() const { return mSkeletonOB; }
    Skeleton *GetSkeleton() { return mSkeletonOB; }
    const ProcessedPhysIn *GetProcessedPhysIn() const { return mProcessedPhysInOB; }
    ProcessedPhysIn *GetProcessedPhysIn() { return mProcessedPhysInOB; }
    const ::Sk8::Physics::Reckoning *GetReckoning() const { return mReckoningS1; }
    ::Sk8::Physics::Reckoning *GetReckoning() { return mReckoningS1; }
    const Wipeout *GetWipeout() const { return mWipeoutOB; }
    Wipeout *GetWipeout() { return mWipeoutOB; }
    const ::Sk8::Physics::TrajectorySelector *GetTrajectorySelector() const { return mTrajectorySelectorS1; }
    ::Sk8::Physics::TrajectorySelector *GetTrajectorySelector() { return mTrajectorySelectorS1; }
    SkeletonController *GetSkeletonController() { return mSkeletonController; }
};

} // namespace Physics
} // namespace OB
} // namespace Sk8

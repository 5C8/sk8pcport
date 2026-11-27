// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysicalPlayerHiLOD: the full (high level of detail) physics of a skater: its board, skeleton, physics
/// states and systems, run through the staged IPhysical update.

#ifndef PHYSICS_PHYSICALPLAYER_H
#define PHYSICS_PHYSICALPLAYER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysical.h"
#include "physdata.h"
#include "EASTL/fixed_hash_map.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/containers/xvector.h"
#include "physics/output/conditioners/externaldata.h"
#include "EASTL/map.h"
#include "rw/collision/aabbox.h"
#include "rw/collision/volume.h"
#include "rw/collision/featureintersection.h"
#include "rw/math/vpu/matrix44affine.h"
#include "score/trickpattern.h"
#include "util/collector.h"
#include "xcore/containers/xless.h"
#include "assman/assetid.h"
#include "pegasus/pegasus.h"
#include "rw/core/resource/resourcetarget.h"
#include "scaffold/util/StringPool.h"
#include "pegasus/raindata.h"
#include "xcore/containers/xhash_map.h"
#include "xcore/containers/xstring.h"
#include "recipes/hat_types.h"
#include "recipes/recipedefs.h"
#include "command/commanddata.h"

namespace Sk8 {

class Actor;
namespace Physics {

class GrindAirAdjust;
class GrindManager;
struct PhysOut;
class PhysOutConditioners;
class PhysState_FollowPath;
class PhysState_Grind_5050;
class PhysState_Grind_5_O;
class PhysState_Grind_Backslash;
class PhysState_Grind_Boardslide;
class PhysState_Grind_Tipslide;
class PhysState_GroundAnimation;
class PhysState_KnownAir;
class PhysState_Nonspecific;
class PhysState_PhysicsAir;
class PhysState_PhysicsGround;
class PhysState_RevertGround;
class PhysState_Sleeping;
class PhysState_SlideGround;
class PhysState_Teleporting;
class PhysState_WipeoutGround;
class PhysicalPlayerStateChanger;
class PhysicsDebugSystem;
class PhysicsState;
struct ProcessedPhysIn;
class Pumping;
class Reckoning;
class Skateboard;
class Skeleton;
class SurfacePhysics;
class TrajectorySelector;
class Wipeout;

} // namespace Physics

class SyncLog;

namespace Physics {

/// The physics of a human-controlled or AI skater at full detail: owns the skateboard and skeleton bodies,
/// one instance of every physics state, and the systems (reckoning, pumping, trajectories, grinds,
/// wipeouts, state changes, output conditioners) the states share.
class PhysicalPlayerHiLOD : public IPhysical
{
    Sk8::Actor *mOwner;
    AIPhysicsInput mAITrajectoryData;
    rw::math::vpu::Vector3 mPrepareJumpVel;
    rw::math::vpu::Vector3 mGroundPos;
    rw::math::vpu::Vector3 mGroundPosAllStates;
    rw::math::vpu::Vector3 mGroundPosDelta;
    rw::math::vpu::Vector3 mGroundVelDamped;
    rw::math::vpu::Vector3 mStateIntendedJumpVel;
    unsigned int mConsiderMultipleTrajectories : 1;
    unsigned int mAllowJump : 1;
    unsigned int mJustTeleported : 1;
    unsigned int mNoDangerZoneLast : 1;
    unsigned int mDangerZoneLast : 1;
    unsigned int mGrindIllegal : 1;
    unsigned int mGrindStartIllegal : 1;
    unsigned int mCollideWithWorldOnly : 1;
    unsigned int mPushedRegular : 1;
    unsigned int mPushedMongo : 1;
    int mGroundStateCount;
    int mFramesSinceJump;
    int mFramesSinceJumpCorrect;
    int mStateCount;
    int mUpdateCount;
    int mGrindIllegalCount;
    int mFramesSpinningTheSameWay;
    int mFramesSinceTeleport;
    float mTimeInState;
    float mStateTimer;
    float mTimeSinceLastInput;
    float mTimeOnGround;
    float mLastSpin;
    PhysState_Sleeping *mPhysState_Sleeping;
    PhysState_PhysicsGround *mPhysState_PhysicsGround;
    PhysState_SlideGround *mPhysState_SlideGround;
    PhysState_RevertGround *mPhysState_RevertGround;
    PhysState_GroundAnimation *mPhysState_GroundAnimation;
    PhysState_PhysicsAir *mPhysState_PhysicsAir;
    PhysState_KnownAir *mPhysState_KnownAir;
    PhysState_Grind_Boardslide *mPhysState_Grind_Boardslide;
    PhysState_Grind_5050 *mPhysState_Grind_5050;
    PhysState_Grind_Tipslide *mPhysState_Grind_Tipslide;
    PhysState_Grind_5_O *mPhysState_Grind_5_O;
    PhysState_Grind_Backslash *mPhysState_Grind_Backslash;
    PhysState_WipeoutGround *mPhysState_WipeoutGround;
    PhysState_Nonspecific *mPhysState_Nonspecific;
    PhysState_Teleporting *mPhysState_Teleporting;
    PhysState_FollowPath *mPhysState_FollowPath;
    PhysicsState *mPhysicsState;
    PhysOut *mPhysOut;
    ProcessedPhysIn *mProcessedPhysIn;
    AnimOutPhysIn *mAnimOutPhysIn;
    AnimOut *mAnimOut;
    Reckoning *mReckoning;
    Pumping *mPumping;
    TrajectorySelector *mTrajectorySelector;
    GrindManager *mGrindManager;
    Wipeout *mWipeout;
    Skateboard *mSkateboard;
    Skeleton *mSkeleton;
    PhysicalPlayerStateChanger *mStateChanger;
    PhysOutConditioners *mPhysOutConditioners;
    SurfacePhysics *mSurfacePhysics;
    GrindAirAdjust *mGrindAirAdjust;
    PhysicsDebugSystem *mPhysicsDebugSystem;

public:
    PhysicalPlayerHiLOD(Sk8::Actor *owner, const Init_IPhysical &init, const rw::math::vpu::Matrix44Affine &pos, Schema::eHatType hatType);

    virtual ~PhysicalPlayerHiLOD();

    virtual void SetPhysUpdateData(AnimOutPhysIn *input);

    virtual void Update1_ProcessInput(Sk8::PhysicalCollection &physicalcollection);

    virtual void Update2_SystemLogic();

    virtual void Update3_State();

    virtual void Update4_PostEngineAdjust();

    virtual void Update5_ProcessOutput();

    virtual void UpdateConditioners(const PhysOutConditionerExternalInput &externalInput);

    void ProcessAnimOut();

    void ProcessIntentsForPhysOut();
#if defined(SK8_PC)
    void PcPhysTrace(bool requestsOnly) const;
#endif

    virtual int GetPlayerID() const;

    virtual void DebugDraw() const;

    virtual Skateboard *GetSkateboard()
    {
        return mSkateboard;
    }

    virtual const Skateboard *GetSkateboard() const
    {
        return mSkateboard;
    }

    virtual Skeleton *GetSkeleton()
    {
        return mSkeleton;
    }

    virtual const Skeleton *GetSkeleton() const
    {
        return mSkeleton;
    }

    virtual GrindManager *GetGrindManager()
    {
        return mGrindManager;
    }

    virtual rw::math::vpu::Matrix44Affine *GetPoseBuffer();

    virtual const rw::math::vpu::Matrix44Affine *GetPoseBuffer() const;

    virtual rw::math::vpu::Matrix44Affine *GetLocalPoseBuffer();

    virtual const rw::math::vpu::Matrix44Affine *GetLocalPoseBuffer() const;

    virtual const PhysOut *GetPhysOut() const
    {
        return mPhysOut;
    }

    virtual Sk8::SimulationFlags GetFlags() const;

    virtual void GetSyncLog(Sk8::SyncLog &log) const;

    void DisableNonWorldCollisionsForFadeout();

    void CollideWithWorldOnly();

    void CollideNormally();

private: SK8_MOD_offboard(friend struct ::Mods::OffBoard::Access;)  // MOD(offboard): private access for the mod (no members added)
    void MakeDataBad();

    void MakeSkeletonBad();

    void MakeSkateboardBad();

    void MakeSkateboardBadVel();

    void CheckForTeleport();

    void TeleportPlayerNow(const rw::math::vpu::Matrix44Affine &resetTransform);

    void CheckForStateChange();

    void SetPhysicsState(ePhysicsState newState);

    ePhysicsState GetPhysicsStateType() const;

    float CalculateHeadingAdjustFactor();

    void ResetSystems();

    void CheckAllowGrindLogic();

    void UpdateCollisionStatus(Sk8::PhysicalCollection &physicalcollection);

    void CheckPlayerInsideVehicle(Sk8::PhysicalCollection &physicalcollection);
};

bool IsSessionPointEnabled();

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_PHYSICALPLAYER_H

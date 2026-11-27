// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_WipeoutGround: the skater wiping out on the ground: the ragdoll skeleton, its hook and drives
/// fading out, the board's wipeout impulse, and the recovery (teleport) once the skater has come to rest.
#include "wipeoutground.h"

#include "physics/output/data/physout.h"
#include "physics/output/data/physout_state.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboard.h"
#include "physics/skateboard/physicsskateboardbody.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/systems/physicsreckoning.h"
#include "physics/systems/physicstrajectoryselector.h"
#include "physics/systems/physicswipeout.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "util/globalattributecollection.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"

/// Attribute collection key of the default physics collections.
#define PHYSICS_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

namespace Sk8 {
namespace Physics {

static cVarFloatRef kUpVelocityScaleLower("Physics_Wipeout", "kUpVelocityScaleLower", "Lower Body Scale vel Up ", 0.0, 0.0, 1.0, NULL);
static cVarFloatRef kUpVelocityScaleUpper("Physics_Wipeout", "kUpVelocityScaleUpper", "UpperBody Scale vel Up", 0.1f, 0.0, 1.0, NULL);
static cVarFloatRef kMaxSkeletonPartVelocity("Physics_Wipeout", "kMaxSkeletonPartVelocity", "Max Skeleton Part Velocity", 20.0, 1.0, 100.0, NULL);
static cVarFloatRef kMinUserWipeoutRecoverSec("Physics_Wipeout", "kMinUserWipeoutRecoverSec", "Min User Wipeout Recover Sec", 1.6f, 0.0, 4.0, NULL);
static cVarIntRef kMaxWipeoutImpulseFrames("Physics_Wipeout", "kMaxWipeoutImpulseFrames", "Max Wipeout Impulse Frames", 21, 0, 100, NULL);

/**
  \brief Creates the state with the default wipeout attributes.
  \param input               The processed physics input.
  \param reckoning           The reckoning.
  \param skateboard          The skateboard.
  \param skeleton            The skeleton.
  \param wipeout             The wipeout detection.
  \param trajectorySelector  The trajectory selector.
*/
// 0x82DC1450
PhysState_WipeoutGround::PhysState_WipeoutGround(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector)
    : PhysicsState(input, reckoning, skateboard, skeleton, wipeout, trajectorySelector)
    , mAttributes(PHYSICS_COLLECTION_DEFAULT, 0)
    , mWipeoutDirection(0.0f, 0.0f, 0.0f)
{
    Reset();
}

/**
  \brief Clears the wipeout's timers and recovery flags.
*/
// 0x82DBE2F0
void PhysState_WipeoutGround::Reset()
{
    mTimeInState = 0.0f;
    mRequestTeleport = false;
    mTimeInWipeoutOver = 0.0f;
    mIsWipeoutOver = false;
    mPreventManualRespawn = false;
    mResetButtonEverPressed = false;
    mHaveEverComeToRest = false;
    mEnoughTimeElapsedForUserReset = false;
}

/**
  \brief Starts the wipeout: the board leaves the skater's control, the skeleton goes ragdoll (slowed on a
         heavy landing, its parts' speed clamped, pushed by a living world impulse), and a pending wipeout
         impulse for the board is taken over.
*/
// 0x82DCF1C0
#line 50
void PhysState_WipeoutGround::Enter()
{
    // (The profiler site and the print sit on the lines the binary reports.)
    PROFILE_FUNCTION();
    XCORE_PRINT("Physics", "Enter wipeout\n");

    GetSkeleton()->UseAnimationTruckTilt();
    Reset();
    GetSkateboard()->SetWipeout();
    GetSkateboard()->EnableDeckVolumes();
    GetSkateboard()->GetSkateboardBody()->SetForceTurnAngle(0.0f);
    GetSkateboard()->GetSkateboardBody()->HookDisableAngularDrive();
    GetSkeleton()->DisableIK();
    GetSkeleton()->SetAngularHookSoft(0.5f);
    GetSkeleton()->SetLinearHookSoft(0.0f);

    if (GetWipeout()->DoesPlayerRequestWipeoutOfType(Wipeout::kWipeoutHeavyLanding))
    {
        GetSkeleton()->ScaleVelocityAlongVector(GetProcessedPhysIn()->mUpVector, kUpVelocityScaleLower, kUpVelocityScaleUpper);
    }
    GetSkeleton()->ClampVelocityMagnitude(rw::math::vpu::VecFloat(kMaxSkeletonPartVelocity));

    const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
    if (processedPhysIn->mLivingWorldImpulseActive)
    {
        const rw::math::vpu::Vector3 livingWorldImpulse = processedPhysIn->mLivingWorldImpulse.mDirection;
        GetSkeleton()->PushRagdoll(livingWorldImpulse * TheGlobalAttributeCollection::Get().physics_wipeout_default->LivingWorldPushForce());
    }
    GetSkeleton()->SetUpRagdoll();

    const float endLinearDrag = TheGlobalAttributeCollection::Get().physics_wipeout_default->EndLinearDrag();
    GetSkeleton()->SetLinearDrag(mIsWipeoutOver ? endLinearDrag : 0.0f);

    mIsImpulseForWipeout = GetProcessedPhysIn()->mIsImpulseForWipeout;
    mWipeoutImpulse = GetProcessedPhysIn()->mWipeoutImpulse;
    mWipeoutImpulseFrames = 0;
}

/**
  \brief Ends the wipeout: the board back to standard.
*/
// 0x82DBE330
void PhysState_WipeoutGround::Exit()
{
    GetSkateboard()->SetStandard();
    mPreventManualRespawn = false;
}

/**
  \brief One frame of the wipeout: the skeleton's hook softens and its drives weaken over their times, the
         board's wipeout impulse, and the recovery.
*/
// 0x82DCF508
#line 108
void PhysState_WipeoutGround::Update()
{
    PROFILE_FUNCTION();

    mTimeInState += GetProcessedPhysIn()->mTimeDelta;

    const float timeToRemoveHook = mAttributes.TimeToRemoveHook();
    const float hookSoftness = rw::math::fpu::Clamp((timeToRemoveHook - mTimeInState) / ((timeToRemoveHook == 0.0f) ? 1.0f : timeToRemoveHook), 0.0f, 1.0f);
    const float timeToRemoveDrives = mAttributes.TimeToRemoveDrives();
    const float driveStrength = (timeToRemoveDrives - mTimeInState) / ((timeToRemoveDrives == 0.0f) ? 1.0f : timeToRemoveDrives);

    GetSkateboard()->UpdateSteeringTilt(0.0f);
    GetSkeleton()->SetAngularHookSoft(hookSoftness);
    GetSkeleton()->UpdateWipeout(GetProcessedPhysIn(), rw::math::fpu::Clamp(driveStrength, 0.0f, 1.0f));
    UpdateWipeoutImpulse();
    ManageRecovery();
}

/**
  \brief Asks for the teleport out of the wipeout: once the player presses reset after enough time (or after
         the skater came to rest), or anyway after the maximum time, unless manual respawn is prevented.
*/
// 0x82DC8518
void PhysState_WipeoutGround::ManageRecovery()
{
    mPreventManualRespawn = mPreventManualRespawn || GetProcessedPhysIn()->mPreventManualRespawn;
    mResetButtonEverPressed = mResetButtonEverPressed || GetProcessedPhysIn()->mWipeoutRecoverRequest;
    mHaveEverComeToRest = mHaveEverComeToRest || mIsWipeoutOver;
    mEnoughTimeElapsedForUserReset = mEnoughTimeElapsedForUserReset || mHaveEverComeToRest || mTimeInState > kMinUserWipeoutRecoverSec;

    if ((mEnoughTimeElapsedForUserReset && mResetButtonEverPressed) || mTimeInState > TheGlobalAttributeCollection::Get().physics_wipeout_default->TeleportMaxTime())
    {
        if (!mPreventManualRespawn)
        {
            mRequestTeleport = true;
        }
    }
}

/**
  \brief Pushes the board with the wipeout impulse for its first frames.
*/
// 0x82DC1640
void PhysState_WipeoutGround::UpdateWipeoutImpulse()
{
    if (mIsImpulseForWipeout && mWipeoutImpulseFrames < kMaxWipeoutImpulseFrames)
    {
        GetSkateboard()->ApplyWorldSpaceForceToDeck(mWipeoutImpulse, GetProcessedPhysIn()->mDeckTransform.wAxis);
        ++mWipeoutImpulseFrames;
    }
}

/**
  \brief The wipeout is over once the hips and the neck have slowed down after its minimum time.
*/
// 0x82DC86E0
void PhysState_WipeoutGround::UpdatePostPhysics()
{
    const Attrib::Gen::physics_wipeout &attributes = *TheGlobalAttributeCollection::Get().physics_wipeout_default;
    const float wipeoutOverSpeed = attributes.WipeoutOverSpeed();
    const float wipeoutOverMinTime = attributes.WipeoutOverMinTime();

    const bool hipsAtRest = rw::math::vpu::Magnitude(GetSkeleton()->GetPartVelocity(SkeletonData::PART_HIPS)) < wipeoutOverSpeed;
    const bool neckAtRest = rw::math::vpu::Magnitude(GetSkeleton()->GetPartVelocity(SkeletonData::PART_NECK1)) < wipeoutOverSpeed;
    const bool longEnough = mTimeInState > wipeoutOverMinTime;
    mIsWipeoutOver = hipsAtRest && neckAtRest && longEnough;
}

/**
  \brief Fills the wipeout output: over or not, the time since, whether the player may leave it, and a
         teleport request.
  \param physOut_outArg  The output to fill.
*/
// 0x82DBE378
void PhysState_WipeoutGround::FillPhysOut(PhysOut *physOut_outArg) const
{
    const bool canLeaveWipeout = mEnoughTimeElapsedForUserReset && !mPreventManualRespawn;
    physOut_outArg->GetSkeleton()->SetIsWipeoutOver(mIsWipeoutOver);
    physOut_outArg->GetSkeleton()->SetTimeInWipeoutOver(mTimeInWipeoutOver);
    physOut_outArg->GetState()->SetCanLeaveWipeout(canLeaveWipeout);

    if (mRequestTeleport)
    {
        physOut_outArg->GetState()->SetPhysicsRequestedTeleport(true);
    }
}

/// Checksums one member of the state and logs it under its name.
#define WIPEOUTGROUND_SYNC_VALUE(value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, #value, value))

/**
  \brief Logs the state for network synchronization checks.
  \param log  The sync log.
*/
// 0x82DC8970
void PhysState_WipeoutGround::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "PhysState_WipeoutGround", TableSyncToken::PUSH));

    WIPEOUTGROUND_SYNC_VALUE(mTimeInState);
    WIPEOUTGROUND_SYNC_VALUE(mWipeoutDirection);
    WIPEOUTGROUND_SYNC_VALUE(mIsWipeoutOver);
    WIPEOUTGROUND_SYNC_VALUE(mRequestTeleport);

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef WIPEOUTGROUND_SYNC_VALUE

} // namespace Physics
} // namespace Sk8

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_PhysicsAir: the air state simulated by physics: trajectory queries, the reckoning turning towards
/// the landing normal, body spin, the jump velocity fix just after a jump, apex and jump height.
#include "physicsair.h"

#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/physics_jump.h"
#include "physics/physicsutility.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboard.h"
#include "physics/skateboard/physicsskateboardbody.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/systems/physicsreckoning.h"
#include "physics/systems/physicstrajectoryselector.h"
#include "physics/systems/physicswipeout.h"
#include "rw/math/vpu/detail/trig_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/math.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

SK8_MOD_offboard(namespace Mods { namespace OffBoard { bool AirKnownAirUpdate(Sk8::Physics::ProcessedPhysIn *ppi); bool AirMountLaunchInfo(const Sk8::Physics::ProcessedPhysIn *ppi, Sk8::Physics::TrajectoryLaunchInfo &launchInfo); } })  // MOD(offboard) H36 / H37

/// Attribute collection key of the default physics collections.
#define PHYSICS_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

namespace Sk8 {
namespace Physics {

static cVarFloatRef kPhysicsAirJumpFixMaxError("Physics_States_PhysicsAir", "kPhysicsAirJumpFixMaxError", "Physics Air Jump Fix Max Error", 3.0, 0.0, 20.0, NULL);
static cVarIntRef kPhysicsAirJumpFixFrames("Physics_States_PhysicsAir", "kPhysicsAirJumpFixFrames", "Physics Air Jump Fix Frames", 12, 0, 30, NULL);
static cVarFloatRef kJumpVelMinYError("Physics_States_PhysicsAir", "kJumpVelMinYError", "Physics Air Jump MaxErrorY", -3.0, -10.0, 10.0, NULL);
static cVarFloatRef kKnownAirPhysAirDamping("Physics_States_PhysicsAir", "kKnownAirPhysAirDamping", "Physics known air damping", 0.96f, 0.0, 1.0, NULL);

/**
  \brief Creates the state with the default air and reckoning attributes and an up landing normal.
  \param input               The processed physics input.
  \param reckoning           The reckoning.
  \param skateboard          The skateboard.
  \param skeleton            The skeleton.
  \param wipeout             The wipeout detection.
  \param trajectorySelector  The trajectory selector.
*/
// 0x82DBF8F0
PhysState_PhysicsAir::PhysState_PhysicsAir(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector)
    : PhysicsState(input, reckoning, skateboard, skeleton, wipeout, trajectorySelector)
    , mAttributes(PHYSICS_COLLECTION_DEFAULT, 0)
    , mReckoningAttributes(PHYSICS_COLLECTION_DEFAULT, 0)
    , mLandingNormal(0.0f, 1.0f, 0.0f)
    , mTimeInState(0.0f)
    , mStartY(0.0f)
    , mMaxY(0.0f)
    , mReachedApex(false)
    , mCameFromKnownAir(false)
    , mTrajectoryTimer(0)
{
}

/**
  \brief Starts the air: up landing normal, air collision, the jump height measured from the ground, and
         whether the skater comes from the known (predicted) air state.
*/
// 0x82DC3130
void PhysState_PhysicsAir::Enter()
{
    mLandingNormal = rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);
    GetSkeleton()->InitAirCollisionUpdate();
    mTimeInState = 0.0f;
    mReachedApex = false;
    mTrajectoryTimer = 0;
    mMaxY = GetSkateboard()->GetTransform().wAxis.GetY();
    mStartY = GetProcessedPhysIn()->mGroundPosAllStates.GetY();
    mCameFromKnownAir = GetProcessedPhysIn()->mLastPhysicsState == PHYSICS_STATE_KNOWN_AIR;
}

/**
  \brief Starts a trajectory query from the skeleton's launch: right after a jump with the velocity the jump
         should have now; coming from the known air with the centre of mass velocity, one frame of gravity
         on, damped.
*/
// 0x82DCB698
void PhysState_PhysicsAir::LaunchTrajectorySelector()
{
    TrajectoryLaunchInfo launchInfo;
    GetSkeleton()->GetLaunchInfo(launchInfo);

    const int framesSinceJump = GetProcessedPhysIn()->mFramesSinceJumpCorrect;
    if (framesSinceJump < kPhysicsAirJumpFixFrames)
    {
        launchInfo.startVel = CalcVelFromJump(framesSinceJump);
    }
    SK8_MOD_offboard(else if (::Mods::OffBoard::AirMountLaunchInfo(GetProcessedPhysIn(), launchInfo)) {})  // MOD(offboard) H37
    else if (mCameFromKnownAir)
    {
        rw::math::vpu::Vector3 rawComVel = GetProcessedPhysIn()->mCentreOfMassVelocity;
        // One 60 Hz frame of gravity.
        rawComVel.SetY(rawComVel.GetY() + -9.8f / 60.0f);
        rawComVel = rawComVel * kKnownAirPhysAirDamping;
        launchInfo.numTrajectories = 1;
        launchInfo.startVel = rawComVel;
    }

    launchInfo.playerJumped = false;
    GetTrajectorySelector()->Launch(launchInfo);
}

/**
  \brief Ends the air: ground collision back, no body spin.
*/
// 0x82DBE170
void PhysState_PhysicsAir::Exit()
{
    mCameFromKnownAir = false;
    GetSkeleton()->SetUpGroundCollision();
    GetReckoning()->ResetBodySpin();
}

/**
  \brief Shows the height of the jump so far.
*/
// 0x82DC3240
void PhysState_PhysicsAir::DebugDraw() const
{
    if (mTimeInState > 0.1f)
    {
        // The binary passes a stray 20 after the height (kept).
        TheDebugOverlay::Get().DrawText2D(40, 180, xcore::tRGBA(0.5f, 0.5f, 1.0f, 1.0f), true, "Height Of Jump = %f", mMaxY - mStartY, 20);
    }
}

/**
  \brief One frame of air: air collision, a new trajectory query every few frames while the skeleton is free,
         the reckoning turning towards the suggested landing normal and spinning the body, the centre of mass
         correction, the skateboard, and the jump height and time in the air.
*/
// 0x82DCE1E0
void PhysState_PhysicsAir::Update()
{
    GetSkeleton()->UpdateAirCollision();

    if (--mTrajectoryTimer <= 0)
    {
        if (!GetProcessedPhysIn()->mIsSkeletonInContact && GetProcessedPhysIn()->mPhysicsState != PHYSICS_STATE_INVALID && GetTrajectorySelector()->Waiting())
        {
            LaunchTrajectorySelector();
            mTrajectoryTimer = 7;
        }
    }

    GetTrajectorySelector()->Update();

    const rw::math::vpu::Vector3 upVector = GetReckoning()->GetUpVector();
    const rw::math::vpu::Vector3 grndNml = GetTrajectorySelector()->GetSuggestedLandingNormal(upVector);
    mLandingNormal = grndNml;

    // Turn towards the landing normal unless it is too far from the current up, or on the first frame.
    const float angleToGround = rw::math::vpu::NormalizeAngle(Math::AngleBetweenVectors(grndNml, upVector));
    float alignSpeed = (angleToGround > mAttributes.DontAlignAnglePhysicsAir()) ? 0.0f : mAttributes.SpeedToAlignToGround_PhysAir();
    if (GetProcessedPhysIn()->mStateTimer == 0.0f)
    {
        alignSpeed = 0.0f;
    }
    GetReckoning()->UpdateAirStates(grndNml, alignSpeed, CalculateBodySpinSpeed(), 0.0f);

    if (mAttributes.UseComCorrectionOnPhysAirState())
    {
        AddCOMCorrection();
    }

    SK8_MOD_offboard(if (!::Mods::OffBoard::AirKnownAirUpdate(GetProcessedPhysIn())))  // MOD(offboard) H36
    GetSkeleton()->UpdateAnimatedSkateboard(GetProcessedPhysIn(), false);
    UpdateSkateboard();

    const float deckY = GetSkateboard()->GetTransform().wAxis.GetY();
    mMaxY = (mMaxY > deckY) ? mMaxY : deckY;
    mTimeInState += GetProcessedPhysIn()->mTimeDelta;
}

/**
  \brief The body spin speed the stick asks for, filtered over the time in the air.
  \return The spin speed in radians per second.
*/
// 0x82DBFB20
float PhysState_PhysicsAir::CalculateBodySpinSpeed()
{
    const float spinSpeed = rw::math::vpu::VecFloat(GetProcessedPhysIn()->mBodySpin * mAttributes.MaxSpinSpeed()) * rw::math::fpu::DEGREES_TO_RADIANS;
    return spinSpeed * mAttributes.BodySpinInputFilter().Evaluate(mTimeInState * 2.0f);
}

/**
  \brief Moves the board: a collision response if it hits something, else right after a jump the velocity
         the jump should have now.
*/
// 0x82DCB818
void PhysState_PhysicsAir::UpdateSkateboard()
{
    GetSkateboard()->UpdateSteeringTilt(0.0f);

    if (TheGlobalAttributeCollection::Get().physics_jump_default->FramesToDisableEndCollision() > 0)
    {
        GetSkateboard()->UpdateDeckVolumes();
    }

    Skateboard::SkateboardForce collisionForce;
    rw::math::vpu::Vector3 collisionTorque;
    if (GetSkateboard()->Toolkit_CalcCollisionForce(&collisionForce, &collisionTorque, NULL))
    {
        GetSkateboard()->AddSkateboardForce(kCollisionResponseForce, collisionForce);
    }
    else
    {
        const int framesSinceJump = GetProcessedPhysIn()->mFramesSinceJumpCorrect;
        if (framesSinceJump < kPhysicsAirJumpFixFrames)
        {
            const rw::math::vpu::Vector3 idealVel = CalcVelFromJump(framesSinceJump);
            GetSkateboard()->SetVelocity(idealVel);
        }
    }
}

/**
  \brief The velocity the board should have some frames after a jump: the intended jump velocity under
         gravity, keeping the actual vertical speed when it fell short of it, and the actual horizontal
         velocity (no longer than the intended one) when it strayed too far from it.
  \param framesSinceJump  The frames since the jump.
  \return                 The velocity.
*/
// 0x82DC3350
#line 246
rw::math::vpu::Vector3 PhysState_PhysicsAir::CalcVelFromJump(int framesSinceJump)
{
    XCORE_ASSERT(framesSinceJump < kPhysicsAirJumpFixFrames);

    // The intended jump velocity after that much gravity.
    const float timeSinceJump = framesSinceJump * GetProcessedPhysIn()->mTimeDelta;
    const float gravity = GetProcessedPhysIn()->mGravity;
    XCORE_ASSERT(gravity < 0.f);
    rw::math::vpu::Vector3 jumpVel = GetProcessedPhysIn()->mLastIntendedJumpVel + rw::math::vpu::Vector3(0.0f, gravity * timeSinceJump, 0.0f);

    const rw::math::vpu::Vector3 actualVelocity = GetProcessedPhysIn()->mVelocity;
    rw::math::vpu::Vector3 deviation = actualVelocity - jumpVel;

    const rw::math::vpu::VecFloat yError = deviation.GetY();
    if (yError > kJumpVelMinYError)
    {
        TheDebugOverlay::Get().DrawText2D(500, 400, xcore::tRGBA::kWhite, true, "fix Y e(%f)", static_cast<float>(yError));
    }
    else
    {
        TheDebugOverlay::Get().DrawText2D(500, 400, xcore::tRGBA::kWhite, true, "leave Y e(%f)", static_cast<float>(yError));
        jumpVel.SetY(actualVelocity.GetY());
    }

    deviation.SetY(0.0f);
    const float xzErrorSq = rw::math::vpu::Dot(deviation, deviation);
    if (xzErrorSq < kPhysicsAirJumpFixMaxError * kPhysicsAirJumpFixMaxError)
    {
        TheDebugOverlay::Get().DrawText2D(500, 420, xcore::tRGBA::kWhite, true, "fix XZ e(%f)", xzErrorSq);
    }
    else
    {
        rw::math::vpu::Vector3 actualVelXZ = actualVelocity;
        actualVelXZ.SetY(0.0f);
        rw::math::vpu::Vector3 jumpVelXZ = jumpVel;
        jumpVelXZ.SetY(0.0f);

        actualVelXZ = PhysicsUtility::ClampVectorWithinMaxLength(actualVelXZ, rw::math::vpu::Magnitude(jumpVelXZ));
        jumpVel.SetX(actualVelXZ.GetX());
        jumpVel.SetZ(actualVelXZ.GetZ());
        TheDebugOverlay::Get().DrawText2D(500, 420, xcore::tRGBA::kWhite, true, "leave e(%f)", xzErrorSq);
    }

    return jumpVel;
}

/**
  \brief Pulls the board towards the skater's centre of mass within one step.
*/
// 0x82DBFBE8
void PhysState_PhysicsAir::AddCOMCorrection()
{
    rw::math::vpu::Vector3 delta = -GetSkeleton()->GetCOMToDeckWorldDelta();
    delta *= 1.0f / GetProcessedPhysIn()->mTimeDelta;
    GetSkateboard()->GetSkateboardBody()->ApplyImpulse(delta);
}

/**
  \brief Predicts the deck as the base state does.
  \return The predicted deck transform.
*/
// 0x82DBFCD0
rw::math::vpu::Matrix44Affine PhysState_PhysicsAir::PredictFutureOfDeck() const
{
    return PhysicsState::PredictFutureOfDeck();
}

/**
  \brief Notes the apex once the board falls, and checks for an air wipeout.
*/
// 0x82DC3830
void PhysState_PhysicsAir::UpdatePostPhysics()
{
    if (!mReachedApex && GetSkateboard()->GetSkateboardBody()->GetVelocity().GetY() < 0.0f)
    {
        mReachedApex = true;
    }

    GetWipeout()->CheckForAirWipeout(false);
}

/**
  \brief Fills the air output: apex, jump height and landing normal.
  \param physOut_outArg  The output to fill.
*/
// 0x82DBFD10
void PhysState_PhysicsAir::FillPhysOut(PhysOut *physOut_outArg) const
{
    physOut_outArg->GetAir()->SetIsAtApex(mReachedApex);
    physOut_outArg->GetAir()->SetJumpHeight(mMaxY - mStartY);
    physOut_outArg->GetAir()->SetLandingNormal(mLandingNormal);
}

/// Checksums one member of the state and logs it under its name.
#define PHYSICSAIR_SYNC_VALUE(value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, #value, value))

/**
  \brief Logs the state for network synchronization checks.
  \param log  The sync log.
*/
// 0x82DBFD58
void PhysState_PhysicsAir::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "PhysState_PhysicsAir", TableSyncToken::PUSH));

    PHYSICSAIR_SYNC_VALUE(mTimeInState);
    PHYSICSAIR_SYNC_VALUE(mStartY);
    PHYSICSAIR_SYNC_VALUE(mMaxY);
    PHYSICSAIR_SYNC_VALUE(mReachedApex);
    PHYSICSAIR_SYNC_VALUE(mTrajectoryTimer);

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef PHYSICSAIR_SYNC_VALUE

} // namespace Physics
} // namespace Sk8

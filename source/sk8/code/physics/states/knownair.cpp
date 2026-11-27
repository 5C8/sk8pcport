// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_KnownAir: the air state along a predicted trajectory: the board follows the trajectory the selector
/// chose, the reckoning aligns to the landing normal and spins/flips the body towards the landing heading, the
/// grind air adjust steers onto a targeted grind, and the board keeps the landing speed along the ground.
#include "knownair.h"

#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/animation.h"
#include "generated/attribsys/classes/physics_jump.h"
#include "generated/attribsys/classes/physics_reckoning.h"
#include "generated/attribsys/classes/physics_wipeout.h"
#include "generated/attribsys/classes/physicstrucks.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboard.h"
#include "physics/skateboard/physicsskateboardbody.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/systems/grindairadjust.h"
#include "physics/systems/physicsreckoning.h"
#include "physics/systems/physicstrajectoryselector.h"
#include "physics/systems/physicswipeout.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "rw/math/vpu/detail/trig_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/angle.h"
#include "scaffold/core/math/math.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

SK8_MOD_offboard(namespace Mods { namespace OffBoard { bool AirKnownAirUpdate(Sk8::Physics::ProcessedPhysIn *ppi); bool KnownAirMountFollow(const Sk8::Physics::ProcessedPhysIn *ppi, Sk8::Physics::TrajectorySelector *selector, int trajIndex, const rw::math::vpu::Vector3 &trajectoryError, float timeInState, float blendAwayTime); } })  // MOD(offboard) H39

/// Attribute collection key of the default physics collections.
#define PHYSICS_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

namespace Sk8 {
namespace Physics {

static cVarBoolRef kDrawLandingInfo("Physics_Skateboard", "kDrawLandingInfo", "Draw Landing Info", false, NULL);
static cVarBoolRef kDrawUpsideWipeout("Physics_Wipeouts", "kDrawUpsideWipeout", "Draw Upside Down Wipeout", false, NULL);
static cVarFloatRef kAirAlignFrames("Physics_Trajectory", "kAirAlignFrames", "Align Frames", 3.0, 0.0, 10.0, NULL);
static cVarFloatRef kBodySpinAgainstSpeedScalar("Physics_Trajectory", "kBodySpinAgainstSpeedScalar", "Scalar applied if going wrong way", 0.005f, 0.0, 1.0, NULL);
static cVarFloatRef kFakieAlignAngle("Physics_Trajectory", "kFakieAlignAngle", "Fakie Align Angle", 45.0, 0.0, 180.0, NULL);

/**
  \brief Creates the state with the default air attributes, an up landing normal and nothing predicted yet.
  \param input               The processed physics input.
  \param reckoning           The reckoning.
  \param skateboard          The skateboard.
  \param skeleton            The skeleton.
  \param wipeout             The wipeout detection.
  \param trajectorySelector  The trajectory selector.
  \param grindAirAdjust      The grind air adjust.
*/
// 0x82DC0248
PhysState_KnownAir::PhysState_KnownAir(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector, GrindAirAdjust *grindAirAdjust)
    : PhysicsState(input, reckoning, skateboard, skeleton, wipeout, trajectorySelector)
    , mAttributes(PHYSICS_COLLECTION_DEFAULT, 0)
    , mGrindAirAdjust(grindAirAdjust)
    , mLandingNormal(0.0f, 1.0f, 0.0f)
    , mApexPos(0.0f, 0.0f, 0.0f)
    , mCollPos(0.0f, 0.0f, 0.0f)
    , mStartPos(0.0f, 0.0f, 0.0f)
    , mTimeInState(0.0f)
    , mMaxY(0.0f)
    , mCollTime(0.0f)
    , mTimeToApex(0.0f)
    , mBodyFlipSpeedTarget(0.0f)
    , mReachedApex(false)
    , mLandingHeadingValid(false)
    , mStartFlipped(false)
    , mBodyFlipping(false)
    , mGrindAirAdjustActivated(false)
    , mTrajIndex(0)
{
}

/**
  \brief Starts the air: air collision, animated truck tilt, the trajectory's landing, apex and timing, the grind
         air adjust when a grind is targeted, the trajectory frame closest to the centre of mass (and the error
         to it), and whether the board left the ground going backwards.
*/
// 0x82DCE470
void PhysState_KnownAir::Enter()
{
    GetSkeleton()->InitAirCollisionUpdate();
    GetSkeleton()->UseAnimationTruckTilt();
    mBodyFlipping = false;
    mGrindAirAdjustActivated = false;
    GetReckoning()->ResetFlipping();
    mReachedApex = false;
    mTimeInState = 0.0f;
    mStartY = GetProcessedPhysIn()->mGroundPos.GetY();
    mMaxY = GetSkateboard()->GetTransform().wAxis.GetY();
    mComMaxY = GetSkeleton()->GetCentreOfMass().GetY();
    InitTrajectoryInfo();

    if (GetTrajectorySelector()->IsTargetingGrind())
    {
        GrindAirAdjustIn grindAdjustIn;
        grindAdjustIn.mGrindPrimitive = GetTrajectorySelector()->GetTargetGrind();
        grindAdjustIn.mGrindOrientations = *GetTrajectorySelector()->GetPossibleGrindOrientations();
        mGrindAirAdjust->Start(grindAdjustIn);
    }

    rw::math::vpu::Vector3 tempError(0.0f, 0.0f, 0.0f);
    mTrajIndex = GetTrajectorySelector()->GetClosestTrajectoryIndexToCOM(GetSkeleton()->GetCentreOfMass(), GetReckoning()->GetTransform(), tempError);
    mTrajectoryError = tempError;

    // Moving against the deck's forward axis: the skater left the ground fakie.
    mStartFlipped = rw::math::vpu::Dot(GetProcessedPhysIn()->mVelocity, GetProcessedPhysIn()->mDeckTransform.zAxis) < 0.0f;
}

/**
  \brief Reads the selected trajectory: landing normal, apex and its time, collision position and time, the body
         flip speed that completes a flip by the landing, the start position, the landing speed into the ground
         and the landing heading (the landing velocity along the ground, when fast enough).
*/
// 0x82DCBAD8
#line 121
void PhysState_KnownAir::InitTrajectoryInfo()
{
    rwASSERT((GetTrajectorySelector()->GetTrajectoryResults().CollisionFound()));

    mLandingNormal = GetTrajectorySelector()->GetLandingNormal();
    const PredictionResults &results = GetTrajectorySelector()->GetTrajectoryResults();
    mApexPos = results.mTrajectory.GetHeighestPosition(mTimeToApex);
    mCollPos = results.GetCollisionPosition();
    mCollTime = results.TimeToCollision();

    // One full turn (scaled) over the time to the landing.
    mBodyFlipSpeedTarget = TheGlobalAttributeCollection::Get().physics_reckoning_default->FlipScalar() / mCollTime * -rw::math::fpu::TWO_PI;
    mStartPos = GetTrajectorySelector()->GetStartPos();

    // The landing velocity: the trajectory's last frame before the collision.
    rw::math::vpu::Vector3 landingVel(0.0f, 0.0f, 0.0f);
    if (results.CollisionFound())
    {
        const int collisionIndex = results.CollisionIndex();
        landingVel = (results.mTrajectory.GetPositionNFramesFromStart(collisionIndex - 1) - results.mTrajectory.GetPositionNFramesFromStart(collisionIndex - 2)) / rw::math::vpu::VecFloat(kUpdateTime);
    }

    mCollSpeed = rw::math::vpu::Dot(mLandingNormal, landingVel);
    const rw::math::vpu::Vector3 landingVelAlongGround = landingVel - mLandingNormal * mCollSpeed;
    if (rw::math::vpu::Magnitude(landingVelAlongGround) < mAttributes.MinTargetHeadingVel())
    {
        mLandingHeading = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    }
    else
    {
        mLandingHeading = Math::NormalizeSafe(landingVelAlongGround);
        mLandingHeadingValid = true;
    }

    if (rw::math::vpu::Dot(mLandingHeading, mLandingHeading) < 0.1f)
    {
        mLandingHeadingValid = false;
    }
}

/**
  \brief Takes the landing normal of the selected trajectory.
*/
// 0x82DC0520
void PhysState_KnownAir::CalculateLandingNormal()
{
    mLandingNormal = GetTrajectorySelector()->GetLandingNormal();
}

/**
  \brief Ends the air: ground collision back, no flip or body spin, the jump heights shown, the landing speed
         along the ground restored when landing on the ground, the trajectory query and grind air adjust reset.
*/
// 0x82DCC010
void PhysState_KnownAir::Exit()
{
    GetSkeleton()->SetUpGroundCollision();
    GetReckoning()->ResetFlipping();

    const float groundY = GetProcessedPhysIn()->mGroundPos.GetY();
    const float truckHeight = rw::math::fpu::Abs(TheGlobalAttributeCollection::Get().physicstrucks_default->TruckYPos());
    TheDebugOverlay::Get().DrawText2DPersistent(40, 180, xcore::tRGBA(0.5f, 0.5f, 1.0f, 1.0f), true, 120, "Height: Skateboard = %1.3f, Centre of Mass = %1.3f", mMaxY - groundY - truckHeight, mComMaxY - groundY);

    if (GetProcessedPhysIn()->mNextPhysicsState == PHYSICS_STATE_PHYSICS_GROUND)
    {
        RestoreVelocity();
    }

    GetTrajectorySelector()->Reset();
    GetReckoning()->ResetBodySpin();
    mGrindAirAdjust->Stop();
}

/**
  \brief Gives the landed board the trajectory's velocity along the ground (scaled down by the landing graph on
         downhill landings), keeping its own speed into the ground, and the speed along the deck that follows.
*/
// 0x82DC3D58
void PhysState_KnownAir::RestoreVelocity()
{
    const PredictionResults &results = GetTrajectorySelector()->GetTrajectoryResults();
    if (mTrajIndex == 0)
    {
        mTrajIndex = 1;
    }

    rw::math::vpu::Vector3 vel = results.mTrajectory.GetVelocityNFramesFromStart(mTrajIndex);
    const rw::math::vpu::Vector3 groundNormal = GetProcessedPhysIn()->mGroundNormal;
    rw::math::vpu::Vector3 planarVel = vel - groundNormal * rw::math::vpu::Dot(vel, groundNormal);
    const rw::math::vpu::Vector3 planarVelDir = Math::NormalizeSafe(planarVel);

    // How much the landing goes down the slope (0 across or up it, 1 straight down).
    const rw::math::vpu::Vector3 slopeDir = Math::NormalizeSafe(rw::math::vpu::Cross(groundNormal, rw::math::vpu::Cross(groundNormal, rw::math::vpu::GetVector3_YAxis())));
    const float direction = rw::math::fpu::Clamp(static_cast<float>(rw::math::vpu::Dot(slopeDir, planarVelDir)), 0.0f, 1.0f);
    const float graphResult = mAttributes.LandingSpeedScalarVsGroundNormalY().Evaluate(groundNormal.GetY());
    const float finalScalar = (graphResult - 1.0f) * direction + 1.0f;
    planarVel = planarVel * finalScalar;

    if (kDrawLandingInfo)
    {
        TheDebugOverlay::Get().DrawText2DPersistent(200, 480, xcore::tRGBA(0.9f, 0.8f, 1.0f, 1.0f), true, 50, "groundNormalY=%f graphResult=%f direction=%f finalScalar=%f ", static_cast<float>(groundNormal.GetY()), graphResult, direction, finalScalar);
    }

    const rw::math::vpu::Vector3 originalVel = GetSkateboard()->GetSkateboardBody()->GetVelocity();
    vel = planarVel + groundNormal * rw::math::vpu::Dot(originalVel, groundNormal);
    GetSkateboard()->SetVelocity(vel);
    GetProcessedPhysIn()->mZSpeed = rw::math::vpu::Dot(vel, GetSkateboard()->GetEffectiveTransform().zAxis);
}

/**
  \brief Shows the landing heading as an arrow from the landing position.
*/
// 0x82DC4130
void PhysState_KnownAir::DebugDraw() const
{
    if (mAttributes.DrawHeadingTarget())
    {
        TheDebugOverlay::Get().DrawArrow(mCollPos, mCollPos + mLandingHeading, xcore::tRGBA::kOrange, xcore::tRGBA::kWhite, 180);
    }
}

/**
  \brief One frame of air: a new trajectory read when it changed, air collision, the grind air adjust activated
         at the apex or close to the landing, the reckoning aligning to the landing normal over the frames left
         with the body spin and flip, the board following the trajectory, head tracking, and the jump heights.
*/
// 0x82DCC1C8
void PhysState_KnownAir::Update()
{
    if (GetTrajectorySelector()->HasJustChanged())
    {
        InitTrajectoryInfo();
    }

    GetSkeleton()->UpdateAirCollision();
    const float bodyFlipSpeed = CalculateBodyFlipSpeed();
    const float bodySpinSpeed = CalculateBodySpinSpeed();

    // Frames left to align to the landing normal (at least 2).
    const float framesToAlign = rw::math::fpu::Max((mCollTime - mTimeInState) / GetProcessedPhysIn()->mTimeDelta - kAirAlignFrames, 2.0f);
    const float alignBlend = 1.0f / framesToAlign;
    const Attrib::Gen::physics_airstates *airDefaults = TheGlobalAttributeCollection::Get().physics_airstates_default;
    if (!mGrindAirAdjustActivated && (mReachedApex || framesToAlign < airDefaults->FramesForGrindAirAssist()))
    {
        mGrindAirAdjust->Activate();
        mGrindAirAdjustActivated = true;
    }

    GetReckoning()->UpdateAirStates(mLandingNormal, alignBlend, bodySpinSpeed, bodyFlipSpeed);
    UpdateTrajectoryFollow();
    SK8_MOD_offboard(if (!::Mods::OffBoard::AirKnownAirUpdate(GetProcessedPhysIn())))  // MOD(offboard) H39
    GetSkeleton()->UpdateAnimatedSkateboard(GetProcessedPhysIn(), false);

    if (mTimeInState < 0.06f)
    {
        GetSkeleton()->AddSkateboardErrorToSkeleton();
    }

    // Flip tricks look at the board, other airs at the landing.
    GetSkeleton()->StateSetHeadTrackingTarget(GetProcessedPhysIn()->mIsFlipTrick ? GetProcessedPhysIn()->mDeckTransform.wAxis : mCollPos);
    UpdateSkateboard();

    const float deckY = GetSkateboard()->GetTransform().wAxis.GetY();
    mMaxY = (mMaxY > deckY) ? mMaxY : deckY;
    mTimeInState += GetProcessedPhysIn()->mTimeDelta;
    mComMaxY = rw::math::fpu::Max(mComMaxY, static_cast<float>(GetSkeleton()->GetCentreOfMass().GetY()));

    const float groundY = GetProcessedPhysIn()->mGroundPos.GetY();
    const float truckHeight = rw::math::fpu::Abs(TheGlobalAttributeCollection::Get().physicstrucks_default->TruckYPos());
    const float comY = GetSkeleton()->GetCentreOfMass().GetY();
    TheDebugOverlay::Get().DrawText2D(40, 180, xcore::tRGBA(0.5f, 0.5f, 1.0f, 1.0f), true, "Height: Skateboard = %1.3f, Centre of Mass = %1.3f", deckY - groundY - truckHeight, comY - groundY);
}

/**
  \brief Starts a body flip once, when the skater grabs and asks for a front or back flip on an air long enough.
  \return The flip speed while grabbing or early in the air, else 0.
*/
// 0x82DC0570
float PhysState_KnownAir::CalculateBodyFlipSpeed()
{
    if (!mBodyFlipping)
    {
        if ((GetProcessedPhysIn()->mIsGrabbing || GetProcessedPhysIn()->mWantsAirGrab) && (GetProcessedPhysIn()->mFrontFlip || GetProcessedPhysIn()->mBackFlip) && mCollTime > mAttributes.MinAirTimeForBodyFlip())
        {
            GetReckoning()->StartFlipping(GetProcessedPhysIn()->mFrontFlip);
            mBodyFlipping = true;
        }
    }

    float bodyFlipSpeed = 0.0f;
    if (GetProcessedPhysIn()->mIsGrabbing || GetProcessedPhysIn()->mWantsAirGrab || mTimeInState < mAttributes.BodyFlipMinGrabTimeFraction())
    {
        bodyFlipSpeed = mBodyFlipSpeedTarget;
    }
    return bodyFlipSpeed;
}

/**
  \brief The body spin: the stick's spin filtered over the time in the air; without stick input and with a valid
         landing heading, an automatic spin that turns the heading onto the landing heading by the landing (or,
         when the reckoning already spins the other way and the fakie landing is close, onto the reversed one).
  \return The spin speed in radians per second.
*/
// 0x82DC4230
float PhysState_KnownAir::CalculateBodySpinSpeed()
{
    const float stickSpinSpeed = rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(mAttributes.MaxSpinSpeed() * GetProcessedPhysIn()->mBodySpin));
    const float filteredSpinSpeed = stickSpinSpeed * mAttributes.BodySpinInputFilter().Evaluate(mTimeInState * 0.5f);

    if (stickSpinSpeed == 0.0f && mLandingHeadingValid)
    {
        Reckoning *reckoning = GetReckoning();
        rw::math::vpu::Vector3 heading = reckoning->GetHeading();
        if ((GetProcessedPhysIn()->mSkateboardFlipped != 0) != mStartFlipped)
        {
            heading = -heading;
        }

        // The heading's angle to the landing heading around the up vector (0 when the up vector is too far from
        // the landing normal to tell).
        float angleToLanding = 0.0f;
        const rw::math::vpu::Vector3 up = reckoning->GetUpVector();
        if (rw::math::vpu::Dot(up, mLandingNormal) > 0.001f)
        {
            angleToLanding = Math::AngleBetweenVectorsOnPlane(heading, mLandingHeading, up);
            if (GetProcessedPhysIn()->mSkateboardFlipped)
            {
                angleToLanding += rw::math::fpu::PI;
            }
        }

        Math::Angle angle(angleToLanding);
        if (rw::math::fpu::Abs(angle.Degrees()) > mAttributes.MaxHeadingAdjustAngle())
        {
            angle += Math::Angle(rw::math::fpu::PI);
        }

        const float invTimeToLanding = 1.0f / rw::math::fpu::Max(mCollTime - mTimeInState, 0.032f);
        float rawRotSpeed = invTimeToLanding * angle * 1.2f;
        if (mAttributes.DrawHeadingTarget())
        {
            TheDebugOverlay::Get().DrawText2D(420, 205, xcore::tRGBA(0.5f, 0.5f, 1.0f, 1.0f), true, "rawRotSpeed %f", rawRotSpeed);
        }

        const float reckoningSpin = GetReckoning()->GetBodySpinSpeed();
        const float maxAutoSpinSpeed = mAttributes.MaxAutoBodySpinSpeed();
        if (reckoningSpin * rawRotSpeed < 0.0f)
        {
            // Spinning the other way already: turn to the fakie landing instead if it is close and that way.
            const Math::Angle badAngle(angleToLanding + rw::math::fpu::PI);
            const float badRotSpeed = invTimeToLanding * badAngle;
            if (rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(kFakieAlignAngle)) > rw::math::fpu::Abs(badAngle.Radians()) && badRotSpeed * reckoningSpin > 0.0f)
            {
                rawRotSpeed = badRotSpeed;
                if (mAttributes.DrawHeadingTarget())
                {
                    TheDebugOverlay::Get().DrawText2D(420, 225, xcore::tRGBA(0.5f, 0.5f, 1.0f, 1.0f), true, "Setting rotspeed to BAD");
                }
            }

            if (mAttributes.DrawHeadingTarget())
            {
                TheDebugOverlay::Get().DrawText2D(420, 215, xcore::tRGBA(0.5f, 0.5f, 1.0f, 1.0f), true, "bad angle RotSpeed %f", badRotSpeed);
            }
        }

        float newBodySpinSpeed = rw::math::fpu::Clamp(rawRotSpeed, -maxAutoSpinSpeed, maxAutoSpinSpeed);
        if (rw::math::fpu::Abs(newBodySpinSpeed) < mAttributes.MinAutoBodySpeed())
        {
            newBodySpinSpeed *= 0.5f;
        }

        // Nearly there: close the rest at half speed.
        if (rw::math::fpu::Abs(angleToLanding) < mAttributes.MinAutoBodySpeed())
        {
            newBodySpinSpeed = angleToLanding / GetProcessedPhysIn()->mTimeDelta * 0.5f;
        }

        float bodySpinSpeed;
        if (newBodySpinSpeed * reckoningSpin >= 0.0f)
        {
            // Already spinning faster that way: ease off.
            if (rw::math::fpu::Abs(reckoningSpin) > rw::math::fpu::Abs(newBodySpinSpeed))
            {
                newBodySpinSpeed *= 0.75f;
            }
            bodySpinSpeed = newBodySpinSpeed;
        }
        else
        {
            bodySpinSpeed = kBodySpinAgainstSpeedScalar * newBodySpinSpeed;
        }

        if (mAttributes.DrawHeadingTarget())
        {
            TheDebugOverlay::Get().DrawText2D(420, 190, xcore::tRGBA(0.5f, 0.5f, 1.0f, 1.0f), true, "reckoning spin %f bodySpinSpeed %f, newBodySpinSpeed %f", GetReckoning()->GetBodySpinSpeed(), bodySpinSpeed, newBodySpinSpeed);

            // The heading tilted from the up vector onto the landing normal, drawn from the landing position.
            rw::math::vpu::Vector3 axis = Math::NormalizeSafe(rw::math::vpu::Cross(up, mLandingNormal), up);
            if (rw::math::vpu::Magnitude(axis) > rw::math::vpu::VecFloat(0.01f))
            {
                axis = rw::math::vpu::Normalize(axis);
                const rw::math::vpu::VecFloat angle = Math::AngleBetweenVectors(up, mLandingNormal, axis);
                const rw::math::vpu::Quaternion quatToLanding = rw::math::vpu::QuaternionFromAxisRotationAngle(axis, angle);
                const rw::math::vpu::Vector3 landingHeading = rw::math::vpu::TransformVector(heading, quatToLanding);
                if (rw::math::vpu::Dot(up, mLandingNormal) > 0.001f)
                {
                    TheDebugOverlay::Get().DrawArrow(mCollPos, mCollPos + landingHeading, xcore::tRGBA::kRed, xcore::tRGBA::kGreen, 1);
                }
                else
                {
                    TheDebugOverlay::Get().DrawArrow(mCollPos, mCollPos + landingHeading, xcore::tRGBA::kRed, xcore::tRGBA::kRed, 1);
                }
            }
        }

        return bodySpinSpeed;
    }

    return filteredSpinSpeed;
}

static cVarBoolRef kFixSkateboardInAir("Physics", "kFixSkateboardInAir", "Fix Skateboard In Air", false, NULL);

/**
  \brief Whether the board is held still in the air (debug console variable kFixSkateboardInAir).
  \return True when it is.
*/
// 0x82DC0680
bool PhysState_KnownAir::IsSuspendingSkater()
{
    return kFixSkateboardInAir;
}

/**
  \brief Moves the board along the trajectory: the next frame (the same one while the board is held still in the
         air), the board position there for the skater's centre of mass and orientation plus the start error
         blended away, reached in one step; the skeleton is told where the board will be.
*/
// 0x82DC4BB8
void PhysState_KnownAir::UpdateTrajectoryFollow()
{
    const float blendAwayTime = TheGlobalAttributeCollection::Get().physics_airstates_default->TrajErrorBlendAwayTime();
    const rw::math::vpu::Vector3 deckPos = GetProcessedPhysIn()->mDeckTransform.wAxis;

    ++mTrajIndex;
    if (mTimeInState > 0.1f)
    {
        if (TheGlobalAttributeCollection::Get().animation_default->FixSkateboardInAir() || kFixSkateboardInAir)
        {
            --mTrajIndex;
        }
    }

    SK8_MOD_offboard(if (::Mods::OffBoard::KnownAirMountFollow(GetProcessedPhysIn(), GetTrajectorySelector(), mTrajIndex, mTrajectoryError, mTimeInState, blendAwayTime)) return;)  // MOD(offboard) H39
    const rw::math::vpu::Vector3 comToDeckWorld = GetSkeleton()->GetCOMToDeckWorld();
    const float errorBlend = rw::math::fpu::Clamp((blendAwayTime - mTimeInState) / blendAwayTime, 0.0f, 1.0f);
    const rw::math::vpu::Vector3 boardPos = mTrajectoryError * errorBlend + GetTrajectorySelector()->GetBoardPos(mTrajIndex, deckPos, comToDeckWorld, GetSkeleton()->GetCentreOfMass(), GetReckoning()->GetTransformNoFlip());
    const rw::math::vpu::Vector3 vel = (boardPos - deckPos) * (1.0f / GetProcessedPhysIn()->mTimeDelta);
    GetSkateboard()->GetSkateboardBody()->SetVelocity(vel);
    GetSkeleton()->SetPredictedSkateboardPos(boardPos);
}

/**
  \brief Moves the board: no steering tilt, and the deck volumes while the jump disables end collisions.
*/
// 0x82DC4EE8
void PhysState_KnownAir::UpdateSkateboard()
{
    GetSkateboard()->UpdateSteeringTilt(0.0f);

    if (TheGlobalAttributeCollection::Get().physics_jump_default->FramesToDisableEndCollision() > 0)
    {
        GetSkateboard()->UpdateDeckVolumes();
    }
}

/**
  \brief Predicts the deck as the base state does.
  \return The predicted deck transform.
*/
// 0x82DC06A0
rw::math::vpu::Matrix44Affine PhysState_KnownAir::PredictFutureOfDeck() const
{
    return PhysicsState::PredictFutureOfDeck();
}

/**
  \brief Notes the apex once the board falls, and checks for air wipeouts.
*/
// 0x82DCC580
void PhysState_KnownAir::UpdatePostPhysics()
{
    if (!mReachedApex && GetSkateboard()->GetSkateboardBody()->GetVelocity().GetY() < 0.0f)
    {
        mReachedApex = true;
    }

    GetWipeout()->CheckForAirWipeout(true);
    CheckForUpsideDownFallingWipeout();
}

/**
  \brief Asks for the upside-down falling wipeout when the skater, not grabbing, is upside down and far from the
         landing normal.
*/
// 0x82DC4F98
void PhysState_KnownAir::CheckForUpsideDownFallingWipeout()
{
    if (!GetProcessedPhysIn()->mIsGrabbing)
    {
        const Attrib::Gen::physics_wipeout *wipeoutDefaults = TheGlobalAttributeCollection::Get().physics_wipeout_default;
        const rw::math::vpu::Vector3 upVector = GetProcessedPhysIn()->mUpVector;
        if (upVector.GetY() < wipeoutDefaults->Wipeout_AirFallingMinUpY())
        {
            const float maxAngle = TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_AirFallingMaxAngle();
            const float dotAngleBetweenUpAndLanding = rw::math::vpu::Dot(mLandingNormal, upVector);
            if (dotAngleBetweenUpAndLanding < maxAngle)
            {
                GetWipeout()->RegisterWipeoutRequest(Wipeout::kWipeoutUpsideDownFalling);
                if (kDrawUpsideWipeout)
                {
                    TheDebugOverlay::Get().DrawText2DPersistent(520, 500, xcore::tRGBA::kGreen, true, 180, "dotAngleBetweenUpAndLanding=%f upVectorY=%f", dotAngleBetweenUpAndLanding, static_cast<float>(upVector.GetY()));
                }
            }
        }
    }
}

/**
  \brief Fills the air output: apex, jump height, the trajectory (apex, landing, start, current position, landing
         heading, speed and times, the trajectory itself and the centre of mass offset) and the height of the
         centre of mass above the landing plane for the next 25 trajectory frames.
  \param physOut_outArg  The output to fill.
*/
// 0x82DC06E0
void PhysState_KnownAir::FillPhysOut(PhysOut *physOut_outArg) const
{
    physOut_outArg->GetAir()->SetIsAtApex(mReachedApex);
    physOut_outArg->GetAir()->SetJumpHeight(mMaxY - mStartY);
    physOut_outArg->GetAir()->SetTrajApex(mApexPos);
    physOut_outArg->GetAir()->SetTotalTimeToApex(mTimeToApex);
    physOut_outArg->GetAir()->SetTrajCollPosition(mCollPos);
    physOut_outArg->GetAir()->SetTrajCollNormal(mLandingNormal);
    physOut_outArg->GetAir()->SetLandingNormal(mLandingNormal);
    physOut_outArg->GetAir()->SetTrajCollisionTime(kFixSkateboardInAir ? rw::math::fpu::MAX_FLOAT : mCollTime - mTimeInState);
    physOut_outArg->GetAir()->SetTimeInKnownAir(mTimeInState);
    physOut_outArg->GetAir()->SetTrajStartPosition(mStartPos);
    physOut_outArg->GetAir()->SetTrajCurrentPos(GetTrajectorySelector()->GetTrajPos(mTrajIndex));
    physOut_outArg->GetAir()->SetTrajTargetHeading(mLandingHeading);
    physOut_outArg->GetAir()->SetTrajCollisionSpeed(mCollSpeed);
    physOut_outArg->GetAir()->SetIsTrajValid(true);
    physOut_outArg->GetAir()->SetTrajectoryStruct(GetTrajectorySelector()->GetTrajectoryResults().mTrajectory);
    physOut_outArg->GetAir()->SetTrajIndex(mTrajIndex);
    physOut_outArg->GetAir()->SetTrajectoryOffset(GetTrajectorySelector()->GetTrajectoryOffset());
    physOut_outArg->GetAir()->SetTrajTotalTime(mCollTime);

    int trajIndex = mTrajIndex - 1;
    if (trajIndex < 0)
    {
        trajIndex = 0;
    }
    const rw::math::vpu::Vector3 localPosOfCOM = GetTrajectorySelector()->GetLocalPosOfCOM(GetReckoning()->GetTransform());
    const tTrajectory &trajectory = GetTrajectorySelector()->GetTrajectoryResults().mTrajectory;
    for (unsigned int i = 0; i < 25; ++i)
    {
        const rw::math::vpu::Vector3 comPos = trajectory.GetPositionNFramesFromStart(trajIndex++) + localPosOfCOM;
        physOut_outArg->GetAir()->SetHeightOfCOM(i, rw::math::vpu::Dot(comPos - mCollPos, mLandingNormal));
    }
}

/// Checksums one member of the state and logs it under its name.
#define KNOWNAIR_SYNC_VALUE(value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, #value, value))

/**
  \brief Logs the state for network synchronization checks.
  \param log  The sync log.
*/
// 0x82DC51A8
void PhysState_KnownAir::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "PhysState_KnownAir", TableSyncToken::PUSH));

    KNOWNAIR_SYNC_VALUE(mLandingNormal);
    KNOWNAIR_SYNC_VALUE(mLandingHeading);
    KNOWNAIR_SYNC_VALUE(mApexPos);
    KNOWNAIR_SYNC_VALUE(mCollPos);
    KNOWNAIR_SYNC_VALUE(mStartPos);
    KNOWNAIR_SYNC_VALUE(mTrajectoryError);
    KNOWNAIR_SYNC_VALUE(mCollSpeed);
    KNOWNAIR_SYNC_VALUE(mTimeInState);
    KNOWNAIR_SYNC_VALUE(mStartY);
    KNOWNAIR_SYNC_VALUE(mMaxY);
    KNOWNAIR_SYNC_VALUE(mComMaxY);
    KNOWNAIR_SYNC_VALUE(mCollTime);
    KNOWNAIR_SYNC_VALUE(mTimeToApex);
    KNOWNAIR_SYNC_VALUE(mBodyFlipSpeedTarget);
    KNOWNAIR_SYNC_VALUE(mReachedApex);
    KNOWNAIR_SYNC_VALUE(mLandingHeadingValid);
    KNOWNAIR_SYNC_VALUE(mStartFlipped);
    KNOWNAIR_SYNC_VALUE(mBodyFlipping);
    KNOWNAIR_SYNC_VALUE(mTrajIndex);

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef KNOWNAIR_SYNC_VALUE

} // namespace Physics
} // namespace Sk8

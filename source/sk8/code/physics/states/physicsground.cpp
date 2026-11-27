// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_PhysicsGround: riding on the ground under physics: steering, speed wobble, wall rides and their exit
/// jump, collision response, feet, push, braking, pumping and the other board forces and torques, the manual,
/// hang-ups on grinds, halfpipe wheel catches and pinning the board where it spawned until the player steers.
#include "physicsground.h"

#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/physics_ai.h"
#include "generated/attribsys/classes/physics_collision.h"
#include "generated/attribsys/classes/physics_feet.h"
#include "generated/attribsys/classes/physics_manual.h"
#include "generated/attribsys/classes/physics_push.h"
#include "physics/collision/grindgeometry.h"
#include "physics/grindutils.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboardbody.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/systems/physicspumping.h"
#include "physics/systems/physicsreckoning.h"
#include "physics/systems/physicstrajectoryselector.h"
#include "physics/systems/physicswipeout.h"
#include "rw/physics/assembly.h"
#include "rw/physics/part.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/math.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

namespace Sk8 {
namespace Physics {

static cVarFloatRef kDotToStopPush("Physics_Skateboard", "kDotToStopPush", "Stop push DP", -0.75, -1.0, 0.0, NULL);
static cVarBoolRef kShowVelRemoval("Physics_Manual", "kShowVelRemoval", "Show Vel Removal", false, NULL);
static cVarBoolRef kDrawSBJoints("Physics_Skateboard", "kDrawSBJoints", "Draw Joints", false, NULL);

/**
  \brief Creates the state: no forces, timers or wall ride yet.
  \param input               The processed physics input.
  \param reckoning           The reckoning.
  \param skateboard          The skateboard.
  \param skeleton            The skeleton.
  \param wipeout             The wipeout detection.
  \param trajectorySelector  The trajectory selector.
  \param pumping             The pumping.
  \param isHuman             Whether a player drives the skater (pinning at the spawn point is for players only).
*/
// 0x82DC6178
PhysState_PhysicsGround::PhysState_PhysicsGround(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector, Pumping *pumping, bool isHuman)
    : PhysicsState(input, reckoning, skateboard, skeleton, wipeout, trajectorySelector)
    , mPumping(pumping)
    , mWipeoutDirection(0.0f, 0.0f, 0.0f)
    , mCollisionTorque(0.0f, 0.0f, 0.0f)
    , mPushScalar(0.0f)
    , mDampedTurn(0.0f)
    , mTimeInState(0.0f)
    , mCollisionTimer(0.0f)
    , mTimeWallRiding(0.0f)
    , mValidSpawnX(0.0f)
    , mValidSpawnZ(0.0f)
    , mExitingFromWallRide(false)
    , mIsPushAccelerating(false)
    , mRequestPushStop(false)
    , mAntiFlipNudgePresent(false)
    , mIsHuman(isHuman)
    , mPlayerProvidedControlsInThisState(false)
    , mSpawnCoordinatesSet(false)
    , mIsPinning(false)
    , mHungUpWipeoutCounter(0)
    , mAntiFlipFrames(0)
{
}

/**
  \brief Starts riding: animated truck tilt, deck collision, no body spin or board animation, the deck spinning only
         about the ground normal, the speed model and wobble reset, the manual kept from another ground state (its
         force scaled) or else reset with the velocity into the ground removed, pumping and timers reset.
*/
// 0x82DCC668
void PhysState_PhysicsGround::Enter()
{
    GetSkeleton()->UseAnimationTruckTilt();
    mJumpInfo.mDoJump = false;
    mPlayerProvidedControlsInThisState = false;
    mSpawnCoordinatesSet = false;
    GetSkateboard()->EnableDeckVolumes();
    GetReckoning()->ResetBodySpin();
    GetSkateboard()->DisableBoardAnimation();

    // Keep only the deck's spin about the ground normal.
    const rw::math::vpu::Vector3 groundNormal = GetProcessedPhysIn()->mGroundNormal;
    const rw::math::vpu::Vector3 deckAngularVelocity = GetProcessedPhysIn()->mDeckAngularVelocity;
    // The binary looks the deck part up once more without using it (kept).
    GetSkateboard()->GetSkateboardBody()->GetAssembly()->Part(SkateboardBody::DECK);
    GetSkateboard()->GetSkateboardBody()->GetAssembly()->Part(SkateboardBody::DECK).GetBody()->SetAngularVelocity(groundNormal * rw::math::vpu::Dot(deckAngularVelocity, groundNormal));

    GetSkateboard()->ResetSpeedModel();
    GetSkateboard()->ResetSpeedWobble();
    if (GetProcessedPhysIn()->mPhysicsCategory != PHYSICS_CATEGORY_GROUND)
    {
        GetSkateboard()->ResetManual();
        RemoveVelIntoGroundForManual();
    }
    else
    {
        GetSkateboard()->ScaleManualForce(TheGlobalAttributeCollection::Get().physics_manual_default->PowerslideExitScalar());
    }

    mPumping->Reset();
    GetWipeout()->SetState(Wipeout::WIPEOUT_GROUND);
    mPushScalar = 1.0f;
    mDampedTurn = 0.0f;
    mTimeInState = 0.0f;
    mCollisionTimer = 0.0f;
    mTimeWallRiding = 0.0f;
    mCollisionTorque = rw::math::vpu::GetVector3_Zero();
    mHangupForce = rw::math::vpu::GetVector3_Zero();
    mAntiFlipTorque = rw::math::vpu::GetVector3_Zero();
    mHangTimer = 0;
    mHangPulseCountdown = 0;
    mHungUpWipeoutCounter = 0;
    mAntiFlipFrames = 0;
    mIsPushAccelerating = false;
    mAntiFlipNudgePresent = false;
}

/**
  \brief Landing in a manual: removes the velocity into the ground of the deck and of the lifted end's wheels and
         truck (the end whose wheels are not down is the one the board balances away from).
*/
// 0x82DC63A8
void PhysState_PhysicsGround::RemoveVelIntoGroundForManual()
{
    const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
    if (processedPhysIn->mBalance != 0.0f)
    {
        Skateboard *skateboard = GetSkateboard();
        const rw::math::vpu::Vector3 groundNormal = processedPhysIn->mGroundNormal;
        skateboard->RemovePartVelAlongNormalVector(SkateboardBody::DECK, groundNormal);

        // The deck's ends swap when the board is flipped.
        const bool backWheelsDown = processedPhysIn->mIsBackWheelInContact;
        const bool frontWheelsDown = processedPhysIn->mIsFrontWheelInContact;
        bool removeFirstEnd;
        bool removeSecondEnd;
        if (!processedPhysIn->mSkateboardFlipped)
        {
            removeFirstEnd = backWheelsDown;
            removeSecondEnd = frontWheelsDown;
        }
        else
        {
            removeFirstEnd = frontWheelsDown;
            removeSecondEnd = backWheelsDown;
        }

        const rw::physics::Assembly *assembly = skateboard->GetSkateboardBody()->GetAssembly();
        if (removeFirstEnd)
        {
            skateboard->RemovePartVelAlongNormalVector(SkateboardBody::WHEEL1, groundNormal);
            skateboard->RemovePartVelAlongNormalVector(SkateboardBody::WHEEL2, groundNormal);
            skateboard->RemovePartVelAlongNormalVector(SkateboardBody::TRUCK_FRONT, groundNormal);
            if (kShowVelRemoval)
            {
                Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
                const rw::math::vpu::Vector3 pos1 = assembly->Part(SkateboardBody::WHEEL1).GetTransform().wAxis;
                const rw::math::vpu::Vector3 pos2 = assembly->Part(SkateboardBody::WHEEL2).GetTransform().wAxis;
                const rw::math::vpu::Vector3 pos3 = assembly->Part(SkateboardBody::TRUCK_FRONT).GetTransform().wAxis;
                overlay.DrawSphere(pos1, 0.05f, xcore::tRGBA::kBlue, xcore::tRGBA::kWhite, 1);
                overlay.DrawSphere(pos2, 0.05f, xcore::tRGBA::kBlue, xcore::tRGBA::kWhite, 1);
                overlay.DrawSphere(pos3, 0.05f, xcore::tRGBA::kBlue, xcore::tRGBA::kWhite, 1);
            }
        }

        if (removeSecondEnd)
        {
            skateboard->RemovePartVelAlongNormalVector(SkateboardBody::WHEEL3, groundNormal);
            skateboard->RemovePartVelAlongNormalVector(SkateboardBody::WHEEL4, groundNormal);
            skateboard->RemovePartVelAlongNormalVector(SkateboardBody::TRUCK_BACK, groundNormal);
            if (kShowVelRemoval)
            {
                Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
                const rw::math::vpu::Vector3 pos1 = assembly->Part(SkateboardBody::WHEEL3).GetTransform().wAxis;
                const rw::math::vpu::Vector3 pos2 = assembly->Part(SkateboardBody::WHEEL4).GetTransform().wAxis;
                const rw::math::vpu::Vector3 pos3 = assembly->Part(SkateboardBody::TRUCK_BACK).GetTransform().wAxis;
                overlay.DrawSphere(pos1, 0.05f, xcore::tRGBA::kBlue, xcore::tRGBA::kWhite, 1);
                overlay.DrawSphere(pos2, 0.05f, xcore::tRGBA::kBlue, xcore::tRGBA::kWhite, 1);
                overlay.DrawSphere(pos3, 0.05f, xcore::tRGBA::kBlue, xcore::tRGBA::kWhite, 1);
            }
        }
    }
}

/**
  \brief Ends riding: steering and pumping reset, no drag, the wheel material back, and on a wall ride exit jump
         the jump velocity with one frame of gravity (clamped).
*/
// 0x82DC0C48
void PhysState_PhysicsGround::Exit()
{
    Skateboard *skateboard = GetSkateboard();
    mPushScalar = 1.0f;
    mDampedTurn = 0.0f;
    mPumping->Reset();
    skateboard->SetLinearDrag(0.0f);
    skateboard->RestoreWheelMaterial();

    if (mJumpInfo.mDoJump)
    {
        rw::math::vpu::Vector3 vel = mJumpInfo.mNewVelocity + rw::math::vpu::Vector3(0.0f, GetProcessedPhysIn()->mGravity, 0.0f) * GetProcessedPhysIn()->mTimeDelta;
        vel = skateboard->Toolkit_ClampJumpVelocity(vel);
        skateboard->SetVelocity(vel);
    }
}

/**
  \brief One frame on the ground: the spawn position noted on the first frame with wheels down, physics truck tilt
         after a moment, the reckoning and skeleton on the ground, pumping with the deck's twist from the board's
         orientation, the board, the predicted board position, and the push stop request.
*/
// 0x82DCEE50
#line 230
void PhysState_PhysicsGround::Update()
{
    PROFILE_FUNCTION();

    ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
    if (!mSpawnCoordinatesSet && processedPhysIn->mNumWheelsInContact > 0)
    {
        mValidSpawnX = processedPhysIn->mDeckTransform.wAxis.GetX();
        mValidSpawnZ = processedPhysIn->mDeckTransform.wAxis.GetZ();
        mSpawnCoordinatesSet = true;
    }

    mAntiFlipTorque = rw::math::vpu::GetVector3_Zero();
    mRequestPushStop = false;
    mAntiFlipNudgePresent = false;
    mIsPinning = false;
    if (mTimeInState > 0.05f)
    {
        GetSkeleton()->UsePhysicsTruckTilt();
    }

    GetReckoning()->UpdateGroundStates(processedPhysIn->mGroundNormal, processedPhysIn->mDynamicUpVector, processedPhysIn->mDeckTransform.zAxis);
    GetSkeleton()->UpdateGroundSkateboard(processedPhysIn);

    // The deck's twist against the board's orientation about the up vector, when the deck is the more upright.
    rw::math::vpu::VecFloat deckAngle(0.0f);
    const rw::math::vpu::Vector3 upVector = GetReckoning()->GetUpVector();
    if (rw::math::vpu::Abs(rw::math::vpu::Dot(processedPhysIn->mDeckTransform.zAxis, upVector)) > rw::math::vpu::Abs(rw::math::vpu::Dot(processedPhysIn->mSkateboardOrientation.zAxis, upVector)))
    {
        const rw::math::vpu::Vector3 leftVector = GetReckoning()->GetGroundTransform().xAxis;
        const rw::math::vpu::VecFloat deckHeading = rw::math::vpu::NormalizeAngle(Math::AngleBetweenVectors(processedPhysIn->mDeckTransform.zAxis, upVector, leftVector));
        const rw::math::vpu::VecFloat boardHeading = rw::math::vpu::NormalizeAngle(Math::AngleBetweenVectors(processedPhysIn->mSkateboardOrientation.zAxis, upVector, leftVector));
        deckAngle = rw::math::vpu::Abs(deckHeading - boardHeading);
    }

    mPumping->Update(processedPhysIn->mDeckTransform.wAxis, processedPhysIn->mZAxisVelocity, GetReckoning()->GetGroundNormal(), GetSkeleton()->GetCOMToDeckWorld(), deckAngle, processedPhysIn->mTimeDelta);
    UpdateSkateboard();
    UpdatePredictedSkateboardPos();

    if (mRequestPushStop)
    {
        GetSkeleton()->RequestPushExit();
    }
    GetSkeleton()->AddSkateboardErrorToSkeleton();
    mTimeInState += processedPhysIn->mTimeDelta;
}

/**
  \brief Tells the skeleton where the board moves this frame: the combined forces' velocity change along the
         ground, over one step (not when leaving a wall ride).
*/
// 0x82DC0D98
void PhysState_PhysicsGround::UpdatePredictedSkateboardPos()
{
    if (!mExitingFromWallRide)
    {
        const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
        const rw::math::vpu::VecFloat timeDelta(processedPhysIn->mTimeDelta);
        const rw::math::vpu::VecFloat timeOverMass = timeDelta / rw::math::vpu::VecFloat(processedPhysIn->mSkateboardMass);
        const rw::math::vpu::Vector3 force = GetSkateboard()->GetCombinedForces();
        const rw::math::vpu::Vector3 velChange = force * timeOverMass;
        const rw::math::vpu::Vector3 groundNormal = GetProcessedPhysIn()->mGroundNormal;
        GetSkeleton()->AddOffsetToHooks((velChange - groundNormal * rw::math::vpu::Dot(velChange, groundNormal)) * timeDelta);
    }
}

/**
  \brief Checks for ground wipeouts, and follows the AI path when the AI adjusts the board.
*/
// 0x82DC6830
void PhysState_PhysicsGround::UpdatePostPhysics()
{
    GetWipeout()->CheckForGroundWipeout();
    if (GetProcessedPhysIn()->mAIPhysicsInput.mDoAIAdjust)
    {
        GetSkateboard()->UpdateAIPathFollowing(TheGlobalAttributeCollection::Get().physics_ai_default);
    }
}

/**
  \brief Predicts the deck as the base state does.
  \return The predicted deck transform.
*/
// 0x82DC0EB0
rw::math::vpu::Matrix44Affine PhysState_PhysicsGround::PredictFutureOfDeck()
{
    return PhysicsState::PredictFutureOfDeck();
}

/**
  \brief Moves the board: truck damping, steering tilt with speed wobble, the wheel material, the wall ride (and the
         jump off it, which launches a trajectory), else the collision response, or the feet, brake, push, speed
         model, slide friction, pump, straightening, heading, anti-flip and manual forces and torques, the drag,
         and the hang-up, halfpipe wheel catch and pinning checks.
*/
// 0x82DCC8C8
void PhysState_PhysicsGround::UpdateSkateboard()
{
    Skateboard *skateboard = GetSkateboard();
    if (kDrawSBJoints)
    {
        GetSkateboard()->DebugDrawJoints();
    }

    skateboard->UpdatePhysicsError();
    const float truckDamping = skateboard->Toolkit_CalcTruckDamping();
    const float steeringTilt = skateboard->Toolkit_CalcSteeringTilt(&mPushScalar, &mDampedTurn);
    const float wobbleTilt = skateboard->UpdateSpeedWobble(steeringTilt, rw::math::vpu::Magnitude(GetSkeleton()->GetCOMToDeckWorld()));
    skateboard->SetTruckDamping(truckDamping);
    skateboard->UpdateSteeringTilt(wobbleTilt);
    skateboard->SetWheelMaterialForSurface();

    bool requestPushStop = false;
    Skateboard::SkateboardForce wallForce;
    if (skateboard->Toolkit_CalcWallRideForce(GetProcessedPhysIn()->mTimeOnGround, mTimeWallRiding, wallForce, mJumpInfo))
    {
        mTimeWallRiding += GetProcessedPhysIn()->mTimeDelta;
    }
    else
    {
        mTimeWallRiding = 0.0f;
    }

    mExitingFromWallRide = false;
    if (mJumpInfo.mDoJump)
    {
        // Jumping off the wall: the jump velocity, and a trajectory query for it.
        skateboard->SetVelocity(mJumpInfo.mNewVelocity);
        GetProcessedPhysIn()->mVelocity = mJumpInfo.mNewVelocity;
        skateboard->SetLinearDrag(0.0f);

        TrajectoryLaunchInfo launchInfo;
        GetSkeleton()->GetLaunchInfo(launchInfo);
        launchInfo.startVel = mJumpInfo.mNewVelocity;
        launchInfo.playerJumped = true;
        launchInfo.velBeforeJump = launchInfo.startVel;
        GetTrajectorySelector()->Launch(launchInfo);
        GetTrajectorySelector()->Update();

        TheDebugOverlay::Get().DrawText2D(500, 460, xcore::tRGBA::kRed, false, "WALL RIDE EXIT");
        mExitingFromWallRide = true;
    }
    else
    {
        Skateboard::SkateboardForce collisionForce;
        rw::math::vpu::Vector3 collisionTorque;
        if (skateboard->Toolkit_CalcCollisionForce(&collisionForce, &collisionTorque, NULL))
        {
            mCollisionForce = collisionForce;
            mCollisionTorque = collisionTorque;
            mCollisionTimer = TheGlobalAttributeCollection::Get().physics_collision_default->CollisionTorqueMaxTime();
            skateboard->TargetAngularDisplacement(collisionTorque);
            skateboard->RequestSpeedModelReset();
            skateboard->AddSkateboardForce(kCollisionResponseForce, collisionForce);

            // Stop pushing when hitting something head on.
            const rw::math::vpu::Vector3 forceDirection = Math::NormalizeSafe(collisionForce.mWorldSpaceForce);
            const float dotToVelocity = rw::math::vpu::Dot(forceDirection, GetProcessedPhysIn()->mVelocity);
            if (dotToVelocity < kDotToStopPush)
            {
                requestPushStop = true;
            }
            mRequestPushStop = requestPushStop;
        }
        else
        {
            const Attrib::Gen::physics_feet *feetDefaults = TheGlobalAttributeCollection::Get().physics_feet_default;
            const float comDeltaScalar = feetDefaults->ComDeltaScalar();
            const float maxTimeWallRidingForFootForce = feetDefaults->MaxTimeWallRidingForFootForce();

            const Skateboard::SkateboardForce brakeForce = skateboard->Toolkit_CalcBraking();
            const Skateboard::SkateboardForce footPushForce = skateboard->Toolkit_CalcPushAcceleration();
            const Skateboard::SkateboardForce frontFoot = skateboard->Toolkit_CalcFrontFootForce(GetProcessedPhysIn()->mTimeOnGround, comDeltaScalar);
            const Skateboard::SkateboardForce rearFoot = skateboard->Toolkit_CalcRearFootForce(GetProcessedPhysIn()->mTimeOnGround, comDeltaScalar);
            const Skateboard::SkateboardForce speedModelForce = skateboard->UpdateSpeedModel();
            const Skateboard::SkateboardForce slideFriction = skateboard->ToolKit_CalcSlideFriction(mTimeInState);
            const Skateboard::SkateboardForce pumpForce = skateboard->Toolkit_CalcPumpForce();
            const rw::math::vpu::Vector3 straightenTorque = skateboard->ToolKit_CalcStraightenOutTorque(mTimeInState);
            const rw::math::vpu::Vector3 headingTorque = skateboard->ToolKit_CalcHeadingTorque();
            const rw::math::vpu::Vector3 antiFlipTorque = skateboard->ToolKit_AntiFlipTorque();
            mAntiFlipTorque = antiFlipTorque;
            const Skateboard::SkateboardManualEffect manualEffect = skateboard->CalcManualEffect(false);
            const float linearDrag = skateboard->Toolkit_CalcLinearDrag();

            rw::math::vpu::Vector3 riderForce = footPushForce.mWorldSpaceForce + brakeForce.mWorldSpaceForce;
            if (rw::math::vpu::MagnitudeSquared(footPushForce.mWorldSpaceForce) > 1.0f)
            {
                mIsPushAccelerating = true;
            }
            UpdateAntiFlipNudge();

            // The feet hold the board on the wall only early in a wall ride.
            if (mTimeWallRiding < maxTimeWallRidingForFootForce)
            {
                skateboard->AddSkateboardForce(kFrontFootForce, frontFoot);
                skateboard->AddSkateboardForce(kRearFootForce, rearFoot);
            }
            skateboard->AddSkateboardForce(kBrakeForce, brakeForce);
            skateboard->AddSkateboardForce(kPushForce, footPushForce);

            // The last collision's torque fades out.
            if (mCollisionTimer > 0.0f)
            {
                const float torqueFadeoff = TheGlobalAttributeCollection::Get().physics_collision_default->CollisionTorqueFadeoff();
                mCollisionTimer -= GetProcessedPhysIn()->mTimeDelta;
                mCollisionTorque = mCollisionTorque * torqueFadeoff;
                skateboard->TargetAngularDisplacement(mCollisionTorque);
            }

            skateboard->TargetAngularDisplacement(straightenTorque);
            skateboard->TargetAngularDisplacement(headingTorque);
            skateboard->ApplyAngularDisplacementToDeck(antiFlipTorque);
            skateboard->ApplyAngularDisplacementToDeck(manualEffect.mAngularDisplacement);
            if (!GetProcessedPhysIn()->mAIPhysicsInput.mDoAIAdjust)
            {
                skateboard->AddSkateboardForce(kSpeedConservationForce, speedModelForce);
            }
            skateboard->AddSkateboardForce(kManualCorrectiveForce, manualEffect.mCorrectiveForce);
            skateboard->AddSkateboardForce(kSlideFrictionForce, slideFriction);
            skateboard->AddSkateboardForce(kPumpForce, pumpForce);
            skateboard->AddSkateboardForce(kWallForce, wallForce);
            skateboard->SetLinearDrag(linearDrag);

            // Driven by the rider: the speed model starts over.
            riderForce += pumpForce.mWorldSpaceForce;
            if (rw::math::vpu::MagnitudeSquared(riderForce) > rw::math::vpu::VecFloat(rw::math::SMALL_FLOAT))
            {
                skateboard->RequestSpeedModelReset();
            }

            ManageHangUps();
            ManageHalfpipeWheelCatches();
            ConsiderPinning();
        }
    }
}

static cVarFloatRef kAntiFlipNudgeMaxDeckSpeed("Physics_States_PhysicsGround", "kAntiFlipNudgeMaxDeckSpeed", "Anti Flip Nudge Max Deck Speed", 1.1f, 0.0, 2.0, NULL);
static cVarFloatRef kAntiFlipNudge("Physics_States_PhysicsGround", "kAntiFlipNudge", "Anti Flip Nudge", 50.0, 0.0, 200.0, NULL);

static cVarIntRef kMinAntiFlipFrames("Physics_States_PhysicsGround", "kMinAntiFlipFrames", "Min Anti Flip Frames", 12, 0, 100, NULL);

/**
  \brief After the anti-flip torque has worked for a while on a slow board, nudges the board horizontally, away from
         where its nose points up.
*/
// 0x82DC68E0
void PhysState_PhysicsGround::UpdateAntiFlipNudge()
{
    const float antiFlipTorqueSquared = rw::math::vpu::Dot(mAntiFlipTorque, mAntiFlipTorque);
    mAntiFlipFrames = (antiFlipTorqueSquared > 0.0f) ? mAntiFlipFrames + 1 : 0;
    if (mAntiFlipFrames > kMinAntiFlipFrames)
    {
        const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
        if (processedPhysIn->mDeckSpeed < kAntiFlipNudgeMaxDeckSpeed)
        {
            const rw::math::vpu::Vector3 deckZ = processedPhysIn->mDeckTransform.zAxis;
            rw::math::vpu::Vector3 nudgeDir = (deckZ.GetY() > 0.0f) ? -deckZ : deckZ;
            nudgeDir.SetY(0.0f);

            const float forwardLenSqr = rw::math::vpu::Dot(nudgeDir, nudgeDir);
            if (forwardLenSqr > 0.001f)
            {
                const float length = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(forwardLenSqr));
                const Skateboard::SkateboardForce antiFlipNudge(nudgeDir * rw::math::vpu::VecFloat(kAntiFlipNudge / length), rw::math::vpu::GetVector3_Zero());
                GetSkateboard()->AddSkateboardForce(kAntiTorqueNudge, antiFlipNudge);
                mAntiFlipNudgePresent = true;
                TheDebugOverlay::Get().DrawText2D(400, 500, xcore::tRGBA::kWhite, true, "nudge!");
            }
        }
    }
}

static cVarFloatRef kHangSpeedThresh("Physics_States_PhysicsGround", "kHangSpeedThresh", "Hang Speed Thresh", 1.1f, 0.0, 5.0, NULL);
static cVarFloatRef kHangTiltThresh("Physics_States_PhysicsGround", "kHangTiltThresh", "Hang Tilt Thresh", 0.9f, 0.0, 1.0, NULL);
static cVarFloatRef kHangSkewForce("Physics_States_PhysicsGround", "kHangSkewForce", "Hang Skew Force", 50.0, 0.0, 200.0, NULL);
static cVarFloatRef kHangUpForce("Physics_States_PhysicsGround", "kHangUpForce", "Hang Up Force", 160.0, 0.0, 200.0, NULL);

static cVarIntRef kHangFrames("Physics_States_PhysicsGround", "kHangFrames", "Hang Frames", 20, 0, 100, NULL);
static cVarIntRef kHangPulseFrames("Physics_States_PhysicsGround", "kHangPulseFrames", "Hang Pulse Frames", 10, 0, 100, NULL);
static cVarIntRef kHungUpWipeoutFrames("Physics_States_PhysicsGround", "kHungUpWipeoutFrames", "Hung Up Wipeout Frames", 20, 0, 100, NULL);

/**
  \brief Frees a slow, tilted board hung up on a grind with pulses of force up and away from the grind; a board hung
         up on a boardslide (not a ledge or an apex) while the anti-flip torque works for long ends in the hung up
         wipeout.
*/
// 0x82DC6B88
void PhysState_PhysicsGround::ManageHangUps()
{
    const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
    if (processedPhysIn->mGrindInvestigation.mHangPrimitiveExists)
    {
        if (processedPhysIn->mDeckSpeed < kHangSpeedThresh)
        {
            const float deckUpY = processedPhysIn->mDeckTransform.yAxis.GetY();
            if (deckUpY < kHangTiltThresh && deckUpY > 0.0f)
            {
                ++mHangTimer;
            }
        }
    }
    else
    {
        mHangTimer = 0;
    }

    if (mHangTimer == kHangFrames)
    {
        // Push across the grind, to the side the deck is on, and up.
        mHangPulseCountdown = kHangPulseFrames;
        const rw::math::vpu::Vector3 grindDir = GrindUtils::CalcNormalizedGrindDir(processedPhysIn->mGrindInvestigation.mHangPrimitive);
        const rw::math::vpu::Vector3 grindNormal = GrindUtils::CalcUpmostNormal(grindDir);
        rw::math::vpu::Vector3 skewDir = rw::math::vpu::Cross(grindNormal, grindDir);
        if (rw::math::vpu::Dot(processedPhysIn->mDeckTransform.wAxis - GetProcessedPhysIn()->mGrindInvestigation.mHangPrimitive.mStartPoint, skewDir) < 0.0f)
        {
            skewDir = skewDir * -1.0f;
        }
        mHangupForce = skewDir * kHangSkewForce + rw::math::vpu::Vector3(0.0f, kHangUpForce, 0.0f);
    }

    if (mHangPulseCountdown > 0)
    {
        if (GetProcessedPhysIn()->mGrindInvestigation.mHangPrimitiveExists)
        {
            GetSkateboard()->ApplyWorldSpaceForceToDeck(mHangupForce, GetProcessedPhysIn()->mDeckTransform.wAxis);
            TheDebugOverlay::Get().DrawText2D(400, 220, xcore::tRGBA::kWhite, true, "Hang Pulse");
        }

        if (--mHangPulseCountdown == 0)
        {
            mHangTimer = 0;
        }
    }

    bool hungUp = false;
    processedPhysIn = GetProcessedPhysIn();
    if (processedPhysIn->mDeckSpeed < 1.1f)
    {
        if (processedPhysIn->mGrindInvestigation.mHangPrimitiveExists && processedPhysIn->mGrindInvestigation.mHangPrimitiveIsBoardslide)
        {
            if (rw::math::vpu::Dot(processedPhysIn->mAntiFlipTorque, processedPhysIn->mAntiFlipTorque) > 0.0f)
            {
                const GrindGeometry grindGeometry = GrindGeometryAnalyzer::CalcGrindGeometry(GetProcessedPhysIn()->mGrindInvestigation.mHangPrimitive, GetProcessedPhysIn()->mGrindInvestigation.mHangPrimitiveLocation, *GetSkateboard()->GetPhysicsIsland());
                if (grindGeometry.mGrindGeometryType != GRIND_GEOMETRY_TYPE_LEDGE && !grindGeometry.mIsApex)
                {
                    hungUp = true;
                }
            }
        }
    }

    mHungUpWipeoutCounter = hungUp ? mHungUpWipeoutCounter + 1 : 0;
    if (mHungUpWipeoutCounter > kHungUpWipeoutFrames)
    {
        GetWipeout()->RegisterWipeoutRequest(Wipeout::kWipeoutHungUpOnRail);
    }
}

static cVarFloatRef kMinWheelCatchDeckSpeed("Physics_States_PhysicsGround", "kMinWheelCatchDeckSpeed", "Min Wheel Catch Deck Speed", 3.0, 0.0, 10.0, NULL);
static cVarFloatRef kWheelCatchXY("Physics_States_PhysicsGround", "kWheelCatchXY", "Wheel Catch X Y", 0.57f, 0.0, 1.0, NULL);
static cVarFloatRef kWheelCatchYY("Physics_States_PhysicsGround", "kWheelCatchYY", "Wheel Catch Y Y", 0.12f, 0.0, 1.0, NULL);
static cVarFloatRef kWheelCatchDistToDeck("Physics_States_PhysicsGround", "kWheelCatchDistToDeck", "Wheel Catch Dist To Deck", 0.11f, 0.0, 1.0, NULL);
static cVarFloatRef kWheelCatchTorque("Physics_States_PhysicsGround", "kWheelCatchTorque", "Wheel Catch Torque", 0.007f, 0.0, 0.05f, NULL);

/**
  \brief A slow board lying across a halfpipe's coping (level sideways, deck nearly vertical, just in front of the
         hang point) is twisted over it, so the wheels do not catch.
*/
// 0x82DC7000
void PhysState_PhysicsGround::ManageHalfpipeWheelCatches()
{
    const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
    const GrindInvestigation &grindInvestigation = processedPhysIn->mGrindInvestigation;
    if (grindInvestigation.mHangPrimitiveExists && processedPhysIn->mDeckSpeed < kMinWheelCatchDeckSpeed)
    {
        const rw::math::vpu::Matrix44Affine deckTransform = processedPhysIn->mDeckTransform;
        if (rw::math::fpu::Abs(static_cast<float>(deckTransform.xAxis.GetY())) < kWheelCatchXY)
        {
            if (rw::math::fpu::Abs(static_cast<float>(deckTransform.yAxis.GetY())) < kWheelCatchYY)
            {
                const float distToDeck = rw::math::vpu::Dot(deckTransform.yAxis, deckTransform.wAxis - grindInvestigation.mHangPrimitiveLocation);
                if (distToDeck < kWheelCatchDistToDeck && distToDeck > 0.0f)
                {
                    const rw::math::vpu::Vector3 upDeckDir = (deckTransform.zAxis.GetY() > 0.0f) ? deckTransform.zAxis : -deckTransform.zAxis;
                    const rw::math::vpu::Vector3 torque = rw::math::vpu::Cross(upDeckDir, deckTransform.yAxis) * kWheelCatchTorque;
                    GetSkateboard()->ApplyAngularDisplacementToDeck(torque);
                    TheDebugOverlay::Get().DrawText2D(450, 210, xcore::tRGBA::kWhite, true, "halpipe wheel catch");
                }
            }
        }
    }
}

static cVarIntRef kMaxGroundPinFrames("Physics_States_PhysicsGround", "kMaxGroundPinFrames", "Max Ground Pin Frames", 90, 0, 180, NULL);

/**
  \brief For a player after a teleport: until the player gives input (or a while has passed), holds the board at the
         spawn position along the ground.
*/
// 0x82DC72C8
void PhysState_PhysicsGround::ConsiderPinning()
{
    const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
    const int framesSinceTeleport = processedPhysIn->mFramesSinceTeleport;
    if (mIsHuman && framesSinceTeleport < kMaxGroundPinFrames)
    {
        const bool playerInput = (framesSinceTeleport > 0) ? !processedPhysIn->mIsNoInput : false;
        mPlayerProvidedControlsInThisState = mPlayerProvidedControlsInThisState || playerInput;
        if (mSpawnCoordinatesSet && !mPlayerProvidedControlsInThisState)
        {
            const rw::math::vpu::Vector3 deckPos = processedPhysIn->mDeckTransform.wAxis;
            const rw::math::vpu::Vector3 spawnPos(mValidSpawnX, deckPos.GetY(), mValidSpawnZ);
            const rw::math::vpu::Vector3 velocity = (spawnPos - deckPos) / processedPhysIn->mTimeDelta;
            GetSkateboard()->SetVelocity(velocity);
            mIsPinning = true;
        }
    }
}

/**
  \brief Fills the ground output: push acceleration and pushable speed, pinning, the wall ride exit and the
         anti-flip torque and nudge.
  \param physOut_outArg  The output to fill.
*/
// 0x82DC7478
void PhysState_PhysicsGround::FillPhysOut(PhysOut *physOut_outArg) const
{
    physOut_outArg->GetSkateboardMotion()->SetIsPushAccelerating(mIsPushAccelerating);
    const Attrib::Gen::physics_push *pushDefaults = TheGlobalAttributeCollection::Get().physics_push_default;
    const bool isAtPushableSpeed = GetProcessedPhysIn()->mAbsBodySpeed < pushDefaults->MaxPushableSpeed_CameraDelta() + pushDefaults->MaxPushableSpeed();
    physOut_outArg->GetGround()->SetIsPinning(mIsPinning);
    physOut_outArg->GetSkateboardMotion()->SetIsAtPushableSpeed(isAtPushableSpeed);
    physOut_outArg->GetGround()->SetWallRideExit(mExitingFromWallRide);
    physOut_outArg->GetGround()->SetAntiFlipTorque(mAntiFlipTorque);
    physOut_outArg->GetGround()->SetAntiFlipNudgePresent(mAntiFlipNudgePresent);
}

/// Checksums one member of the state and logs it under its name.
#define PHYSICSGROUND_SYNC_VALUE(value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, #value, value))

/**
  \brief Logs the state for network synchronization checks.
  \param log  The sync log.
*/
// 0x82DC7570
void PhysState_PhysicsGround::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "PhysState_PhysicsGround", TableSyncToken::PUSH));

    PHYSICSGROUND_SYNC_VALUE(mCollisionForce.mLocalSpacePos);
    PHYSICSGROUND_SYNC_VALUE(mCollisionForce.mWorldSpaceForce);
    PHYSICSGROUND_SYNC_VALUE(mWipeoutDirection);
    PHYSICSGROUND_SYNC_VALUE(mCollisionTorque);
    PHYSICSGROUND_SYNC_VALUE(mPushScalar);
    PHYSICSGROUND_SYNC_VALUE(mDampedTurn);
    PHYSICSGROUND_SYNC_VALUE(mTimeInState);
    PHYSICSGROUND_SYNC_VALUE(mCollisionTimer);
    PHYSICSGROUND_SYNC_VALUE(mIsPushAccelerating);

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef PHYSICSGROUND_SYNC_VALUE

} // namespace Physics
} // namespace Sk8

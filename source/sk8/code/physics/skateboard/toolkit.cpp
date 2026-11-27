// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The skateboard toolkit: the processed input the toolkit reads, and the forces and torques the
/// physics states apply to the board (braking, pushing, feet, sliding, steering, heading, jumps,
/// wall rides, anti-flip, collisions).

#include "physicsskateboard.h"
#include "physicsskateboardbody.h"
#include "debug/debugoverlay.h"
#include "entity/Entity.h"
#include "generated/attribsys/classes/physics_brakes.h"
#include "generated/attribsys/classes/physics_collision.h"
#include "generated/attribsys/classes/physics_feet.h"
#include "generated/attribsys/classes/physics_friction.h"
#include "generated/attribsys/classes/physics_heading.h"
#include "generated/attribsys/classes/physics_jump.h"
#include "generated/attribsys/classes/physics_manual.h"
#include "generated/attribsys/classes/physics_pumping.h"
#include "generated/attribsys/classes/physics_push.h"
#include "generated/attribsys/classes/physics_slide.h"
#include "generated/attribsys/classes/physics_steering.h"
#include "generated/attribsys/classes/physics_surfaces.h"
#include "generated/attribsys/classes/physics_trajectory.h"
#include "generated/attribsys/classes/physicswheels.h"
#include "physics/physicsutility.h"
#include "physics/privatephysdata.h"
#include "physics/systems/physicspumping.h"
#include "physics/systems/physicsreckoning.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "rw/physics/assembly.h"
#include "rw/physics/part.h"
#include "rw/physics/rigidbodymethods.h"
#include "scaffold/core/math/angle.h"
#include "scaffold/core/math/math.h"
#include "util/globalattributecollection.h"

#include <xboxmath.h>

namespace Sk8 {
namespace Physics {

typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > TheGlobalAttributeCollection;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

/// 2 / pi: maps an angle in [0, pi/2] to [0, 1].
#define TOOLKIT_TWO_OVER_PI 0.63661975f

/// 1 / pi.
#define TOOLKIT_ONE_OVER_PI 0.31830987f

/// Degrees to radians.
#define TOOLKIT_DEG_TO_RAD 0.017453292f

#line 31
static cVarBoolRef kDrawAntiFlipTorque("Physics_Skateboard", "kDrawAntiFlipTorque", "Draw Anti Flip Torque", false, NULL);
static cVarBoolRef kDrawWallRide("Physics_Skateboard", "kDrawWallRide", "Draw Wall Ride Info", false, NULL);
static cVarBoolRef kDrawGroundTorque("Physics_Skateboard", "kDrawGroundTorque", "Draw Ground Torque Info", false, NULL);
static cVarBoolRef kDrawVertTurning("Physics_Skateboard", "kDrawVertTurning", "Draw Vert Turning Info", false, NULL);
static cVarBoolRef kDrawJump("Physics_Skateboard", "kDrawJump", "Draw Jump Info", false, NULL);

static cVarFloatRef kGroundMaxCosAngleDelta("Physics_Skateboard", "kGroundMaxCosAngleDelta", "Cos of max angle change", 0.935f, 0.0, 1.0, NULL);
static cVarFloatRef kGroundProportionalBlend("Physics_Skateboard", "kGroundProportionalBlend", "Blend to extreme ground normal", 0.1f, 0.0, 1.0, NULL);

/**
  \brief Fills the processed input the toolkit reads: board mass, deck and effective transforms, the
         body axes (x and z negated while flipped), the body z direction on the horizontal plane and
         the body y direction across it, the speed along the body z axis, and the jump normal (the
         ground normal, blended from the last jump normal when it turned too far).
*/
// 0x82D761D0
#line 45
void Skateboard::PrepareToolkitInput()
{
    // The toolkit input is written here, for the rest of the update to read.
    ProcessedPhysIn *processedPhysIn = const_cast<ProcessedPhysIn *>(mProcessedPhysIn);

#line 52
    processedPhysIn->mSkateboardMass = mSkateboardBody->GetMass();

#line 55
    processedPhysIn->mDeckTransform = mSkateboardBody->GetAssembly()->Part(SkateboardBody::DECK).GetTransform();
    processedPhysIn->mEffectiveTransform = GetEffectiveTransform();

#line 60
    processedPhysIn->mBodyXAxis = processedPhysIn->mDeckTransform.GetX();
    processedPhysIn->mBodyYAxis = processedPhysIn->mDeckTransform.GetY();
    processedPhysIn->mBodyZAxis = processedPhysIn->mDeckTransform.GetZ();

#line 62
    processedPhysIn->mFlippedControlsScalar = processedPhysIn->mSkateboardFlipped ? -1.0f : 1.0f;

#line 73
    processedPhysIn->mBodyXAxis *= processedPhysIn->mFlippedControlsScalar;
    processedPhysIn->mBodyZAxis *= processedPhysIn->mFlippedControlsScalar;
    processedPhysIn->mBodyZDirection = processedPhysIn->mBodyZAxis;
    processedPhysIn->mBodyZDirection.mV.y = 0.0f;
    if (rw::math::vpu::MagnitudeSquared(processedPhysIn->mBodyZDirection) > 0.00001f)
    {
#line 75
        processedPhysIn->mBodyZDirection = rw::math::vpu::Normalize(processedPhysIn->mBodyZDirection);
    }

#line 84
    processedPhysIn->mBodyYDirection = rw::math::vpu::Normalize(processedPhysIn->mBodyYAxis - processedPhysIn->mBodyZDirection * rw::math::vpu::Dot(processedPhysIn->mBodyYAxis, processedPhysIn->mBodyZDirection));
    processedPhysIn->mZAxisVelocity = processedPhysIn->mBodyZAxis * processedPhysIn->mZSpeed;

#line 86
    const float speedSign = processedPhysIn->mZSpeed > 0.0f ? 1.0f : -1.0f;

#line 92
    processedPhysIn->mAbsBodySpeed = processedPhysIn->mZSpeed * speedSign;
    processedPhysIn->mZAxisVelocityDir = processedPhysIn->mBodyZAxis * speedSign;

#line 94
    rw::math::vpu::Vector3 newJumpNormal = processedPhysIn->mGroundNormal;
    const float dotGroundNorm = rw::math::vpu::Dot(mJumpNormal, newJumpNormal);
#line 98
    if (dotGroundNorm <= kGroundMaxCosAngleDelta)
    {
        // The ground normal turned too far since the last jump normal: move only part of the way.
#line 101
        const float blend = kGroundProportionalBlend;
        newJumpNormal = Math::NormalizeSafe(mJumpNormal * (1.0f - blend) + newJumpNormal * blend);
    }

#line 104
    mJumpNormal = newJumpNormal;
    if (kDrawJump)
    {
#line 106
        TheDebugOverlay::Get().DrawText2D(600, 580, xcore::tRGBA::kRed, true, "dotGroundNorm=(%f)", dotGroundNorm);
        TheDebugOverlay::Get().DrawArrow(mProcessedPhysIn->mGroundPos, mProcessedPhysIn->mGroundPos + processedPhysIn->mGroundNormal, xcore::tRGBA::kGray, xcore::tRGBA::kGreen, 3);
    }

#line 110
    processedPhysIn->mJumpNormal = mJumpNormal;
}

/**
  \brief The truck damping for this update.
  \return  The processed input's z speed (what the binary returns).
*/
// 0x82D6EE40
#line 118
float Skateboard::Toolkit_CalcTruckDamping()
{
    return mProcessedPhysIn->mZSpeed;
}

/**
  \brief The braking force along the body z direction, against the direction of travel: the foot
         brake input times FootBrakeForce, or TailBrakeForce while manual braking, scaled by the
         surface's BrakingScalar; none below SlowSpeed.
*/
// 0x82D76810
#line 126
Skateboard::SkateboardForce Skateboard::Toolkit_CalcBraking()
{
    float brakeForce = mProcessedPhysIn->mIsFootBraking ? TheGlobalAttributeCollection::Get().physics_brakes_default->FootBrakeForce() * mProcessedPhysIn->mFootBrake : 0.0f;
#line 130
    if (mProcessedPhysIn->mIsManualBraking)
    {
        brakeForce = TheGlobalAttributeCollection::Get().physics_brakes_default->TailBrakeForce();
    }

#line 133
    brakeForce = mProcessedPhysIn->mSurfacePhysicsCollection->BrakingScalar() * brakeForce;
    // Against the direction of travel.
    const bool reversing = mProcessedPhysIn->mZSpeed < 0.0f;
    brakeForce = (reversing ? 1.0f : -1.0f) * brakeForce;

#line 136
    if (mProcessedPhysIn->mAbsBodySpeed < TheGlobalAttributeCollection::Get().physics_brakes_default->SlowSpeed())
    {
        brakeForce = 0.0f;
    }

#line 143
    SkateboardForce brakingForce;
#line 145
    brakingForce.mLocalSpacePos = rw::math::vpu::GetVector3_Zero();
#line 149
    brakingForce.mWorldSpaceForce = mProcessedPhysIn->mBodyZDirection * brakeForce;
    return brakingForce;
}

/**
  \brief The linear drag: 1 (stop) while braking at under twice SlowSpeed without pushing or a
         manual; ManualSpinDrag while spinning slowly in a manual on flat enough ground; else 0.
*/
// 0x82D76AA0
#line 155
float Skateboard::Toolkit_CalcLinearDrag()
{
    const Attrib::Gen::physics_brakes *brakeAttributes = TheGlobalAttributeCollection::Get().physics_brakes_default;
#line 164
    const float absBodySpeed = mProcessedPhysIn->mAbsBodySpeed;
    float linearDrag = 0.0f;
    const bool stopping = absBodySpeed < brakeAttributes->SlowSpeed() * 2.0f && (mProcessedPhysIn->mIsFootBraking || mProcessedPhysIn->mIsManualBraking) && !(mProcessedPhysIn->mPush > 0.0f) && mProcessedPhysIn->mBalance == 0.0f;

#line 168
    const bool manualSpinning = mProcessedPhysIn->mBalance != 0.0f && absBodySpeed < brakeAttributes->ManualSpinDragSpeed() && mReckoning->GetGroundNormal().GetY() > brakeAttributes->ManualSpinDragNormal();
    if (manualSpinning)
    {
#line 170
        linearDrag = TheGlobalAttributeCollection::Get().physics_brakes_default->ManualSpinDrag();
    }

#line 172
    return stopping ? 1.0f : linearDrag;
}

/**
  \brief The push force along the body z axis: the mass times the speed change towards the
         animation's push speed (at most MaxHumanPushDV, and not past MaxPushableSpeed) over the time
         step. A push the board may not make aborts the push.
*/
// 0x82D76CA0
#line 180
Skateboard::SkateboardForce Skateboard::Toolkit_CalcPushAcceleration()
{
#line 190
    SkateboardForce pushForce;
    pushForce.mLocalSpacePos = rw::math::vpu::GetVector3_Zero();
    pushForce.mWorldSpaceForce = rw::math::vpu::GetVector3_Zero();

    if (mProcessedPhysIn->mIsPhysicallyPushing)
    {
#line 192
        if (mProcessedPhysIn->mSkateboardDontPush)
        {
#line 230
            mAbortPush = 1;
            return pushForce;
        }

#line 199
        float deltaV = mProcessedPhysIn->mAnimPushSpeed - mProcessedPhysIn->mZSpeed;
#line 202
        if (deltaV <= 0.0f)
        {
            deltaV = 0.0f;
        }

#line 205
        const Attrib::Gen::physics_push *pushAttributes = TheGlobalAttributeCollection::Get().physics_push_default;
#line 206
        if (deltaV > pushAttributes->MaxHumanPushDV())
        {
            deltaV = pushAttributes->MaxHumanPushDV();
        }
        else if (deltaV < -pushAttributes->MaxHumanPushDV())
        {
            deltaV = -pushAttributes->MaxHumanPushDV();
        }

#line 213
        if (mProcessedPhysIn->mAbsBodySpeed + deltaV > pushAttributes->MaxPushableSpeed())
        {
#line 217
            deltaV = rw::math::fpu::Max(pushAttributes->MaxPushableSpeed() - mProcessedPhysIn->mAbsBodySpeed, 0.0f);
        }

#line 224
        pushForce.mWorldSpaceForce = mProcessedPhysIn->mBodyZAxis * (mProcessedPhysIn->mSkateboardMass * deltaV / mProcessedPhysIn->mTimeDelta);
    }

#line 230
    return pushForce;
}

/**
  \brief The force that pushes the skater's hips out of a collision: the board's surface velocity
         is driven towards TargetDisplacementVel along the hook-to-hips direction (on the ground
         plane), the force limited to MaxVelDelta; a torque about the up vector turns the board
         from that direction (CollisionTorqueVsAngle).
  \param skateboardForce_outArg  The force, at ForceYOffset above the deck.
  \param torque_outArg           The torque.
  \param newVel_outArg           The target surface velocity (may be NULL).
  \return                        Whether a force applies.
*/
// 0x82D76EC8
#line 238
bool Skateboard::Toolkit_CalcCollisionForce(Skateboard::SkateboardForce *skateboardForce_outArg, rw::math::vpu::Vector3 *torque_outArg, rw::math::vpu::Vector3 *newVel_outArg)
{
    if (!mProcessedPhysIn->mIsSkeletonInCollision)
    {
        return false;
    }

#line 244
    const Attrib::Gen::physics_collision *collisionAttributes = TheGlobalAttributeCollection::Get().physics_collision_default;
#line 248
    const rw::math::vpu::Vector3 groundNormal = mReckoning->GetGroundNormal();
#line 252
    const rw::math::vpu::Vector3 hookToHips = mProcessedPhysIn->mCollisionHookToHips;
    const rw::math::vpu::Vector3 surfaceVelocity = mProcessedPhysIn->mSurfaceVelocity;
    const float maxVelDelta = collisionAttributes->MaxVelDelta();
    const float forceYOffset = collisionAttributes->ForceYOffset();
    const rw::math::vpu::Vector3 displacement = hookToHips - groundNormal * rw::math::vpu::Dot(hookToHips, groundNormal);
    const float displacementLength = rw::math::vpu::Magnitude(displacement);

#line 255
    if (displacementLength < 0.000015258789f)
    {
        return false;
    }

#line 271
    const rw::math::vpu::Vector3 displacementDir = displacement * (1.0f / displacementLength);
    const float targetDisplacementVel = TheGlobalAttributeCollection::Get().physics_collision_default->TargetDisplacementVel();
    const float forceScalar = TheGlobalAttributeCollection::Get().physics_collision_default->CollisionForceScalar();
    const float displacementVel = rw::math::vpu::Dot(surfaceVelocity, displacementDir);
    const rw::math::vpu::Vector3 newVel = displacementDir * targetDisplacementVel + (surfaceVelocity - displacementDir * displacementVel);
    if (newVel_outArg != NULL)
    {
#line 273
        *newVel_outArg = newVel;
    }

#line 276
    rw::math::vpu::Vector3 deltaVel = (newVel - surfaceVelocity) * forceScalar;
#line 278
    if (displacementVel > targetDisplacementVel)
    {
#line 280
        deltaVel = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    }

#line 288
    bool applyForce = true;
    rw::math::vpu::Vector3 force = deltaVel * mProcessedPhysIn->mSkateboardMass / rw::math::vpu::VecFloat(mProcessedPhysIn->mTimeDelta);
    const float deltaVelLength = rw::math::vpu::Magnitude(deltaVel);
#line 289
    if (deltaVelLength < 0.01f)
    {
#line 292
        force = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
        applyForce = false;
    }
    else
    {
#line 296
        const float scale = deltaVelLength > maxVelDelta ? maxVelDelta / deltaVelLength : 1.0f;
#line 297
        force *= scale;
    }

#line 309
    skateboardForce_outArg->mWorldSpaceForce = force;
    skateboardForce_outArg->mLocalSpacePos = rw::math::vpu::Vector3(0.0f, forceYOffset, 0.0f);
    *torque_outArg = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);

    const Math::Angle angle(Math::AngleBetweenVectors(mProcessedPhysIn->mZAxisVelocityDir, displacementDir, mProcessedPhysIn->mUpVector));
#line 311
    const float angleRadians = angle.Radians();
#line 314
    const float torque = TheGlobalAttributeCollection::Get().physics_collision_default->CollisionTorqueVsAngle().Evaluate(rw::math::fpu::Abs(angleRadians) * TOOLKIT_ONE_OVER_PI);

#line 318
    *torque_outArg = mProcessedPhysIn->mUpVector * (angleRadians >= 0.0f ? torque : -torque);
    return applyForce;
}

/**
  \brief The steering tilt: the turn input (full lock while hard turning, damped when dampedTurn is
         given) scaled by the speed and input graphs, the hard turn increase, the push scalar, the
         truck tightness, a manual and the flipped controls.
  \param pushScalar  In: the push scalar of the last update; out: this update's (may be NULL).
  \param dampedTurn  In: the damped turn of the last update; out: this update's (may be NULL).
  \return            The steering tilt.
*/
// 0x82D77478
#line 323
float Skateboard::Toolkit_CalcSteeringTilt(float *pushScalar, float *dampedTurn)
{
#line 330
    const Attrib::Gen::physics_steering *steeringAttributes = TheGlobalAttributeCollection::Get().physics_steering_default;
    float turn = mProcessedPhysIn->mTurn;
#line 332
    const float hardTurnScalar = rw::math::fpu::Abs(mProcessedPhysIn->mHardTurn) * steeringAttributes->HardTurnIncrease() + 1.0f;
    if (mProcessedPhysIn->mHardTurn != 0.0f)
    {
        turn = turn >= 0.0f ? 1.0f : -1.0f;
    }

#line 337
    if (dampedTurn != NULL)
    {
#line 339
        turn = (1.0f - steeringAttributes->Damping()) * *dampedTurn + steeringAttributes->Damping() * turn;
        *dampedTurn = turn;
    }

#line 346
    const float absTurn = turn >= 0.0f ? turn : -turn;
#line 353
    const float speedScalar = TheGlobalAttributeCollection::Get().physics_steering_default->SteeringVsSpeed().Evaluate(rw::math::fpu::Clamp(mProcessedPhysIn->mAbsBodySpeed / TheGlobalAttributeCollection::Get().physics_steering_default->SteeringVsSpeedMaxSpeed(), 0.0f, 1.0f));
#line 357
    const float inputScalar = TheGlobalAttributeCollection::Get().physics_steering_default->SteeringVsInput().Evaluate(absTurn);

#line 361
    float newPushScalar = 1.0f;
    if (pushScalar != NULL)
    {
#line 364
        const Attrib::Gen::physics_steering *pushAttributes = TheGlobalAttributeCollection::Get().physics_steering_default;
#line 370
        if (mProcessedPhysIn->mIsGenerallyPushing)
        {
            newPushScalar = *pushScalar - pushAttributes->PushScalarDecriment();
        }
        else
        {
            newPushScalar = *pushScalar + pushAttributes->PushScalarIncriment();
        }

#line 374
        if (newPushScalar > 1.0f)
        {
            newPushScalar = 1.0f;
        }
        else if (newPushScalar < pushAttributes->PushScalarMin())
        {
            newPushScalar = pushAttributes->PushScalarMin();
        }

#line 376
        *pushScalar = newPushScalar;
    }

#line 381
    const GlobalAttributeCollection &attributes = TheGlobalAttributeCollection::Get();
    const float truckTightness = mProcessedPhysIn->mTruckTightness;
#line 386
    float manualScalar = 1.0f;
    if (mProcessedPhysIn->mBalance != 0.0f)
    {
#line 388
        manualScalar = attributes.physics_manual_default->Tilt_TiltScalar();
    }

#line 399
    const float tightTrucksScalar = attributes.physics_steering_default->SteeringScalar_TightTrucks() * truckTightness + 1.0f - truckTightness;
#line 403
    return mProcessedPhysIn->mFlippedControlsScalar * attributes.physics_steering_default->GeneralScalar() * manualScalar * tightTrucksScalar * newPushScalar * inputScalar * speedScalar * hardTurnScalar * turn;
}

/**
  \brief The power slide force: against the surface side velocity, from the surface's speed graph,
         scaled by the wheel hardness (between SoftestWheelPowerslideFactor and 1), applied above or
         below the deck by PowerSlideForceYOffset (below while it pulls against the velocity).
*/
// 0x82D777A8
#line 408
Skateboard::SkateboardForce Skateboard::ToolKit_CalcPowerSlideForce()
{
#line 412
    SkateboardForce powerSlideForce;
#line 413
    const rw::math::vpu::Vector3 sideVelocity = ToolkitHelper_CalcSurfaceSideVelocity();
#line 427
    const float forceYOffset = TheGlobalAttributeCollection::Get().physics_slide_default->PowerSlideForceYOffset();
    const float speedToForce = mProcessedPhysIn->mSurfacePhysicsCollection->Powerslide_SpeedToForce().Evaluate(mProcessedPhysIn->mAbsBodySpeed);
#line 431
    const float wheelHardness = speedToForce <= 0.0f ? 1.0f : mProcessedPhysIn->mWheelHardness;
#line 432
    const float softestWheelFactor = TheGlobalAttributeCollection::Get().physicswheels_default->SoftestWheelPowerslideFactor();
    XCORE_ASSERT(!(softestWheelFactor < 0.f || softestWheelFactor > 1.f));

#line 436
    const float hardnessScalar = (1.0f - softestWheelFactor) * wheelHardness + softestWheelFactor;
#line 442
    powerSlideForce.mWorldSpaceForce = sideVelocity * (hardnessScalar * speedToForce);
    powerSlideForce.mLocalSpacePos = rw::math::vpu::Vector3(0.0f, static_cast<float>(rw::math::vpu::Dot(powerSlideForce.mWorldSpaceForce, mProcessedPhysIn->mVelocity)) >= 0.0f ? forceYOffset : -forceYOffset, 0.0f);
    return powerSlideForce;
}

/**
  \brief The side friction against the surface side velocity: from the ground slope (SlideVsNormal),
         the surface speed (SlideVsSpeed), the time sliding (SideFrictionFactor over the surface's
         StraightenOut_ForceTime), the surface's SideFriction_Scalar and the wheel hardness.
  \param time  The time sliding.
*/
// 0x82D77A48
#line 448
Skateboard::SkateboardForce Skateboard::ToolKit_CalcSlideFriction(float time)
{
#line 452
    const rw::math::vpu::Vector3 sideVelocity = ToolkitHelper_CalcSurfaceSideVelocity();
    const rw::math::vpu::VecFloat slopeAngle = rw::math::vpu::ACos(rw::math::vpu::Clamp(mProcessedPhysIn->mGroundNormal.GetY(), rw::math::vpu::VecFloat(-1.0f), rw::math::vpu::VecFloat(1.0f)));

#line 456
    const float slideVsNormal = TheGlobalAttributeCollection::Get().physics_friction_default->SlideVsNormal().Evaluate(rw::math::fpu::Clamp(static_cast<float>(slopeAngle) * TOOLKIT_TWO_OVER_PI, 0.0f, 1.0f));
#line 457
    const float slideVsSpeed = TheGlobalAttributeCollection::Get().physics_friction_default->SlideVsSpeed().Evaluate(mProcessedPhysIn->mSurfaceSpeed * 0.1f);
    const float frictionScalar = rw::math::fpu::Max(1.0f - slideVsNormal, 1.0f - slideVsSpeed);

#line 463
    const float forceTime = mProcessedPhysIn->mSurfacePhysicsCollection->StraightenOut_ForceTime();
    const float sideFriction = TheGlobalAttributeCollection::Get().physics_heading_default->SideFrictionFactor().Evaluate(rw::math::fpu::Min(rw::math::fpu::Max(time, 0.0f), forceTime) / forceTime);

#line 467
    const float wheelHardness = mProcessedPhysIn->mWheelHardness;
    const float softestWheelFactor = TheGlobalAttributeCollection::Get().physicswheels_default->SoftestWheelSideFrictionScalar();
    XCORE_ASSERT(!(softestWheelFactor < 0.f));

#line 471
    const float hardnessScalar = (1.0f - softestWheelFactor) * wheelHardness + softestWheelFactor;
#line 473
    SkateboardForce frictionForce;
#line 476
    frictionForce.mLocalSpacePos = rw::math::vpu::GetVector3_Zero();
    frictionForce.mWorldSpaceForce = sideVelocity * -(mProcessedPhysIn->mSurfacePhysicsCollection->SideFriction_Scalar() * hardnessScalar * sideFriction * frictionScalar);
    return frictionForce;
}

/**
  \brief The torque about the ground normal that turns the board's z axis into its velocity
         (StraightenOutForce over the wheel-hardness scaled StraightenOut_ForceTime, times the
         surface's StraightenOut_Scalar); less of it while steering against it.
  \param time  The time since the straightening started.
*/
// 0x82D77DE0
#line 482
rw::math::vpu::Vector3 Skateboard::ToolKit_CalcStraightenOutTorque(float time)
{
#line 488
    const float wheelHardness = mProcessedPhysIn->mWheelHardness;
    const float softestWheelFactor = TheGlobalAttributeCollection::Get().physicswheels_default->SoftestWheelStraightenOutTimeScalar();
    XCORE_ASSERT(!(softestWheelFactor < 0.f || softestWheelFactor > 1.f));

#line 490
    const float forceTime = ((1.0f - softestWheelFactor) * wheelHardness + softestWheelFactor) * mProcessedPhysIn->mSurfacePhysicsCollection->StraightenOut_ForceTime();
#line 496
    const float straightenOut = TheGlobalAttributeCollection::Get().physics_heading_default->StraightenOutForce().Evaluate(rw::math::fpu::Min(rw::math::fpu::Max(time, 0.0f), forceTime) / forceTime);

#line 499
    const rw::math::vpu::Vector3 velocity = mProcessedPhysIn->mVelocity;
#line 501
    const rw::math::vpu::Vector3 bodyZAxis = mProcessedPhysIn->mBodyZAxis;
    const float straightenForce = mProcessedPhysIn->mSurfacePhysicsCollection->StraightenOut_Scalar() * straightenOut;
#line 502
    const rw::math::vpu::Vector3 closestZ = static_cast<float>(rw::math::vpu::Dot(bodyZAxis, velocity)) >= 0.0f ? bodyZAxis : -bodyZAxis;

#line 508
    const rw::math::vpu::Vector3 groundNormal = mProcessedPhysIn->mGroundNormal;
#line 510
    const float turnAmount = rw::math::vpu::Dot(rw::math::vpu::Cross(closestZ, velocity), groundNormal);
    rw::math::vpu::Vector3 torque = groundNormal * (turnAmount * straightenForce);
    if (mProcessedPhysIn->mTurn * turnAmount < 0.0f)
    {
        // Steering against the straightening: less of it the harder the turn.
#line 514
        const float maxTurnInput = TheGlobalAttributeCollection::Get().physics_heading_default->StraightenMaxTurnInput();
#line 518
        torque *= 1.0f - rw::math::fpu::Min(rw::math::fpu::Max(rw::math::fpu::Abs(mProcessedPhysIn->mTurn), 0.0f), maxTurnInput) / maxTurnInput;
    }

#line 520
    return torque;
}

/**
  \brief The heading torque about the ground normal. In a spinning manual: the manual spin speed
         (blended, SpinVsSpeed) times the spin input. Otherwise the turn input torque (scaled by the
         heading adjust factor and the counter-spin graph) combined with an automatic torque that
         turns the board down the slope (the stronger one of the two when they agree).
*/
// 0x82D78100
#line 525
rw::math::vpu::Vector3 Skateboard::ToolKit_CalcHeadingTorque()
{
#line 530
    const float balance = mProcessedPhysIn->mBalance;
    if (balance != 0.0f && mProcessedPhysIn->mSpin != 0.0f)
    {
#line 532
        const Attrib::Gen::physics_manual *manualAttributes = TheGlobalAttributeCollection::Get().physics_manual_default;
#line 537
        float spin = mProcessedPhysIn->mSpin;
        if ((mProcessedPhysIn->mIsBackWheelInContact && balance < 0.0f) || (mProcessedPhysIn->mIsFrontWheelInContact && balance > 0.0f))
        {
            // The wheels that should be lifted are on the ground.
#line 539
            spin = mProcessedPhysIn->mSpin * manualAttributes->SpinNoLiftScalar();
        }

#line 547
        const float blendSpeed = manualAttributes->ManualSpinBlendSpeed();
        const float spinSpeed = manualAttributes->SpinVsSpeed().Evaluate(mProcessedPhysIn->mDeckSpeed);

#line 554
        mManualSpinAngle = (1.0f - blendSpeed) * mManualSpinAngle + static_cast<float>(rw::math::vpu::VecFloat(spinSpeed) * TOOLKIT_DEG_TO_RAD) * blendSpeed;
        return mProcessedPhysIn->mGroundNormal * (mProcessedPhysIn->mTimeDelta * mManualSpinAngle * spin);
    }

#line 562
    mManualSpinAngle = 0.0f;
    rw::math::vpu::Vector3 vecGrav(0.0f, -1.0f, 0.0f);
    const rw::math::vpu::Matrix44Affine mtx = rw::math::vpu::Inverse(mReckoning->GetGroundTransform());

#line 566
    vecGrav = rw::math::vpu::TransformVector(vecGrav, mtx);
    float slope = rw::math::vpu::ACos(rw::math::vpu::VecFloat(rw::math::fpu::Clamp(static_cast<float>(mtx.GetY().GetY()), -1.0f, 1.0f))) * TOOLKIT_TWO_OVER_PI;
    XCORE_ASSERT(slope >= 0.0f);

#line 571
    if (slope > 1.2f)
    {
#line 573
        slope = 0.0f;
    }

    // Down the slope, on the ground plane.
#line 581
    vecGrav.mV.y = 0.0f;
    vecGrav = Math::NormalizeSafe(vecGrav);
#line 585
    vecGrav *= TheGlobalAttributeCollection::Get().physics_heading_default->HeadingAdjustVsSlope().Evaluate(slope);

#line 591
    const Attrib::Gen::physics_heading *headingAttributes = TheGlobalAttributeCollection::Get().physics_heading_default;
    rw::math::vpu::Vector3 localVelocity = rw::math::vpu::TransformVector(mProcessedPhysIn->mZAxisVelocity, mtx);
    localVelocity.mV.y = 0.0f;
    const rw::math::vpu::Vector3 cp = rw::math::vpu::Cross(localVelocity, vecGrav);

#line 595
    const float maxSpeed = headingAttributes->HeadingAdjustMaxSpeed();
    const float speedScalar = headingAttributes->HeadingAdjustVsSpeed().Evaluate(rw::math::fpu::Min(rw::math::fpu::Max(rw::math::fpu::Abs(mProcessedPhysIn->mZSpeed), 0.0f), maxSpeed) / maxSpeed);
#line 602
    const float autoTorque = headingAttributes->HeadingAdjustFactor() * speedScalar * cp.GetY();
    const float turnScalar = mProcessedPhysIn->mRawTurn;

#line 605
    const Attrib::Gen::physics_heading *turnAttributes = TheGlobalAttributeCollection::Get().physics_heading_default;
#line 608
    const float generalTurnScalar = turnAttributes->TurnTorqueScalar();
    const float angularVelocity = rw::math::fpu::Max(static_cast<float>(rw::math::vpu::Dot(mProcessedPhysIn->mDeckAngularVelocity, mProcessedPhysIn->mGroundNormal) * -turnScalar), 0.0f);
    const float angularVelScalar = turnAttributes->TurnTorqueVsNegAngVel().Evaluate(angularVelocity);

#line 612
    const float turnTorque = mProcessedPhysIn->mHeadingAdjustFactor * angularVelScalar * generalTurnScalar * turnScalar;
    float finalTorque;
#line 616
    if (turnTorque * autoTorque >= 0.0f)
    {
        // Both turn the same way: the stronger one.
#line 625
        finalTorque = rw::math::fpu::Abs(turnTorque) <= rw::math::fpu::Abs(autoTorque) ? autoTorque : turnTorque;
    }
    else
    {
#line 619
        finalTorque = turnTorque;
    }

#line 630
    const rw::math::vpu::Vector3 torque = mProcessedPhysIn->mGroundNormal * finalTorque;
    if (kDrawVertTurning)
    {
#line 632
        TheDebugOverlay::Get().DrawText2D(360, 390, xcore::tRGBA::kRed, true, "turnScalar       = %f", turnScalar);
        TheDebugOverlay::Get().DrawText2D(360, 420, xcore::tRGBA::kRed, true, "generalTurnScalar= %f", generalTurnScalar);
        TheDebugOverlay::Get().DrawText2D(360, 430, xcore::tRGBA::kRed, true, "turnTorque       = %f", turnTorque);
        TheDebugOverlay::Get().DrawText2D(360, 440, xcore::tRGBA::kRed, true, "autoTorque       = %f", autoTorque);
        TheDebugOverlay::Get().DrawText2D(360, 450, xcore::tRGBA::kRed, true, "finalTorque      = %f", finalTorque);
        TheDebugOverlay::Get().DrawText2D(360, 460, xcore::tRGBA::kRed, true, "mHeadingAdjustFactor  = %f", mProcessedPhysIn->mHeadingAdjustFactor);
        TheDebugOverlay::Get().DrawText2D(360, 472, xcore::tRGBA::kRed, true, "angularVelocity = %f", angularVelocity);
        TheDebugOverlay::Get().DrawText2D(360, 484, xcore::tRGBA::kRed, true, "angularVelScalar = %f", angularVelScalar);
    }

#line 642
    return torque;
}

/// The surface velocity (the velocity less its part along the ground normal) along the deck's x axis.
// 0x82D72080
#line 677
rw::math::vpu::Vector3 Skateboard::ToolkitHelper_CalcSurfaceSideVelocity()
{
#line 679
    const rw::math::vpu::Vector3 groundNormal = mProcessedPhysIn->mGroundNormal;
    const rw::math::vpu::Vector3 surfaceVelocity = mProcessedPhysIn->mVelocity - groundNormal * rw::math::vpu::Dot(mProcessedPhysIn->mVelocity, groundNormal);
#line 681
    const rw::math::vpu::Vector3 deckX = mProcessedPhysIn->mDeckTransform.GetX();
#line 687
    return deckX * rw::math::vpu::Dot(surfaceVelocity, deckX);
}

/**
  \brief A foot's force down the up vector, at a point along the deck: the landing force (fading from
         MaxLandingForce over LandingForceTime, only in a manual right at landing), a speed scaled
         MinForce, and the centre of mass moving towards the deck (at most 100).
  \param timeSinceLanding     The time since landing.
  \param forwardDisplacement  Where along the deck's z axis the force acts.
  \param comScalar            Scales the centre of mass part.
  \param generalScalar        Scales the whole force.
*/
// 0x82D78BA0
#line 694
Skateboard::SkateboardForce Skateboard::ToolkitHelper_CalcFootForce(float timeSinceLanding, float forwardDisplacement, float comScalar, float generalScalar)
{
#line 702
    const Attrib::Gen::physics_feet *feetAttributes = TheGlobalAttributeCollection::Get().physics_feet_default;
    const float landingFraction = rw::math::fpu::Clamp(timeSinceLanding / feetAttributes->LandingForceTime(), 0.0f, 1.0f);
    const float manualFlag = mProcessedPhysIn->mBalance == 0.0f ? 0.0f : 1.0f;
#line 703
    const float landingScalar = timeSinceLanding == 0.0f ? manualFlag : 1.0f;

#line 741
    SkateboardForce footForce;
#line 742
    footForce.mLocalSpacePos = rw::math::vpu::Vector3(0.0f, 0.0f, forwardDisplacement);
    const float comForce = rw::math::fpu::Min(rw::math::fpu::Max(static_cast<float>(rw::math::vpu::Dot(mReckoning->GetUpVector(), mProcessedPhysIn->mComToDeckDelta)) * comScalar, 0.0f), 100.0f);
    const float landingForce = (1.0f - landingFraction) * feetAttributes->MaxLandingForce() * landingScalar;
    const float speedForce = feetAttributes->MinForce() * (mProcessedPhysIn->mSurfaceSpeed * 0.125f) * landingFraction;
    footForce.mWorldSpaceForce = mReckoning->GetUpVector() * -((landingForce + speedForce + comForce) * generalScalar);
    return footForce;
}

/**
  \brief The front foot's force (FootForceOffset ahead): full without a manual, doubled in a nose
         manual, none in a tail manual; no centre of mass part while the front wheels touch.
  \param timeSinceLanding  The time since landing.
  \param comScalar         Scales the centre of mass part.
*/
// 0x82D78E08
#line 749
Skateboard::SkateboardForce Skateboard::Toolkit_CalcFrontFootForce(float timeSinceLanding, float comScalar)
{
#line 752
    const float balance = mProcessedPhysIn->mBalance;
    float generalScalar = 0.0f;
    const float frontComScalar = mProcessedPhysIn->mIsFrontWheelInContact ? 0.0f : 1.0f;
#line 755
    if (balance <= 0.0f)
    {
        generalScalar = balance >= 0.0f ? 1.0f : 2.0f;
    }

#line 757
    return ToolkitHelper_CalcFootForce(timeSinceLanding, TheGlobalAttributeCollection::Get().physics_feet_default->FootForceOffset(), frontComScalar * comScalar, generalScalar);
}

/**
  \brief The rear foot's force (FootForceOffset behind): full without a manual, doubled in a tail
         manual, none in a nose manual; no centre of mass part while the back wheels touch.
  \param timeSinceLanding  The time since landing.
  \param comScalar         Scales the centre of mass part.
*/
// 0x82D78F18
#line 764
Skateboard::SkateboardForce Skateboard::Toolkit_CalcRearFootForce(float timeSinceLanding, float comScalar)
{
#line 767
    const float balance = mProcessedPhysIn->mBalance;
    float scale = 1.0f;
    const float rearComScalar = mProcessedPhysIn->mIsBackWheelInContact ? 0.0f : 1.0f;
#line 769
    if (balance > 0.0f)
    {
        scale = 2.0f;
    }

#line 772
    const float generalScalar = balance >= 0.0f ? scale : 0.0f;
    return ToolkitHelper_CalcFootForce(timeSinceLanding, -TheGlobalAttributeCollection::Get().physics_feet_default->FootForceOffset(), rearComScalar * comScalar, generalScalar);
}

/**
  \brief The pump force: the pump acceleration times the board mass over the time step, along the
         body z velocity direction (none while pumping is disabled).
*/
// 0x82D79028
#line 779
Skateboard::SkateboardForce Skateboard::Toolkit_CalcPumpForce()
{
#line 785
    float pumpForce = mPumping->GetPumpAcceleration() * mProcessedPhysIn->mSkateboardMass / mProcessedPhysIn->mTimeDelta;
    if (!TheGlobalAttributeCollection::Get().physics_pumping_default->EnablePumping())
    {
#line 786
        pumpForce = 0.0f;
    }

#line 789
    SkateboardForce pumpingForce;
#line 793
    pumpingForce.mLocalSpacePos = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    pumpingForce.mWorldSpaceForce = Math::NormalizeSafe(mProcessedPhysIn->mZAxisVelocity) * pumpForce;
    return pumpingForce;
}

/**
  \brief The processed velocity, scaled down so it is no faster than vel (when it is faster than 1).
  \param vel  The velocity whose speed limits the result.
*/
// 0x82D720C8
#line 893
rw::math::vpu::Vector3 Skateboard::Toolkit_ClampJumpVelocity(const rw::math::vpu::Vector3 &vel)
{
#line 900
    const rw::math::vpu::Vector3 velocity = mProcessedPhysIn->mVelocity;
    const float speed = rw::math::fpu::Max(static_cast<float>(rw::math::vpu::Magnitude(velocity)), 1.0f);
    const float maxSpeed = rw::math::vpu::Magnitude(vel);
    float scale = 1.0f;
#line 901
    if (speed > maxSpeed)
    {
        scale = maxSpeed / speed;
    }

#line 904
    return velocity * scale;
}

/**
  \brief The jump off the ground when a jump starts: the planar velocity (held to the prepared jump
         velocity's speed when the two differ, scaled by their angle), the vertical speed that
         reaches the jump height (between the minimum and maximum heights for the speed and the
         jump strength, less the current centre of mass height), a bonus for steep jump normals and
         the jump adjust input across and along the body. Stores the change as mJumpDV.
  \return  The jump (mDoJump false when no jump starts).
*/
// 0x82D791B8
#line 911
SkateboardJumpInfo Skateboard::Toolkit_CalcGroundJump()
{
#line 919
    SkateboardJumpInfo jumpInfo;
    if (mProcessedPhysIn->mStartJump)
    {
#line 921
        const rw::math::vpu::Vector3 jumpNormal = mProcessedPhysIn->mJumpNormal;
#line 922
        const float yScalar = TheGlobalAttributeCollection::Get().physics_jump_default->JumpYScalarVsGroundNormalY().Evaluate(jumpNormal.GetY());

#line 938
        const rw::math::vpu::Vector3 prepareJumpVel = mProcessedPhysIn->mPrepareJumpVel;
        const rw::math::vpu::Vector3 velocity = mProcessedPhysIn->mVelocity;
        rw::math::vpu::Vector3 planarVel = prepareJumpVel - jumpNormal * rw::math::vpu::Dot(prepareJumpVel, jumpNormal);
        const rw::math::vpu::Vector3 planarVelRaw = velocity - jumpNormal * rw::math::vpu::Dot(velocity, jumpNormal);
        if (rw::math::vpu::MagnitudeSquared(planarVelRaw - planarVel) > 7.0f)
        {
            // The velocity changed since the jump was prepared: keep the prepared speed, less of it
            // the more the direction turned.
#line 943
            const rw::math::vpu::Vector3 v1 = Math::NormalizeSafe(planarVelRaw);
#line 944
            const rw::math::vpu::Vector3 v2 = Math::NormalizeSafe(planarVel);
#line 947
            const rw::math::vpu::VecFloat angle = rw::math::vpu::ACos(rw::math::vpu::Clamp(rw::math::vpu::Dot(v1, v2), rw::math::vpu::VecFloat(0.0f), rw::math::vpu::VecFloat(1.0f))) / rw::math::vpu::VecFloat(rw::math::fpu::PI);
#line 949
            const float clampValue = TheGlobalAttributeCollection::Get().physics_jump_default->JumpSpeedScalarVsAngle().Evaluate(angle);
#line 953
            planarVel = PhysicsUtility::ClampVectorWithinMaxLength(planarVelRaw, rw::math::vpu::Magnitude(planarVel) * clampValue);

#line 958
            if (kDrawJump)
            {
#line 961
                TheDebugOverlay::Get().DrawText2D(600, 420, xcore::tRGBA::kRed, true, "angle %f, clampValue %f", static_cast<float>(angle), clampValue);
                PhysicsUtility::DebugDrawVector("jump vel before", planarVelRaw, 400, 460, 1);
                PhysicsUtility::DebugDrawVector("jump vel after ", planarVel, 400, 510, 1);
            }
        }

#line 970
        const Attrib::Gen::physics_jump *jumpAttributes = TheGlobalAttributeCollection::Get().physics_jump_default;
#line 972
        const float speedFraction = rw::math::fpu::Clamp(mProcessedPhysIn->mSurfaceSpeed / jumpAttributes->SpeedResponseMaxSpeed(), 0.0f, 1.0f);
        const float minHeightScalar = jumpAttributes->MinHeightVsSpeed().Evaluate(speedFraction);
#line 973
        const float maxHeightScalar = TheGlobalAttributeCollection::Get().physics_jump_default->MaxHeightVsSpeed().Evaluate(speedFraction);

#line 995
        const Attrib::Gen::physics_jump *heightAttributes = TheGlobalAttributeCollection::Get().physics_jump_default;
#line 1006
        const float jumpStrength = mProcessedPhysIn->mJumpStrength;
        const float minHeight = (heightAttributes->MinHeight() - heightAttributes->AbsoluteMinHeight()) * minHeightScalar + heightAttributes->AbsoluteMinHeight();
        const float maxHeight = (heightAttributes->MaxHeight() - heightAttributes->AbsoluteMinHeight()) * maxHeightScalar + heightAttributes->AbsoluteMinHeight();
        const float comHeight = rw::math::vpu::Dot(mProcessedPhysIn->mCentreOfMass - mProcessedPhysIn->mGroundPos, mReckoning->GetUpVector());
        const float jumpHeight = (1.0f - jumpStrength) * minHeight + jumpStrength * maxHeight - comHeight;
        // v^2 = -2 g h
        const rw::math::vpu::VecFloat verticalSpeed = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(mProcessedPhysIn->mGravity * rw::math::fpu::Max(jumpHeight, 0.0f) * -2.0f));

        float verticalScalar = 1.0f;
        if (heightAttributes->VerticalEnable())
        {
            // Less vertical speed the steeper the jump normal.
#line 1010
            const float normalAngle = rw::math::vpu::ACos(rw::math::vpu::Clamp(jumpNormal.GetY(), rw::math::vpu::VecFloat(-1.0f), rw::math::vpu::VecFloat(1.0f))) * TOOLKIT_TWO_OVER_PI;
            verticalScalar = heightAttributes->VerticalResponse().Evaluate(rw::math::fpu::Clamp(normalAngle, 0.0f, 1.0f));
        }

#line 1032
        jumpInfo.mDoJump = true;
        jumpInfo.mNewVelocity = planarVel + jumpNormal * (verticalSpeed * rw::math::fpu::Max(verticalScalar, TheGlobalAttributeCollection::Get().physics_jump_default->MinScalar()));

        // A bonus up for a jump off a steep normal.
#line 1036
        const float yBonusScalar = yScalar - 1.0f;
#line 1040
        const Attrib::Gen::physics_jump *bonusAttributes = TheGlobalAttributeCollection::Get().physics_jump_default;
#line 1061
        const float yBonus = rw::math::fpu::Clamp(static_cast<float>(jumpInfo.mNewVelocity.GetY() * yBonusScalar), 0.0f, bonusAttributes->JumpYBonusMax());
        jumpInfo.mNewVelocity.mV.y = static_cast<float>(jumpInfo.mNewVelocity.GetY() + rw::math::vpu::VecFloat(yBonus));

        // The jump adjust input, across (x) and along (z) the body.
        const float verticalVel = rw::math::vpu::Dot(jumpInfo.mNewVelocity, jumpNormal);
        const rw::math::vpu::Vector3 xDirection = Math::NormalizeSafe(rw::math::vpu::Cross(rw::math::vpu::GetVector3_YAxis(), mProcessedPhysIn->mBodyZAxis));
#line 1064
        const rw::math::vpu::Vector3 zDirection = rw::math::vpu::Cross(xDirection, rw::math::vpu::GetVector3_YAxis());
#line 1070
        const rw::math::vpu::Vector3 jumpAdjust = zDirection * (mProcessedPhysIn->mJumpAdjustZ * TheGlobalAttributeCollection::Get().physics_jump_default->JumpAdjustZFactor() * verticalVel) + xDirection * -(mProcessedPhysIn->mJumpAdjustX * TheGlobalAttributeCollection::Get().physics_jump_default->JumpAdjustXFactor() * verticalVel);
        jumpInfo.mNewVelocity += jumpAdjust;

#line 1072
        if (TheGlobalAttributeCollection::Get().physics_trajectory_default->ShowTrajectories())
        {
#line 1074
            XCORE_PRINT("Physics", "Jump Adjust(%f, %f)=%f, %f, %f\n", mProcessedPhysIn->mJumpAdjustX, mProcessedPhysIn->mJumpAdjustZ, static_cast<float>(jumpAdjust.GetX()), static_cast<float>(jumpAdjust.GetY()), static_cast<float>(jumpAdjust.GetZ()));
        }

#line 1079
        mJumpDV = jumpInfo.mNewVelocity - mProcessedPhysIn->mVelocity;

#line 1081
        if (kDrawJump)
        {
#line 1083
            TheDebugOverlay::Get().DrawArrow(mProcessedPhysIn->mGroundPos, mProcessedPhysIn->mGroundPos + mProcessedPhysIn->mJumpNormal, xcore::tRGBA::kWhite, xcore::tRGBA::kBlue, 60);
        }
    }
    else
    {
#line 1092
        jumpInfo.mDoJump = false;
    }

    return jumpInfo;
}

/**
  \brief The wall ride: on a steep wall (ground normal y below WallRideMaxWallY) gravity is countered
         by WallRideAntiGravityVsTime; once riding, a line test from the deck down the wall decides
         an automatic jump off it (near the floor below it, or after WallRideMaxTime) with the
         velocity along the wall plus WallRideAutoJumpForce out of it.
  \param groundTime       The time on the wall.
  \param wallRideTime     The time wall riding.
  \param skateboardForce  Out: the anti-gravity force.
  \param jumpInfo         Out: the automatic jump.
  \return                 Whether the board is on a wall.
*/
// 0x82D79E88
#line 1097
bool Skateboard::Toolkit_CalcWallRideForce(float groundTime, float wallRideTime, Skateboard::SkateboardForce &skateboardForce, SkateboardJumpInfo &jumpInfo)
{
#line 1103
    bool onWall = false;
#line 1114
    const Attrib::Gen::physics_feet *feetAttributes = TheGlobalAttributeCollection::Get().physics_feet_default;
    rw::math::vpu::Vector3 result(0.0f, 0.0f, 0.0f);
    const rw::math::vpu::Vector3 forcePos(0.0f, 0.0f, 0.0f);
    const float maxWallY = feetAttributes->WallRideMaxWallY();
    const float maxDotFloorWall = feetAttributes->WallRideMaxDotFloorWall();
    jumpInfo.mCentreOfMassHeight = 0.0f;
    jumpInfo.mDoJump = false;
    const rw::math::vpu::Vector3 groundNormal = mProcessedPhysIn->mGroundNormal;
    if (maxWallY > rw::math::vpu::Abs(groundNormal.GetY()))
    {
#line 1121
        onWall = true;
        const rw::math::vpu::Vector3 processedPhysInVelocity = mProcessedPhysIn->mVelocity;
#line 1122
        const float footForceTime = TheGlobalAttributeCollection::Get().physics_feet_default->WallRideFootForceTime();
        const float antiGravity = TheGlobalAttributeCollection::Get().physics_feet_default->WallRideAntiGravityVsTime().Evaluate(groundTime);
#line 1126
        result = rw::math::vpu::Vector3(0.0f, -(mProcessedPhysIn->mSkateboardMass * mProcessedPhysIn->mGravity * antiGravity), 0.0f);
        if (kDrawWallRide)
        {
#line 1128
            TheDebugOverlay::Get().DrawText2D(360, 378, xcore::tRGBA::kRed, true, "Wall Riding Time = %f, %f [%d]", groundTime, wallRideTime, mProcessedPhysIn->mNumWheelsInContact);
        }

#line 1132
        if ((groundTime > 0.01f && mProcessedPhysIn->mNumWheelsInContact > 0) || groundTime > footForceTime)
        {
            // Look down the wall from the deck.
#line 1139
            const rw::math::vpu::Vector3 startPos = mProcessedPhysIn->mDeckTransform.GetW() + groundNormal * TheGlobalAttributeCollection::Get().physics_trajectory_default->WallRideTestDist();
            const rw::math::vpu::Vector3 dirDownSlope = Math::NormalizeSafe(rw::math::vpu::Cross(rw::math::vpu::Cross(rw::math::vpu::GetVector3_YAxis(), groundNormal), groundNormal));
#line 1141
            const rw::math::vpu::Vector3 testDir = dirDownSlope * 4.0f;
            if (0.000015258789f > rw::math::vpu::MagnitudeSquared(testDir))
            {
#line 1143
                return false;
            }

#line 1150
            const rw::math::vpu::Vector3 endPos = startPos + testDir;
            Island &island = mOwnerEntity->GetPhysicsIsland();
#line 1154
            PhysicsUtility::CollTestResult collTestResult;
            PhysicsUtility::LineWorldCollisionTest(startPos, endPos, island, &collTestResult);
            if (kDrawWallRide)
            {
#line 1158
                TheDebugOverlay::Get().DrawText2D(360, 350, xcore::tRGBA::kRed, true, "collTestResult.mHit = %d", collTestResult.mHit);
            }

#line 1163
            if (collTestResult.mHit)
            {
#line 1165
                const float autoJumpHeight = TheGlobalAttributeCollection::Get().physics_feet_default->WallRideAutoJumpHeight();
#line 1170
                const float maxTime = TheGlobalAttributeCollection::Get().physics_feet_default->WallRideMaxTime();
#line 1175
                const float distToGround = rw::math::vpu::Abs(collTestResult.mPosition.GetY() - startPos.GetY()) + processedPhysInVelocity.GetY() * TheGlobalAttributeCollection::Get().physics_feet_default->WallRideVelTimeToConsider();
                const float dotWithFloor = rw::math::vpu::Dot(collTestResult.mNormal, groundNormal);
                if (kDrawWallRide)
                {
#line 1177
                    TheDebugOverlay::Get().DrawText2D(360, 340, xcore::tRGBA::kRed, true, "WR DistToGround = %f, dotWithFloor=%f", distToGround, dotWithFloor);
                }

#line 1181
                if (dotWithFloor < maxDotFloorWall && (distToGround < autoJumpHeight || wallRideTime > maxTime))
                {
#line 1195
                    jumpInfo.mDoJump = true;
                    rw::math::vpu::Vector3 newVel = processedPhysInVelocity - groundNormal * rw::math::vpu::Dot(groundNormal, processedPhysInVelocity);
                    if (0.0f > newVel.GetY())
                    {
#line 1197
                        newVel.SetY(newVel.GetY() * TheGlobalAttributeCollection::Get().physics_feet_default->WallRideAutoJumpYDownScalar());
                    }

#line 1200
                    newVel += groundNormal * TheGlobalAttributeCollection::Get().physics_feet_default->WallRideAutoJumpForce();
#line 1202
                    jumpInfo.mNewVelocity = newVel;
                    if (kDrawWallRide)
                    {
#line 1206
                        TheDebugOverlay::Get().DrawText2DPersistent(360, 390, xcore::tRGBA::kRed, true, 60, "Auto Exit NOW");
                    }
                }
            }
        }
    }

#line 1217
    skateboardForce = SkateboardForce(result, forcePos);
    return onWall;
}

/**
  \brief The torque that rights the deck when it rolls (about its z axis) or pitches (about its x
         axis) away from the up vector: AntiFlipTorqueX/Z of the angle (0 to 1 for 0 to 90 degrees),
         signed by the direction; the roll part only without a manual. None while manual braking.
*/
// 0x82D7A760
#line 1226
rw::math::vpu::Vector3 Skateboard::ToolKit_AntiFlipTorque()
{
#line 1231
    rw::math::vpu::Vector3 antiFlipTorque(0.0f, 0.0f, 0.0f);
    if (!mProcessedPhysIn->mIsManualBraking)
    {
#line 1233
        const float noManual = mProcessedPhysIn->mBalance == 0.0f ? 1.0f : 0.0f;
#line 1234
        const rw::math::vpu::Vector3 upVector = mProcessedPhysIn->mUpVector;
#line 1235
        const rw::math::vpu::Vector3 deckZ = mProcessedPhysIn->mDeckTransform.GetZ();
#line 1236
        const rw::math::vpu::Vector3 deckX = mProcessedPhysIn->mDeckTransform.GetX();
#line 1238
        const rw::math::vpu::Vector3 deckZAxisPerp = Math::NormalizeSafe(deckZ - upVector * rw::math::vpu::Dot(upVector, deckZ));
#line 1239
        const rw::math::vpu::Vector3 deckXAxisPerp = Math::NormalizeSafe(deckX - upVector * rw::math::vpu::Dot(upVector, deckX));

#line 1247
        const rw::math::vpu::VecFloat cosZDelta = rw::math::vpu::Clamp(rw::math::vpu::Dot(deckZ, deckZAxisPerp), rw::math::vpu::VecFloat(0.0f), rw::math::vpu::VecFloat(1.0f));
        const rw::math::vpu::VecFloat cosXDelta = rw::math::vpu::Clamp(rw::math::vpu::Dot(deckX, deckXAxisPerp), rw::math::vpu::VecFloat(0.0f), rw::math::vpu::VecFloat(1.0f));
#line 1250
        const float zSide = rw::math::vpu::Dot(deckX, rw::math::vpu::Cross(deckZ, deckZAxisPerp));
        const float xSide = rw::math::vpu::Dot(deckZ, rw::math::vpu::Cross(deckX, deckXAxisPerp));
        const float zAngle = rw::math::vpu::ACos(cosZDelta) * TOOLKIT_TWO_OVER_PI;
#line 1251
        const float xAngle = rw::math::vpu::ACos(cosXDelta) * TOOLKIT_TWO_OVER_PI;

#line 1256
        const float zSign = zSide >= 0.0f ? 1.0f : -1.0f;
        const float xSign = xSide >= 0.0f ? 1.0f : -1.0f;
        const float torqueX = TheGlobalAttributeCollection::Get().physics_feet_default->AntiFlipTorqueX().Evaluate(zAngle) * zSign * noManual;
#line 1259
        const float torqueZ = TheGlobalAttributeCollection::Get().physics_feet_default->AntiFlipTorqueZ().Evaluate(xAngle) * xSign;

#line 1264
        antiFlipTorque = deckX * torqueX + deckZ * torqueZ;
        if (kDrawAntiFlipTorque)
        {
#line 1266
            TheDebugOverlay::Get().DrawText2D(360, 390, xcore::tRGBA::kRed, true, "torq input [%f,%f]", zAngle, xAngle);
            TheDebugOverlay::Get().DrawText2D(360, 370, xcore::tRGBA::kRed, true, "torq res   [%f,%f]", torqueX, torqueZ);

#line 1271
            const rw::math::vpu::Vector3 deckPos = mProcessedPhysIn->mDeckTransform.GetW();
            TheDebugOverlay::Get().DrawLine3D(deckPos, deckPos + deckZ, 3, xcore::tRGBA::kPurple, 1);
            TheDebugOverlay::Get().DrawLine3D(deckPos, deckPos + deckX, 3, xcore::tRGBA::kPurple, 1);
            TheDebugOverlay::Get().DrawLine3D(deckPos, deckPos + deckZAxisPerp, 3, xcore::tRGBA::kRed, 1);
            TheDebugOverlay::Get().DrawLine3D(deckPos, deckPos + deckXAxisPerp, 3, xcore::tRGBA::kRed, 1);
        }
    }

#line 1279
    return antiFlipTorque;
}

} // namespace Physics
} // namespace Sk8

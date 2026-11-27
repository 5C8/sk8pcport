// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Skateboard mutators: forces, steering, deck volumes, the manual and speed models, transforms,
/// the board animation target and the post-physics corrections that pull the board onto an AI path.

#include "physicsskateboard.h"
#include "physicsskateboardbody.h"
#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/physics_ai.h"
#include "generated/attribsys/classes/physics_animation.h"
#include "generated/attribsys/classes/physics_friction.h"
#include "generated/attribsys/classes/physics_jump.h"
#include "generated/attribsys/classes/physics_manual.h"
#include "generated/attribsys/classes/physics_speed_conservation.h"
#include "generated/attribsys/classes/physics_steering.h"
#include "generated/attribsys/classes/physics_surfaces.h"
#include "physics/physicsutility.h"
#include "physics/privatephysdata.h"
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

#line 20
static cVarBoolRef kShowManualInfo("Physics_Manual", "kShowManualInfo", "Draw Manual Info", false, NULL);
static cVarBoolRef kSetAngularVel("Physics_Skateboard", "kSetAngularVel", "Set Angular Velocity", false, NULL);
static cVarBoolRef kbShowDebugInfo("Physics_AI_Debug", "kbShowDebugInfo", "Show AI Debug", false, NULL);

static cVarFloatRef kMaxAIPathFollowingVelocity("Physics_AI", "kMaxAIPathFollowingVelocity", "Max Speed NoGeom Following", 40.0, 0.0, 60.0, NULL);
static cVarFloatRef kMaxAIPathFollowingAcceleration("Physics_AI", "kMaxAIPathFollowingAcceleration", "Max Acc NoGeom Following", 5.0, 0.0, 60.0, NULL);

typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > TheGlobalAttributeCollection;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

/**
  \brief Collects a force for this update (ApplyForces applies the collected forces); forces beyond
         the 19 the list holds are dropped.
  \param forcetype        What the force is for.
  \param skateboardForce  The force and the deck-local point it acts on.
*/
// 0x82D8B520
#line 28
void Skateboard::AddSkateboardForce(eSkateboardForceType forcetype, const Skateboard::SkateboardForce &skateboardForce)
{
    if (mSkateBoardForcesAdded.size() < mSkateBoardForcesAdded.max_size())
    {
        mSkateBoardForcesAdded.push_back(AppliedSkateboardForce(forcetype, skateboardForce));
    }
}

/**
  \brief Applies a world space force to the deck's rigid body at a world space point.
  \param force     The force.
  \param worldPos  The point it acts on.
*/
// 0x82D81E48
#line 59
void Skateboard::ApplyWorldSpaceForceToDeck(const rw::math::vpu::Vector3 &force, const rw::math::vpu::Vector3 &worldPos)
{
    const rw::math::vpu::Vector3 offset = worldPos - mSkateboardBody->GetPosition(SkateboardBody::DECK).GetW();
    mDeckRigidBody->AddLocalForce(force, rw::physics::WORLD_SPACE, offset, rw::physics::WORLD_SPACE);
}

/**
  \brief Applies an angular impulse to the deck.
  \param ai  The angular impulse.
*/
// 0x82D82188
#line 66
void Skateboard::ApplyAngularImpulseToDeck(const rw::math::vpu::Vector3 &ai)
{
    mSkateboardBody->ApplyAngularImpulseToDeck(ai);
}

/**
  \brief Applies an angular displacement to the deck.
  \param ai  The angular displacement.
*/
// 0x82D88F58
#line 71
void Skateboard::ApplyAngularDisplacementToDeck(const rw::math::vpu::Vector3 &ai)
{
    mSkateboardBody->ApplyAngularDisplacementToDeck(ai);
}

/**
  \brief Sets the linear drag of every part of the board.
  \param linearDrag  The drag.
*/
// 0x82D6EE50
#line 78
void Skateboard::SetLinearDrag(const float linearDrag)
{
    mSkateboardBody->SetLinearDrag(linearDrag, -1);
}

/**
  \brief Sets the trucks' speed damping factor.
  \param damping  The damping factor.
*/
// 0x82D722A8
#line 86
void Skateboard::SetTruckDamping(const float damping)
{
    mSkateboardBody->SetTruckDamping(damping);
}

/**
  \brief Sets the steering tilt at once and forces both trucks to it.
  \param steeringTilt  The tilt.
*/
// 0x82D722B8
#line 93
void Skateboard::SetSteeringTilt(const float steeringTilt)
{
    mDeckTilt = steeringTilt;
    mSkateboardBody->SetForceTurnAngle(mDeckTilt);
}

/**
  \brief Blends the steering tilt towards a target (SteeringTiltBlending) and forces the trucks to it,
         with the wheel contacts of the board's front and back (swapped when the board is flipped).
  \param targetSteeringTilt  The target tilt.
*/
// 0x82D7AE88
#line 102
void Skateboard::UpdateSteeringTilt(const float targetSteeringTilt)
{
    const Attrib::Gen::physics_steering *steeringAttributes = TheGlobalAttributeCollection::Get().physics_steering_default;
    const ProcessedPhysIn *processedPhysIn = mProcessedPhysIn;
    mDeckTilt = (1.0f - steeringAttributes->SteeringTiltBlending()) * mDeckTilt + steeringAttributes->SteeringTiltBlending() * targetSteeringTilt;

    const bool skateboardFlipped = processedPhysIn->mSkateboardFlipped;
    const bool backWheelInContact = skateboardFlipped ? processedPhysIn->mIsBackWheelInContact : processedPhysIn->mIsFrontWheelInContact;
    const bool frontWheelInContact = skateboardFlipped ? processedPhysIn->mIsFrontWheelInContact : processedPhysIn->mIsBackWheelInContact;
    mSkateboardBody->SetForceTurnAngle(mDeckTilt, frontWheelInContact, backWheelInContact);
}

/**
  \brief Turns the collision of every deck part back on.
*/
// 0x82D7AF98
#line 130
void Skateboard::EnableDeckVolumes()
{
    mEnableDeckTimer = 0;
    for (SkateboardBody::DeckPart deckPart = SkateboardBody::DECK_NOSE; deckPart < SkateboardBody::DECK_NUM_PARTS; deckPart = static_cast<SkateboardBody::DeckPart>(deckPart + 1))
    {
        mSkateboardBody->DeckCollisionSetEnabled(true, deckPart);
    }
}

/**
  \brief Right after a jump turns off the collision of the end of the deck that lifts (nose or tail)
         for FramesToDisableEndCollision frames, then turns the deck volumes back on.
*/
// 0x82D7B008
#line 140
void Skateboard::UpdateDeckVolumes()
{
    if (mEnableDeckTimer > 0)
    {
        --mEnableDeckTimer;
        if (mEnableDeckTimer == 0)
        {
            EnableDeckVolumes();
        }
    }

    if (mProcessedPhysIn->mFramesSinceJump == 1)
    {
        mSkateboardBody->DeckCollisionSetEnabled(false, mProcessedPhysIn->mIsNoseLifting ? SkateboardBody::DECK_TAIL : SkateboardBody::DECK_NOSE);
        mEnableDeckTimer = TheGlobalAttributeCollection::Get().physics_jump_default->FramesToDisableEndCollision();
    }
}

/**
  \brief Sets the velocity of the board.
  \param v  The velocity.
*/
// 0x82D7B0E8
#line 162
void Skateboard::SetVelocity(const rw::math::vpu::Vector3 &v)
{
    mSkateboardBody->SetVelocity(v);
}

/// Gives the board its grind materials.
// 0x82D7B0F8
#line 169
void Skateboard::SetMaterialsForGrind()
{
    mSkateboardBody->SetGrindMaterials();
}

/// Gives the board its standard materials back after a grind.
// 0x82D7B108
#line 176
void Skateboard::RestoreMaterialsFromGrind()
{
    mSkateboardBody->SetStandardMaterials();
}

/// Gives the wheels the material of the surface under them.
// 0x82D7B118
#line 183
void Skateboard::SetWheelMaterialForSurface()
{
    mSkateboardBody->ApplyWheelMaterial(mProcessedPhysIn->mSurfacePhysicsWheelMaterial);
}

/// Gives the wheels their standard material back.
// 0x82D7B130
#line 190
void Skateboard::RestoreWheelMaterial()
{
    mSkateboardBody->RestoreWheelMaterial();
}

/**
  \brief Sets the angular displacement the deck is driven towards.
  \param disp  The angular displacement.
*/
// 0x82D88F68
#line 197
void Skateboard::TargetAngularDisplacement(const rw::math::vpu::Vector3 &disp)
{
    mSkateboardBody->TargetAngularDisplacement(disp);
}

/**
  \brief Drives the board towards the animated board orientation, blended from the physics error
         while it lasts.
  \param bUseFastBlend  Blend the physics error away quickly.
  \return               The orientation the board is driven to.
*/
// 0x82D89B08
#line 205
rw::math::vpu::Matrix44Affine Skateboard::ApplyBoardAnimation(bool bUseFastBlend)
{
    XCORE_ASSERT(mProcessedPhysIn->mSkateboardOrientationValid);
    rw::math::vpu::Matrix44Affine boardTransform = mProcessedPhysIn->mSkateboardOrientation;
    if (mPhysicsErrorBlending)
    {
        boardTransform = BlendToAnimatedBoard(boardTransform, bUseFastBlend);
    }
    SetTargetOrientation(boardTransform, 1.0f);
    return boardTransform;
}

/**
  \brief Remembers the rotation between the physical deck and the animated board as the physics error
         to blend away (BlendToAnimatedBoard).
*/
// 0x82D722E0
#line 223
void Skateboard::UpdatePhysicsError()
{
    rw::math::vpu::VecFloat determinant;
    const rw::math::vpu::Matrix44Affine invAnimatedTransform = rw::math::vpu::Inverse(mProcessedPhysIn->mSkateboardOrientation, determinant);
    const rw::math::vpu::Matrix44Affine mError = rw::math::vpu::Mult(mSkateboardBody->GetPosition(SkateboardBody::DECK), invAnimatedTransform);
    mSkateboardErrorQuat = rw::math::vpu::QuaternionFromMatrix44Affine(rw::math::vpu::OrthoNormalize(mError), rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT));
    mPhysicsErrorBlending = true;
}

/// Forgets the physics error.
// 0x82D723B0
#line 231
void Skateboard::ResetPhysicsError()
{
    mSkateboardErrorQuat = rw::math::vpu::GetQuaternion_Identity();
}

/// Lets the board go: no linear or angular drive towards the animated board.
// 0x82D7B140
#line 237
void Skateboard::DisableBoardAnimation()
{
    mSkateboardBody->HookDisableLinearDrive();
    mSkateboardBody->HookDisableAngularDrive();
}

/// Restarts the speed model at the deck's current forward speed.
// 0x82D7B188
#line 245
void Skateboard::ResetSpeedModel()
{
    mTargetSpeed = rw::math::fpu::Abs(static_cast<float>(rw::math::vpu::Dot(GetDeckVelocity(), GetEffectiveTransform().GetZ())));
}

/**
  \brief Whether the speed model pushes the board: not while pushing, braking, with the deck down or
         an anti-torque nudge, and only with two or more wheels down.
*/
// 0x82D6EE60
#line 260
bool Skateboard::ShouldSpeedModelApplyForce()
{
    const ProcessedPhysIn *processedPhysIn = mProcessedPhysIn;
    const bool otherInfluence = processedPhysIn->mIsPhysicallyPushing != 0 || processedPhysIn->mIsFootBraking != 0 || processedPhysIn->mIsManualBraking != 0 ||
                                processedPhysIn->mIsDeckInContact != 0 || processedPhysIn->mIsAntiTorqueNudgePresent != 0;
    const bool lessThanTwoWheels = processedPhysIn->mNumWheelsInContact < 2;
    const bool noForce = otherInfluence || lessThanTwoWheels;
    return !noForce;
}

/**
  \brief Scales the manual torque and its error integral.
  \param scalar  The scale.
*/
// 0x82D6EF18
#line 278
void Skateboard::ScaleManualForce(float scalar)
{
    mManualTorque = scalar * mManualTorque;
    mManualErrorIntegral = scalar * mManualErrorIntegral;
}

/// Restarts the manual controller.
// 0x82D6EF40
#line 284
void Skateboard::ResetManual()
{
    mManualErrorIntegral = 0.0f;
    mManualLastTargetAngle = 0.0f;
    mManualLastActualAngle = 0.0f;
    mManualTorque = 0.0f;
    mManualUpdateTimeSinceReset = 0.0f;
}

/**
  \brief The manual (or powerslide) balance controller: a PID controller that tilts the deck about
         the ground's x axis towards the angle the balance input asks for (MaxTiltAngle at full
         balance), with procedural and animation noise; without the wheel contact the balance needs it
         bleeds the torque off instead.
  \param powerSliding  Use the powerslide gains (PowerScalar_*) instead of the manual ones.
  \return              The angular displacement to apply to the deck; no corrective force.
*/
// 0x82D82198
#line 295
Skateboard::SkateboardManualEffect Skateboard::CalcManualEffect(bool powerSliding)
{
    using namespace rw::math::vpu;

    SkateboardManualEffect manualEffect;
    const float flippedControlsScalar = mProcessedPhysIn->mFlippedControlsScalar;
    const float balance = mProcessedPhysIn->mBalance;

    float pScalar;
    float iScalar;
    float dScalar;
    if (powerSliding)
    {
        const Attrib::Gen::physics_manual *manualAttributes = TheGlobalAttributeCollection::Get().physics_manual_default;
        pScalar = manualAttributes->PowerScalar_P();
        iScalar = manualAttributes->PowerScalar_I();
        dScalar = manualAttributes->PowerScalar_D();
    }
    else
    {
        const Attrib::Gen::physics_manual *manualAttributes = TheGlobalAttributeCollection::Get().physics_manual_default;
        pScalar = manualAttributes->ManualScalar_P();
        iScalar = manualAttributes->ManualScalar_I();
        dScalar = manualAttributes->ManualScalar_D();
    }

    float torqueScalar = 1.0f;
    const Matrix44Affine groundTransform = mReckoning->GetGroundTransform();
    const Vector3 tiltAxis = -groundTransform.GetX();

    if (kShowManualInfo)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        const Vector3 &deckPos = mProcessedPhysIn->mDeckTransform.wAxis;
        overlay.DrawArrow(deckPos, deckPos + tiltAxis, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, 1);
    }

    if (balance != 0.0f)
    {
        // The balance shaped so that a small input already asks for a quarter of the tilt.
        const float flippedBalance = balance * flippedControlsScalar;
        const float balanceSign = flippedBalance > 0.0f ? 1.0f : -1.0f;
        const float shapedBalance = (rw::math::fpu::Abs(flippedBalance) * 0.75f + 0.25f) * balanceSign;
        // No derivative term on the first update after a reset.
        const float derivativeActive = mManualUpdateTimeSinceReset == 0.0f ? 0.0f : 1.0f;

        const Attrib::Gen::physics_manual *manualAttributes = TheGlobalAttributeCollection::Get().physics_manual_default;
        Math::Angle requiredAngle(rw::math::vpu::DegToRad(VecFloat(manualAttributes->MaxTiltAngle() * shapedBalance)));
        if (!mProcessedPhysIn->mIsManualBraking)
        {
            // Wobble: the animation's deck movement plus a procedural sine noise, scaled with the speed.
            const float animationNoise = mProcessedPhysIn->mAnimDeckZYDelta * manualAttributes->AnimationNoiseScalar() * flippedControlsScalar;
            const VecFloat proceduralNoise = Sin(VecFloat(mProcessedPhysIn->mStateTimer * manualAttributes->ProceduralNoiseFreq() * 6.2831855f)) * manualAttributes->ProceduralNoiseScalar();
            const float noiseScalar = manualAttributes->NoiseVsSpeed().Evaluate(mProcessedPhysIn->mAbsBodySpeed);
            requiredAngle += Math::Angle(noiseScalar * (static_cast<float>(proceduralNoise) + animationNoise));
        }

        if (mManualUpdateTimeSinceReset == 0.0f)
        {
            mManualTorque = (requiredAngle * TheGlobalAttributeCollection::Get().physics_manual_default->StartTorqueScalar()).Radians();
        }

        mManualLastTargetAngle = requiredAngle.Radians();
        const Math::Angle actualAngle(Math::AngleBetweenVectors(mSkateboardBody->GetPosition(SkateboardBody::DECK).GetZ(), groundTransform.GetZ(), groundTransform.GetX()));
        const float angleChange = actualAngle.Radians() - mManualLastActualAngle;
        mManualLastActualAngle = actualAngle.Radians();
        Math::Angle angleDist = requiredAngle;
        angleDist -= actualAngle;

        const Attrib::Gen::physics_manual *pidAttributes = TheGlobalAttributeCollection::Get().physics_manual_default;
        float dComponent = angleChange * derivativeActive * dScalar;
        const float clampedAngleDist = rw::math::fpu::Clamp(angleDist.Radians(), -pidAttributes->MaxAngleDiff(), pidAttributes->MaxAngleDiff());
        const float pComponent = clampedAngleDist * pScalar;
        mManualErrorIntegral = clampedAngleDist * 0.05f + mManualErrorIntegral * 0.95f;
        const float iComponent = mManualErrorIntegral * iScalar;

        const Attrib::Gen::physics_manual *limitAttributes = TheGlobalAttributeCollection::Get().physics_manual_default;
        dComponent = rw::math::fpu::Clamp(dComponent, -limitAttributes->D_Scalar_Limit(), limitAttributes->D_Scalar_Limit());

        // The balance needs the wheels on its side down: the back ones to lean back, the front ones forwards.
        if ((mProcessedPhysIn->mIsBackWheelInContact || balance <= 0.0f) && (mProcessedPhysIn->mIsFrontWheelInContact || balance >= 0.0f))
        {
            mManualTorque = mManualTorque + dComponent + iComponent + pComponent;
        }
        else
        {
            mManualTorque = limitAttributes->TorqueBleedOffWithNoContact() * mManualTorque;
            torqueScalar = TheGlobalAttributeCollection::Get().physics_manual_default->TorqueScalarWithNoContact();
        }

        if (kShowManualInfo)
        {
            Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
            overlay.DrawText2D(500, 500, xcore::tRGBA::kWhite, true, "ManualTorque  = %f", mManualTorque);
            overlay.DrawText2D(500, 520, xcore::tRGBA::kWhite, true, "requiredAngle = %f", requiredAngle.Radians());
            overlay.DrawText2D(500, 540, xcore::tRGBA::kWhite, true, "actualAngle   = %f", actualAngle.Radians());
            overlay.DrawText2D(500, 560, xcore::tRGBA::kWhite, true, "angleDist     = %f", angleDist.Radians());
            overlay.DrawText2D(500, 580, xcore::tRGBA::kWhite, true, "pComponent     = %f", pComponent);
            overlay.DrawText2D(500, 600, xcore::tRGBA::kWhite, true, "iComponent     = %f", iComponent);
            overlay.DrawText2D(500, 620, xcore::tRGBA::kWhite, true, "dComponent     = %f", dComponent);
            overlay.DrawText2D(500, 640, xcore::tRGBA::kWhite, true, "back(%d) front(%d) bal(%f)", mProcessedPhysIn->mIsBackWheelInContact, mProcessedPhysIn->mIsFrontWheelInContact, balance);
        }

        mManualUpdateTimeSinceReset = mProcessedPhysIn->mTimeDelta + mManualUpdateTimeSinceReset;
    }
    else
    {
        ResetManual();
    }

    manualEffect.mAngularDisplacement = tiltAxis * (mManualTorque * torqueScalar);
    manualEffect.mCorrectiveForce = SkateboardForce(GetVector3_Zero(), GetVector3_Zero());
    return manualEffect;
}

#line 450
static cVarIntRef kManualForceMaxFramesSpinningTheSameWay("Physics_Manual", "kManualForceMaxFramesSpinningTheSameWay", "max spin frames", 30, 0, 120, NULL);
static cVarBoolRef kSpeedConservationDebugDisplay("Physics_SpeedConservation", "kSpeedConservationDebugDisplay", "Draw Debug Info", false, NULL);

/**
  \brief The speed model: keeps a target speed within the surface's Friction_MaxSpeedChange of the
         current speed, changed by gravity along the surface, friction, coffin acceleration, the manual
         spin correction and the no-input and manual friction; when the speed model may apply a force
         it pushes the deck along its forward axis towards the target speed.
  \return  The force along the deck (no local position).
*/
// 0x82D7B288
#line 453
Skateboard::SkateboardForce Skateboard::UpdateSpeedModel()
{
    using namespace rw::math::vpu;

    const bool applyForce = ShouldSpeedModelApplyForce();
    const ProcessedPhysIn *processedPhysIn = mProcessedPhysIn;
    const float speed = rw::math::fpu::Abs(processedPhysIn->mZSpeed);
    const float timeDelta = processedPhysIn->mTimeDelta;
    const float maxSpeedChange = processedPhysIn->mSurfacePhysicsCollection->Friction_MaxSpeedChange();
    const float speedMax = processedPhysIn->mSurfacePhysicsCollection->Friction_MaxSpeedChange() + speed;
    const float speedMin = rw::math::fpu::Max(0.0f, speed - processedPhysIn->mSurfacePhysicsCollection->Friction_MaxSpeedChange());

    float targetSpeed;
    if (!mShouldResetSpeedModel)
    {
        targetSpeed = rw::math::fpu::Clamp(mTargetSpeed, speedMin, speedMax);
    }
    else
    {
        mTargetSpeed = speed;
        targetSpeed = speed;
        mShouldResetSpeedModel = 0;
    }

    float coffinEffect = 0.0f;
    if (processedPhysIn->mIsGenerallyDoingCoffin)
    {
        coffinEffect = TheGlobalAttributeCollection::Get().physics_speed_conservation_default->CoffinAcceleration() * timeDelta;
    }

    // The deck's forward axis, and the direction of the surface's motion along it, in the ground plane.
    const Matrix44Affine &effectiveTransform = GetEffectiveTransform();
    const Vector3 &deckForward = effectiveTransform.zAxis;
    Vector3 surfaceVelDir = deckForward * Dot(mProcessedPhysIn->mSurfaceVelocity, deckForward);
    surfaceVelDir = surfaceVelDir - mProcessedPhysIn->mGroundNormal * Dot(surfaceVelDir, mProcessedPhysIn->mGroundNormal);
    surfaceVelDir = Math::NormalizeSafe(surfaceVelDir);

    // Gravity along the surface.
    const Attrib::Gen::physics_speed_conservation *speedAttributes = TheGlobalAttributeCollection::Get().physics_speed_conservation_default;
    processedPhysIn = mProcessedPhysIn;
    const float gravityAcceleration = static_cast<float>(-surfaceVelDir.GetY() * speedAttributes->Gravity());
    const float gravityEffect = rw::math::fpu::Clamp(gravityAcceleration, -speedAttributes->MaxGravityAcceleration(), speedAttributes->MaxGravityAcceleration()) * timeDelta;

    // The manual spin correction, until the skater has spun the same way for too long.
    if (processedPhysIn->mFramesSpinningTheSameWay < kManualForceMaxFramesSpinningTheSameWay)
    {
        const float manualActive = mManualTorque == 0.0f ? 0.0f : 1.0f;
        float balanceSign = processedPhysIn->mBalance > 0.0f ? 1.0f : -1.0f;
        if (Dot(processedPhysIn->mBodyZAxis, surfaceVelDir) < 0.0f)
        {
            balanceSign = balanceSign * -1.0f;
        }

        const Attrib::Gen::physics_manual *manualAttributes = TheGlobalAttributeCollection::Get().physics_manual_default;
        processedPhysIn = mProcessedPhysIn;
        const float deckSpeed = rw::math::fpu::Abs(processedPhysIn->mDeckSpeed);
        const float belowMaxSpeed = deckSpeed > manualAttributes->MaxSpeedForCorrection() ? 0.0f : 1.0f;
        const float belowMinSpeed = deckSpeed > manualAttributes->MinSpeedForCorrection() ? 0.0f : 1.0f;
        float spinEffect = manualAttributes->SpinCorrectiveForce() * (processedPhysIn->mSpin * processedPhysIn->mSpin) * belowMaxSpeed * balanceSign * manualActive;
        if (spinEffect < 0.0f)
        {
            // Slowing down only below MinSpeedForCorrection.
            spinEffect *= belowMinSpeed;
        }
        targetSpeed = spinEffect + targetSpeed;
    }

    // Friction slows down; gravity speeds up on top of it, or slows down no more than friction.
    const float frictionEffect = -processedPhysIn->mSurfacePhysicsCollection->FrictionVsSpeedNew().Evaluate(processedPhysIn->mSurfaceSpeed) * timeDelta;
    float combinedEffect;
    if (gravityEffect > 0.0f)
    {
        combinedEffect = frictionEffect + gravityEffect;
    }
    else
    {
        combinedEffect = rw::math::fpu::Min(gravityEffect, frictionEffect);
    }

    float newTargetSpeed = combinedEffect + coffinEffect + targetSpeed;
    const Attrib::Gen::physics_friction *frictionAttributes = TheGlobalAttributeCollection::Get().physics_friction_default;
    if (mProcessedPhysIn->mTimeSinceLastInput > frictionAttributes->NoInputTime())
    {
        newTargetSpeed = combinedEffect + coffinEffect + targetSpeed - frictionAttributes->FrictionVsSpeed_NoInput().Evaluate(mProcessedPhysIn->mSurfaceSpeed) * timeDelta;
    }
    if (mProcessedPhysIn->mBalance != 0.0f)
    {
        newTargetSpeed = newTargetSpeed - TheGlobalAttributeCollection::Get().physics_friction_default->FrictionVsSpeed_Manual().Evaluate(mProcessedPhysIn->mSurfaceSpeed) * timeDelta;
    }
    mTargetSpeed = rw::math::fpu::Max(newTargetSpeed, 0.0f);

    // Push towards the target speed, no faster than the surface allows.
    const float speedError = rw::math::fpu::Clamp(mTargetSpeed - speed, -maxSpeedChange, maxSpeedChange);
    float forceScalar = 0.0f;
    if (applyForce)
    {
        if (speedError < 0.0f)
        {
            forceScalar = TheGlobalAttributeCollection::Get().physics_speed_conservation_default->NegativeGeneralAmount();
        }
        else
        {
            forceScalar = TheGlobalAttributeCollection::Get().physics_speed_conservation_default->GeneralAmount();
        }
    }

    const float mass = mSkateboardBody->GetMass();
    SkateboardForce speedForce;
    speedForce.mLocalSpacePos = Vector3(0.0f, 0.0f, 0.0f);
    const float pushForce = mass * forceScalar * speedError / timeDelta;
    const Vector3 pushDir = Dot(deckForward, surfaceVelDir) > 0.0f ? deckForward : -deckForward;
    speedForce.mWorldSpaceForce = pushDir * pushForce;

    if (kSpeedConservationDebugDisplay)
    {
        TheDebugOverlay::Get().DrawText2D(560, 390, xcore::tRGBA::kRed, true, "gravityEffect=%f", gravityEffect);
        TheDebugOverlay::Get().DrawText2D(560, 400, xcore::tRGBA::kBlue, true, "combined=%f", combinedEffect);
        TheDebugOverlay::Get().DrawText2D(560, 410, xcore::tRGBA::kGreen, true, "target=%f, speed=%f", mTargetSpeed, speed);
        TheDebugOverlay::Get().DrawText2D(560, 420, xcore::tRGBA::kOrange, true, "frictionEffect=%f", frictionEffect);
        TheDebugOverlay::Get().DrawText2D(560, 430, xcore::tRGBA::kOrange, true, "speedMin=%f", speedMin);
        TheDebugOverlay::Get().DrawText2D(560, 440, xcore::tRGBA::kOrange, true, "speedMax=%f", speedMax);
        TheDebugOverlay::Get().DrawText2D(560, 450, xcore::tRGBA::kOrange, true, "speedMax=%f", speedMax);
        TheDebugOverlay::Get().DrawText2D(560, 460, xcore::tRGBA::kOrange, true, "pushForce=%f", pushForce);
        TheDebugOverlay::Get().DrawText2D(560, 470, xcore::tRGBA::kOrange, true, "generalAmount=%f", forceScalar);
    }

    return speedForce;
}

/**
  \brief Sets the transform of the board.
  \param mtx  The transform.
*/
// 0x82D89C20
#line 618
void Skateboard::SetTransform(const rw::math::vpu::Matrix44Affine &mtx)
{
    mSkateboardBody->SetTransform(mtx);
}

/**
  \brief Moves the whole board so that the deck is at a position, keeping its orientation.
  \param pos  The deck position.
*/
// 0x82D89C30
#line 624
void Skateboard::SetPosition(const rw::math::vpu::Vector3 &pos)
{
    rw::math::vpu::Matrix44Affine newTransform = mSkateboardBody->GetPosition(SkateboardBody::DECK);
    newTransform.wAxis = pos;
    mSkateboardBody->SetTransform(newTransform);
}

/**
  \brief Moves the deck alone to a position, keeping its orientation.
  \param pos  The deck position.
*/
// 0x82D72408
#line 643
void Skateboard::SetDeckPosition(const rw::math::vpu::Vector3 &pos)
{
    rw::math::vpu::Matrix44Affine newTransform = mSkateboardBody->GetPosition(SkateboardBody::DECK);
    newTransform.wAxis = pos;
    mSkateboardBody->SetPosition(newTransform, SkateboardBody::DECK);
}

/**
  \brief Sets the board's transform from the effective transform, whose x and z axes are reversed when
         the board is flipped.
  \param mtx  The effective transform.
*/
// 0x82D89CA8
#line 666
void Skateboard::SetEffectiveTransform(const rw::math::vpu::Matrix44Affine &mtx)
{
    rw::math::vpu::Matrix44Affine temp = mtx;
    if (mProcessedPhysIn->mSkateboardFlipped)
    {
        temp.xAxis = -mtx.xAxis;
        temp.zAxis = -mtx.zAxis;
    }
    mSkateboardBody->SetTransform(temp);
}

/**
  \brief Drives the deck towards an orientation: a soft angular hook drive (spring 3600 times strength,
         critically damped for 3600 less 57.6, SkateboardHookStrength times strength), no linear drive.
  \param transform  The target orientation.
  \param strength   The drive strength.
*/
// 0x82D88F78
#line 688
void Skateboard::SetTargetOrientation(const rw::math::vpu::Matrix44Affine &transform, float strength)
{
    const Attrib::Gen::physics_animation *animationAttributes = TheGlobalAttributeCollection::Get().physics_animation_default;
    const float kSpring = 3600.0f;
    const float spring = strength * kSpring;
    const float damping = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(kSpring)) * 2.0f - 57.600002f;
    const float driveStrength = animationAttributes->SkateboardHookStrength() * strength;

    mSkateboardBody->HookSetDriveTransform(transform);
    mSkateboardBody->HookEnableAngularDrive(spring, damping, driveStrength);
    mSkateboardBody->HookDisableLinearDrive();
    if (kSetAngularVel)
    {
        mSkateboardBody->TargetTransformWithAngularDisplacement(transform);
    }
}

/**
  \brief Moves the deck a part of the way to a target position, at most maxAdjust.
  \param targetPos  The target position.
  \param blend      The part of the way.
  \param maxAdjust  The largest move.
*/
// 0x82D7BE00
#line 711
void Skateboard::PostPhysics_AdjustPosition(const rw::math::vpu::Vector3 &targetPos, float blend, float maxAdjust)
{
    XCORE_ASSERT(maxAdjust >= 0.0f);
    using namespace rw::math::vpu;

    const Vector3 deckPos = mSkateboardBody->GetPosition(SkateboardBody::DECK).GetW();
    const Vector3 posError = targetPos - deckPos;
    const Vector3 Adjust = posError * blend;
    const VecFloat clampedAdjustMag = Min(Magnitude(Adjust), VecFloat(maxAdjust));
    SetDeckPosition(deckPos + Math::NormalizeSafe(Adjust) * clampedAdjustMag);

    if (kbShowDebugInfo)
    {
        TheDebugOverlay::Get().DrawText2D(260, 390, xcore::tRGBA::kBlue, true, "Pos Error =%f", static_cast<float>(Magnitude(posError)));
        TheDebugOverlay::Get().DrawText2D(260, 410, xcore::tRGBA::kBlue, true, "Pos Adjust =%f", static_cast<float>(clampedAdjustMag));
    }
}

/**
  \brief Changes the deck velocity a part of the way to a target velocity, at most maxAdjust.
  \param targetVel  The target velocity.
  \param blend      The part of the way.
  \param maxAdjust  The largest change.
*/
// 0x82D7C140
#line 732
void Skateboard::PostPhysics_AdjustVelocity(const rw::math::vpu::Vector3 &targetVel, float blend, float maxAdjust)
{
    XCORE_ASSERT(maxAdjust >= 0.0f);
    using namespace rw::math::vpu;

    const Vector3 oldVel = GetDeckVelocity();
    const Vector3 Adjust = (targetVel - oldVel) * blend;
    const Vector3 newVel = oldVel + Math::NormalizeSafe(Adjust) * Min(Magnitude(Adjust), VecFloat(maxAdjust));
    mSkateboardBody->SetDeckVelocity(newVel);

    if (kbShowDebugInfo)
    {
        TheDebugOverlay::Get().DrawText2D(260, 430, xcore::tRGBA::kBlue, true, "targetVel =%f, %f, %f", static_cast<float>(targetVel.GetX()), static_cast<float>(targetVel.GetY()), static_cast<float>(targetVel.GetZ()));
        TheDebugOverlay::Get().DrawText2D(260, 450, xcore::tRGBA::kBlue, true, "oldVel    =%f, %f, %f", static_cast<float>(oldVel.GetX()), static_cast<float>(oldVel.GetY()), static_cast<float>(oldVel.GetZ()));
        TheDebugOverlay::Get().DrawText2D(260, 470, xcore::tRGBA::kBlue, true, "newVel    =%f, %f, %f", static_cast<float>(newVel.GetX()), static_cast<float>(newVel.GetY()), static_cast<float>(newVel.GetZ()));
    }
}

/**
  \brief Turns the deck about the ground's up axis towards a target heading, by the ground heading
         blend of the AI attributes (not blend: the binary reads GroundHeadingBlend itself), at most
         GroundHeadingMaxDelta degrees.
  \param targetZAxis  The target forward axis.
  \param blend        Unused.
*/
// 0x82D89D70
#line 754
void Skateboard::PostPhysics_AdjustHeading(const rw::math::vpu::Vector3 &targetZAxis, float blend)
{
    using namespace rw::math::vpu;

    const Attrib::Gen::physics_ai *aiAttributes = TheGlobalAttributeCollection::Get().physics_ai_default;
    const Matrix44Affine groundTransform = mReckoning->GetGroundTransform();
    const float headingBlend = aiAttributes->GroundHeadingBlend();
    const float maxHeadingDelta = DegToRad(VecFloat(aiAttributes->GroundHeadingMaxDelta()));
    VecFloat determinant;
    const Matrix44Affine invGroundTransform = Inverse(groundTransform, determinant);

    // The target heading in the ground's frame, flattened onto its xz plane.
    Vector3 localTarget = TransformVector(targetZAxis, invGroundTransform);
    localTarget.SetY(0.0f);
    localTarget = Math::NormalizeSafe(localTarget);
    const float angleBetweenHeadings = NormalizeAngle(VecFloat(static_cast<float>(Math::AngleBetweenVectors(GetVector3_ZAxis(), localTarget, GetVector3_YAxis()))));
    const float angleAdjust = rw::math::fpu::Clamp(angleBetweenHeadings * headingBlend, -maxHeadingDelta, maxHeadingDelta);

    // Rotate the deck about the ground's up axis, keeping its position.
    const Matrix44Affine localDeckTransform = Mult(mSkateboardBody->GetPosition(SkateboardBody::DECK), invGroundTransform);
    Matrix44Affine newTransform = Mult(Mult(localDeckTransform, Matrix44AffineFromYRotationAngle(VecFloat(angleAdjust))), groundTransform);
    newTransform.wAxis = mSkateboardBody->GetPosition(SkateboardBody::DECK).wAxis;
    mSkateboardBody->SetTransform(newTransform);

    if (kbShowDebugInfo)
    {
        TheDebugOverlay::Get().DrawText2D(260, 490, xcore::tRGBA::kOrange, true, "angleBetweenHeadings =%f", angleBetweenHeadings);
        TheDebugOverlay::Get().DrawText2D(260, 510, xcore::tRGBA::kOrange, true, "angleAdjust          =%f", angleAdjust);
    }
}

/**
  \brief Without collision geometry, sets the deck velocity that reaches the AI's desired deck position
         in one update, limited to kMaxAIPathFollowingVelocity and to a change of
         kMaxAIPathFollowingAcceleration.
*/
// 0x82D7C4F8
#line 788
void Skateboard::FollowPath_NoGeometry()
{
    using namespace rw::math::vpu;

    const AIPhysicsInput &aiPhysicsInput = mProcessedPhysIn->mAIPhysicsInput;
    if (aiPhysicsInput.mDoDeckPosition)
    {
        const float timeDelta = mProcessedPhysIn->mTimeDelta;
        const Vector3 deckPos = mSkateboardBody->GetPosition(SkateboardBody::DECK).GetW();
        const Vector3 targetPos = aiPhysicsInput.mDesiredDeckTransform.GetW();
        const Vector3 oldVel = mSkateboardBody->GetVelocity();
        Vector3 vel = (targetPos - deckPos) / timeDelta;
        vel = PhysicsUtility::ClampVectorWithinMaxLength(vel, kMaxAIPathFollowingVelocity);
        mSkateboardBody->SetDeckVelocity(PhysicsUtility::ClampVectorAWithinRangeOfVectorB(vel, oldVel, kMaxAIPathFollowingAcceleration));
    }
}

/**
  \brief Pulls the deck's position, velocity and heading towards those the AI asks for.
  \param attributeCollection  The AI's ground blends and limits.
*/
// 0x82D8A1F8
#line 812
void Skateboard::UpdateAIPathFollowing(const Attrib::Gen::physics_ai *attributeCollection)
{
    const AIPhysicsInput &aiPhysicsInput = mProcessedPhysIn->mAIPhysicsInput;
    if (aiPhysicsInput.mDoDeckPosition)
    {
        PostPhysics_AdjustPosition(aiPhysicsInput.mDesiredDeckTransform.wAxis, attributeCollection->GroundPosBlend(), attributeCollection->GroundPosMaxDelta());
    }
    if (aiPhysicsInput.mDoDeckVelocity)
    {
        PostPhysics_AdjustVelocity(aiPhysicsInput.mDesiredDeckVelocity, attributeCollection->GroundVelocityBlend(), attributeCollection->GroundVelocityMaxDelta());
    }
    if (aiPhysicsInput.mDoDeckOrientation)
    {
        PostPhysics_AdjustHeading(aiPhysicsInput.mDesiredDeckTransform.zAxis, attributeCollection->GroundHeadingBlend());
    }
}

/**
  \brief Puts the board at a transform at rest: no tilt, physics error, board animation, collected
         forces or target speed; the jump normal straight up.
  \param resetTransform  The effective transform to put the board at.
*/
// 0x82D8A2B8
#line 832
void Skateboard::TeleportReset(const rw::math::vpu::Matrix44Affine &resetTransform)
{
    PhysicsUtility::DebugDrawMtx("skateboard reset", resetTransform, 500, 300);
    mSkateboardBody->InitializeTransforms();
    SetEffectiveTransform(resetTransform);
    GetSkateboardBody()->TeleportReset(resetTransform);
    SetSteeringTilt(0.0f);
    ResetPhysicsError();
    DisableBoardAnimation();
    SK8_MOD_offboard(::Mods::OffBoard::SkateboardTeleportReset(*this);)  // MOD(offboard) H26
    mSkateBoardForcesAdded.reset();
    mTargetSpeed = 0.0f;
    mJumpNormal = rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);
}

} // namespace Physics
} // namespace Sk8

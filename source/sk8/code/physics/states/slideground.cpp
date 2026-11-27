// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_SlideGround: the powerslide on the ground: the deck yaws towards the slide direction, with the
/// feet, wall and powerslide forces, and wall rides that turn into jumps.
#include "slideground.h"

#include "physics/privatephysdata.h"
#include "physics/output/data/physout.h"
#include "physics/skateboard/physicsskateboard.h"
#include "physics/skateboard/physicsskateboardbody.h"
#include "physics/physicsbody.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/systems/physicsreckoning.h"
#include "physics/systems/physicstrajectoryselector.h"
#include "physics/systems/physicswipeout.h"
#include "generated/attribsys/classes/physics_manual.h"
#include "generated/attribsys/classes/physics_slide.h"
#include "generated/attribsys/classes/physics_surfaces.h"
#include "generated/attribsys/classes/physicswheels.h"
#include "rw/physics/assembly.h"
#include "util/globalattributecollection.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"

#include <xboxmath.h>

typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

namespace Sk8 {
namespace Physics {

/**
  \brief Starts the slide: physics truck tilt, deck volumes, no body spin or board animation, the deck's
         spin stopped, no linear drag, the manual reset when coming from off the ground, ground wipeouts, and
         the surface speed as the target speed.
*/
// 0x82DC0F10
void PhysState_SlideGround::Enter()
{
    GetSkeleton()->UsePhysicsTruckTilt();
    GetSkateboard()->EnableDeckVolumes();
    GetReckoning()->ResetBodySpin();
    GetSkateboard()->DisableBoardAnimation();
    GetSkateboard()->GetSkateboardBody()->GetAssembly()->Part(SkateboardBody::DECK).GetBody()->SetAngularVelocity(rw::math::vpu::GetVector3_Zero());
    GetSkateboard()->SetLinearDrag(0.0f);
    if (GetProcessedPhysIn()->mPhysicsCategory != PHYSICS_CATEGORY_GROUND)
    {
        GetSkateboard()->ResetManual();
    }
    GetWipeout()->SetState(Wipeout::WIPEOUT_GROUND);

    mTargetSpeed = GetProcessedPhysIn()->mSurfaceSpeed;
    BoardIsFlipped = false;
    mPushScalar = 1.0f;
    mDampedTurn = 0.0f;
}

/**
  \brief Ends the slide: steering state reset, the wheel material back.
*/
// 0x82DBE2A8
void PhysState_SlideGround::Exit()
{
    mPushScalar = 1.0f;
    mDampedTurn = 0.0f;
    GetSkateboard()->RestoreWheelMaterial();
}

/**
  \brief One frame: ground reckoning, the skeleton on the board, then the board itself.
*/
// 0x82DCD1D0
void PhysState_SlideGround::Update()
{
    GetReckoning()->UpdateGroundStates(GetProcessedPhysIn()->mGroundNormal, GetProcessedPhysIn()->mDynamicUpVector, GetProcessedPhysIn()->mDeckTransform.zAxis);
    GetSkeleton()->UpdateGroundSkateboard(GetProcessedPhysIn());
    UpdateSkateboard();
}

/**
  \brief Moves the sliding board: truck damping and steering tilt; a wall ride that turns into a jump
         launches it; otherwise the deck yaws towards the slide direction (the velocity turned by the slide
         angle about the ground normal), harder on harder wheels, with the manual and anti-flip
         displacements, and the feet, wall and powerslide forces (or a collision response).
*/
// 0x82DC7CB8
#line 73
void PhysState_SlideGround::UpdateSkateboard()
{
    GetSkateboard()->UpdatePhysicsError();
    GetSkateboard()->SetWheelMaterialForSurface();
    const float truckDamping = GetSkateboard()->Toolkit_CalcTruckDamping();
    GetSkateboard()->SetTruckDamping(truckDamping);
    const float steeringTilt = GetSkateboard()->Toolkit_CalcSteeringTilt(&mPushScalar, &mDampedTurn);
    GetSkateboard()->UpdateSteeringTilt(steeringTilt);
    const Skateboard::SkateboardManualEffect manualEffect = GetSkateboard()->CalcManualEffect(true);

    SkateboardJumpInfo jumpInfo;
    Skateboard::SkateboardForce wallForce;
    GetSkateboard()->Toolkit_CalcWallRideForce(GetProcessedPhysIn()->mTimeOnGround, 0.0f, wallForce, jumpInfo);

    if (jumpInfo.mDoJump)
    {
        GetSkateboard()->SetVelocity(jumpInfo.mNewVelocity);
        GetSkateboard()->SetLinearDrag(0.0f);

        TrajectoryLaunchInfo launchInfo;
        GetSkeleton()->GetLaunchInfo(launchInfo);
        launchInfo.startVel = jumpInfo.mNewVelocity;
        launchInfo.playerJumped = true;
        GetTrajectorySelector()->Launch(launchInfo);
        GetTrajectorySelector()->Update();
    }
    else
    {
        const rw::math::vpu::Vector3 antiFlipTorque = GetSkateboard()->ToolKit_AntiFlipTorque();
        const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();

        // The slide direction: the velocity turned about the ground normal by the slide angle.
        const float slide_angle = processedPhysIn->mSlide * rw::math::fpu::PI;
        const rw::math::vpu::Vector3 velDir = rw::math::vpu::Normalize(processedPhysIn->mVelocity);
        const rw::math::vpu::Vector3 sideDir = rw::math::vpu::Normalize(rw::math::vpu::Cross(processedPhysIn->mGroundNormal, velDir));
        const rw::math::vpu::Vector3 slideDir = velDir * rw::math::vpu::Cos(rw::math::vpu::VecFloat(slide_angle)) + sideDir * rw::math::vpu::Sin(rw::math::vpu::VecFloat(slide_angle));

        // Yaw towards it; when the board faces away from it, about the ground normal, the short way round.
        rw::math::vpu::Vector3 angular_impulse = rw::math::vpu::Cross(processedPhysIn->mBodyZAxis, slideDir);
        if (rw::math::vpu::Dot(processedPhysIn->mBodyZAxis, slideDir) < 0.0f)
        {
            angular_impulse = (angular_impulse.GetY() < 0.0f) ? -processedPhysIn->mGroundNormal : processedPhysIn->mGroundNormal;
        }

        // Softer wheels yaw less: from the softest wheel factor at hardness 0 to full at hardness 1.
        const float wheelHardness = GetProcessedPhysIn()->mWheelHardness;
        const float softestWheelFactor = TheGlobalAttributeCollection::Get().physicswheels_default->SoftestWheelPowerslideSpinFactor();
#line 130
        XCORE_ASSERT(!(softestWheelFactor < 0.f || softestWheelFactor > 1.f));
        const Attrib::Gen::physics_surfaces &surface = *processedPhysIn->mSurfacePhysicsCollection;
        const rw::math::vpu::Vector3 yaw = processedPhysIn->mDeckAngularVelocity * surface.Powerslide_YawDamping()
                                         + angular_impulse * (surface.Powerslide_YawStrength() * ((1.0f - softestWheelFactor) * wheelHardness + softestWheelFactor));

        rw::math::vpu::Vector3 angularDisp = yaw * TheGlobalAttributeCollection::Get().physics_slide_default->AngularForceScalar();
        angularDisp = GetProcessedPhysIn()->mGroundNormal * rw::math::vpu::Dot(angularDisp, GetProcessedPhysIn()->mGroundNormal);
        GetSkateboard()->ApplyAngularDisplacementToDeck(angularDisp);

        const rw::math::vpu::Vector3 manualImpulse = manualEffect.mAngularDisplacement * TheGlobalAttributeCollection::Get().physics_manual_default->PowerSlideScalar();
        GetSkateboard()->ApplyAngularDisplacementToDeck(manualImpulse);
        GetSkateboard()->ApplyAngularDisplacementToDeck(antiFlipTorque);

        const Skateboard::SkateboardForce frontFoot = GetSkateboard()->Toolkit_CalcFrontFootForce(GetProcessedPhysIn()->mTimeOnGround, 0.0f);
        const Skateboard::SkateboardForce rearFoot = GetSkateboard()->Toolkit_CalcRearFootForce(GetProcessedPhysIn()->mTimeOnGround, 0.0f);
        const Skateboard::SkateboardForce powerslideforce = GetSkateboard()->ToolKit_CalcPowerSlideForce();

        Skateboard::SkateboardForce collisionForce;
        rw::math::vpu::Vector3 collisionTorque;
        if (GetSkateboard()->Toolkit_CalcCollisionForce(&collisionForce, &collisionTorque, NULL))
        {
            GetSkateboard()->AddSkateboardForce(kCollisionResponseForce, collisionForce);
        }
        else
        {
            GetSkateboard()->AddSkateboardForce(kFrontFootForce, frontFoot);
            GetSkateboard()->AddSkateboardForce(kRearFootForce, rearFoot);
            GetSkateboard()->AddSkateboardForce(kWallForce, wallForce);
            GetSkateboard()->AddSkateboardForce(kPowerSlideForce, powerslideforce);
        }
    }
}

/**
  \brief Checks for a ground wipeout after the physics step, and steers along the AI path when asked.
*/
// 0x82DC8468
void PhysState_SlideGround::UpdatePostPhysics()
{
    GetWipeout()->CheckForGroundWipeout();
    if (GetProcessedPhysIn()->mAIPhysicsInput.mDoAIAdjust)
    {
        GetSkateboard()->UpdateAIPathFollowing(TheGlobalAttributeCollection::Get().physics_ai_default);
    }
}

/// Checksums one member of the state and logs it under its name.
#define SLIDEGROUND_SYNC_VALUE(value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, #value, value))

/**
  \brief Logs the state for network synchronization checks.
  \param log  The sync log.
*/
// 0x82DC1068
void PhysState_SlideGround::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "PhysState_SlideGround", TableSyncToken::PUSH));

    SLIDEGROUND_SYNC_VALUE(mTargetSpeed);
    SLIDEGROUND_SYNC_VALUE(BoardIsFlipped);
    SLIDEGROUND_SYNC_VALUE(mPushScalar);
    SLIDEGROUND_SYNC_VALUE(mDampedTurn);

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef SLIDEGROUND_SYNC_VALUE

} // namespace Physics
} // namespace Sk8

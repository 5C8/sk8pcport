// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_GroundAnimation: the ground state driven by an animation: the board follows it, pushed by the feet,
/// braked and slid, and can jump.
#include "groundanimation.h"

#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboard.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/systems/physicsreckoning.h"
#include "physics/systems/physicstrajectoryselector.h"
#include "physics/systems/physicswipeout.h"
#include "scaffold/profiling/impl/profileimpl.h"

namespace Sk8 {
namespace Physics {

/**
  \brief Creates the state with no jump pending.
  \param input               The processed physics input.
  \param reckoning           The reckoning.
  \param skateboard          The skateboard.
  \param skeleton            The skeleton.
  \param wipeout             The wipeout detection.
  \param trajectorySelector  The trajectory selector.
*/
// 0x82DBF580
PhysState_GroundAnimation::PhysState_GroundAnimation(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector)
    : PhysicsState(input, reckoning, skateboard, skeleton, wipeout, trajectorySelector)
{
}

/**
  \brief Starts the state: no jump yet, physics truck tilt, deck volumes on, ground wipeouts.
*/
// 0x82DBF6B0
void PhysState_GroundAnimation::Enter()
{
    mJumpedThisFrame = false;
    mJumpVel = rw::math::vpu::GetVector3_Zero();
    GetSkeleton()->UsePhysicsTruckTilt();
    GetSkateboard()->EnableDeckVolumes();
    GetWipeout()->SetState(Wipeout::WIPEOUT_GROUND);
}

/**
  \brief Ends the state: no linear drag, the wheel material back; a jump taken this frame leaves with its
         velocity after one step of gravity, clamped as a jump.
*/
// 0x82DBF728
void PhysState_GroundAnimation::Exit()
{
    GetSkateboard()->SetLinearDrag(0.0f);
    GetSkateboard()->RestoreWheelMaterial();

    if (mJumpInfo.mDoJump)
    {
        rw::math::vpu::Vector3 vel = mJumpInfo.mNewVelocity + rw::math::vpu::Vector3(0.0f, GetProcessedPhysIn()->mGravity, 0.0f) * GetProcessedPhysIn()->mTimeDelta;
        vel = GetSkateboard()->Toolkit_ClampJumpVelocity(vel);
        GetSkateboard()->SetVelocity(vel);
    }
}

/**
  \brief One frame: ground reckoning with a fixed heading, the skateboard following the animation (its error
         added to the skeleton), then the board's own forces or jump.
*/
// 0x82DCF8D0
#line 60
void PhysState_GroundAnimation::Update()
{
    PROFILE_FUNCTION();

    mJumpedThisFrame = false;
    GetReckoning()->UpdateGroundStatesFixedHeading(GetProcessedPhysIn()->mGroundNormal, GetProcessedPhysIn()->mDynamicUpVector);
    GetSkeleton()->UpdateAnimatedSkateboard(GetProcessedPhysIn(), true);
    GetSkeleton()->AddSkateboardErrorToSkeleton();
    UpdateSkateboard();
}

/**
  \brief Moves the board: a ground jump launches it (and the trajectory selector with it); otherwise a
         collision response, or the feet, slide friction and braking forces and the linear drag.
*/
// 0x82DCEB80
#line 73
void PhysState_GroundAnimation::UpdateSkateboard()
{
    PROFILE_FUNCTION();

    GetSkateboard()->UpdateSteeringTilt(0.0f);
    GetSkateboard()->SetWheelMaterialForSurface();

    mJumpInfo = GetSkateboard()->Toolkit_CalcGroundJump();
    if (mJumpInfo.mDoJump)
    {
        const rw::math::vpu::Vector3 newVelocity = mJumpInfo.mNewVelocity;
        GetSkateboard()->SetVelocity(newVelocity);
        mJumpedThisFrame = true;
        GetSkateboard()->SetLinearDrag(0.0f);

        TrajectoryLaunchInfo launchInfo;
        GetSkeleton()->GetLaunchInfo(launchInfo);
        launchInfo.startVel = mJumpInfo.mNewVelocity;
        launchInfo.playerJumped = true;
        GetTrajectorySelector()->Launch(launchInfo);
        GetTrajectorySelector()->Update();
        mJumpVel = GetTrajectorySelector()->GetLaunchVel();
    }
    else
    {
        const Skateboard::SkateboardForce frontFoot = GetSkateboard()->Toolkit_CalcFrontFootForce(1.0f, 0.0f);
        const Skateboard::SkateboardForce rearFoot = GetSkateboard()->Toolkit_CalcRearFootForce(1.0f, 0.0f);
        const Skateboard::SkateboardForce brakeForce = GetSkateboard()->Toolkit_CalcBraking();
        const Skateboard::SkateboardForce slideFriction = GetSkateboard()->ToolKit_CalcSlideFriction(GetProcessedPhysIn()->mStateTimer);
        const float linearDrag = GetSkateboard()->Toolkit_CalcLinearDrag();

        Skateboard::SkateboardForce collisionForce;
        rw::math::vpu::Vector3 torque;
        if (GetSkateboard()->Toolkit_CalcCollisionForce(&collisionForce, &torque, NULL))
        {
            GetSkateboard()->AddSkateboardForce(kCollisionResponseForce, collisionForce);
        }
        else
        {
            GetSkateboard()->AddSkateboardForce(kFrontFootForce, frontFoot);
            GetSkateboard()->AddSkateboardForce(kRearFootForce, rearFoot);
            GetSkateboard()->AddSkateboardForce(kSlideFrictionForce, slideFriction);
            GetSkateboard()->AddSkateboardForce(kBrakeForce, brakeForce);
            GetSkateboard()->SetLinearDrag(linearDrag);
        }
    }
}

/**
  \brief Checks for an animated ground wipeout after the physics step.
*/
// 0x82DBE160
void PhysState_GroundAnimation::UpdatePostPhysics()
{
    GetWipeout()->CheckForAnimatedGroundWipeout();
}

/**
  \brief Predicts the deck as the base state does.
  \return The predicted deck transform.
*/
// 0x82DBF870
rw::math::vpu::Matrix44Affine PhysState_GroundAnimation::PredictFutureOfDeck() const
{
    return PhysicsState::PredictFutureOfDeck();
}

/**
  \brief Reports a jump taken this frame.
  \param physOut_outArg  The output to fill.
*/
// 0x82DBF8B0
void PhysState_GroundAnimation::FillPhysOut(PhysOut *physOut_outArg) const
{
    if (mJumpedThisFrame)
    {
        physOut_outArg->GetAir()->SetStateTriggeredJump(true);
        physOut_outArg->GetAir()->SetStateIntendedJumpVel(mJumpVel);
    }
}

} // namespace Physics
} // namespace Sk8

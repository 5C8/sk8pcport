// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_Nonspecific: a state with no specific behaviour: keeps the board under the skater with its weight
/// and anti-flip torque, and jumps as off a grind.
#include "nonspecific.h"

#include "grind_common.h"

#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboard.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/systems/grindexits.h"
#include "physics/systems/physicsreckoning.h"
#include "scaffold/core/confman/consolevar.h"

namespace Sk8 {
namespace Physics {

static cVarFloatRef kNonspecificSideJumpScalar("Physics_States_Nonspecific", "kNonspecificSideJumpScalar", "Side Jump Scalar", 0.7f, 0.0, 1.0, NULL);
static cVarFloatRef kNonspecificReckoningSmoothness("Physics_States_Nonspecific", "kNonspecificReckoningSmoothness", "Reckoning Smoothness", 0.98f, 0.0, 1.0, NULL);
static cVarFloatRef kPlayerWeight("Debug_Physics_States_Nonspecific", "kPlayerWeight", "Player Weight", 40.0, 0.0, 200.0, NULL);

/**
  \brief Starts the state: no jump yet, physics truck tilt, no body spin, no board animation.
*/
// 0x82DC28C8
void PhysState_Nonspecific::Enter()
{
    mJumpedThisFrame = false;
    mJumpVel = rw::math::vpu::GetVector3_Zero();
    GetSkeleton()->UsePhysicsTruckTilt();
    GetReckoning()->ResetBodySpin();
    GetSkateboard()->DisableBoardAnimation();
}

/**
  \brief Nothing to tear down when the state ends.
*/
// 0x82DBE938
void PhysState_Nonspecific::Exit()
{
}

/**
  \brief One frame: a jump launches the board as off a grind; otherwise the skeleton and board are updated.
         The reckoning follows the deck as in a grind.
*/
// 0x82DCDFB8
void PhysState_Nonspecific::Update()
{
    ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
    mJumpedThisFrame = false;

    if (processedPhysIn->mStartJump)
    {
        mJumpVel = mGrindJumper->LaunchSkateboard(kNonspecificSideJumpScalar, PhysState_Grind_Common::GetCommonVerticalJump());
        mJumpedThisFrame = true;
    }
    else
    {
        GetSkeleton()->UpdateGroundSkateboard(processedPhysIn);
        UpdateSkateboard();
    }

    GetReckoning()->UpdateGrindStates(GetProcessedPhysIn()->mDeckTransform.yAxis, GetProcessedPhysIn()->mDeckTransform.zAxis, kNonspecificReckoningSmoothness);
}

/**
  \brief Moves the board: no steering tilt, the physics error, the anti-flip torque and the skater's weight.
*/
// 0x82DCAAB0
void PhysState_Nonspecific::UpdateSkateboard()
{
    GetSkateboard()->UpdateSteeringTilt(0.0f);
    GetSkateboard()->UpdatePhysicsError();
    const rw::math::vpu::Vector3 antiFlipTorque = GetSkateboard()->ToolKit_AntiFlipTorque();
    GetSkateboard()->ApplyAngularDisplacementToDeck(antiFlipTorque);
    ApplyPlayerWeight();
}

/**
  \brief Pushes the deck down along the up vector by the skater's weight.
*/
// 0x82DC2938
void PhysState_Nonspecific::ApplyPlayerWeight()
{
    const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
    const rw::math::vpu::Vector3 force = processedPhysIn->mUpVector * -kPlayerWeight;
    GetSkateboard()->ApplyWorldSpaceForceToDeck(force, processedPhysIn->mDeckTransform.wAxis);
}

/**
  \brief Predicts the deck as the base state does.
  \return The predicted deck transform.
*/
// 0x82DC29D8
rw::math::vpu::Matrix44Affine PhysState_Nonspecific::PredictFutureOfDeck() const
{
    return PhysicsState::PredictFutureOfDeck();
}

/**
  \brief Reports a jump taken this frame.
  \param physOut_outArg  The output to fill.
*/
// 0x82DC2A18
void PhysState_Nonspecific::FillPhysOut(PhysOut *physOut_outArg) const
{
    if (mJumpedThisFrame)
    {
        physOut_outArg->GetAir()->SetStateTriggeredJump(true);
        physOut_outArg->GetAir()->SetStateIntendedJumpVel(mJumpVel);
    }
}

} // namespace Physics
} // namespace Sk8

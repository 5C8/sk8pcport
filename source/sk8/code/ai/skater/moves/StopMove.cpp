// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StopMove: the AI move that brakes a skater to a stop and holds the board where it stopped.

#include "stopmove.h"

#include "ai/skater/aicontroller.h"
#include "entity/actor.h"
#include "entity/intents.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/physdata.h"
#include "state/content/skaterintentnames.h"

namespace Sk8 {
namespace AI {
AIProcessID StopMove::mAIProcessID;

/**
  \brief Creates the move for a controller: identity deck transform, full braking.
  \param controller  The AI controller the move runs on.
*/
// 0x82808BA0
#line 13
StopMove::StopMove(AIController *controller)
: Move(controller),
  mDeckTransform(rw::math::vpu::GetMatrix44Affine_Identity()),
  mBrakingAmount(1.0f)
{
}

/// Back to the identity deck transform and full braking.
// 0x827FAF18
#line 19
void StopMove::Reset()
{
    mDeckTransform = rw::math::vpu::GetMatrix44Affine_Identity();
    mBrakingAmount = 1.0f;
}

/// Starts the move: takes the skateboard's current transform as the one to hold.
// 0x827FAF88
#line 27
void StopMove::OnBegin()
{
    mDeckTransform = mAIController->GetActor()->GetPhysOut()->GetSkateboardReckoning()->GetTransform();
}

/**
  \brief Updates the move (all the work is in OnUpdateActionGraphIntent).
  \param dT  Time step (unused).
  \return    True (the move keeps running).
*/
// 0x827FB020
#line 33
bool StopMove::OnUpdate(const float dT)
{
    return true;
}

/**
  \brief Brakes, and holds the board: without the skater's local world loaded the board is pinned to the held
         transform with no velocity; with it the physics stops the board and the move only follows its transform.
  \param intents  The intents to fill (the brake intent).
  \param aiOut    The AI output (unused).
*/
// 0x8283A8B0
#line 38
void StopMove::OnUpdateActionGraphIntent(Sk8::Intents *intents, AIOut *aiOut)
{
    (*intents)[Sk8::Skater::BrakeIntent] = mBrakingAmount;

    Sk8::Actor *actor = mAIController->GetActor();
    if (!mAIController->GetLocalWorldIsLoaded())
    {
        Sk8::Physics::AIPhysicsInput aiPhysicsInput;
        aiPhysicsInput.mDesiredDeckTransform = mDeckTransform;
        aiPhysicsInput.mDesiredDeckVelocity = rw::math::vpu::GetVector3_Zero();
        aiPhysicsInput.mDoAIAdjust = true;
        aiPhysicsInput.mDoDeckPosition = true;
        aiPhysicsInput.mDoDeckOrientation = true;
        aiPhysicsInput.mDoDeckVelocity = true;
        actor->ApplyAIPhysicsInput(aiPhysicsInput);
    }
    else
    {
        mDeckTransform = actor->GetPhysOut()->GetSkateboardReckoning()->GetTransform();
    }
}

/**
  \brief Sets how hard the skater brakes.
  \param amount  The braking amount, 0 to 1.

  Binary bug, kept: the range assert checks the old mBrakingAmount instead of the new amount.
*/
// 0x827FB030
#line 65
void StopMove::SetBrakingAmount(const float amount)
{
    XCORE_ASSERT_MSG(mBrakingAmount >= 0.0f && mBrakingAmount <= 1.0f, "Braking amount must be between 0.0 and 1.0.");
    mBrakingAmount = amount;
}

} // namespace AI
} // namespace Sk8

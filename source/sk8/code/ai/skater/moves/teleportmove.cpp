// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TeleportMove: the AI move that teleports a skater to a transform.

#include "teleportmove.h"

#include "ai/skater/aicontroller.h"
#include "entity/actor.h"
#include "generated/eventsys/messages/cmsgteleport.h"
#include "sim/sim.h"

namespace Sk8 {
namespace AI {
AIProcessID TeleportMove::mAIProcessID;

/**
  \brief Creates the move for a controller, teleporting to the identity transform until SetTeleportMatrix is called.
  \param controller  The AI controller the move runs on.
*/
// 0x827FB0D8
#line 15
TeleportMove::TeleportMove(AIController *controller)
: Move(controller),
  mTeleportMatrix(rw::math::vpu::GetMatrix44Affine_Identity())
{
}

/// Sets the transform to teleport the skater to.
// 0x827FB198
#line 20
void TeleportMove::SetTeleportMatrix(const rw::math::vpu::Matrix44Affine &teleportMatrix)
{
    mTeleportMatrix = teleportMatrix;
}

/// Starts the move: asks the simulation to teleport the skater (cMsgTeleport).
// 0x82823E68
#line 25
void TeleportMove::Begin()
{
    cMsgTeleport msg(mTeleportMatrix);
    TheSimulation::Get().GetBroadcaster().SendMsg(msg);
}

/**
  \brief Updates the move until the skater has arrived.
  \param dT  Time step (unused).
  \return    True while the skater is more than 1 unit from the teleport position.
*/
// 0x827FB1E0
#line 31
bool TeleportMove::OnUpdate(const float dT)
{
    const float distanceSquared = rw::math::vpu::MagnitudeSquared(mAIController->GetActor()->GetPosition() - mTeleportMatrix.wAxis);
    if (distanceSquared > 1.0f)
        return true;

    return false;
}

} // namespace AI
} // namespace Sk8

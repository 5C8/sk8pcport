// (c) Electronic Arts. All Rights Reserved.

/// \file
/// WanderBehavior: the AI behavior that lets a skater follow the nearest ambient AI path.

#include "wanderbehavior.h"

#include "ai/aipaths/aipathmanager.h"
#include "ai/skater/aicontroller.h"
#include "ai/skater/moves/followpathmove.h"
#include "entity/actor.h"

namespace Sk8 {
namespace AI {

AIProcessID WanderBehavior::mAIProcessID;

/**
  \brief Creates the behavior for a controller.
  \param controller  The AI controller the behavior runs on.
*/
// 0x827FAA48
WanderBehavior::WanderBehavior(AIController *controller)
: Behavior(controller)
{
}

/**
  \brief Starts wandering: clears the controller's moves and, when an AI path is near the skater, pushes a follow
         path move that branches at random and keeps to the path manager's ambient paths.
*/
// 0x8283A5D0
#line 18
void WanderBehavior::OnBegin()
{
    DoClearMoveStack();

    Sk8::AIPath::PathManager &pathManager = Sk8::AIPath::ThePathManager::Get();
    Sk8::AIPath::PathQueryResult queryResult;

    // The controller is asserted only here, after DoClearMoveStack has used it (as in the binary); the asserts sit on
    // the lines the binary reports (27 and 33).
    XCORE_ASSERT(mAIController);
    if (pathManager.GetNearestPath(mAIController->GetActor()->GetPosition(), &queryResult, Sk8::AIPath::ePathQueryTypeAny,
                                   NULL, NULL))
    {
        FollowPathMove *move = static_cast<FollowPathMove *>(DoPushMove<FollowPathMove>());

        XCORE_ASSERT(move);
        if (move != NULL)
        {
            move->SetBranchMode(PathFollowing::eBranchMode_BranchRandom);
            move->SetFilter(pathManager.GetAmbientFilter());
        }
    }
}

/**
  \brief Stops wandering: pops the follow path move.
*/
// 0x82808A38
void WanderBehavior::OnEnd()
{
    DoPopMove();
}

} // namespace AI
} // namespace Sk8

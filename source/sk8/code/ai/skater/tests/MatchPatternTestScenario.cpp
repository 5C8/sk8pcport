// (c) Electronic Arts. All Rights Reserved.

/// \file
/// MatchPatternTestScenario: debug test that spawns an AI skater on the test path matching a trick pattern.

#include "matchpatterntestscenario.h"

#include "ai/aipaths/aipath.h"
#include "ai/aipaths/aipathmanager.h"
#include "ai/skater/aicontroller.h"
#include "ai/skater/aiskatermanager.h"
#include "ai/skater/behaviors/followpathbehavior.h"
#include "ai/skater/move.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "generated/eventsys/messages/cmsgteleport.h"
#include "score/trickscoringsettings.h"
#include "sim/sim.h"
namespace Sk8 {
namespace AI {
AIProcessID MatchPatternTestScenario::mAIProcessID;

/**
  \brief Creates the scenario with the trick pattern it looks for: a manual followed by a flip trick.
*/
// 0x827FB410
#line 19
MatchPatternTestScenario::MatchPatternTestScenario()
{
    // Constructed but never used (its constructor and destructor still run in the binary).
    Sk8::Score::TrickScoringSettings settings("inwardheelflip");

    mTrickPattern.SetLength(2);
    mTrickPattern.SetItem(0, Sk8::Score::eTrickPatterMatchTypeTrickType, Sk8::Score::eTrickTypeManual);
    mTrickPattern.SetItem(1, Sk8::Score::eTrickPatterMatchTypeTrickType, Sk8::Score::eTrickTypeFlip);
}

/**
  \brief Starts the test: loads test set 3, finds the path of that set matching the trick pattern, spawns a test
         AI skater at its first node and teleports the player to a fixed spot.
*/
// 0x82837490
#line 31
void MatchPatternTestScenario::OnBegin()
{
    AISkaterManager &aiSkaterManager = TheAISkaterManager::Get();
    Sk8::AIPath::PathManager &pathManager = Sk8::AIPath::ThePathManager::Get();

    pathManager.LoadStaticTestPaths(3);

    // Any path of test set 3.
    Sk8::AIPath::AIPathID filterID;
    filterID.SetProgressionPath(Sk8::Challenge::PP_TEST);
    filterID.SetTestIndex(3);
    filterID.SetSuffix(Sk8::AIPath::AIPathID::GetWildcardSuffix());

    // The binary reports the asserts below on lines 48 and 52.

#line 48
    XCORE_ASSERT(pathManager.GetAIPathIDMatchingTrickPattern( mTrickPattern, 0, mPathID, &filterID, true ));

    Sk8::AIPath::Path *path = pathManager.GetAIPath(mPathID);

    XCORE_ASSERT_MSG(path != NULL, "Cannot find path");

    const rw::math::vpu::Matrix44Affine spawnMatrix = path->GetNode(0)->GetMatrix();
    aiSkaterManager.SpawnAISkater(spawnMatrix, aiSkaterManager.GetFirstUnusedPlayerIDForAI(1), AC_TEST_SCENARIO, "default", Schema::eMarqueeRecipe_None);

    const rw::math::vpu::Matrix44Affine playerMatrix(rw::math::vpu::GetVector3_XAxis(), rw::math::vpu::GetVector3_YAxis(),
                                                     rw::math::vpu::GetVector3_ZAxis(),
                                                     rw::math::vpu::Vector3(-5.9f, 1.0f, -10.674f));
    cMsgTeleport msg(playerMatrix);
    TheSimulation::Get().GetBroadcaster().SendMsg(msg);
}

/// Ends the test (nothing to undo).
// 0x827FB590
#line 65
void MatchPatternTestScenario::OnEnd()
{
}

/**
  \brief Gives every test AI skater without a behavior a follow path behavior on the matched path, following the
         trick pattern and branching by ambition level.
  \param dT  Time step (unused).
  \return    True (the test keeps running).
*/
// 0x82823F90
#line 69
bool MatchPatternTestScenario::OnUpdate(const float dT)
{
    for (int i = 0; i < static_cast<int>(TheSimulation::Get().GetSkaterManager().GetCount()); ++i)
    {
        AIController *aiController = TheSimulation::Get().GetSkaterManager().GetActor(i)->GetAIController();
        if (aiController != NULL && aiController->GetClientType() == AC_TEST_SCENARIO && aiController->GetBehavior() == NULL)
        {
            FollowPathBehavior *followPathBehavior = static_cast<FollowPathBehavior *>(aiController->SetBehavior<FollowPathBehavior>());
            followPathBehavior->SetPathID(mPathID);
            followPathBehavior->SetTrickPattern(mTrickPattern);
            followPathBehavior->SetTrickSwapMode(PathFollowing::eTrickSwapMode_FollowTrickPattern);
            followPathBehavior->SetBranchMode(PathFollowing::eBranchMode_AmbitionLevel);
        }
    }

    return true;
}

} // namespace AI
} // namespace Sk8

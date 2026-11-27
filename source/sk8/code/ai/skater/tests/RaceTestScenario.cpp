// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RaceTestScenario: debug test that races three AI skaters along the paths of test set 2.

#include "racetestscenario.h"

#include "ai/aipaths/aipath.h"
#include "ai/aipaths/aipathalias.h"
#include "ai/aipaths/aipathmanager.h"
#include "ai/pathcontroller.h"
#include "ai/skater/aicontroller.h"
#include "ai/skater/aiskatermanager.h"
#include "ai/skater/behaviors/racebehavior.h"
#include "ai/skater/skaterprofile.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "generated/eventsys/messages/cmsgteleport.h"
#include "sim/sim.h"

namespace Sk8 {
namespace AI {
AIProcessID RaceTestScenario::mAIProcessID;

enum
{
    kRaceSkaterCount = 3,           ///< AI skaters raced, one per path suffix 0 to 2 of test set 2.
    kStartLineUpdateCount = 300,    ///< Updates the skaters wait at the start line.
    kRaceEndUpdateCount = 3900,     ///< Updates after which the race ends.
};

/// Creates the scenario with an empty path filter.
// 0x8281A050
#line 18
RaceTestScenario::RaceTestScenario()
{
}

/**
  \brief Starts the test: loads test set 2, spawns one test AI skater at the first node of each of its paths
         (suffixes 0 to 2), teleports the player to a fixed spot and restarts the update count.
*/
// 0x828377C0
#line 22
void RaceTestScenario::OnBegin()
{
    AISkaterManager &aiSkaterManager = TheAISkaterManager::Get();
    Sk8::AIPath::PathManager &pathManager = Sk8::AIPath::ThePathManager::Get();

    pathManager.LoadStaticTestPaths(2);

    // The race follows the paths of test set 2.
    Sk8::AIPath::AIPathID raceID;
    raceID.SetProgressionPath(Sk8::Challenge::PP_TEST);
    raceID.SetTestIndex(2);
    raceID.SetSuffix(0xFF);
    mFilter.AddPathID(raceID);

    int skaterID = 0;
    for (unsigned int suffix = 0; suffix < kRaceSkaterCount; ++suffix)
    {
        raceID.SetSuffix(static_cast<unsigned short>(suffix));

        Sk8::AIPath::Path *path = pathManager.GetAIPath(raceID);

        // The binary reports the assert below on line 50.

#line 50
        XCORE_ASSERT_MSG(path != NULL, "Cannot find path");

        const rw::math::vpu::Matrix44Affine spawnMatrix = path->GetNode(0)->GetMatrix();
        skaterID = aiSkaterManager.GetFirstUnusedPlayerIDForAI(skaterID + 1);
        aiSkaterManager.SpawnAISkater(spawnMatrix, skaterID, AC_TEST_SCENARIO, "default", Schema::eMarqueeRecipe_None);
    }

    const rw::math::vpu::Matrix44Affine playerMatrix(rw::math::vpu::GetVector3_XAxis(), rw::math::vpu::GetVector3_YAxis(),
                                                     rw::math::vpu::GetVector3_ZAxis(),
                                                     rw::math::vpu::Vector3(-5.9f, 1.0f, -10.674f));
    cMsgTeleport msg(playerMatrix);
    TheSimulation::Get().GetBroadcaster().SendMsg(msg);

    mUpdateCount = 0;
}

/// Ends the test (nothing to undo).
// 0x827FB598
#line 66
void RaceTestScenario::OnEnd()
{
}

/**
  \brief Runs the race on every test AI skater: for kStartLineUpdateCount updates they get a race behavior (lap
         race, start line, the scenario's filter; a positive gesture when their profile celebrates), then they
         race until kRaceEndUpdateCount, then the race ends.
  \param dT  Time step (unused).
  \return    True (the test keeps running).
*/
// 0x8283B180
#line 70
bool RaceTestScenario::OnUpdate(const float dT)
{
    ++mUpdateCount;

    for (int i = 0; i < static_cast<int>(TheSimulation::Get().GetSkaterManager().GetCount()); ++i)
    {
        AIController *aiController = TheSimulation::Get().GetSkaterManager().GetActor(i)->GetAIController();
        if (aiController != NULL && aiController->GetClientType() == AC_TEST_SCENARIO)
        {
            if (mUpdateCount < kStartLineUpdateCount)
            {
                if (aiController->GetBehavior() == NULL)
                {
                    aiController->TriggerGesture(eGestureTypePositive);

                    RaceBehavior *raceBehavior = static_cast<RaceBehavior *>(aiController->SetBehavior<RaceBehavior>());
                    raceBehavior->SetLapRace(true);
                    raceBehavior->SetRaceState(RaceBehavior::eRaceState_StartLine);
                    raceBehavior->SetFilter(&mFilter);
                }
            }
            else if (mUpdateCount < kRaceEndUpdateCount)
            {
                static_cast<RaceBehavior *>(aiController->GetBehavior())->SetRaceState(RaceBehavior::eRaceState_Racing);
            }
            else
            {
                static_cast<RaceBehavior *>(aiController->GetBehavior())->SetRaceState(RaceBehavior::eRaceState_Ended);
            }
        }
    }

    return true;
}

} // namespace AI
} // namespace Sk8

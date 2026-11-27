// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::AIPathTestScenariosMenu: debug menu of the AI path test scenarios and the simple soak test.

#include "aipathtestscenariosmenu.h"

#include "ai/aipaths/aipathmanager.h"
#include "ai/skater/aiskatermanager.h"
#include "ai/skater/tests/matchpatterntestscenario.h"
#include "ai/skater/tests/racetestscenario.h"
#include "be/bestates/spotchallenge/bestate_spotchallenge.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "fe/fe.h"
#include "sim/sim.h"

namespace Sk8 {
namespace AIPath {

/**
    \brief Builds the items, then lays the menu out.
*/
// 0x828050C8
AIPathTestScenariosMenu::AIPathTestScenariosMenu()
    : mTitleItem("AI Paths | Test scenarios"),
      mSpaceItem(10),
      mTestRaceBehaviorItem(MC_TestRaceBehavior, "Test race behavior", 0),
      mTestMatchPatternItem(MC_TestMatchPattern, "Test match pattern", 0),
      mListDeadEndPathsItem(MC_ListDeadEndPaths, "List deadend paths", 0),
      mTeleportToWorstDeadEndPathItem(MC_TeleportToWorstDeadEndPath, "Teleport to worst deadend path", 0),
      mSimpleSoakTestItem(MC_SimpleSoakTest, "Simple Soaktest", 0),
      mCachedShowMedicalBillValue(true),
      mCachedShowJackedOverlayValue(true),
      mCachedNewSpotScreenValue(true),
      mCachedSkateZoneMessageValue(true)
{
    Setup();
}

// 0x827F7A28
AIPathTestScenariosMenu::~AIPathTestScenariosMenu()
{
}

/// Adds the items in display order.
// 0x827F7AC0
void AIPathTestScenariosMenu::Setup()
{
    remAllItems();
    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);
    addItem(&mTestRaceBehaviorItem, -1);
    addItem(&mTestMatchPatternItem, -1);
    addItem(&mListDeadEndPathsItem, -1);
    addItem(&mTeleportToWorstDeadEndPathItem, -1);
    addItem(&mSimpleSoakTestItem, -1);
}

/**
    \brief Starts a test scenario, lists or teleports to the dead end paths, or toggles the simple soak
    test.

    The soak test hands the local skater to the AI, following the universal filter path, and switches
    off the screens that would interrupt it (medical bill, jacked overlay, new spot, no-skate-zone
    message); run again while the AI drives (or with no local actor) it stops and restores them.
    \param item  The command item.
    \param arg   Unused.
    \return      MIR_ExitMenu for every command, else MIR_Null.
*/
// 0x82829C80
tMIR AIPathTestScenariosMenu::onCommand(cMenuItem *item, int arg)
{
    tMIR result = MIR_Null;
    AI::AISkaterManager &aiSkaterManager = AI::TheAISkaterManager::Get();

    switch (item->getID())
    {
    case MC_TestRaceBehavior:
        aiSkaterManager.StartTestScenario<AI::RaceTestScenario>();
        result = MIR_ExitMenu;
        break;

    case MC_TestMatchPattern:
        aiSkaterManager.StartTestScenario<AI::MatchPatternTestScenario>();
        result = MIR_ExitMenu;
        break;

    case MC_ListDeadEndPaths:
        ThePathManager::Get().ListDeadEndPaths();
        result = MIR_ExitMenu;
        break;

    case MC_TeleportToWorstDeadEndPath:
        ThePathManager::Get().TeleportToWorstDeadEndPath();
        result = MIR_ExitMenu;
        break;

    case MC_SimpleSoakTest:
    {
        PathManager &pathManager = ThePathManager::Get();
        SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
        const int localPlayerID = skaterManager.GetLocalIndex();
        Actor *localActor = skaterManager.GetActor(localPlayerID);

        if (localActor != NULL && localActor->GetAIController() == NULL)
        {
            aiSkaterManager.SetPlayerToFollowPath(localPlayerID, true, pathManager.GetUniversalFilterPathID());

            mCachedShowMedicalBillValue = FE::TrickDisplayManager::GetShowMedicalBillConfVar();
            mCachedShowJackedOverlayValue = FE::TrickDisplayManager::GetShowJackedOverlayConfVar();
            mCachedNewSpotScreenValue = BackEndState_SpotChallenge::GetShowNewSpotFoundScreenConfVar();
            mCachedSkateZoneMessageValue = FE::FrontEndManager::GetShowNoSkateZoneMessageConfVar();
            FE::TrickDisplayManager::SetShowMedicalBillConfVar(false);
            FE::TrickDisplayManager::SetShowJackedOverlayConfVar(false);
            BackEndState_SpotChallenge::SetShowNewSpotFoundScreenConfVar(false);
            FE::FrontEndManager::SetShowNoSkateZoneMessageConfVar(false);
        }
        else
        {
            aiSkaterManager.SetPlayerToIgnorePath(localPlayerID);

            FE::TrickDisplayManager::SetShowMedicalBillConfVar(mCachedShowMedicalBillValue);
            FE::TrickDisplayManager::SetShowJackedOverlayConfVar(mCachedShowJackedOverlayValue);
            BackEndState_SpotChallenge::SetShowNewSpotFoundScreenConfVar(mCachedNewSpotScreenValue);
            FE::FrontEndManager::SetShowNoSkateZoneMessageConfVar(mCachedSkateZoneMessageValue);
        }

        result = MIR_ExitMenu;
        break;
    }
    }

    return result;
}

} // namespace AIPath
} // namespace Sk8

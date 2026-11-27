// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::AIPathSkaterMenu: debug menu of the NPC (test AI) skater settings.

#include "aipathskatermenu.h"

#include "ai/aipaths/aipathmanager.h"
#include "ai/skater/aiskatermanager.h"
#include "entity/SkaterManager.h"
#include "sim/sim.h"

namespace Sk8 {
namespace AIPath {

/**
    \brief Builds the items, then lays the menu out.
*/
// 0x82804D78
AIPathSkaterMenu::AIPathSkaterMenu()
    : mTitleItem("AI Paths | NPC Skater settings"),
      mSpaceItem(10),
      mNPCSkaterCountItem(MC_NPCSkaterCount, &mNPCSkaterCount, 0, 5, "NPC skater count:"),
      mNPCSkatersFollowPathItem(MC_NPCSkatersFollowPathItem, &mNPCSkatersFollowPath, "NPC skaters follow nearby paths:", "ON", "OFF"),
      mPlayerFollowsPathItem(MC_PlayerFollowsPathItem, &mPlayerFollowsPath, "Player follows nearby paths:", "ON", "OFF"),
      mNPCSkaterCount(0),
      mNPCSkatersFollowPath(false),
      mPlayerFollowsPath(false)
{
    Setup();
}

// 0x827F7788
AIPathSkaterMenu::~AIPathSkaterMenu()
{
}

/// Adds the items in display order.
// 0x827F7808
void AIPathSkaterMenu::Setup()
{
    remAllItems();
    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);
    addItem(&mNPCSkaterCountItem, -1);
    addItem(&mNPCSkatersFollowPathItem, -1);
    addItem(&mPlayerFollowsPathItem, -1);
}

/**
    \brief Reads the requested NPC skater count and whether the NPC skaters and the local player
    follow the paths the universal filter selects.
*/
// 0x82820810
void AIPathSkaterMenu::UpdateState()
{
    AI::AISkaterManager &skaterManager = AI::TheAISkaterManager::Get();
    const PathManager &pathManager = ThePathManager::Get();
    const int localPlayerID = TheSimulation::Get().GetSkaterManager().GetLocalIndex();

    mNPCSkaterCount = skaterManager.GetRequestedTestSkaterCount();
    mNPCSkatersFollowPath = skaterManager.IsTestAIFollowingPath(pathManager.GetUniversalFilterPathID());
    mPlayerFollowsPath = skaterManager.IsPlayerFollowingPath(localPlayerID, pathManager.GetUniversalFilterPathID());
}

/**
    \brief Refreshes the items when the menu opens.
    \param parent  The menu system.
*/
// 0x82820958
void AIPathSkaterMenu::onGainFocus(cMenuSys *parent)
{
    cMenu::onGainFocus(parent);
    UpdateState();
}

/// The menu has no command items.
// 0x827F78A8
tMIR AIPathSkaterMenu::onCommand(cMenuItem *item, int arg)
{
    return MIR_Null;
}

/**
    \brief Applies a changed item to the AI skater manager: the NPC skater count, or whether the NPC
    skaters or the local player follow the paths the universal filter selects.
    \param item  The changed item.
*/
// 0x828298C8
void AIPathSkaterMenu::onChange(cMenuItem *item)
{
    AI::AISkaterManager &skaterManager = AI::TheAISkaterManager::Get();
    const PathManager &pathManager = ThePathManager::Get();

    switch (item->getID())
    {
    case MC_NPCSkaterCount:
        skaterManager.SetTestAICount(mNPCSkaterCount);
        break;

    case MC_NPCSkatersFollowPathItem:
        if (mNPCSkatersFollowPath)
            skaterManager.SetTestAIToFollowPath(pathManager.GetUniversalFilterPathID());
        else
            skaterManager.SetTestAIToIgnorePath();
        break;

    case MC_PlayerFollowsPathItem:
    {
        const int localPlayerID = TheSimulation::Get().GetSkaterManager().GetLocalIndex();

        if (mPlayerFollowsPath)
            skaterManager.SetPlayerToFollowPath(localPlayerID, mPlayerFollowsPath, pathManager.GetUniversalFilterPathID());
        else
            skaterManager.SetPlayerToIgnorePath(localPlayerID);
        break;
    }
    }
}

} // namespace AIPath
} // namespace Sk8

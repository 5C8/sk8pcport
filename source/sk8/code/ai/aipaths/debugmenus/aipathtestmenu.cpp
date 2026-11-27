// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::AIPathTestMenu: debug menu to test one AI path with NPC skaters, the player and test obstacles.

#include "aipathtestmenu.h"

#include "ai/skater/aiskatermanager.h"
#include "entity/SkaterManager.h"
#include "sim/sim.h"

namespace Sk8 {
namespace AIPath {

/**
    \brief Builds the items, then lays the menu out.
*/
// 0x82804F20
AIPathTestMenu::AIPathTestMenu()
    : mTitleItem("AI Paths | Browse | Test Path"),
      mSpaceItem(10),
      mNPCSkaterCountItem(MC_NPCSkaterCount, &mNPCSkaterCount, 0, 5, "NPC skater count:"),
      mNPCSkatersFollowPathItem(MC_NPCSkatersFollowPathItem, &mNPCSkatersFollowPath, "NPC skaters follow THIS path:", "ON", "OFF"),
      mPlayerFollowsPathItem(MC_PlayerFollowsPathItem, &mPlayerFollowsPath, "Player follows THIS path:", "ON", "OFF"),
      mSpawnTestObstaclesItem(MC_SpawnTestObstacles, "Spawn test obstacles on this path", 0),
      mUnspawnTestObstaclesItem(MC_UnspawnTestObstacles, "Unspawn test obstacles", 0),
      mNPCSkaterCount(0),
      mNPCSkatersFollowPath(false),
      mPlayerFollowsPath(false)
{
    Setup();
}

// 0x827F78B8
AIPathTestMenu::~AIPathTestMenu()
{
}

/// Adds the items in display order.
// 0x827F7950
void AIPathTestMenu::Setup()
{
    remAllItems();
    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);
    addItem(&mNPCSkaterCountItem, -1);
    addItem(&mNPCSkatersFollowPathItem, -1);
    addItem(&mPlayerFollowsPathItem, -1);
    addItem(&mSpawnTestObstaclesItem, -1);
    addItem(&mUnspawnTestObstaclesItem, -1);
}

/**
    \brief Reads the requested NPC skater count and whether the NPC skaters and the local player
    follow the menu's path.
*/
// 0x828209A0
void AIPathTestMenu::UpdateState()
{
    AI::AISkaterManager &skaterManager = AI::TheAISkaterManager::Get();
    const int localPlayerID = TheSimulation::Get().GetSkaterManager().GetLocalIndex();

    mNPCSkaterCount = skaterManager.GetRequestedTestSkaterCount();
    mNPCSkatersFollowPath = skaterManager.IsTestAIFollowingPath(mAIPathID);
    mPlayerFollowsPath = skaterManager.IsPlayerFollowingPath(localPlayerID, mAIPathID);
}

/**
    \brief Refreshes the items when the menu opens.
    \param parent  The menu system.
*/
// 0x82820AB0
void AIPathTestMenu::onGainFocus(cMenuSys *parent)
{
    cMenu::onGainFocus(parent);
    UpdateState();
}

/**
    \brief Spawns test obstacles on the menu's path, or removes them.
    \param item  The command item.
    \param arg   Unused.
    \return      MIR_Null.
*/
// 0x82829A70
tMIR AIPathTestMenu::onCommand(cMenuItem *item, int arg)
{
    AI::TestObstacleManager &testObstacleManager = AI::TheAISkaterManager::Get().GetTestObstacleManager();

    switch (item->getID())
    {
    case MC_SpawnTestObstacles:
        testObstacleManager.SpawnTestObstacles(mAIPathID);
        break;

    case MC_UnspawnTestObstacles:
        testObstacleManager.UnspawnTestObstacles();
        break;
    }

    return MIR_Null;
}

/**
    \brief Applies a changed item to the AI skater manager: the NPC skater count, or whether the NPC
    skaters or the local player follow the menu's path.
    \param item  The changed item.
*/
// 0x82829B20
void AIPathTestMenu::onChange(cMenuItem *item)
{
    AI::AISkaterManager &skaterManager = AI::TheAISkaterManager::Get();

    switch (item->getID())
    {
    case MC_NPCSkaterCount:
        skaterManager.SetTestAICount(mNPCSkaterCount);
        break;

    case MC_NPCSkatersFollowPathItem:
        if (mNPCSkatersFollowPath)
            skaterManager.SetTestAIToFollowPath(mAIPathID);
        else
            skaterManager.SetTestAIToIgnorePath();
        break;

    case MC_PlayerFollowsPathItem:
    {
        const int localPlayerID = TheSimulation::Get().GetSkaterManager().GetLocalIndex();

        if (mPlayerFollowsPath)
            skaterManager.SetPlayerToFollowPath(localPlayerID, mPlayerFollowsPath, mAIPathID);
        else
            skaterManager.SetPlayerToIgnorePath(localPlayerID);
        break;
    }
    }
}

/// Sets the path the menu tests.
// 0x827F7A18
void AIPathTestMenu::SetAIPathID(const AIPathID &id)
{
    mAIPathID = id;
}

} // namespace AIPath
} // namespace Sk8

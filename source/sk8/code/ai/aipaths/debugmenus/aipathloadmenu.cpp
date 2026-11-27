// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::AIPathLoadMenu: debug menu to load and unload AI paths.

#include "aipathloadmenu.h"

#include "ai/aipaths/aipathmanager.h"

namespace Sk8 {
namespace AIPath {

/**
    \brief Builds the items and the load-for-challenge submenu, then lays the menu out.
*/
// 0x828294A0
AIPathLoadMenu::AIPathLoadMenu()
    : mTitleItem("AI Paths | Load paths"),
      mSpaceItem(10),
      mLoadAllItem(MC_LoadAll, "Load all paths", 0),
      mLoadAmbientItem(MC_LoadAmbient, "Load all ambient paths", 0),
      mLoadAllForChallengeItem(&mLoadAllForChallengeMenu, "Load all paths for challenge..."),
      mLoadAllForChallengeMenu(AIPathFilterMenu::MT_LoadForChallenge),
      mSpaceItem2(10),
      mLoadTestSetItem(MC_LoadTestSet, "Load test set", 0),
      mTestSetItem(MC_TestSet, &mTestSet, 1, 255, "Test set to load:"),
      mTestSet(1),
      mSpaceItem3(10),
      mUnloadStaticPathsItem(MC_UnloadStaticPaths, "Unload static paths", 0),
      mUnloadAmbientPathsItem(MC_UnloadAmbientPaths, "Unload ambient paths", 0),
      mTestBinaryLoadingItem(MC_TestBinaryLoading, "Test binary loading", 0)
{
    Setup();
}

// 0x827F7420
AIPathLoadMenu::~AIPathLoadMenu()
{
}

/**
    \brief Adds the items in display order and titles the load-for-challenge submenu.
*/
// 0x827F74F0
void AIPathLoadMenu::Setup()
{
    remAllItems();
    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);
    addItem(&mLoadAllItem, -1);
    addItem(&mLoadAmbientItem, -1);
    addItem(&mLoadAllForChallengeItem, -1);
    addItem(&mSpaceItem2, -1);
    addItem(&mTestSetItem, -1);
    addItem(&mLoadTestSetItem, -1);
    addItem(&mSpaceItem3, -1);
    addItem(&mUnloadStaticPathsItem, -1);
    addItem(&mUnloadAmbientPathsItem, -1);
    addItem(&mTestBinaryLoadingItem, -1);
    mLoadAllForChallengeMenu.SetTitleCaption("AI Paths | Load paths | Load all paths for challenge...");
}

/**
    \brief Loads or unloads paths through the path manager.
    \param item  The command item.
    \param arg   Unused.
    \return      MIR_PopMenu after a load or unload, MIR_ExitMenu after the binary loading test, else
                 MIR_Null.
*/
// 0x82837330
tMIR AIPathLoadMenu::onCommand(cMenuItem *item, int arg)
{
    tMIR result = MIR_Null;
    PathManager &pathManager = ThePathManager::Get();

    switch (item->getID())
    {
    case MC_LoadAll:
        pathManager.LoadAllPaths();
        result = MIR_PopMenu;
        break;

    case MC_LoadAmbient:
        pathManager.LoadAmbientPaths();
        result = MIR_PopMenu;
        break;

    case MC_LoadTestSet:
        pathManager.LoadStaticTestPaths(mTestSet);
        result = MIR_PopMenu;
        break;

    case MC_UnloadStaticPaths:
        pathManager.UnloadStaticPaths();
        result = MIR_PopMenu;
        break;

    case MC_UnloadAmbientPaths:
        pathManager.UnloadAmbientPaths();
        result = MIR_PopMenu;
        break;

    case MC_TestBinaryLoading:
        pathManager.LoadBinaryPathPackage("te_2_AIPaths");
        result = MIR_ExitMenu;
        break;
    }

    return result;
}

} // namespace AIPath
} // namespace Sk8

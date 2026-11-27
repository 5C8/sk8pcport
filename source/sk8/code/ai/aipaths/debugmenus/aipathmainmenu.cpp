// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::AIPathMainMenu: top-level "AI Paths" debug menu.

#include "aipathmainmenu.h"

#include "ai/aipaths/aipathmanager.h"

namespace Sk8 {
namespace AIPath {

cMenu *AIPathMainMenu::sNewestInstance;

/**
    \brief Builds the items and submenus, lays the menu out and makes it the newest instance.
*/
// 0x828342F8
AIPathMainMenu::AIPathMainMenu()
    : mTitleItem("AI Paths"),
      mSpaceItem(10),
      mRecordingItem(&mRecordingMenu, "Record new path..."),
      mRecordingMenu(),
      mBrowsingItem(&mBrowsingMenu, "Browse existing paths..."),
      mBrowsingMenu(),
      mSkaterItem(&mSkaterMenu, "NPC Skater settings..."),
      mSkaterMenu(),
      mPreprocessItem(MC_Preprocess, "Pre-process all paths", 0),
      mOptionsItem(&mOptionsMenu, "Options..."),
      mOptionsMenu(),
      mLoadItem(&mLoadMenu, "Load paths..."),
      mLoadMenu(),
      mSaveItem(MC_Save, "Save paths", 0),
      mResumeItem(MC_Resume, "Resume game", 0),
      mTestScenariosItem(&mTestScenariosMenu, "Test scenarios..."),
      mTestScenariosMenu()
{
    Setup();
    sNewestInstance = this;
}

/// Forgets the instance if it is the newest one.
// 0x8281F9C8
AIPathMainMenu::~AIPathMainMenu()
{
    if (this == sNewestInstance)
        sNewestInstance = NULL;
}

/**
    \brief Adds the items in display order and refreshes the item locks.
*/
// 0x82828FB8
void AIPathMainMenu::Setup()
{
    remAllItems();
    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);
    addItem(&mRecordingItem, -1);
    addItem(&mBrowsingItem, -1);
    addItem(&mSkaterItem, -1);
    addItem(&mPreprocessItem, -1);
    addItem(&mOptionsItem, -1);
    addItem(&mLoadItem, -1);
    addItem(&mSaveItem, -1);
    addItem(&mTestScenariosItem, -1);
    addItem(&mResumeItem, -1);
    UpdateLocks();
}

/**
    \brief Pre-processes, loads or saves the paths, or resumes the game.
    \param item  The command item.
    \param arg   Unused.
    \return      MIR_ExitMenu to resume the game, else MIR_Null.
*/
// 0x82836E88
tMIR AIPathMainMenu::onCommand(cMenuItem *item, int arg)
{
    PathManager &pathManager = ThePathManager::Get();
    tMIR result = MIR_Null;

    switch (item->getID())
    {
    case MC_Preprocess:
        pathManager.PreProcessPaths(Sk8::Challenge::PP_WILDCARD);
        break;

    case MC_Load:
        pathManager.LoadAllPaths();
        UpdateLocks();
        break;

    case MC_Save:
        pathManager.SaveAllChangedPaths();
        UpdateLocks();
        break;

    case MC_Resume:
        result = MIR_ExitMenu;
        break;
    }

    return result;
}

/**
    \brief Refreshes the item locks when the menu opens.
    \param parent  The menu system.
*/
// 0x828290D8
void AIPathMainMenu::onGainFocus(cMenuSys *parent)
{
    cMenu::onGainFocus(parent);
    UpdateLocks();
}

/**
    \brief Locks browsing and pre-processing while no path is loaded, and saving while nothing changed.
*/
// 0x8281FB80
void AIPathMainMenu::UpdateLocks()
{
    PathManager &pathManager = ThePathManager::Get();
    const bool hasPaths = pathManager.GetPathCount() > 0;

    mBrowsingItem.lock(!hasPaths);
    mPreprocessItem.lock(!hasPaths);
    mSaveItem.lock(!pathManager.GetUnsavedChangesExist());
}

} // namespace AIPath
} // namespace Sk8

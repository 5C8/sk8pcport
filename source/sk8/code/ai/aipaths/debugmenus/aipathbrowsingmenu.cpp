// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::AIPathBrowsingMenu: debug menu to browse, select, edit and test the loaded AI paths.

#include "aipathbrowsingmenu.h"

#include "ai/aipaths/aipath.h"
#include "ai/aipaths/aipatheditor.h"
#include "ai/aipaths/aipathmanager.h"

#include <string.h>

namespace Sk8 {
namespace AIPath {

/**
    \brief Builds the items and the filter, edit and test submenus, then lays the menu out.
*/
// 0x828323C8
AIPathBrowsingMenu::AIPathBrowsingMenu()
    : mTitleItem("AI Paths | Browse"),
      mSpaceItem(10),
      mCurrentPathItem(MC_CurrentPath, CurrentPathItemStringCallbackStatic, this, &mCurrentPathIndex, "Current:", 0),
      mFilterItem(&mFilterMenu, "Filter settings..."),
      mFilterMenu(AIPathFilterMenu::MT_FilterSettings),
      mFilterActiveItem(MC_FilterActive, &mFilterActive, "Filter:", "ON", "OFF"),
      mUseDebugCameraItem(MC_UseDebugCamera, "Select path using debug camera", 0),
      mUseRuntimeCyclingItem(MC_RuntimePathCycling, "Select path using runtime cycling", 0),
      mUseDebugCameraAndRuntimeCyclingItem(MC_DebugCameraAndRuntimePathCycling, "Select path using camera with runtime cycling", 0),
      mConfirmPathSelectionItem(MC_ConfirmPathSelection, "Confirm path selection", 0),
      mEditItem(&mEditMenu, "Edit path..."),
      mEditMenu(),
      mTestItem(&mTestMenu, "Test path..."),
      mTestMenu()
{
    mFilterActive = false;
    mCurrentPathIndex = 0;
    Setup();
}

// 0x82814458
AIPathBrowsingMenu::~AIPathBrowsingMenu()
{
}

/**
    \brief Adds the items in display order, titles the filter submenu and refreshes the current path item
    and the item locks.
*/
// 0x8281FCC0
void AIPathBrowsingMenu::Setup()
{
    remAllItems();
    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);
    addItem(&mCurrentPathItem, -1);
    addItem(&mFilterActiveItem, -1);
    addItem(&mFilterItem, -1);
    addItem(&mUseDebugCameraItem, -1);
    addItem(&mUseRuntimeCyclingItem, -1);
    addItem(&mUseDebugCameraAndRuntimeCyclingItem, -1);
    addItem(&mConfirmPathSelectionItem, -1);
    addItem(&mEditItem, -1);
    addItem(&mTestItem, -1);
    mFilterMenu.SetTitleCaption("AI Paths | Browse | Filter");
    UpdateCurrentPathItem();
    UpdateLocks();
}

/**
    \brief Locks the items that cannot be used in the path editor's current state.

    The filter items are always locked; the selection commands are locked while the editor is busy,
    confirming only works while a path is being selected, and edit/test need at least one path.
*/
// 0x82814530
void AIPathBrowsingMenu::UpdateLocks()
{
    PathManager &pathManager = ThePathManager::Get();
    const PathEditor *pathEditor = pathManager.GetPathEditor();
    const bool isEditing = pathEditor->IsEditing();
    const bool isSelectingPath = pathEditor->IsSelectingPath();
    const bool hasNoPaths = pathManager.GetPathCount() == 0;

    mFilterActiveItem.lock(true);
    mFilterItem.lock(true);
    mUseDebugCameraItem.lock(isEditing);
    mUseRuntimeCyclingItem.lock(isEditing);
    mUseDebugCameraAndRuntimeCyclingItem.lock(isEditing);
    mConfirmPathSelectionItem.lock(!isSelectingPath);
    mEditItem.lock(hasNoPaths);
    mTestItem.lock(hasNoPaths);
}

/**
    \brief Takes the path manager's selected path as the current one when the menu opens.
    \param parent  The menu system.
*/
// 0x82829120
void AIPathBrowsingMenu::onGainFocus(cMenuSys *parent)
{
    cMenu::onGainFocus(parent);
    mCurrentPathIndex = ThePathManager::Get().GetCurrentSelectedPathIndex();
    UpdateChildMenus();
    UpdateCurrentPathItem();
    UpdateLocks();
}

/**
    \brief Starts a path selection mode of the path editor, or confirms the selected path.
    \param item  The command item.
    \param arg   Unused.
    \return      MIR_ExitMenuNoPop after starting a selection mode (the menu hides while the user
                 picks a path), else MIR_Null.
*/
// 0x82835610
tMIR AIPathBrowsingMenu::onCommand(cMenuItem *item, int arg)
{
    PathEditor *pathEditor = ThePathManager::Get().GetPathEditor();
    tMIR result = MIR_Null;

    switch (item->getID())
    {
    case MC_UseDebugCamera:
        pathEditor->SelectPathWithDebugCamera();
        UpdateLocks();
        result = MIR_ExitMenuNoPop;
        break;

    case MC_RuntimePathCycling:
        pathEditor->SelectPathWithRuntimeCycling();
        UpdateLocks();
        result = MIR_ExitMenuNoPop;
        break;

    case MC_DebugCameraAndRuntimePathCycling:
        pathEditor->SelectPathWithCameraAndRuntimeCycling();
        UpdateLocks();
        result = MIR_ExitMenuNoPop;
        break;

    case MC_ConfirmPathSelection:
        pathEditor->ConfirmEdit();
        mCurrentPathIndex = ThePathManager::Get().GetCurrentSelectedPathIndex();
        UpdateChildMenus();
        UpdateLocks();
        break;
    }

    return result;
}

/**
    \brief Hands a newly cycled current path to the child menus.
    \param item  The changed item.
*/
// 0x828291D0
void AIPathBrowsingMenu::onChange(cMenuItem *item)
{
    if (item->getID() == MC_CurrentPath)
        UpdateChildMenus();
}

/**
    \brief Clamps the current path index to the path count, selects that path in the path manager and
    passes its id to the edit and test submenus.
*/
// 0x8281FDF8
void AIPathBrowsingMenu::UpdateChildMenus()
{
    PathManager &pathManager = ThePathManager::Get();
    const int pathCount = pathManager.GetPathCount();

    if (pathCount != 0)
    {
        if (mCurrentPathIndex >= pathCount)
            mCurrentPathIndex = pathCount - 1;

        Path *path = pathManager.GetAIPathByIndex(mCurrentPathIndex);
        pathManager.SetCurrentSelectedPathIndex(mCurrentPathIndex);
        mEditMenu.SetAIPathID(path->GetID());
        mTestMenu.SetAIPathID(path->GetID());
    }
}

/// Cycles the current path item over all loaded paths.
// 0x82814688
void AIPathBrowsingMenu::UpdateCurrentPathItem()
{
    mCurrentPathItem.setEnumMax(ThePathManager::Get().GetPathCount());
}

/**
    \brief Writes the current path's friendly name for the current path item.
    \param stringOut        Receives the text.
    \param stringOutLength  Size of stringOut.
*/
// 0x8281FED0
void AIPathBrowsingMenu::CurrentPathItemStringCallback(char *stringOut, unsigned int stringOutLength)
{
    PathManager &pathManager = ThePathManager::Get();

    if (mCurrentPathIndex < pathManager.GetPathCount())
        pathManager.GetAIPathByIndex(mCurrentPathIndex)->GetID().GetFriendlyString(stringOut, stringOutLength, false);
    else
        strcpy(stringOut, "Invalid path");
}

} // namespace AIPath
} // namespace Sk8

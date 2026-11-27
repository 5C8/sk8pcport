// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::AIPathRecordingMenu: debug menu to record the local skater's movement as an AI path.

#include "aipathrecordingmenu.h"

#include "ai/aipaths/aipathmanager.h"
#include "ai/aipaths/aipathrecording.h"
#include "entity/SkaterManager.h"
#include "sim/sim.h"
#include "util/menu/menusys.h"

namespace Sk8 {
namespace AIPath {

/**
    \brief Builds the items and the store submenu, then lays the menu out.
*/
// 0x828297E0
AIPathRecordingMenu::AIPathRecordingMenu()
    : mTitleItem("AI Paths | Record"),
      mSpaceItem(10),
      mStartItem(MC_Start, "Start recording", 0),
      mStoreItem(MC_Store, "Store recording", 0),
      mStoreMenu(AIPathFilterMenu::MT_StoreAs),
      mClearItem(MC_Clear, "Clear", 0)
{
    Setup();
}

// 0x827F76F8
AIPathRecordingMenu::~AIPathRecordingMenu()
{
}

/**
    \brief Adds the items in display order, titles the store submenu and refreshes the item locks.
*/
// 0x82820580
void AIPathRecordingMenu::Setup()
{
    remAllItems();
    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);
    addItem(&mStartItem, -1);
    addItem(&mStoreItem, -1);
    addItem(&mClearItem, -1);
    mStoreMenu.SetTitleCaption("AI Paths | Record | Store");
    UpdateItemLocks();
}

/**
    \brief Starts recording the local skater, stops the recording and opens the store submenu, or
    clears the recording.
    \param item  The command item.
    \param arg   Unused.
    \return      MIR_ExitMenuNoPop when recording starts (back to the game), else MIR_Null.
*/
// 0x82820638
tMIR AIPathRecordingMenu::onCommand(cMenuItem *item, int arg)
{
    tMIR result = MIR_Null;
    PathManager &pathManager = ThePathManager::Get();
    const int localPlayerID = TheSimulation::Get().GetSkaterManager().GetLocalIndex();

    switch (item->getID())
    {
    case MC_Start:
        pathManager.StartRecording(localPlayerID);
        result = MIR_ExitMenuNoPop;
        break;

    case MC_Store:
        pathManager.StopRecording(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        getMenuSys()->pushMenu(&mStoreMenu);
        break;

    case MC_Clear:
        pathManager.ClearRecording();
        break;
    }

    UpdateItemLocks();
    return result;
}

// 0x827F7780
void AIPathRecordingMenu::onGainFocus(cMenuSys *parent)
{
    cMenu::onGainFocus(parent);
}

/**
    \brief Locks starting while a recording runs, and storing and clearing while none does.
*/
// 0x82814F78
void AIPathRecordingMenu::UpdateItemLocks()
{
    const PathManager &pathManager = ThePathManager::Get();

    mStartItem.lock(pathManager.IsRecording());
    mStoreItem.lock(!pathManager.IsRecording());
    mClearItem.lock(!pathManager.IsRecording());
}

} // namespace AIPath
} // namespace Sk8

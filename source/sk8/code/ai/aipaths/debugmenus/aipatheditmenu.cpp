// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::AIPathEditMenu: debug menu to edit a recorded AI path.

#include "aipatheditmenu.h"

#include "ai/aipaths/aipatheditor.h"
#include "ai/aipaths/aipathmanager.h"
#include "scaffold/core/confman/consolevar.h"

#include <string.h>

namespace Sk8 {
namespace AIPath {

/// Width the "Auto Widen" command gives the nodes of the path (the menu's "Default Width" starts from it).
static cVarIntRef kDefaultAutoWidenWidth("AI_Path", "kDefaultAutoWidenWidth", "kDefaultAutoWidenWidth", 255, 0, 255, NULL);

/**
    \brief Builds the items and the rename submenu, then lays the menu out.
*/
// 0x8282FF78
AIPathEditMenu::AIPathEditMenu()
    : mTitleItem("AI Paths | Browse | Edit path"),
      mSpaceItem(10),
      mPathNameItem(""),
      mTrimStart(MC_TrimStart, "Trim start of path", 0),
      mTrimEnd(MC_TrimEnd, "Trim end of path", 0),
      mEditWidths(MC_EditWidths, "Edit widths", 0),
      mDefaultWidth(MC_DefaultWidth, &mDefaultWidthValue, 0, 255, "Default Width"),
      mDefaultWidthValue(kDefaultAutoWidenWidth),
      mAutoWiden(MC_AutoWiden, "Auto Widen", 0),
      mConfirmEdit(MC_ConfirmEdit, "Confirm Edit", 0),
      mCancelEdit(MC_CancelEdit, "Cancel Edit", 0),
      mRenameItem(&mRenameMenu, "Rename..."),
      mRenameMenu(AIPathFilterMenu::MT_Rename),
      mDeleteItem(MC_Delete, "Delete this path", 0),
      mDeleteFromDiskItem(MC_DeleteFromDisk, "Delete this path from disk (and source control)", 0)
{
    Setup();
}

// 0x82804AA0
AIPathEditMenu::~AIPathEditMenu()
{
}

/**
    \brief Adds the items in display order, points the path name item at its text buffer, titles the
    rename submenu and refreshes the item locks.
*/
// 0x8281FF90
void AIPathEditMenu::Setup()
{
    remAllItems();
    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);
    addItem(&mPathNameItem, -1);
    addItem(&mTrimStart, -1);
    addItem(&mTrimEnd, -1);
    addItem(&mEditWidths, -1);
    addItem(&mDefaultWidth, -1);
    addItem(&mAutoWiden, -1);
    addItem(&mConfirmEdit, -1);
    addItem(&mCancelEdit, -1);
    addItem(&mRenameItem, -1);
    addItem(&mDeleteItem, -1);
    addItem(&mDeleteFromDiskItem, -1);
    mPathNameItem.setCaption(mPathNameItemText);
    mRenameMenu.SetTitleCaption("AI Paths | Browse | Edit path | Rename");
    mPathNameItemText[0] = '\0';
    UpdateItemLocks();
}

/**
    \brief Locks the items that do not apply in the path editor's current edit mode.

    Editing commands need an idle editor and a path that did not come from a binary package (those
    are never edited, renamed or deleted); confirming needs an edit in progress, cancelling an edit
    that can be cancelled.
*/
// 0x82814780
void AIPathEditMenu::UpdateItemLocks()
{
    PathManager &pathManager = ThePathManager::Get();
    const PathEditor *pathEditor = pathManager.GetPathEditor();
    const bool isEditing = pathEditor->IsEditing();
    const bool canCancelEditing = pathEditor->CanCancelEditing();
    const bool isBinaryPath = pathManager.IsBinaryPath(GetPathID());
    const bool canStartEditing = !isEditing && !isBinaryPath;

    mTrimStart.lock(!canStartEditing);
    mTrimEnd.lock(!canStartEditing);
    mEditWidths.lock(!canStartEditing);
    mAutoWiden.lock(!canStartEditing);
    mConfirmEdit.lock(!isEditing);
    mCancelEdit.lock(!canCancelEditing);
    mRenameItem.lock(isBinaryPath);
    mDeleteItem.lock(isBinaryPath);
    mDeleteFromDiskItem.lock(isBinaryPath);
}

/**
    \brief Runs an edit command on the menu's path.
    \param item  The command item.
    \param arg   Unused.
    \return      MIR_ExitMenuNoPop when an interactive edit starts (trim, edit widths), MIR_PopMenu after
                 auto widening or deleting the path, else MIR_Null.
*/
// 0x82836F98
tMIR AIPathEditMenu::onCommand(cMenuItem *item, int arg)
{
    tMIR result = MIR_Null;
    PathManager &pathManager = ThePathManager::Get();
    PathEditor *pathEditor = pathManager.GetPathEditor();

    switch (item->getID())
    {
    case MC_TrimStart:
        pathEditor->TrimStart(GetPathID());
        result = MIR_ExitMenuNoPop;
        break;

    case MC_TrimEnd:
        pathEditor->TrimEnd(GetPathID());
        result = MIR_ExitMenuNoPop;
        break;

    case MC_EditWidths:
        pathEditor->EditWidths(GetPathID());
        result = MIR_ExitMenuNoPop;
        break;

    case MC_AutoWiden:
        pathEditor->AutoWiden(GetPathID(), mDefaultWidthValue);
        result = MIR_PopMenu;
        break;

    case MC_ConfirmEdit:
        pathEditor->ConfirmEdit();
        break;

    case MC_CancelEdit:
        pathEditor->CancelEdit();
        break;

    case MC_Delete:
        pathManager.DeletePath(GetPathID());
        result = MIR_PopMenu;
        break;

    case MC_DeleteFromDisk:
        pathManager.DeletePathFromDisk(GetPathID());
        result = MIR_PopMenu;
        break;
    }

    UpdateItemLocks();
    return result;
}

/**
    \brief Refreshes the item locks and shows the path's friendly name in the path name item.
    \param parent  The menu system.
*/
// 0x82814980
void AIPathEditMenu::onGainFocus(cMenuSys *parent)
{
    cMenu::onGainFocus(parent);
    UpdateItemLocks();
    strcpy(mPathNameItemText, "Path: \"");
    strcat(mPathNameItemText, mRenameMenu.GetPathIDFriendlyName());
    strcat(mPathNameItemText, "\"");
}

/// Sets the path the menu edits.
// 0x82804B78
void AIPathEditMenu::SetAIPathID(const AIPathID &id)
{
    mRenameMenu.SetPathID(id);
}

/// The path the menu edits.
// 0x827F7160
const AIPathID &AIPathEditMenu::GetPathID()
{
    return mRenameMenu.GetPathID();
}

} // namespace AIPath
} // namespace Sk8

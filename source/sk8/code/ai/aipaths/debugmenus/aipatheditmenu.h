// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::AIPathEditMenu: debug menu to edit a recorded AI path.

#ifndef AI_AIPATHS_DEBUGMENUS_AIPATHEDITMENU_H
#define AI_AIPATHS_DEBUGMENUS_AIPATHEDITMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aipathfiltermenu.h"
#include "util/menu/menuitem/submenu.h"

namespace Sk8 {
namespace AIPath {

class AIPathID;

} // namespace AIPath
} // namespace Sk8

class cMenuItem;
class cMenuSys;

namespace Sk8 {
namespace AIPath {

/// Debug menu "AI Paths | Browse | Edit path": edits one AI path (SetAIPathID chooses it, GetPathID returns it): trim
/// the start or the end, edit the widths, set the default width and auto widen, confirm or cancel the edit, rename it
/// (through an AIPathFilterMenu), delete it or delete it from disk (and source control). Setup builds the items,
/// UpdateItemLocks locks the items that do not apply in the path editor's current edit mode; MenuCommand ids the
/// command items.
class AIPathEditMenu : public cMenu
{
public:
    enum MenuCommand
    {
        MC_TrimStart = 0,
        MC_TrimEnd = 1,
        MC_EditWidths = 2,
        MC_DefaultWidth = 3,
        MC_AutoWiden = 4,
        MC_ConfirmEdit = 5,
        MC_CancelEdit = 6,
        MC_Delete = 7,
        MC_DeleteFromDisk = 8,
    };

private:
    cNullMenuItem mTitleItem;
    cSpaceMenuItem mSpaceItem;
    cNullMenuItem mPathNameItem;
    cCommandMenuItem mTrimStart;
    cCommandMenuItem mTrimEnd;
    cCommandMenuItem mEditWidths;
    cIntMenuItem mDefaultWidth;
    int mDefaultWidthValue;
    cCommandMenuItem mAutoWiden;
    cCommandMenuItem mConfirmEdit;
    cCommandMenuItem mCancelEdit;
    cSubMenuItem mRenameItem;
    AIPathFilterMenu mRenameMenu;
    cCommandMenuItem mDeleteItem;
    cCommandMenuItem mDeleteFromDiskItem;
    char mPathNameItemText[128];

public:
    AIPathEditMenu();

    virtual ~AIPathEditMenu();

    virtual tMIR onCommand(cMenuItem *item, int arg);

    virtual void onGainFocus(cMenuSys *parent);

    void Setup();

    void SetAIPathID(const AIPathID &id);

    const AIPathID &GetPathID();

private:
    void UpdateItemLocks();
};

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_DEBUGMENUS_AIPATHEDITMENU_H

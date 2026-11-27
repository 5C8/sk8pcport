// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::AIPathRecordingMenu: debug menu to record an AI path from the local skater.

#ifndef AI_AIPATHS_DEBUGMENUS_AIPATHRECORDINGMENU_H
#define AI_AIPATHS_DEBUGMENUS_AIPATHRECORDINGMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aipathfiltermenu.h"

class cMenuItem;
class cMenuSys;

namespace Sk8 {
namespace AIPath {

/// Debug menu "AI Paths | Record": records the local skater's movement as an AI path (start), stores the recording
/// under a path ID (through an AIPathFilterMenu) or clears it. Setup builds the items, UpdateItemLocks locks the items
/// that do not apply in the current recording state; MenuCommand ids the command items.
class AIPathRecordingMenu : public cMenu
{
public:
    enum MenuCommand
    {
        MC_Start = 0,
        MC_Store = 1,
        MC_Clear = 2,
    };

private:
    cNullMenuItem mTitleItem;
    cSpaceMenuItem mSpaceItem;
    cCommandMenuItem mStartItem;
    cCommandMenuItem mStoreItem;
    AIPathFilterMenu mStoreMenu;
    cCommandMenuItem mClearItem;

public:
    AIPathRecordingMenu();

    virtual ~AIPathRecordingMenu();

    virtual tMIR onCommand(cMenuItem *item, int arg);

    virtual void onGainFocus(cMenuSys *parent);

    void Setup();

private:
    void UpdateItemLocks();
};

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_DEBUGMENUS_AIPATHRECORDINGMENU_H

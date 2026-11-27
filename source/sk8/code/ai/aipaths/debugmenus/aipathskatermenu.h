// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::AIPathSkaterMenu: debug menu with the NPC skater settings of the AI paths.

#ifndef AI_AIPATHS_DEBUGMENUS_AIPATHSKATERMENU_H
#define AI_AIPATHS_DEBUGMENUS_AIPATHSKATERMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "util/menu/menu.h"
#include "util/menu/menuitem/bool.h"
#include "util/menu/menuitem/int.h"
#include "util/menu/menuitem/null.h"
#include "util/menu/menuitem/space.h"

class cMenuItem;
class cMenuSys;

namespace Sk8 {
namespace AIPath {

/// Debug menu "AI Paths | NPC Skater settings": the number of NPC skaters and whether the NPC skaters and the player
/// follow nearby paths. Setup builds the items, UpdateState copies the current settings into the items, onChange
/// applies a changed item; MenuCommand ids the items.
class AIPathSkaterMenu : public cMenu
{
public:
    enum MenuCommand
    {
        MC_Resume = 0,
        MC_NPCSkaterCount = 1,
        MC_NPCSkatersFollowPathItem = 2,
        MC_PlayerFollowsPathItem = 3,
    };

private:
    cNullMenuItem mTitleItem;
    cSpaceMenuItem mSpaceItem;
    cIntMenuItem mNPCSkaterCountItem;
    cBoolMenuItem mNPCSkatersFollowPathItem;
    cBoolMenuItem mPlayerFollowsPathItem;
    int mNPCSkaterCount;
    bool mNPCSkatersFollowPath;
    bool mPlayerFollowsPath;

public:
    AIPathSkaterMenu();

    virtual ~AIPathSkaterMenu();

    virtual void onGainFocus(cMenuSys *parent);

    virtual tMIR onCommand(cMenuItem *item, int arg);

    virtual void onChange(cMenuItem *item);

    void Setup();

private:
    void UpdateState();
};

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_DEBUGMENUS_AIPATHSKATERMENU_H

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::AIPathBrowsingMenu: debug menu to browse, select, edit and test the loaded AI paths.

#ifndef AI_AIPATHS_DEBUGMENUS_AIPATHBROWSINGMENU_H
#define AI_AIPATHS_DEBUGMENUS_AIPATHBROWSINGMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aipatheditmenu.h"
#include "aipathtestmenu.h"
#include "util/menu/menuitem/dynamicenum.h"
#include "physics/output/physicsoutput.h"
class cMenuItem;
class cMenuSys;

namespace Sk8 {
namespace AIPath {

/// Debug menu "AI Paths | Browse": the current path (cycled through the paths the filter lets through), the
/// filter settings and whether the filter is active, path selection with the debug camera, by runtime cycling or
/// both (through the PathEditor), confirming the selection, and the edit and test submenus for the current path.
/// MenuCommand ids the command items.
class AIPathBrowsingMenu : public cMenu
{
public:
    enum MenuCommand
    {
        MC_CurrentPath = 0,
        MC_FilterActive = 1,
        MC_UseDebugCamera = 2,
        MC_RuntimePathCycling = 3,
        MC_DebugCameraAndRuntimePathCycling = 4,
        MC_ConfirmPathSelection = 5,
    };

private:
    cNullMenuItem mTitleItem;
    cSpaceMenuItem mSpaceItem;
    cDynamicEnumMenuItem mCurrentPathItem;
    cSubMenuItem mFilterItem;
    AIPathFilterMenu mFilterMenu;
    cBoolMenuItem mFilterActiveItem;
    cCommandMenuItem mUseDebugCameraItem;
    cCommandMenuItem mUseRuntimeCyclingItem;
    cCommandMenuItem mUseDebugCameraAndRuntimeCyclingItem;
    cCommandMenuItem mConfirmPathSelectionItem;
    cSubMenuItem mEditItem;
    AIPathEditMenu mEditMenu;
    cSubMenuItem mTestItem;
    AIPathTestMenu mTestMenu;
    bool mFilterActive;
    int mCurrentPathIndex;

public:
    AIPathBrowsingMenu();

    virtual ~AIPathBrowsingMenu();

    virtual void onGainFocus(cMenuSys *parent);

    virtual tMIR onCommand(cMenuItem *item, int arg);

    virtual void onChange(cMenuItem *item);

    void Setup();

private:
    void UpdateChildMenus();

    void UpdateCurrentPathItem();

    void UpdateLocks();

    // 0x82828F48 (the cDynamicEnumMenuItem string callback; context is the menu)
    static void CurrentPathItemStringCallbackStatic(void *context, char *stringOut, unsigned int stringOutLength)
    {
        static_cast<AIPathBrowsingMenu *>(context)->CurrentPathItemStringCallback(stringOut, stringOutLength);
    }

    void CurrentPathItemStringCallback(char *stringOut, unsigned int stringOutLength);
};

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_DEBUGMENUS_AIPATHBROWSINGMENU_H

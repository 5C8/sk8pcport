// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::AIPathLoadMenu: debug menu to load and unload AI paths.

#ifndef AI_AIPATHS_DEBUGMENUS_AIPATHLOADMENU_H
#define AI_AIPATHS_DEBUGMENUS_AIPATHLOADMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aipathfiltermenu.h"
#include "util/menu/menuitem/submenu.h"

class cMenuItem;

namespace Sk8 {
namespace AIPath {

/// Debug menu "AI Paths | Load paths": loads all paths, the ambient paths, all paths for a challenge (through an
/// AIPathFilterMenu) or a numbered test set, unloads the static or the ambient paths and tests the binary loading.
/// Setup builds the items; MenuCommand ids the command items.
class AIPathLoadMenu : public cMenu
{
public:
    enum MenuCommand
    {
        MC_LoadAll = 0,
        MC_LoadAmbient = 1,
        MC_LoadTestSet = 2,
        MC_TestSet = 3,
        MC_UnloadStaticPaths = 4,
        MC_UnloadAmbientPaths = 5,
        MC_TestBinaryLoading = 6,
    };

private:
    cNullMenuItem mTitleItem;
    cSpaceMenuItem mSpaceItem;
    cCommandMenuItem mLoadAllItem;
    cCommandMenuItem mLoadAmbientItem;
    cSubMenuItem mLoadAllForChallengeItem;
    AIPathFilterMenu mLoadAllForChallengeMenu;
    cSpaceMenuItem mSpaceItem2;
    cCommandMenuItem mLoadTestSetItem;
    cIntMenuItem mTestSetItem;
    int mTestSet;
    cSpaceMenuItem mSpaceItem3;
    cCommandMenuItem mUnloadStaticPathsItem;
    cCommandMenuItem mUnloadAmbientPathsItem;
    cCommandMenuItem mTestBinaryLoadingItem;

public:
    AIPathLoadMenu();

    virtual ~AIPathLoadMenu();

    virtual tMIR onCommand(cMenuItem *item, int arg);

    void Setup();
};

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_DEBUGMENUS_AIPATHLOADMENU_H

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::AIPathMainMenu: the top-level AI paths debug menu.

#ifndef AI_AIPATHS_DEBUGMENUS_AIPATHMAINMENU_H
#define AI_AIPATHS_DEBUGMENUS_AIPATHMAINMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aipathbrowsingmenu.h"
#include "aipathloadmenu.h"
#include "aipathoptionsmenu.h"
#include "aipathrecordingmenu.h"
#include "aipathskatermenu.h"
#include "aipathtestscenariosmenu.h"

class cMenuItem;
class cMenuSys;

namespace Sk8 {
namespace AIPath {

/// Debug menu "AI Paths": the record, browse, NPC skater, options, load and test scenario submenus, and the
/// pre-process, save and resume commands (MenuCommand). The newest instance is kept in sNewestInstance.
class AIPathMainMenu : public cMenu
{
public:
    enum MenuCommand
    {
        MC_Preprocess = 0,
        MC_Load = 1,
        MC_Save = 2,
        MC_Resume = 3,
    };

private:
    cNullMenuItem mTitleItem;
    cSpaceMenuItem mSpaceItem;
    cSubMenuItem mRecordingItem;
    AIPathRecordingMenu mRecordingMenu;
    cSubMenuItem mBrowsingItem;
    AIPathBrowsingMenu mBrowsingMenu;
    cSubMenuItem mSkaterItem;
    AIPathSkaterMenu mSkaterMenu;
    cCommandMenuItem mPreprocessItem;
    cSubMenuItem mOptionsItem;
    AIPathOptionsMenu mOptionsMenu;
    cSubMenuItem mLoadItem;
    AIPathLoadMenu mLoadMenu;
    cCommandMenuItem mSaveItem;
    cCommandMenuItem mResumeItem;
    cSubMenuItem mTestScenariosItem;
    AIPathTestScenariosMenu mTestScenariosMenu;
    static cMenu *sNewestInstance;

public:
    AIPathMainMenu();

    virtual ~AIPathMainMenu();

    virtual tMIR onCommand(cMenuItem *item, int arg);

    virtual void onGainFocus(cMenuSys *parent);

    void Setup();

    // 0x82BEC4D0 (one line in the original header: the function and its assert are on line 33)
#line 33
    static cMenu *GetNewestInstance() { XCORE_ASSERT(sNewestInstance != 0); return sNewestInstance; }

private:
    void UpdateLocks();
};

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_DEBUGMENUS_AIPATHMAINMENU_H

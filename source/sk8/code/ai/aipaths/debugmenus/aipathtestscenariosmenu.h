// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::AIPathTestScenariosMenu: debug menu to start AI path test scenarios.

#ifndef AI_AIPATHS_DEBUGMENUS_AIPATHTESTSCENARIOSMENU_H
#define AI_AIPATHS_DEBUGMENUS_AIPATHTESTSCENARIOSMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "util/menu/menu.h"
#include "util/menu/menuitem/command.h"
#include "util/menu/menuitem/null.h"
#include "util/menu/menuitem/space.h"

class cMenuItem;

namespace Sk8 {
namespace AIPath {

/// Debug menu "AI Paths | Test scenarios": runs the race behavior and match pattern tests, lists the dead end paths
/// and teleports to the worst one, and toggles a simple soak test: the local player follows the universal filter path
/// under AI control, with the medical bill, jacked overlay, new spot screen and no-skate-zone message switched off
/// (their old settings are kept in the mCached members and restored when the test ends). Setup builds the items;
/// MenuCommand ids the command items.
class AIPathTestScenariosMenu : public cMenu
{
public:
    enum MenuCommand
    {
        MC_TestRaceBehavior = 0,
        MC_TestMatchPattern = 1,
        MC_ListDeadEndPaths = 2,
        MC_TeleportToWorstDeadEndPath = 3,
        MC_SimpleSoakTest = 4,
    };

private:
    cNullMenuItem mTitleItem;
    cSpaceMenuItem mSpaceItem;
    cCommandMenuItem mTestRaceBehaviorItem;
    cCommandMenuItem mTestMatchPatternItem;
    cCommandMenuItem mListDeadEndPathsItem;
    cCommandMenuItem mTeleportToWorstDeadEndPathItem;
    cCommandMenuItem mSimpleSoakTestItem;
    bool mCachedShowMedicalBillValue;
    bool mCachedShowJackedOverlayValue;
    bool mCachedNewSpotScreenValue;
    bool mCachedSkateZoneMessageValue;

public:
    AIPathTestScenariosMenu();

    virtual ~AIPathTestScenariosMenu();

    virtual tMIR onCommand(cMenuItem *item, int arg);

    void Setup();
};

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_DEBUGMENUS_AIPATHTESTSCENARIOSMENU_H

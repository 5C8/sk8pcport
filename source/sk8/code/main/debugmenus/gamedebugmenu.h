// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::GameDebugMenu: the debug pause menu of the game.

#ifndef MAIN_DEBUGMENUS_GAMEDEBUGMENU_H
#define MAIN_DEBUGMENUS_GAMEDEBUGMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fedebugmenu.h"
#include "graphdebugmenu.h"
#include "livingworldanimviewermenu.h"
#include "ai/aipaths/debugmenus/aipathmainmenu.h"
#include "challenge/debugmenu/challengedebugmenu.h"
#include "challenge/debugmenu/locationteleportdebugmenu.h"
#include "trigger/triggervolumedebugmenu.h"

class cMenuItem;
class cMenuSys;

namespace Sk8 {

/// The "Debug Pause Menu" of the game (21288 bytes): sub menus for the config variables, the debug graphs, the front end,
/// challenges, AI paths, the living world animation viewer, trigger volumes and teleporting to a location, plus commands
/// for the manual camera (enter or exit), the shot editor, exiting the game, the Maya play data (begin or stop recording),
/// starting the challenge now and resetting the simulation. onGainFocus rebuilds the challenge, graph and AI path menus
/// and, in an online game, adds "Start Challenge Now" (host only) and "Reset Simulation"; onLoseFocus removes those two.
class GameDebugMenu : public cMenu
{
public:
    /// Ids of the commands of the debug pause menu.
    enum eDebugMenuCommands
    {
        kDMC_ManualCam = 0,
        kDMC_Exit = 1,
        kDMC_MayaInput = 2,
        kDMC_ShotEditor = 3,
        kDMC_QuickStart = 4,
        kDMC_ResetSimulation = 5,
    };

    /// Menu id for the automatic time debug menu (no code in the binary uses it).
    enum
    {
        kAutoTimeDebugMenuID = -2,
    };

    cNullMenuItem mTitleItem;
    cSpaceMenuItem mSpaceItem;
    cConsoleVarMenu mConsoleVarMenu;
    cSubMenuItem mConsoleVarItem;
    Debug::GraphMenu mGraphMenu;
    cSubMenuItem mGraphMenuItem;
    cFEDebugMenu mFEDebugMenu;
    cSubMenuItem mFEDebugItem;
    cEnumMenuItem mManualCamItem;
    int mManualCamMode;
    cCommandMenuItem mShotCamItem;
    cCommandMenuItem mExitItem;
    cCommandMenuItem mMayaInputItem;
    cSubMenuItem mChallengeItem;
    Challenge::cChallengeDebugMenu mChallengeMenu;
    cSubMenuItem mAIPathMainItem;
    AIPath::AIPathMainMenu mAIPathMainMenu;
    cSubMenuItem mLivingWorldAnimViewerItem;
    LivingWorld::cLivingWorldAnimViewerDebugMenu mLivingWorldAnimViewerMenu;
    cSubMenuItem mTriggerVolumeMenuItem;
    cTriggerVolumeDebugMenu mTriggerVolumeMenu;
    cSubMenuItem mTeleportLocationMenuItem;
    Challenge::cLocationTeleportDebugMenu mTeleportLocationMenu;
    cCommandMenuItem mQuickStartItem;
    cCommandMenuItem mResetSimulationItem;

    GameDebugMenu();

    virtual ~GameDebugMenu();

    virtual tMIR onCommand(cMenuItem *item, int arg);

    virtual void onGainFocus(cMenuSys *parent);

    virtual void onLoseFocus();
};

} // namespace Sk8

#endif // MAIN_DEBUGMENUS_GAMEDEBUGMENU_H

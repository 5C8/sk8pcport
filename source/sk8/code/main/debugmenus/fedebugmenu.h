// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cFEDebugMenu: the front end debug menu (screens, HUDs, memory card tests, leaderboards).

#ifndef MAIN_DEBUGMENUS_FEDEBUGMENU_H
#define MAIN_DEBUGMENUS_FEDEBUGMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "cacdebugmenu.hpp"
#include "consolevarmenu.h"
#include "util/menu/menuitem/submenu.h"

class cMenuItem;

/// Debug menu for the front end (2752 bytes): command items that open test screens and HUDs (fonts, popups, pause
/// menu, backpack, skate shop, NIS screens, chyron, terms of service, messages, virtual keyboard, best trick, jam,
/// spot race, X Games megaramp and follow-me HUDs, unlocks, medical bill), memory card profile tests, incoming call
/// and PS3 invite tests and leaderboards, plus the console variable and CAC debug sub menus. onCommand runs the
/// selected item.
class cFEDebugMenu : public cMenu
{
public:
    /// Ids of the commands of the front end debug menu.
    enum eFEDebugMenuCommands
    {
        kFEDMC_FEFontTest = 0,
        kFEDMC_ReloadHUD = 1,
        kFEDMC_FEPopupTest = 2,
        kFEDMC_FEReplayNoHud = 3,
        kFEDMC_FEPauseMenu = 4,
        kFEDMC_FEBackpack = 5,
        kFEDMC_FELanguage = 6,
        kFEDMC_FESkateShop = 7,
        kFEDMC_FENISScreens = 8,
        kFEDMC_FEChyron = 9,
        kFEDMC_ToS = 10,
        kFEDMC_ReadMessage = 11,
        kFEDMC_FEDavidTest = 12,
        kFEDMC_FEAdidas = 13,
        kFEDMC_BestTrickHUD = 14,
        kFEDMC_JamHUD = 15,
        kFEDMC_SpotRaceHUD = 16,
        kFEDMC_XGamesMegarampHUD = 17,
        kFEDMC_Unlock = 18,
        kFEDMC_MedicalBill = 19,
        kFEDMC_PressA = 20,
        kFEDMC_MatchingSkaters = 21,
        kFEDMC_FollowMeHUD = 22,
        kFEDMC_VKB = 23,
        kFEDMC_FEMemcardSaveProfile = 24,
        kFEDMC_FEMemcardAutoSave = 25,
        kFEDMC_FEMemcardFindEntries = 26,
        kFEDMC_FEMemcardLoadProfile = 27,
        kFEDMC_FEMemcardAutoLoadProfile = 28,
        kFEDMC_FEMemcardLoadAllHeadersProfile = 29,
        kFEDMC_FEMemcardDeleteProfile = 30,
        kFEDMC_AddIncomingCall = 31,
        kFEDMC_OTSLeaderboard = 32,
        kFEDMC_Leaderboard = 33,
        kFEDMC_PS3Invite = 34,
        kFEDMC_TestHUD = 35,
    };

    cNullMenuItem mTitleItem;
    cSpaceMenuItem mSpaceItem;
    cConsoleVarMenu mConsoleVarMenu;
    cSubMenuItem mConsoleVarItem;
    cCommandMenuItem mFEFontTestItem;
    cCommandMenuItem mFEReloadHUDItem;
    cCommandMenuItem mFEPopupTestItem;
    cCommandMenuItem mFEReplayNoHudItem;
    cCommandMenuItem mFEPauseMenuItem;
    cCommandMenuItem mFEBackpackItem;
    cEnumMenuItem mFESkateShopItem;
    int mFESkateShopSelected;
    cEnumMenuItem mFENISScreens;
    int mFENISScreenSelected;
    cEnumMenuItem mFEChyronItem;
    int mFEChyronSelected;
    cEnumMenuItem mFELanguage;
    int mFELanguageSelected;
    cCACDebugMenu mCACMenu;
    cSubMenuItem mCACMenuItem;
    cCommandMenuItem mFEToSItem;
    cCommandMenuItem mFEReadMessage;
    cCommandMenuItem mAddIncomingCall;
    cCommandMenuItem mFEDavidTestItem;
    cEnumMenuItem mFEAdidasItem;
    int mFEAdidasItemSelected;
    cCommandMenuItem mVKBItem;
    cEnumMenuItem mBestTrickItem;
    int mBestTrickSelected;
    cEnumMenuItem mJamItem;
    int mJamSelected;
    cEnumMenuItem mSpotRaceItem;
    int mSpotRaceSelected;
    cEnumMenuItem mXGamesMegarampItem;
    int mXGamesMegarampSelected;
    cCommandMenuItem mUnlockItem;
    cCommandMenuItem mMedicalBillItem;
    int mUnlockCoverageSelected;
    cEnumMenuItem mPressAItem;
    cCommandMenuItem mMatchingSkatersItem;
    int mMatchingSkatersScreenId;
    int mSidekickScreenId;
    cEnumMenuItem mFollowMeItem;
    int mFollowMeStateSelected;
    int mFontScreen;
    cCommandMenuItem mFEMemcardSaveProfile;
    cCommandMenuItem mFEMemcardAutoSave;
    cCommandMenuItem mFEMemcardFindEntries;
    cCommandMenuItem mFEMemcardLoadProfile;
    cCommandMenuItem mFEMemcardAutoLoadProfile;
    cCommandMenuItem mFEMemcardLoadAllHeadersProfile;
    cCommandMenuItem mFEMemcardDeleteProfile;
    cCommandMenuItem mOTSLeaderboard;
    int mLeaderboardSelected;
    cEnumMenuItem mLeaderboardItem;
    cCommandMenuItem mPS3InviteChyron;
#if 0 /* 10/10 link only: absent from sk8_na_zd 10/11 (the Test HUD item) */
    int mTestHUDSelected;
    cEnumMenuItem mTestHUDItem;
#endif

    cFEDebugMenu();

    virtual ~cFEDebugMenu();

    virtual tMIR onCommand(cMenuItem *item, int arg);
};

namespace Sk8 {
namespace FE {

extern const char *DEFAULT_SCREEN_LAYER;
extern const char *gIncomingCallCodes[74];

} // namespace FE
} // namespace Sk8

#endif // MAIN_DEBUGMENUS_FEDEBUGMENU_H

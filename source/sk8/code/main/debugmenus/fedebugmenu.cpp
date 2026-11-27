// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cFEDebugMenu: the front end debug menu (screen, HUD, popup, memory card and back end state tests).

#include "fedebugmenu.h"

#include "be/be_fe.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/bestates/common/bestate_unlockcoverage.h"
#include "be/bestates/online/bestate_adidaspromotion.h"
#include "be/bestates/replay/bestate_replay.h"
#include "be/bestates/virtualkeyboard/bestate_virtualkeyboard.h"
#include "challenge/progressiondata.h"
#include "challenge/progressionmanager.h"
#include "fe/fe.h"
#include "fe/fe_popup.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/ihudcomponent.h"
#include "generated/eventsys/messages/cmsgopenunlockoverlay.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"

// Choices of the enum items (tCFMEnumTag: caption and value).
static const tCFMEnumTag kLanguageTags[7] = { { "English", 0 }, { "French", 1 }, { "German", 2 }, { "Italian", 3 }, { "Spanish", 4 }, { "Largest", 5 }, { "Labels", 6 } };
static const tCFMEnumTag kChyronTags[3] = { { "On", 0 }, { "Off", 1 }, { "Test Display", 2 } };
static const tCFMEnumTag kSkateShopTags[3] = { { "Street", 0 }, { "Punk", 1 }, { "Adidas", 2 } };
static const tCFMEnumTag kNISScreensTags[21] = {
    { "Clear", 0 },
    { "Test1", 1 },
    { "SpotFound_BottomLeft", 2 },
    { "SpotFound_BottomRight", 3 },
    { "SpotFound_TopLeft", 4 },
    { "SpotFound_TopRight", 5 },
    { "SpotOwned_BottomLeft", 6 },
    { "SpotOwned_BottomRight", 7 },
    { "SpotOwned_TopLeft", 8 },
    { "SpotOwned_TopRight", 9 },
    { "ProBioInfoOverlay_Left", 10 },
    { "ProBioInfoOverlay_Right", 11 },
    { "ProChallengeIntro_Left", 12 },
    { "ProChallengeIntro_Right", 13 },
    { "SkateAcceptDeclineOverlay", 14 },
    { "Imagesize_DoublePage_Large", 15 },
    { "Imagesize_FullPage_Tall", 16 },
    { "Imagesize_HalfPage_Med", 17 },
    { "Imagesize_QuarterPage_Small", 18 },
    { "Imagesize_SBMCover", 19 },
    { "Imagesize_ThrasherCover", 20 }
};
static const tCFMEnumTag kUnlockCoverageTags[14] = {
    { "SkateboardMag0", 0 },
    { "SkateboardMag1", 1 },
    { "SkateboardMag2", 2 },
    { "SkateboardMag3", 3 },
    { "SkateboardMag4", 4 },
    { "SkateboardMag5", 5 },
    { "SkateboardMag6", 6 },
    { "Thrasher0", 7 },
    { "Thrasher1", 8 },
    { "Thrasher2", 9 },
    { "Thrasher3", 10 },
    { "Thrasher4", 11 },
    { "Thrasher5", 12 },
    { "Thrasher6", 13 }
};
static const tCFMEnumTag kBestTrickTags[15] = {
    { "state 0", 0 },
    { "state 1", 1 },
    { "state 2", 2 },
    { "state 3", 3 },
    { "state 4", 4 },
    { "state 5", 5 },
    { "state 6", 6 },
    { "state 7", 7 },
    { "state 8", 8 },
    { "state 9", 9 },
    { "state 10", 10 },
    { "state 11", 11 },
    { "state 12", 12 },
    { "state 13", 13 },
    { "state 14", 14 }
};
static const tCFMEnumTag kJamTags[15] = {
    { "state 0", 0 },
    { "state active", 1 },
    { "state 2", 2 },
    { "state 3", 3 },
    { "state 4", 4 },
    { "state 5", 5 },
    { "state 6", 6 },
    { "state 7", 7 },
    { "state 8", 8 },
    { "state 9", 9 },
    { "state 10", 10 },
    { "state 11", 11 },
    { "state 12", 12 },
    { "state 13", 13 },
    { "state 14", 14 }
};
static const tCFMEnumTag kSpotRaceTags[15] = {
    { "state 0", 0 },
    { "state 1", 1 },
    { "state 2", 2 },
    { "state 3", 3 },
    { "state 4", 4 },
    { "state 5", 5 },
    { "state 6", 6 },
    { "state 7", 7 },
    { "state 8", 8 },
    { "state 9", 9 },
    { "state 10", 10 },
    { "state 11", 11 },
    { "state 12", 12 },
    { "state 13", 13 },
    { "state 14", 14 }
};
static const tCFMEnumTag kMegarampTags[15] = {
    { "state introduce", 0 },
    { "state active", 1 },
    { "state HIDEMEH", 2 },
    { "state 3", 3 },
    { "state 4", 4 },
    { "state 5", 5 },
    { "state 6", 6 },
    { "state 7", 7 },
    { "state 8", 8 },
    { "state 9", 9 },
    { "state 10", 10 },
    { "state 11", 11 },
    { "state 12", 12 },
    { "state 13", 13 },
    { "state 14", 14 }
};
static const tCFMEnumTag kFollowMeTags[5] = { { "state Intro", 1 }, { "state InProgress", 4 }, { "state Success", 5 }, { "state Failed", 6 }, { "state Summary", 7 } };
static const tCFMEnumTag kAdidasPromotionTags[2] = { { "Gonz Challenge", 0 }, { "Pro Challenge", 1 } };
static const tCFMEnumTag kLBTags[6] = { { "Skate", 0 }, { "OTS", 1 }, { "Best Trick", 2 }, { "Jam", 3 }, { "Death Race", 4 }, { "Spot Race", 5 } };
#if 0 /* 10/10 link only: absent from sk8_na_zd 10/11 (the Test HUD item) */
static const tCFMEnumTag kTestHUDTags[4] = { { "Show", 0 }, { "Hide", 1 }, { "Load", 2 }, { "Unload", 3 } };
#endif

namespace Sk8 {
namespace FE {

/// Codes of the incoming phone calls, indexed by eIncomingCalls.
const char *gIncomingCallCodes[74] = {
    "shingo01",
    "shingo02",
    "joel01",
    "seb01",
    "seb02",
    "joel02",
    "seb03",
    "teamfilm_zero",
    "teamfilm_alien",
    "teamfilm_girl",
    "teamfilm_planb",
    "teamfilm_almost",
    "teamfilm_mystery",
    "teamfilm_baker",
    "teamfilm_enjoi",
    "teamfilm_flip",
    "teamfilm_real",
    "procongrats_zero",
    "procongrats_alien",
    "procongrats_girl",
    "procongrats_planb",
    "procongrats_almost",
    "procongrats_mystery",
    "procongrats_baker",
    "procongrats_enjoi",
    "procongrats_flip",
    "procongrats_real",
    "promodel2_zero",
    "promodel2_alien",
    "promodel2_girl",
    "promodel2_planb",
    "promodel2_almost",
    "promodel2_mystery",
    "promodel2_baker",
    "promodel2_enjoi",
    "promodel2_flip",
    "promodel2_real",
    "switchteam_zero",
    "switchteam_alien",
    "switchteam_girl",
    "switchteam_planb",
    "switchteam_almost",
    "switchteam_mystery",
    "switchteam_baker",
    "switchteam_enjoi",
    "switchteam_flip",
    "switchteam_real",
    "seb04",
    "joel03",
    "seb05",
    "joel04",
    "gonz01",
    "teamfilm02_zero",
    "teamfilm02_alien",
    "teamfilm02_girl",
    "teamfilm02_planb",
    "teamfilm02_almost",
    "teamfilm02_mystery",
    "teamfilm02_baker",
    "teamfilm02_enjoi",
    "teamfilm02_flip",
    "teamfilm02_real",
    "sal01",
    "way01",
    "mikef01",
    "mikef02",
    "mikef03",
    "mikef04",
    "mikef05",
    "mikef06",
    "mikef07",
    "slappy01",
    "adidascode_gonz",
    "adidascode_pro"
};

} // namespace FE
} // namespace Sk8

typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > FrontEndManagerSingleton;
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > StateManagerBackEndSingleton;
typedef SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> > ProgressionManagerSingleton;

/**
  \brief Builds the menu. Every item is constructed, but "Pause Menu", "Find Entries" and
         "Load all headers" are never added to it.
*/
#line 214
// 0x838031C8
cFEDebugMenu::cFEDebugMenu()
    : mTitleItem("Debug Front End Menu"),
      mSpaceItem(40),
      mConsoleVarItem(&mConsoleVarMenu, "Config Variables"),
      mFEFontTestItem(kFEDMC_FEFontTest, "Font Test", 0),
      mFEReloadHUDItem(kFEDMC_ReloadHUD, "Reload HUD", 0),
      mFEPopupTestItem(kFEDMC_FEPopupTest, "Popup Test", 0),
      mFEReplayNoHudItem(kFEDMC_FEReplayNoHud, "Replay", 0),
      mFEBackpackItem(kFEDMC_FEBackpack, "Backpack", 0),
      mFESkateShopItem(kFEDMC_FESkateShop, &mFESkateShopSelected, "SkateShop", 3, kSkateShopTags),
      mFESkateShopSelected(0),
      mFENISScreens(kFEDMC_FENISScreens, &mFENISScreenSelected, "NIS Screens", 21, kNISScreensTags),
      mFENISScreenSelected(0),
      mFEChyronItem(kFEDMC_FEChyron, &mFEChyronSelected, "Chyron", 3, kChyronTags),
      mFEChyronSelected(2),
      mFELanguage(kFEDMC_FELanguage, &mFELanguageSelected, "Languages", 7, kLanguageTags),
      mFELanguageSelected(0),
      mCACMenuItem(&mCACMenu, "CAC Test"),
      mFEToSItem(kFEDMC_ToS, "Terms of Service", 0),
      mFEReadMessage(kFEDMC_ReadMessage, "Read Message", 0),
      mAddIncomingCall(kFEDMC_AddIncomingCall, "Add Incoming Calls", 0),
      mFEDavidTestItem(kFEDMC_FEDavidTest, "Transit Map", 0),
      mFEAdidasItem(kFEDMC_FEAdidas, &mFEAdidasItemSelected, "Adidas Promotion", 2, kAdidasPromotionTags),
      mFEAdidasItemSelected(0),
      mVKBItem(kFEDMC_VKB, "Virtual Keyboard", 0),
      mBestTrickItem(kFEDMC_BestTrickHUD, &mBestTrickSelected, "Best Trick HUD TEST", 15, kBestTrickTags),
      mBestTrickSelected(0),
      mJamItem(kFEDMC_JamHUD, &mJamSelected, "Jam HUD TEST", 15, kJamTags),
      mJamSelected(0),
      mSpotRaceItem(kFEDMC_SpotRaceHUD, &mSpotRaceSelected, "DEMO HUD TESTSTST", 15, kSpotRaceTags),
      mSpotRaceSelected(0),
      mXGamesMegarampItem(kFEDMC_XGamesMegarampHUD, &mXGamesMegarampSelected, "XGames StreetSkating HUD TEST", 15, kMegarampTags),
      mXGamesMegarampSelected(0),
      mUnlockItem(kFEDMC_Unlock, "Unlock Overlay", 0),
      mMedicalBillItem(kFEDMC_MedicalBill, "Medical bill", 0),
      mUnlockCoverageSelected(0),
      mPressAItem(kFEDMC_PressA, &mUnlockCoverageSelected, "Unlock Coverage Overlay", 14, kUnlockCoverageTags),
      mMatchingSkatersItem(kFEDMC_MatchingSkaters, "Matching Skaters Overlay", 0),
      mMatchingSkatersScreenId(-1),
      mSidekickScreenId(-1),
      mFollowMeItem(kFEDMC_FollowMeHUD, &mFollowMeStateSelected, "Follow Me HUD TEST", 5, kFollowMeTags),
      mFollowMeStateSelected(1),
      mFontScreen(-1),
      mFEMemcardSaveProfile(kFEDMC_FEMemcardSaveProfile, "save profile", 0),
      mFEMemcardAutoSave(kFEDMC_FEMemcardAutoSave, "auto save", 0),
      mFEMemcardFindEntries(kFEDMC_FEMemcardFindEntries, "Find Entries", 0),
      mFEMemcardLoadProfile(kFEDMC_FEMemcardLoadProfile, "Load profile", 0),
      mFEMemcardAutoLoadProfile(kFEDMC_FEMemcardAutoLoadProfile, "Auto Load profile", 0),
      mFEMemcardLoadAllHeadersProfile(kFEDMC_FEMemcardLoadAllHeadersProfile, "Load all headers", 0),
      mFEMemcardDeleteProfile(kFEDMC_FEMemcardDeleteProfile, "Delete Profile", 0),
      mOTSLeaderboard(kFEDMC_OTSLeaderboard, "Open OTS Leaderboard", 0),
      mLeaderboardSelected(0),
      mLeaderboardItem(kFEDMC_Leaderboard, &mLeaderboardSelected, "Leaderboard AKA Results Screen NOT THE SIDEKICK ONE!", 6, kLBTags),
      mPS3InviteChyron(kFEDMC_PS3Invite, "Show PS3 Invite Chyron", 0)
#if 0 /* 10/10 link only: absent from sk8_na_zd 10/11 (ctor 0x82B2ACA8: 36 addItem calls, ends with the PS3 invite chyron; no "Test HUD") */
      ,
      mTestHUDSelected(0),
      mTestHUDItem(kFEDMC_TestHUD, &mTestHUDSelected, "Test HUD", 4, kTestHUDTags)
#endif
{
    addItem(&mTitleItem, -1);  // -1: append
    addItem(&mSpaceItem, -1);

    addItem(&mConsoleVarItem, -1);

    addItem(&mCACMenuItem, -1);
    addItem(&mFEFontTestItem, -1);
    addItem(&mFEReloadHUDItem, -1);
    addItem(&mFEReplayNoHudItem, -1);
    addItem(&mFESkateShopItem, -1);
    addItem(&mFENISScreens, -1);
    addItem(&mFEChyronItem, -1);
    addItem(&mFELanguage, -1);
    addItem(&mFEBackpackItem, -1);
    addItem(&mFEPopupTestItem, -1);
    addItem(&mFEToSItem, -1);
    addItem(&mFEReadMessage, -1);
    addItem(&mAddIncomingCall, -1);
    addItem(&mFEDavidTestItem, -1);
    addItem(&mFEAdidasItem, -1);
    addItem(&mVKBItem, -1);
    addItem(&mBestTrickItem, -1);
    addItem(&mJamItem, -1);
    addItem(&mSpotRaceItem, -1);
    addItem(&mXGamesMegarampItem, -1);
    addItem(&mUnlockItem, -1);
    addItem(&mMedicalBillItem, -1);
    addItem(&mPressAItem, -1);
    addItem(&mMatchingSkatersItem, -1);
    addItem(&mFEMemcardSaveProfile, -1);
    addItem(&mFEMemcardAutoSave, -1);
    addItem(&mFEMemcardLoadProfile, -1);
    addItem(&mFEMemcardAutoLoadProfile, -1);
    addItem(&mFEMemcardDeleteProfile, -1);
    addItem(&mFollowMeItem, -1);
    addItem(&mOTSLeaderboard, -1);
    addItem(&mLeaderboardItem, -1);
    addItem(&mPS3InviteChyron, -1);
#if 0 /* 10/10 link only: absent from sk8_na_zd 10/11 */
    addItem(&mTestHUDItem, -1);
#endif

    // mFEPauseMenuItem, mFEMemcardFindEntries and mFEMemcardLoadAllHeadersProfile are not in the menu.
#line 318
}

#line 319
// 0x83803AD0
cFEDebugMenu::~cFEDebugMenu()
{
}

/**
  \brief Runs a command item of the menu.
  \param item  The item chosen (its ID is an eFEDebugMenuCommands).
  \param arg   Unused.
  \return      MIR_ExitMenu after a command, MIR_Null when the menu stays open.
*/
#line 323
// 0x83803D00
tMIR cFEDebugMenu::onCommand(cMenuItem *item, int arg)
{
    switch (item->getID())
    {
        case kFEDMC_FEFontTest:
        {
            // Toggle the font test screen.
            Sk8::FE::FrontEndManager &fe = FrontEndManagerSingleton::Get();

            if (mFontScreen == -1)
            {
                Sk8::FE::sScreenCallBack scrcallback;
                scrcallback.SetIdReference(&mFontScreen);  // the screen writes its id here, and -1 when it closes
                fe.OpenScreen(Sk8::FE::eSk8FEScreenState_DebugFonts, &scrcallback, Sk8::FE::DEFAULT_SCREEN_LAYER);
            }
            else
            {
                fe.CloseScreen(mFontScreen);
            }
        }
            break;

        case kFEDMC_ReloadHUD:
        {
            Sk8::FE::FrontEndManager &fe = FrontEndManagerSingleton::Get();
            fe.GetHudManager().Shutdown();
            fe.GetHudManager().Initialize();

            return MIR_ExitMenu;
        }

        case kFEDMC_FEPopupTest:
        {
            Sk8::FE::FrontEndManager &fe = FrontEndManagerSingleton::Get();

            Sk8::FE::sPopupInfo customDialogTest;
            customDialogTest.SetTitle("#Hello!");  // '#': literal text, not a string id
            customDialogTest.SetDescription("#Groovalicious");
            customDialogTest.SetNumOptions(2);
            customDialogTest.SetOption(0, "#Option Un");
            customDialogTest.SetOption(1, "#Option Un");

            fe.OpenPopup(&customDialogTest);

            return MIR_ExitMenu;
        }

        case kFEDMC_FEReplayNoHud:
        {
            StateManagerBackEndSingleton::Instance().PushState(Sk8::FE::eSk8HUDState_Replay);
            Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(StateManagerBackEndSingleton::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_Replay));
            replay->SetReplayBar(Sk8::BackEndState_Replay::eReplayType_REPLAY_BUFFER);

            return MIR_ExitMenu;
        }

        case kFEDMC_FEBackpack:
        {
            Sk8::StateManagerBackEnd &be = StateManagerBackEndSingleton::Instance();

            if (be.IsStateInStack(Sk8::FE::eSk8HUDState_Options))
            {
                be.PopState(Sk8::FE::eSk8HUDState_Options);
            }
            StateManagerBackEndSingleton::Instance().PushState(Sk8::FE::eSk8HUDState_Backpack);
            return MIR_ExitMenu;
        }

        case kFEDMC_FELanguage:
        {
            cEnumMenuItem *enumItem = static_cast<cEnumMenuItem *>(item);
            Sk8::FE::LanguageManager::SetLanguage(static_cast<Sk8::FE::LanguageManager::eLanguages>(enumItem->getEnum()));
            return MIR_ExitMenu;
        }

        case kFEDMC_FESkateShop:
        {
            Sk8::BE::FEBackEnd *feBackEnd = static_cast<Sk8::BE::FEBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE));

            switch (mFESkateShopSelected)
            {
                case 0:
                    feBackEnd->SetSkateShopType(Sk8::BE::eFESkateShopTypes_Street);
                    break;
                case 1:
                    feBackEnd->SetSkateShopType(Sk8::BE::eFESkateShopTypes_Punk);
                    break;
                case 2:
                    feBackEnd->SetSkateShopType(Sk8::BE::eFESkateShopTypes_Adidas);
                    break;
                default:
                    feBackEnd->SetSkateShopType(Sk8::BE::eFESkateShopTypes_None);
                    break;
            }

            Sk8::StateManagerBackEnd &be = StateManagerBackEndSingleton::Instance();
            be.PushState(Sk8::FE::eSk8HUDState_SkateShopClerk);

            return MIR_ExitMenu;
        }

        case kFEDMC_FENISScreens:
        {
            Sk8::StateManagerBackEnd &be = StateManagerBackEndSingleton::Instance();

            be.SetState(Sk8::FE::eSk8HUDState_NIS, mFENISScreenSelected);  // the sub-state picks the NIS screen

            return MIR_ExitMenu;
        }

        case kFEDMC_FEChyron:
        {
            Sk8::FE::FrontEndManager &fe = FrontEndManagerSingleton::Get();

            switch (mFEChyronSelected)
            {
                case 0:
                    // "On"
                    fe.GetChyron().Enable(true);
                    break;
                case 1:
                    fe.GetChyron().Enable(false);
                    break;
                case 2:
                    fe.GetChyron().Display("#Some artist", "#Some title", "#Some album");
                    break;
                default:
                    break;
            }

            return MIR_Null;  // stays open to try the next choice
        }

        case kFEDMC_ToS:
        {
            Sk8::Flow::Manager &manager = Sk8::SK8App->GetFlowMan();
            Sk8::Flow::StateMessage_ViewTOS *tos = new (kMemCategory_System, "FlowMessage", 1) Sk8::Flow::StateMessage_ViewTOS;

            manager.SendMessage(tos);
            return MIR_ExitMenu;
        }

        case kFEDMC_OTSLeaderboard:
        {
            // Opens the leaderboard of one Own the Spot challenge (a fixed challenge key); the
            // challenge list is fetched but not used.
            eastl::vector<cImportedChallengeWrapper *> allChallenges;
            allChallenges.clear();
            ProgressionManagerSingleton::Get().GetAllChallenges(Sk8::BE::eMapProgCategory_OwnTheSpot, &allChallenges);

            unsigned __int64 challengeKey = 0xF888AF82BB4E5264ULL;

            Sk8::Flow::Manager &manager = Sk8::SK8App->GetFlowMan();
            Sk8::Flow::StateMessage_FE_OpenOTSLeaderboard *ots = new (kMemCategory_System, "FlowMessage", 1) Sk8::Flow::StateMessage_FE_OpenOTSLeaderboard(challengeKey);

            manager.SendMessage(ots);
            return MIR_ExitMenu;
        }

        case kFEDMC_ReadMessage:
        {
            Sk8::StateManagerBackEnd &be = StateManagerBackEndSingleton::Instance();
            Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(Sk8::FE::eSk8HUDState_Sidekick));
            be_sk->SetCurrentMessageType(Sk8::FE::eMESSAGE_GAME_INVITE);
            be.PushState(Sk8::FE::eSk8HUDState_ReadMessage);
            return MIR_ExitMenu;
        }

        case kFEDMC_AddIncomingCall:
        {
            for (int i = 0; i < Sk8::FE::eIncomingCalls_Count; ++i)
            {
                Sk8::FE::ReceiveIncomingCall(Sk8::FE::gIncomingCallCodes[i]);
            }
            return MIR_ExitMenu;
        }

        case kFEDMC_FEDavidTest:
        {
            StateManagerBackEndSingleton::Instance().PushState(Sk8::FE::eSk8HUDState_TransitMap);

            return MIR_ExitMenu;
        }

        case kFEDMC_FEAdidas:
        {
            Sk8::BackEndState_AdidasPromotion *beAdidas = static_cast<Sk8::BackEndState_AdidasPromotion *>(StateManagerBackEndSingleton::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_AdidasPromotion));
            if (mFEAdidasItemSelected == 0)
                beAdidas->SetChallengeType(Sk8::Challenge::eChallengeTypes_Follow);  // "Gonz Challenge"
            else
                beAdidas->SetChallengeType(Sk8::Challenge::eChallengeTypes_Pro);

            Sk8::Flow::Manager &manager = Sk8::SK8App->GetFlowMan();
            Sk8::Flow::StateMessage_AdidasOffer *adidas = new (kMemCategory_System, "FlowMessage", 0) Sk8::Flow::StateMessage_AdidasOffer(mFEAdidasItemSelected);
            manager.SendMessage(Sk8::Net::Ptr<Sk8::Flow::StateMessage>(adidas));

            return MIR_ExitMenu;
        }

        case kFEDMC_VKB:
        {
            Sk8::BackEndState_VirtualKeyboard *be_vkb = static_cast<Sk8::BackEndState_VirtualKeyboard *>(StateManagerBackEndSingleton::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_VirtualKeyboard));

            be_vkb->SetData("#test title", "sometext", NULL, NULL, Sk8::BackEndState_VirtualKeyboard::eVKBMask_None, 128, Sk8::FE::eSk8FEPopup_Unknown);

            Sk8::sBEStateInfo beInfo;
            beInfo.mbKeepPrevious = true;  // the keyboard opens over the current state
            StateManagerBackEndSingleton::Instance().PushState(Sk8::FE::eSk8HUDState_VirtualKeyboard, beInfo);

            return MIR_ExitMenu;
        }

        // HUD tests: show the mission HUD in the state the item picked.
        case kFEDMC_BestTrickHUD:
            StateManagerBackEndSingleton::Instance().SetHUDState(Sk8::FE::eSk8HUDState_MissionBestTrickChallenge, mBestTrickSelected);
            return MIR_ExitMenu;

        case kFEDMC_JamHUD:
            StateManagerBackEndSingleton::Instance().SetHUDState(Sk8::FE::eSk8HUDState_MissionJamChallenge, mJamSelected);
            return MIR_ExitMenu;

        case kFEDMC_SpotRaceHUD:
            StateManagerBackEndSingleton::Instance().SetHUDState(Sk8::FE::eSk8HUDState_MissionSpotRaceChallenge, mSpotRaceSelected);
            return MIR_ExitMenu;

        case kFEDMC_XGamesMegarampHUD:
            StateManagerBackEndSingleton::Instance().SetHUDState(Sk8::FE::eSk8HUDState_MissionXGamesStreetSkatingChallenge, mXGamesMegarampSelected);
            return MIR_ExitMenu;

        case kFEDMC_Unlock:
        {
            cMsgOpenUnlockOverlay msg;
            FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);
            return MIR_ExitMenu;
        }

        case kFEDMC_MedicalBill:
            StateManagerBackEndSingleton::Instance().PushState(Sk8::FE::eSk8HUDState_MedicalBill);
            return MIR_ExitMenu;

        case kFEDMC_PressA:
        {
            Sk8::StateManagerBackEnd &be = StateManagerBackEndSingleton::Instance();
            Sk8::BackEndState_UnlockCoverage *be_unlock = static_cast<Sk8::BackEndState_UnlockCoverage *>(be.GetBackEndState(Sk8::FE::eSk8HUDState_UnlockCoverageOverlay));
            be_unlock->SetDebugMagazine(mUnlockCoverageSelected);

            StateManagerBackEndSingleton::Instance().PushState(Sk8::FE::eSk8HUDState_UnlockCoverageOverlay);
            return MIR_ExitMenu;
        }

        case kFEDMC_MatchingSkaters:
        {
            Sk8::FE::FrontEndManager &fe = FrontEndManagerSingleton::Get();
            if (mMatchingSkatersScreenId > 0)
            {
                // Open: close both screens.
                fe.DestroyScreen(mSidekickScreenId);
                fe.DestroyScreen(mMatchingSkatersScreenId);
                mMatchingSkatersScreenId = -1;
                mSidekickScreenId = -1;
            }
            else
            {
                // The matching skaters overlay sits over the sidekick screen.
                Sk8::FE::sScreenCallBack sidekickcallback;
                sidekickcallback.SetIdReference(&mSidekickScreenId);
                fe.OpenScreen(Sk8::FE::eSk8FEScreenState_SidekickOverlay, &sidekickcallback, Sk8::FE::DEFAULT_SCREEN_LAYER);

                Sk8::FE::sScreenCallBack matchingskatercallback;
                matchingskatercallback.SetIdReference(&mMatchingSkatersScreenId);
                fe.OpenScreen(Sk8::FE::eSk8FEScreenState_MatchingUpSkaters, &matchingskatercallback, Sk8::FE::DEFAULT_SCREEN_LAYER);
            }
            return MIR_ExitMenu;
        }

        case kFEDMC_FollowMeHUD:
            StateManagerBackEndSingleton::Instance().SetHUDState(Sk8::FE::eSk8HUDState_MissionFollowMeChallenge, mFollowMeStateSelected);
            return MIR_ExitMenu;

        // Memory card tests: each starts the memory card flow in one entry state.
        case kFEDMC_FEMemcardSaveProfile:
        {
            Sk8::Flow::Manager &manager = Sk8::SK8App->GetFlowMan();
            Sk8::Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 1) Sk8::Flow::StateMessage_Memcard_Start_Flow;
            msg->mEntryState = EA::Memcard::MEMCARD_SAVE;
            msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();
            manager.SendMessage(Sk8::Net::Ptr<Sk8::Flow::StateMessage>(msg));
            return MIR_ExitMenu;
        }
            break;

        case kFEDMC_FEMemcardAutoSave:
            EA::Memcard::MemcardManager::Get()->RequestAutosave();
            return MIR_ExitMenu;

            break;
        case kFEDMC_FEMemcardFindEntries:
        {
            Sk8::Flow::Manager &manager = Sk8::SK8App->GetFlowMan();
            Sk8::Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 1) Sk8::Flow::StateMessage_Memcard_Start_Flow;
            msg->mEntryState = EA::Memcard::MEMCARD_FIND_ALL_ENTRY;
            msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();
            manager.SendMessage(Sk8::Net::Ptr<Sk8::Flow::StateMessage>(msg));
            return MIR_ExitMenu;
        }

        case kFEDMC_FEMemcardLoadProfile:
        {
            Sk8::Flow::Manager &manager = Sk8::SK8App->GetFlowMan();
            Sk8::Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 1) Sk8::Flow::StateMessage_Memcard_Start_Flow;
            msg->mEntryState = EA::Memcard::MEMCARD_LOAD;
            msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();
            msg->mMemcardFile->InitFilename("NAME");
            manager.SendMessage(Sk8::Net::Ptr<Sk8::Flow::StateMessage>(msg));
            return MIR_ExitMenu;
        }

        case kFEDMC_FEMemcardAutoLoadProfile:
        {
            Sk8::Flow::Manager &manager = Sk8::SK8App->GetFlowMan();
            Sk8::Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 1) Sk8::Flow::StateMessage_Memcard_Start_Flow;
            msg->mEntryState = EA::Memcard::MEMCARD_AUTO_LOAD;
            manager.SendMessage(Sk8::Net::Ptr<Sk8::Flow::StateMessage>(msg));
            return MIR_ExitMenu;
        }

        case kFEDMC_FEMemcardLoadAllHeadersProfile:
        {
            Sk8::Flow::Manager &manager = Sk8::SK8App->GetFlowMan();
            Sk8::Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 1) Sk8::Flow::StateMessage_Memcard_Start_Flow;
            msg->mEntryState = EA::Memcard::MEMCARD_LOAD_ALL_HEADERS;
            msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();
            manager.SendMessage(Sk8::Net::Ptr<Sk8::Flow::StateMessage>(msg));
            return MIR_ExitMenu;
        }

        case kFEDMC_FEMemcardDeleteProfile:
        {
            Sk8::Flow::Manager &manager = Sk8::SK8App->GetFlowMan();
            Sk8::Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 1) Sk8::Flow::StateMessage_Memcard_Start_Flow;
            msg->mEntryState = EA::Memcard::MEMCARD_DELETE;
            msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();
            msg->mMemcardFile->InitFilename("NAME");
            manager.SendMessage(Sk8::Net::Ptr<Sk8::Flow::StateMessage>(msg));
            return MIR_ExitMenu;
        }

        case kFEDMC_Leaderboard:
        {
            // Shows the results screen of a challenge type: its HUD state in the sub-state of its
            // results.
            switch (mLeaderboardSelected)
            {
                case 0:  // "Skate"
                    StateManagerBackEndSingleton::Instance().SetHUDState(Sk8::FE::eSk8HUDState_MissionSkateChallenge, 11);
                    break;

                case 1:  // "OTS"
                    StateManagerBackEndSingleton::Instance().SetHUDState(Sk8::FE::eSk8HUDState_MissionSpotChallenge, 10);
                    break;

                case 2:  // "Best Trick"
                    StateManagerBackEndSingleton::Instance().SetHUDState(Sk8::FE::eSk8HUDState_MissionBestTrickChallenge, 2);
                    break;

                case 3:  // "Jam"
                    StateManagerBackEndSingleton::Instance().SetHUDState(Sk8::FE::eSk8HUDState_MissionJamChallenge, 8);
                    break;

                case 4:  // "Death Race"
                    StateManagerBackEndSingleton::Instance().SetHUDState(Sk8::FE::eSk8HUDState_MissionDeathRaceChallenge, 4);
                    break;

                case 5:  // "Spot Race"
                    StateManagerBackEndSingleton::Instance().SetHUDState(Sk8::FE::eSk8HUDState_MissionSpotRaceChallenge, 4);
                    break;

                default:
                    break;
            }

            return MIR_ExitMenu;
        }

        case kFEDMC_PS3Invite:
        {
            Sk8::FE::FrontEndManager &fe = FrontEndManagerSingleton::Get();
            Sk8::FE::InviteChyron *chyron = fe.GetInviteChyron();
            chyron->Display(Sk8::FE::eSk8FEPopup_Online_Error_DisconnectFromXBL_SP);
            return MIR_ExitMenu;
        }
            break;

#if 0 /* 10/10 link only: absent from sk8_na_zd 10/11 (onCommand 0x82BBA640 switches on cmplwi 0x22: cases 0..34, no kFEDMC_TestHUD) */
        case kFEDMC_TestHUD:
        {
            Sk8::HUD::HUDManager2 &hudMan = FrontEndManagerSingleton::Instance().GetHUDManager2();

            switch (mTestHUDSelected)
            {
                case 0:  // "Show"
                    hudMan.GetHUD(Sk8::HUD::eHUDComponent_Test).Show(true);
                    break;

                case 1:  // "Hide"
                    hudMan.GetHUD(Sk8::HUD::eHUDComponent_Test).Show(false);
                    break;

                case 2:  // "Load"
                    hudMan.Load(Sk8::HUD::eHUDComponent_Test);
                    break;

                case 3:  // "Unload"
                    hudMan.Unload(Sk8::HUD::eHUDComponent_Test);
                    break;

                default:
                    break;
            }

            return MIR_ExitMenu;
        }
            break;
#endif

#line 750
        default:
            XCORE_ASSERT(0);  // not a command of this menu
            break;
    }
    return MIR_Null;
}

// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::StateManagerBackEnd: the screen and HUD stacks of back-end states, their queued requests and the popups.
#include "bestate_manager.h"

#include "ai/aipaths/aipathmanager.h"
#include "be/be_fe.h"
#include "be/be_replay.h"
#include "be/bestates/backpack/bestate_backpack.h"
#include "be/bestates/besttrickchallenge/bestate_besttrickchallenge.h"
#include "be/bestates/cac/bestate_cac.h"
#include "be/bestates/common/bestate_challenge101.h"
#include "be/bestates/common/bestate_challengeinfo.h"
#include "be/bestates/common/bestate_endchallengeoptions.h"
#include "be/bestates/common/bestate_freeskate.h"
#include "be/bestates/common/bestate_idle.h"
#include "be/bestates/common/bestate_jackedoverlay.h"
#include "be/bestates/common/bestate_leaderboard.h"
#include "be/bestates/common/bestate_medicalbill.h"
#include "be/bestates/common/bestate_nis.h"
#include "be/bestates/common/bestate_popup.h"
#include "be/bestates/common/bestate_pressa.h"
#include "be/bestates/common/bestate_signupposter.h"
#include "be/bestates/common/bestate_teleporter.h"
#include "be/bestates/common/bestate_unlock.h"
#include "be/bestates/common/bestate_unlockcoverage.h"
#include "be/bestates/deathracechallenge/bestate_deathracechallenge.h"
#include "be/bestates/demochallenge/bestate_demochallenge.h"
#include "be/bestates/extras/bestate_bonusvideo.h"
#include "be/bestates/extras/bestate_credits.h"
#include "be/bestates/extras/bestate_extras.h"
#include "be/bestates/filmchallenge/bestate_filmchallenge.h"
#include "be/bestates/followmechallenge/bestate_followmechallenge.h"
#include "be/bestates/howtoplay/bestate_howtoplay.h"
#include "be/bestates/howtoplay/bestate_howtoplay_subscreen.h"
#include "be/bestates/jamchallenge/bestate_jamchallenge.h"
#include "be/bestates/main/bestate_bootflow.h"
#include "be/bestates/main/bestate_esrb.h"
#include "be/bestates/main/bestate_freeskateoption.h"
#include "be/bestates/main/bestate_intro.h"
#include "be/bestates/main/bestate_loading.h"
#include "be/bestates/main/bestate_mainmenu.h"
#include "be/bestates/main/bestate_mainmenuoptions.h"
#include "be/bestates/main/bestate_partyplay.h"
#include "be/bestates/movieplayer/bestate_movieplayer.h"
#include "be/bestates/movieplayer/bestate_movieplayernotransition.h"
#include "be/bestates/movieplayer/bestate_movieplayerrop.h"
#include "be/bestates/online/bestate_adidaspromotion.h"
#include "be/bestates/online/bestate_message.h"
#include "be/bestates/online/bestate_tos.h"
#include "be/bestates/options/bestate_cheats.h"
#include "be/bestates/options/bestate_options.h"
#include "be/bestates/photochallenge/bestate_photochallenge.h"
#include "be/bestates/prochallenge/bestate_prochallenge.h"
#include "be/bestates/replay/bestate_ratingmenu.h"
#include "be/bestates/scrapbook/bestate_logbook.h"
#include "be/bestates/scrapbook/bestate_mapscreen.h"
#include "be/bestates/scrapbook/bestate_spotbible.h"
#include "be/bestates/sidekick/bestate_profile.h"
#include "be/bestates/sidekick/bestate_sidekickvideo.h"
#include "be/bestates/sidekick/mediasave/bestate_onlinefootagesave.h"
#include "be/bestates/sidekick/mediasave/bestate_onlinephotosave.h"
#include "be/bestates/sidekick/mediasave/bestate_photosave.h"
#include "be/bestates/sidekick/mediasave/bestate_replaysave.h"
#include "be/bestates/skatechallenge/bestate_skatechallenge.h"
#include "be/bestates/skateshop/bestate_shopclerk.h"
#include "be/bestates/skateshop/bestate_shopcoffeetable.h"
#include "be/bestates/skateshop/bestate_shoplounge.h"
#include "be/bestates/skateshop/bestate_shopmagazines.h"
#include "be/bestates/skateshop/bestate_shopsponsers.h"
#include "be/bestates/skateshop/bestate_shopstore.h"
#include "be/bestates/spotchallenge/bestate_spotchallenge.h"
#include "be/bestates/spotracechallenge/bestate_spotracechallenge.h"
#include "be/bestates/trainstation/bestate_transitmap.h"
#include "be/bestates/tricktutorial/bestate_tricktutorial.h"
#include "be/bestates/tutorialchallenge/bestate_tutorialchallenge.h"
#include "be/bestates/tutorialchallenge/bestate_tutorialcomplete.h"
#include "be/bestates/virtualkeyboard/bestate_virtualkeyboard.h"
#include "be/bestates/xgameschallenge/bestate_xgames_leaderboard.h"
#include "be/bestates/xgameschallenge/bestate_xgames_megaramp.h"
#include "be/bestates/xgameschallenge/bestate_xgames_streetskating.h"
#include "be/missions/be_filmmission.h"
#include "be/missions/be_missionmanager.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "fe/fe_popup.h"
#include "fe/hud/hudtypes.h"
#include "fe/keyboard_usb.h"
#include "generated/eventsys/messages/cmsgadddebugbestatestack.h"
#include "generated/eventsys/messages/cmsgcleardebugstatestack.h"
#include "generated/eventsys/messages/cmsgfemusicstatechange.h"
#include "generated/eventsys/messages/cmsgrumblereset.h"
#include "ICE/runtime/common/icemanager.h"
#include "interfaces/isessionmarker.h"
#include "juice/juiceskatefemanager.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/pauseman.h"
#include "main/sk8appman.h"
#include "presentation/presentation.h"
#include "sim/nismanager.h"

#include <bitset>
#include <string.h>

namespace Sk8 {
/// The back-end states, one row per FE::eSk8HUDState in enum order: the state, the BackEndState class that runs
/// it, then its sFEStateInfo settings (mbPause, mbEnableChyron, mbTransition, mShowHUD, mbHUDStack, mFEMusicState,
/// mbInputToActionscript). gFEStateInfo is built from the settings columns, Initialize creates the classes from the
/// first two. (The binary proves only that Initialize creates all 81 states from one source line; the shared list
/// is a reconstruction.)
#define SK8_BESTATE_LIST(X) \
    X(Idle,                                BackEndState_Idle,                    false, false, false, Show,             false, Ignore,        false) \
    X(FreeSkate,                           BackEndState_FreeSkate,               false, false, false, Show,             true,  InGame,        false) \
    X(NIS,                                 BackEndState_NIS,                     false, false, false, Ignore,           false, InGame,        false) \
    X(MapScreenMain,                       BackEndState_MapScreen,               true,  true,  true,  Hide,             false, Backpack,      true ) \
    X(LogBookFront,                        BackEndState_LogBook,                 true,  true,  true,  Hide,             false, Backpack,      true ) \
    X(SpotBibleFront,                      BackEndState_SpotBible,               true,  true,  true,  Hide,             false, Backpack,      true ) \
    X(SkateShopClerk,                      BackEndState_ShopClerk,               true,  true,  true,  Hide,             false, Ignore,        true ) \
    X(SkateShopLounge,                     BackEndState_ShopLounge,              true,  true,  true,  Hide,             false, Ignore,        true ) \
    X(SkateShopStore,                      BackEndState_ShopStore,               true,  true,  true,  Hide,             false, Ignore,        true ) \
    X(SkateShopCoffeeTable,                BackEndState_ShopCoffeeTable,         true,  true,  true,  Hide,             false, Ignore,        true ) \
    X(SkateShopSponsers,                   BackEndState_ShopSponsers,            true,  true,  true,  Hide,             false, Ignore,        true ) \
    X(SkateShopMagazines,                  BackEndState_ShopMagazines,           true,  true,  true,  Hide,             false, Ignore,        true ) \
    X(Sidekick,                            BackEndState_Sidekick,                true,  true,  true,  Hide,             false, Ignore,        true ) \
    X(SidekickVideo,                       BackEndState_SidekickVideo,           true,  true,  false, Hide,             false, Ignore,        true ) \
    X(ReadMessage,                         BackEndState_Message,                 true,  true,  false, Hide,             false, Ignore,        true ) \
    X(MissionFilmChallenge,                BackEndState_FilmChallenge,           false, false, false, Show,             true,  InGame,        false) \
    X(MissionSpotChallenge,                BackEndState_SpotChallenge,           false, false, false, Show,             true,  InGame,        false) \
    X(MissionPhotoChallenge,               BackEndState_PhotoChallenge,          false, false, false, Show,             true,  InGame,        false) \
    X(MissionSkateChallenge,               BackEndState_SkateChallenge,          false, false, false, Show,             true,  InGame,        false) \
    X(MissionTutorialChallenge,            BackEndState_TutorialChallenge,       false, false, false, Show,             true,  InGame,        false) \
    X(Backpack,                            BackEndState_Backpack,                true,  true,  true,  Hide,             false, Backpack,      true ) \
    X(TermsOfService,                      BackEndState_TOS,                     true,  true,  false, Hide,             false, Ignore,        true ) \
    X(Options,                             BackEndState_Options,                 true,  false, false, HideExceptOnline, false, PauseMenu,     true ) \
    X(EndChallengeOptions,                 BackEndState_EndChallengeOptions,     true,  false, false, Hide,             false, InGame,        true ) \
    X(MedicalBill,                         BackEndState_MedicalBill,             true,  false, false, Hide,             false, InGame,        true ) \
    X(UnlockOverlay,                       BackEndState_Unlock,                  true,  false, false, Hide,             false, InGame,        true ) \
    X(Replay,                              BackEndState_Replay,                  true,  false, false, Hide,             false, Ignore,        true ) \
    X(PhotoSave,                           BackEndState_PhotoSave,               true,  false, false, Ignore,           false, Ignore,        true ) \
    X(ReplaySave,                          BackEndState_ReplaySave,              true,  false, false, Hide,             false, Ignore,        true ) \
    X(OnlinePhotoSave,                     BackEndState_OnlinePhotoSave,         true,  false, false, Hide,             false, Ignore,        true ) \
    X(OnlineFootageSave,                   BackEndState_OnlineFootageSave,       true,  false, false, Hide,             false, Ignore,        true ) \
    X(RatingMenu,                          BackEndState_RatingMenu,              true,  false, false, Hide,             false, Replay,        true ) \
    X(Cheats,                              BackEndState_Cheats,                  true,  false, false, Hide,             false, PauseMenu,     true ) \
    X(TrickTutorial,                       BackEndState_TrickTutorial,           true,  true,  true,  Hide,             false, Backpack,      true ) \
    X(MissionDeathRaceChallenge,           BackEndState_DeathRaceChallenge,      false, false, false, Show,             true,  InGame,        false) \
    X(MissionSpotRaceChallenge,            BackEndState_SpotRaceChallenge,       false, false, false, Show,             true,  InGame,        false) \
    X(MissionBestTrickChallenge,           BackEndState_BestTrickChallenge,      false, false, false, Show,             true,  InGame,        false) \
    X(MissionProChallenge,                 BackEndState_ProChallenge,            false, false, false, Show,             true,  InGame,        false) \
    X(MissionJamChallenge,                 BackEndState_JamChallenge,            false, false, false, Show,             true,  InGame,        false) \
    X(MissionDemoChallenge,                BackEndState_DemoChallenge,           false, false, false, Show,             true,  InGame,        false) \
    X(MissionXGamesMegarampChallenge,      BackEndState_XGamesMegaramp,          false, false, false, Show,             true,  InGame,        false) \
    X(MissionXGamesStreetSkatingChallenge, BackEndState_XGamesStreetSkating,     false, false, false, Show,             true,  InGame,        false) \
    X(CaC,                                 BackEndState_CaC,                     true,  true,  true,  Hide,             false, Ignore,        true ) \
    X(CaCDetails,                          BackEndState_CaCDetails,              true,  false, false, Hide,             false, Ignore,        true ) \
    X(ExtrasMenu,                          BackEndState_Extras,                  true,  true,  true,  Hide,             false, MainMenu,      true ) \
    X(BonusVideo,                          BackEndState_BonusVideo,              true,  false, false, Hide,             false, Ignore,        false) \
    X(Credits,                             BackEndState_Credits,                 true,  true,  true,  Hide,             false, Off,           true ) \
    X(MainMenu,                            BackEndState_MainMenu,                true,  true,  true,  Hide,             false, MainMenu,      true ) \
    X(BootFlow,                            BackEndState_BootFlow,                true,  false, true,  Hide,             false, Ignore,        true ) \
    X(LeaderBoard,                         BackEndState_LeaderBoard,             true,  false, false, HideExceptOnline, true,  Leaderboard,   true ) \
    X(XGamesLeaderBoard,                   BackEndState_XGamesLeaderBoard,       true,  false, false, Show,             true,  InGame,        true ) \
    X(MoviePlayer,                         BackEndState_MoviePlayer,             true,  false, true,  Hide,             false, Off,           false) \
    X(MoviePlayerROP,                      BackEndState_MoviePlayerRop,          true,  false, false, Hide,             false, Off,           false) \
    X(MoviePlayerNoTransition,             BackEndState_MoviePlayerNoTransition, true,  false, false, Hide,             false, Off,           false) \
    X(LoadingTips,                         BackEndState_LoadingTips,             true,  false, true,  Hide,             false, Loading,       false) \
    X(LoadingController,                   BackEndState_LoadingController,       true,  false, true,  Hide,             false, Loading,       false) \
    X(LoadingQuick,                        BackEndState_LoadingQuick,            false, false, true,  Hide,             false, Loading,       false) \
    X(LoadingBlank,                        BackEndState_LoadingTips,             true,  false, true,  Hide,             false, Loading,       false) \
    X(LoadingWelcome,                      BackEndState_LoadingWelcome,          true,  false, true,  Hide,             false, Loading,       false) \
    X(Intro,                               BackEndState_Intro,                   true,  false, true,  Hide,             false, Ignore,        false) \
    X(HowToPlaySubscreen,                  BackEndState_HowToPlaySubscreen,      true,  true,  false, Hide,             false, MainMenu,      false) \
    X(HowToPlay,                           BackEndState_HowToPlay,               true,  true,  false, Hide,             false, MainMenu,      false) \
    X(AdidasPromotion,                     BackEndState_AdidasPromotion,         true,  false, false, Hide,             false, Ignore,        true ) \
    X(TransitMap,                          BackEndState_TransitMap,              true,  false, false, Hide,             false, Ignore,        true ) \
    X(Profile,                             BackEndState_Profile,                 true,  false, true,  Hide,             false, Ignore,        true ) \
    X(SignUpPoster,                        BackEndState_SignUpPoster,            true,  false, false, Hide,             false, InGame,        true ) \
    X(Popup,                               BackEndState_Popup,                   true,  false, false, Hide,             false, Ignore,        true ) \
    X(MissionFollowMeChallenge,            BackEndState_FollowMeChallenge,       false, false, false, Show,             true,  InGame,        false) \
    X(VirtualKeyboard,                     BackEndState_VirtualKeyboard,         true,  true,  false, Ignore,           false, Ignore,        true ) \
    X(ComingSoon,                          BackEndState_ComingSoon,              false, false, true,  Hide,             false, Ignore,        true ) \
    X(PartyPlay,                           BackEndState_PartyPlay,               true,  true,  true,  Hide,             false, Ignore,        true ) \
    X(Challenge101,                        BackEndState_Challenge101,            true,  false, false, Show,             false, InGame,        true ) \
    X(ChallengeInfo,                       BackEndState_ChallengeInfo,           true,  false, false, Hide,             false, Ignore,        true ) \
    X(TutorialComplete,                    BackEndState_TutorialComplete,        true,  false, false, Hide,             false, InGame,        true ) \
    X(PressA,                              BackEndState_PressA,                  true,  false, false, Hide,             false, InGame,        true ) \
    X(FreeSkateOption,                     BackEndState_FreeSkateOption,         true,  true,  true,  Hide,             false, Ignore,        true ) \
    X(Teleporter,                          BackEndState_Teleporter,              true,  false, false, Hide,             false, Ignore,        true ) \
    X(JackedOverlay,                       BackEndState_JackedOverlay,           true,  false, false, Hide,             false, JackedOverlay, false) \
    X(UnlockCoverageOverlay,               BackEndState_UnlockCoverage,          true,  false, false, Hide,             false, Ignore,        false) \
    X(MainMenuOptions,                     BackEndState_MainMenuOptions,         true,  true,  true,  Hide,             false, Ignore,        true ) \
    X(ESRB,                                BackEndState_ESRB,                    true,  false, true,  Hide,             false, Off,           false)

/// One gFEStateInfo row of a SK8_BESTATE_LIST entry.
#define SK8_BESTATE_INFO(state, StateClass, pause, chyron, transition, hud, hudStack, music, inputToActionscript) \
    { pause, chyron, transition, FE::eHUDState_##hud, hudStack, FE::eFEMusicState_##music, inputToActionscript },

sFEStateInfo gFEStateInfo[FE::eSk8HUDState_Max] =
{
    SK8_BESTATE_LIST(SK8_BESTATE_INFO)
};

#undef SK8_BESTATE_INFO

} // namespace Sk8

// The binary's line numbers (the asserts' __LINE__) resume here.
#line 150
namespace {

cVarIntRef kbFEGMissionFailedTimeout("FE", "kbFEGMissionFailedTimeout", "Timeout for failed conditions", 4000, 0, 5000, NULL);

} // namespace

/// Front end screen states of the HUD's action overlay (FrontEndManager::SetScreenState).
enum
{
    kActionOverlay_SessionMarkerOpen = 17,      ///< Shows the session marker overlay.
    kActionOverlay_SessionMarkerClose = 18      ///< Hides it.
};

namespace Sk8 {

/// Names of the back-end state classes, indexed by FE::eSk8HUDState (Presentation prints them). Home proven by
/// the binary's .rdata: the 81 name literals follow this file's console variable strings (game337).
#define SK8_BESTATE_NAME(state, StateClass, pause, chyron, transition, hud, hudStack, music, inputToActionscript) #StateClass,
const char *gBEStateNames[FE::eSk8HUDState_Max] =
{
    SK8_BESTATE_LIST(SK8_BESTATE_NAME)
};
#undef SK8_BESTATE_NAME










// 0x83898CC0
StateManagerBackEnd::StateManagerBackEnd()
{
    mHUDStateStack.clear();
    mNextHUDStateStack.clear();

    mStateStack.clear();
    mNextStateStack.clear();

    mInputLocked = false;
    mFEMusicState = FE::eFEMusicState_Ignore;
    mbDisableBackpackAndPauseMenu = false;
    mbDisablePushAndSet = false;
    mbSessionMarkerUp = false;
}

// 0x83898DF0
StateManagerBackEnd::~StateManagerBackEnd()
{
}
/// Creates the back-end state object of every FE::eSk8HUDState (SK8_BESTATE_LIST).
// 0x83898E50
void StateManagerBackEnd::Initialize()
{
#define SK8_BESTATE_CREATE(state, StateClass, pause, chyron, transition, hud, hudStack, music, inputToActionscript) \
    mBackEndStates[FE::eSk8HUDState_##state] = new (kMemCategory_FE, "StateManagerBackEnd", EA::Allocator::MEM_PERM) StateClass();

    SK8_BESTATE_LIST(SK8_BESTATE_CREATE)

#undef SK8_BESTATE_CREATE
}
/// Deletes the back-end state objects.
// 0x8389A908
void StateManagerBackEnd::Shutdown()
{
    for (FE::eSk8HUDState i = FE::eSk8HUDState_Idle; i < FE::eSk8HUDState_Max; i++)
    {
        delete mBackEndStates[i];
        mBackEndStates[i] = NULL;
    }
}
/// Leaves a state: OnLeave, then the screen transition to targetstate (or the screen is removed when the state
/// has no transition), and a pausing state releases its front end pause.
// 0x8389A9B8
void StateManagerBackEnd::UpdateOnLeave(FE::eSk8HUDState currentstate, FE::eSk8HUDState targetstate)
{
    mBackEndStates[currentstate]->OnLeave();

    if (!gFEStateInfo[currentstate].mbTransition)
    {
        mBackEndStates[currentstate]->RemoveScreen();
    }
    else
    {
        mBackEndStates[currentstate]->UpdateScreenTransition(targetstate);
    }

    if (gFEStateInfo[currentstate].mbPause == true)
    {
        if (ThePauseMan::IsValid())
        {
            ThePauseMan::Get().Pull(kPAUSE_STATE_FRONTEND);
        }
    }
}

// 0x8389AAA0
bool StateManagerBackEnd::CheckForSessionMarker(int keycode)
{
    // The left bumper opens the session marker overlay, its release closes it; true while it is up.
    if (!CheckForPauseState())
    {
        return false;
    }
    GameModule *game = QueryModule<GameModule>(SK8App->GetActiveModule());
    if (game)
    {
        const ISessionMarker *pSessionMarker = game->GetSessionMarker();

        if (pSessionMarker && (pSessionMarker->IsUseAllowed() || pSessionMarker->IsSetAllowed()))
        {
            if (keycode == FE::eAptInput_AptLShift1)
            {
                EnableSessionMarkerOverlay(true);
            }
        }
    }

    if (keycode == FE::eAptInput_AptLShift1Released)
    {
        EnableSessionMarkerOverlay(false);
    }

    if (mbSessionMarkerUp)
    {
        return true;
    }

    return false;
}
/// Shows or hides the session marker overlay (never shown without a session marker), with the bumper sound.
// 0x8389ABB0
void StateManagerBackEnd::EnableSessionMarkerOverlay(bool bEnable)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int actionOverlay = fe.GetHudManager().GetActionOverlay();

    GameModule *module = QueryModule<GameModule>(SK8App->GetActiveModule());
    if (module->GetSessionMarker() == NULL)
    {
        bEnable = false;
    }

    if (bEnable)
    {
        if (!mbSessionMarkerUp)
        {
            FE::GlobalFEPlaySound(FE::FE_SOUND_LEFT_BUMPER_POPUP);
            mbSessionMarkerUp = true;
            fe.SetScreenState(actionOverlay, kActionOverlay_SessionMarkerOpen);
        }
    }
    else
    {
        if (mbSessionMarkerUp == true)
        {
            mbSessionMarkerUp = false;
            fe.SetScreenState(actionOverlay, kActionOverlay_SessionMarkerClose);
        }
    }
}


/// Result of setting the session marker from the overlay: closes it on success, else plays the refusal sound.
// 0x8389AC90
void StateManagerBackEnd::OnTrySetSessionMarker(bool success)
{
    if (mbSessionMarkerUp)
    {
        if (success)
        {
            FE::GlobalFEPlaySound(FE::FE_SOUND_LEFT_BUMPER_SET);
            EnableSessionMarkerOverlay(false);
        }
        else
        {
            FE::GlobalFEPlaySound(FE::FE_SOUND_LEFT_BUMPER_SELECT);
        }
    }
}
/// Result of going to the session marker from the overlay: closes it on success, else plays the refusal sound.
// 0x8389ACF0
void StateManagerBackEnd::OnTryUseSessionMarker(bool success)
{
    if (mbSessionMarkerUp)
    {
        if (success)
        {
            FE::GlobalFEPlaySound(FE::FE_SOUND_LEFT_BUMPER_GO);
            EnableSessionMarkerOverlay(false);
        }
        else
        {
            FE::GlobalFEPlaySound(FE::FE_SOUND_LEFT_BUMPER_SELECT);
        }
    }
}
// 0x8389AD50
void StateManagerBackEnd::SetSessionMarkerClosed()
{
    // Hides the session marker overlay without a sound.
    if (mbSessionMarkerUp == true)
    {
        mbSessionMarkerUp = false;
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
        int actionOverlay = fe.GetHudManager().GetActionOverlay();
        fe.SetScreenState(actionOverlay, kActionOverlay_SessionMarkerClose);
    }
}
// 0x8389ADB8
bool StateManagerBackEnd::CheckForBackpack(int keycode)
{
    // Back opens the backpack (online: the smart phone) or pops back out of it; true when the input is used.
    if ((bool)kbEnableDownloadableDEMO)
    {
        return false;
    }
    if (!CheckForPauseState())
    {
        return false;
    }
    if (mbDisableBackpackAndPauseMenu)
    {
        return false;
    }
    if (mStateStack.size() != 0 && mNextStateStack.size() == 0)
    {
        FE::eSk8HUDState currentstate = mStateStack.back().mScreen;

        XCORE_ASSERT(currentstate>=Sk8::FE::eSk8HUDState_Idle && currentstate<Sk8::FE::eSk8HUDState_Max);

        BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
        BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);

        StateManagerBackEnd &be = TheBackEndStateManager::Instance();

        if (keycode == FE::eAptInput_AptSelect && !replayBackEnd->IsReplayState() && Presentation::Get() && !Presentation::Get()->IsInReplay())
        {
            if (gameBackEnd->GetIsNetworkGame())
            {
                // Online the back button opens the smart phone instead.
                if (!be.IsStateInStack(FE::eSk8HUDState_Sidekick))
                {
                    if (mBackEndStates[FE::eSk8HUDState_Sidekick]->GetScreenState() == FE::eScreenState_None)
                    {
                        Flow::Manager &manager = SK8App->GetFlowMan();
                        Flow::StateMessage_OpenSmartPhone *phone = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_PERM) Flow::StateMessage_OpenSmartPhone();
                        phone->mSmartPhoneState = BackEndState_Sidekick::eSidekick_Online;
                        manager.SendMessage(phone);
                    }
                }
            }
            else
            {
                if (!be.IsStateInStack(FE::eSk8HUDState_Backpack))
                {
                    if (mBackEndStates[FE::eSk8HUDState_Backpack]->GetScreenState() == FE::eScreenState_None)
                    {
                        mInputLocked = true;

                        be.PushState(FE::eSk8HUDState_Backpack);
                    }
                }
                else
                {
                    // Back out of the backpack (and whatever it opened).
                    if (be.GetState() == FE::eSk8HUDState_Backpack)
                    {
                        be.PopState(FE::eSk8HUDState_Backpack);
                    }
                    else
                    {
                        be.PopToState(FE::eSk8HUDState_Backpack);
                    }
                }
            }
            return true;
        }
    }

    return false;
}






/// The start button opens the pause menu (Options), except in a replay, a film challenge replay, while the AI path
/// manager blocks the front end menu or while the menus are disabled.
/// \return  Whether the input is used.
// 0x8389B058
bool StateManagerBackEnd::CheckForOptions(int keycode)
{
    if (!CheckForPauseState())
    {
        return false;
    }

    if (mbDisableBackpackAndPauseMenu)
    {
        return false;
    }

    if (mStateStack.size() != 0 && mNextStateStack.size() == 0)
    {
        BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
        StateManagerBackEnd &be = TheBackEndStateManager::Instance();

        BE::FilmMissionBackEnd *pFilmMission = BE::MissionBackEndManager::GetFilmMission();

        bool bIsFilmMissionReplayActive = false;

        if (pFilmMission)
        {
            bIsFilmMissionReplayActive = pFilmMission->GetInReplay();
        }

        if (keycode == FE::eAptInput_AptStart && !replayBackEnd->IsReplayState() && AIPath::ThePathManager::Get().EnableFrontendMenu() && Presentation::Get() && !Presentation::Get()->IsInReplay() && !bIsFilmMissionReplayActive)
        {
            if (!be.IsStateInStack(FE::eSk8HUDState_Options))
            {
                if (mBackEndStates[FE::eSk8HUDState_Options]->GetScreenState() == FE::eScreenState_None)
                {
                    mInputLocked = true;
                    be.PushState(FE::eSk8HUDState_Options);
                }
            }

            return true;
        }
    }

    return false;
}







/// \return  Whether the player may open the pause menu or the backpack: in game, no pausing state on either stack,
///          no NIS, no create-a-character and the game not paused by anything but the manual camera.
// 0x8389B1C8
bool StateManagerBackEnd::CheckForPauseState()
{
    BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);
    if (feBackEnd->GetFEState() != BE::FEBackEnd::eFE_STATE_IN_GAME)
    {
        return false;
    }

    if (mStateStack.size() != 0)
    {
        FE::eSk8HUDState currentstate = mStateStack.back().mScreen;
        if (gFEStateInfo[currentstate].mbPause)
        {
            return false;
        }
    }

    if (mHUDStateStack.size() != 0)
    {
        FE::eSk8HUDState currentstate = mHUDStateStack.back().mScreen;
        if (gFEStateInfo[currentstate].mbPause)
        {
            return false;
        }
    }

    if (TheSimulation::Get().GetNISManager().IsInNIS())
    {
        return false;
    }

    FE::CaCManager &cacManager = SingletonHolder<FE::CaCManager, DynamicMemorySingletonTypeTraits<FE::CaCManager> >::Instance();
    if (cacManager.IsActive())
    {
        return false;
    }

    if (ThePauseMan::Get().GetOwner() != kPAUSE_STATE_INIT && ThePauseMan::Get().GetOwner() != kPAUSE_STATE_MANUALCAM)
    {
        return false;
    }

    return true;
}






/// Enters a state: shows or hides the HUD (screen stack states; mShowHUD), takes the front end pause for a pausing
/// state (resetting the rumble outside the front end), enables or disables the chyron, then OnEnter.
// 0x8389B320
void StateManagerBackEnd::UpdateOnEnter(FE::eSk8HUDState currentstate)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    if (gFEStateInfo[currentstate].mShowHUD != FE::eHUDState_Ignore
        // HUD states leave the HUD as it is.
        && !gFEStateInfo[currentstate].mbHUDStack)
    {
        if (gFEStateInfo[currentstate].mShowHUD == FE::eHUDState_Show)
        {
            fe.GetHudManager().Show(true);
            fe.GetHudManager().SetOnlineHudsVisible(true);
        }
        else if (gFEStateInfo[currentstate].mShowHUD == FE::eHUDState_Hide)
        {
            fe.GetHudManager().Show(false);
            fe.GetHudManager().SetOnlineHudsVisible(false);
        }
        else if (gFEStateInfo[currentstate].mShowHUD == FE::eHUDState_HideExceptOnline)
        {
            fe.GetHudManager().Show(false);
            fe.GetHudManager().SetOnlineHudsVisible(true);
        }
    }

    if (gFEStateInfo[currentstate].mbPause == true)
    {
        if (ThePauseMan::IsValid())
        {
            BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);

            if (feBackEnd->GetFEState() != BE::FEBackEnd::eFE_STATE_IN_FE)
            {
                cMsgRumbleReset msg(true);
                TheSimulation::Get().GetBroadcaster().SendMsg(msg);
            }

            ThePauseMan::Get().Push(kPAUSE_STATE_FRONTEND);
        }
    }

    if (gFEStateInfo[currentstate].mbEnableChyron)
    {
        if (!fe.GetChyron().IsEnabled())
        {
            fe.GetChyron().Enable(true);

            fe.GetChyron().DisplayCurrentPlayingSong();
        }
    }
    else
    {
        fe.GetChyron().Enable(false);
    }

    mBackEndStates[currentstate]->OnEnter();
}












/// \return  Whether a screen stack state is on the screen stack or queued for it.
// 0x8389B578
bool StateManagerBackEnd::IsStateInStack(FE::eSk8HUDState stateId)
{
    XCORE_ASSERT(gFEStateInfo[ stateId ].mbHUDStack == false);
    eastl::vector<sStateStack, eastl::allocator>::iterator nextStateIterator;
    eastl::vector<sStateStack, eastl::allocator>::iterator hudStateIterator;

    for (hudStateIterator = mStateStack.begin(); hudStateIterator != mStateStack.end(); ++hudStateIterator)
    {
        if (hudStateIterator->mScreen == stateId)
            return true;
    }

    for (nextStateIterator = mNextStateStack.begin(); nextStateIterator != mNextStateStack.end(); ++nextStateIterator)
    {
        if (nextStateIterator->mScreen == stateId)
            return true;
    }

    return false;
}


/// \return  Whether a HUD state is on the HUD stack or queued for it.
// 0x8389B690
bool StateManagerBackEnd::IsHUDStateInStack(FE::eSk8HUDState stateId)
{
    XCORE_ASSERT(gFEStateInfo[ stateId ].mbHUDStack == true);
    eastl::vector<sStateStack, eastl::allocator>::iterator nextStateIterator;
    eastl::vector<sStateStack, eastl::allocator>::iterator hudStateIterator;

    for (hudStateIterator = mHUDStateStack.begin(); hudStateIterator != mHUDStateStack.end(); ++hudStateIterator)
    {
        if (hudStateIterator->mScreen == stateId)
            return true;
    }

    for (nextStateIterator = mNextHUDStateStack.begin(); nextStateIterator != mNextHUDStateStack.end(); ++nextStateIterator)
    {
        if (nextStateIterator->mScreen == stateId)
            return true;
    }

    return false;
}

/// Carries out a set request: a state already on top only gets the new sub state; otherwise the top is left and
/// replaced (or the state pushed onto an empty stack) and entered. The top state then gets SetState(subState).
// 0x8389B7A8
void StateManagerBackEnd::ExecuteSetState(eastl::vector<sStateStack, eastl::allocator> *pStack, FE::eSk8HUDState stateId, int subState)
{
    FE::eSk8HUDState currentstate = FE::eSk8HUDState_Unknown;

    sStateStack state;
    state.mScreen = stateId;
    state.mInfo.mbKeepPrevious = false;
    state.mInfo.mSubState = subState;

    if (pStack->size() != 0)
    {
        currentstate = pStack->back().mScreen;

        if (stateId != currentstate)
        {
            UpdateOnLeave(currentstate, stateId);
            pStack->pop_back();

            pStack->push_back(state);
            UpdateOnEnter(stateId);
            ChangeFEMusicState(stateId);
            currentstate = pStack->back().mScreen;
        }
        else
        {
            pStack->back().mInfo.mSubState = subState;
        }
    }
    else
    {
        pStack->push_back(state);
        UpdateOnEnter(stateId);
        ChangeFEMusicState(stateId);
        currentstate = stateId;
    }

    mBackEndStates[currentstate]->SetState(subState);
}
/// Carries out a push request: the current top is left (or, with mbKeepPrevious, kept and shown or hidden as
/// mbKeepPreviousVisible says), the music follows the new state, which is pushed, given its info, entered and
/// set to its sub state. A state may be on its stack only once.
// 0x8389B8F0
void StateManagerBackEnd::ExecutePushState(eastl::vector<sStateStack, eastl::allocator> *pStack, FE::eSk8HUDState stateId, sBEStateInfo stateInfo)
{
    XCORE_ASSERT(stateId>=Sk8::FE::eSk8HUDState_Idle && stateId<Sk8::FE::eSk8HUDState_Max);

    // A state may be on its stack only once.
    if (pStack == &mStateStack)
    {
        if (IsStateInStack(stateId))
        {
            XCORE_ASSERT(0);
        }
    }
    else
    {
        if (IsHUDStateInStack(stateId))
        {
            XCORE_ASSERT(0);
        }
    }

    bool bKeepPrevious = stateInfo.mbKeepPrevious;
    bool bKeepPreviousVisible = stateInfo.mbKeepPreviousVisible;
    int subState = stateInfo.mSubState;

    if (pStack->size() != 0)
    {
        // The state under the new one remembers whether it stays (and stays visible), for its return
        // (ExecutePopState) and for Update.
        pStack->back().mInfo.mbKeepPrevious = bKeepPrevious;
        pStack->back().mInfo.mbKeepPreviousVisible = bKeepPreviousVisible;
        FE::eSk8HUDState currentstate = pStack->back().mScreen;

        if (!bKeepPrevious)
        {


            XCORE_ASSERT(currentstate>=Sk8::FE::eSk8HUDState_Idle && currentstate<Sk8::FE::eSk8HUDState_Max);

            UpdateOnLeave(currentstate, stateId);
        }
        else
        {
            mBackEndStates[currentstate]->Show(bKeepPreviousVisible);
        }

        ChangeFEMusicState(stateId);
    }
    else
    {
        ChangeFEMusicState(stateId);
    }

    sStateStack state;
    state.mScreen = stateId;
    state.mInfo.mbKeepPrevious = false;
    state.mInfo.mbKeepPreviousVisible = false;
    state.mInfo.mSubState = subState;

    pStack->push_back(state);

    mBackEndStates[state.mScreen]->SetInfo(&stateInfo);
    UpdateOnEnter(state.mScreen);
    mBackEndStates[state.mScreen]->SetState(subState);

    BackEndState *pBEState = GetBackEndState(stateId);

    if (gFEStateInfo[stateId].mbTransition == true)
    {
        // A state with a screen transition replaces the screen under it.









        XCORE_ASSERT(stateInfo.mbKeepPrevious==false);
        XCORE_ASSERT(stateInfo.mbKeepPreviousVisible==false);

        // The screen type is read but not used.
        FE::eSk8FEScreenState screen = pBEState->GetScreenType();
    }
    else
    {
        FE::eSk8FEScreenState screen = pBEState->GetScreenType();
    }
}














// 0x8389BC18
FE::eSk8HUDState StateManagerBackEnd::GetState()
{
    XCORE_ASSERT(mStateStack.size() != 0);
    return mStateStack.back().mScreen;
}

// 0x8389BC78
FE::eSk8HUDState StateManagerBackEnd::GetHUDState()
{
    XCORE_ASSERT(mHUDStateStack.size() != 0);
    return mHUDStateStack.back().mScreen;
}

// 0x8389BCD8
void StateManagerBackEnd::ExecutePopState(eastl::vector<sStateStack, eastl::allocator> *pStack)
{
    XCORE_ASSERT(mStateStack.size() != 0);
    // Pops the top state; the one under it is entered again, or only shown again when it was kept.

    FE::eSk8HUDState currentstate = pStack->back().mScreen;
    pStack->pop_back();
    if (pStack->size() != 0)
    {
        FE::eSk8HUDState newstate = pStack->back().mScreen;
        UpdateOnLeave(currentstate, newstate);
        XCORE_ASSERT(newstate != Sk8::FE::eSk8HUDState_Unknown);

        ChangeFEMusicState(newstate);

        if (!pStack->back().mInfo.mbKeepPrevious)
        {
            UpdateOnEnter(newstate);
        }
        else
        {
            // The state stayed under the popped one: show it again and take the pause back that UpdateOnLeave
            // released.
            if (gFEStateInfo[newstate].mbPause == true)
            {
                if (ThePauseMan::IsValid())
                {
                    BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);

                    if (feBackEnd->GetFEState() != BE::FEBackEnd::eFE_STATE_IN_FE)
                    {
                        cMsgRumbleReset msg(true);
                        TheSimulation::Get().GetBroadcaster().SendMsg(msg);
                    }

                    ThePauseMan::Get().Push(kPAUSE_STATE_FRONTEND);
                }
            }

            mBackEndStates[newstate]->Show(true);
        }
    }
    else
    {
        UpdateOnLeave(currentstate, FE::eSk8HUDState_Max);
        ChangeFEMusicState(FE::eSk8HUDState_Idle);
    }
}


// 0x8389BEB0
BackEndState *StateManagerBackEnd::GetActiveState()
{
    if (mPopupList.size() != 0)
    {
        return mBackEndStates[FE::eSk8HUDState_Popup];
    }

    if (mStateStack.size() != 0
        // An Idle screen stack passes to the HUD stack.
        && mStateStack.back().mScreen != FE::eSk8HUDState_Idle)
    {
        return mBackEndStates[mStateStack.back().mScreen];
    }

    if (mHUDStateStack.size() != 0)
    {
        return mBackEndStates[mHUDStateStack.back().mScreen];
    }

    return NULL;
}
/// Carries out a request to pop a given state: the states above it are popped too (each one kept under the
/// one above it is left as well), then the new top is entered.
// 0x8389BF78
void StateManagerBackEnd::ExecutePopState(eastl::vector<sStateStack, eastl::allocator> *pStack, FE::eSk8HUDState state)
{
    if (pStack->size() != 0)
    {
        XCORE_ASSERT(state != Sk8::FE::eSk8HUDState_Popup);

        if (IsStateInStack(state))
        {
            bool bPop = true;

            FE::eSk8HUDState currentstate = pStack->back().mScreen;
            if (currentstate == state)
            {
                ExecutePopState(pStack);
            }
            else
            {
                UpdateOnLeave(currentstate, FE::eSk8HUDState_Max);

                while (bPop)
                {
                    pStack->pop_back();

                    if (currentstate == state)
                    {
                        currentstate = pStack->back().mScreen;
                        UpdateOnEnter(currentstate);
                        ChangeFEMusicState(currentstate);
                        bPop = false;
                        break;
                    }

                    currentstate = pStack->back().mScreen;

                    if (pStack->back().mInfo.mbKeepPrevious)
                    {
                        UpdateOnLeave(currentstate, FE::eSk8HUDState_Max);
                    }

                }
            }
        }
    }
}
/// Carries out a pop-to request: pops until the given state is on top (leaving each kept state on the way), then
/// enters it.
// 0x8389C0C8
void StateManagerBackEnd::ExecutePopToState(eastl::vector<sStateStack, eastl::allocator> *pStack, FE::eSk8HUDState state)
{
    if (pStack->size() != 0)
    {
        XCORE_ASSERT(IsStateInStack(state) == true);

        bool bPop = true;

        FE::eSk8HUDState currentstate = pStack->back().mScreen;

        if (currentstate != state)
        {
            UpdateOnLeave(currentstate, FE::eSk8HUDState_Max);

            while (bPop)
            {
                pStack->pop_back();

                currentstate = pStack->back().mScreen;

                if (currentstate == state)
                {
                    UpdateOnEnter(currentstate);
                    bPop = false;
                    break;
                }
                else
                {
                    if (pStack->back().mInfo.mbKeepPrevious)
                    {
                        UpdateOnLeave(currentstate, FE::eSk8HUDState_Max);
                    }
                }
            }

            ChangeFEMusicState(currentstate);
        }
    }
}


/// Lets the popup take input, else the tops of both stacks (the Disable*ForCurrentFrame calls hold it back).
// 0x8389C1F0
void StateManagerBackEnd::PrepareInput()
{
    if (mPopupList.size() != 0)
    {
        BackEndState *pPopup = GetBackEndState(FE::eSk8HUDState_Popup);

        pPopup->AllowInput(true);
    }
    else
    {
        if (mStateStack.size() != 0)
        {
            FE::eSk8HUDState currentstate = mStateStack.back().mScreen;
            mBackEndStates[currentstate]->AllowInput(true);
        }

        if (mHUDStateStack.size() != 0)
        {
            FE::eSk8HUDState currentstate = mHUDStateStack.back().mScreen;
            mBackEndStates[currentstate]->AllowInput(true);
        }
    }
}
// 0x8389C2C8
void StateManagerBackEnd::ReceiveInput(int screenId, int keycode, int controller)
{
    // Routes a key to the popup, the manager's own keys (CheckFor*), then the tops of the stacks.
#if !defined(EA_PLATFORM_XENON)
    if (FE::Sk8PcFeInputTrace())
        XCORE_PRINT("Default", "[fe input] ReceiveInput key %d pad %d\n", keycode, controller);
#endif
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    if (!fe.IsMultiTransitionComplete())
        return;

    if (mNextStateStack.size() != 0)
        return;

    if (mNextHUDStateStack.size() != 0)
        return;

    if (mPopupList.size() != 0)
    {
        BackEndState *pPopup = GetBackEndState(FE::eSk8HUDState_Popup);

        if (pPopup->IsScreenReady())
        {
            int Id = pPopup->GetScreenId();

            if (pPopup->IsInputAllowed() && !mInputLocked)
            {
                if (!pPopup->ReceiveInput(Id, keycode, controller))
                {
                    fe.SetScreenInput(Id, keycode, controller);
                }
            }
        }
    }
    else
    {
        // The ICE shift key: back (the backpack key) is the ICE editor's while it is held.
        if (keycode == FE::eAptInput_AptRShift2)
            mbIceShiftOn = true;
        else if (keycode != FE::eAptInput_AptSelect)
            mbIceShiftOn = false;

        if (keycode == FE::eAptInput_AptSelect && mbIceShiftOn)
        {
            return;
        }

        if (!TheICEManager.IsEditorOn())
        {
            if (!mInputLocked)
            {
                bool bResult = CheckForSessionMarker(keycode);

                if (!bResult)
                {
                    bResult = CheckForOptions(keycode);
                }

                if (!bResult)
                {
                    bResult = CheckForBackpack(keycode);
                }

                if (!bResult)
                {
                    if (mStateStack.size() != 0)
                    {
                        FE::eSk8HUDState currentstate = mStateStack.back().mScreen;

                        if (mBackEndStates[currentstate]->IsScreenReady())
                        {
                            if (mBackEndStates[currentstate]->IsInputAllowed())
                            {
                                int Id = mBackEndStates[currentstate]->GetScreenId();
                                mBackEndStates[currentstate]->ReceiveInput(Id, keycode, controller);
                                if (gFEStateInfo[currentstate].mbInputToActionscript == true)
                                {
                                    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                                    fe.SetScreenInput(Id, keycode, controller);
                                }
                            }
                        }

                        if (mNextStateStack.size() == 0 && mStateStack.back().mScreen == FE::eSk8HUDState_Idle)
                        {
                            if (mHUDStateStack.size() != 0)
                            {
                                FE::eSk8HUDState currentstate = mHUDStateStack.back().mScreen;

                                if (mBackEndStates[currentstate]->IsScreenReady())
                                {
                                    int Id = mBackEndStates[currentstate]->GetScreenId();

                                    if (mBackEndStates[currentstate]->IsInputAllowed())
                                    {
                                        mBackEndStates[currentstate]->ReceiveInput(Id, keycode, controller);
                                        if (gFEStateInfo[currentstate].mbInputToActionscript == true)
                                        {
                                            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                                            fe.SetScreenInput(Id, keycode, controller);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}



















/// Updates the popup, the HUD stack (unless paused) and the screen stack: on each stack the top state and every
/// state kept visible under it update their screens, and those with a ready screen get OnUpdate. On the virtual
/// keyboard, typed USB keyboard characters go to it.
// 0x8389C6E0
void StateManagerBackEnd::Update(unsigned int dT)
{
    if (mPopupList.size() != 0)
    {
        mBackEndStates[FE::eSk8HUDState_Popup]->OnUpdate(dT);
    }

    if (mHUDStateStack.size() != 0 && !IsPaused())
    {
        FE::eSk8HUDState currenthudstate = mHUDStateStack.back().mScreen;



        XCORE_ASSERT(currenthudstate>=Sk8::FE::eSk8HUDState_Idle && currenthudstate<Sk8::FE::eSk8HUDState_Max);

        eastl::vector<sStateStack, eastl::allocator>::iterator stateIterator;

        for (stateIterator = mHUDStateStack.begin(); stateIterator != mHUDStateStack.end(); ++stateIterator)
        {
            FE::eSk8HUDState state = stateIterator->mScreen;
            if (state == currenthudstate || stateIterator->mInfo.mbKeepPreviousVisible)
            {
                mBackEndStates[state]->UpdateScreen();
                if (mBackEndStates[state]->IsScreenReady())
                {
                    mBackEndStates[state]->OnUpdate(dT);
                }
            }
        }
    }

    if (mStateStack.size() != 0)
    {
        FE::eSk8HUDState currentstate = mStateStack.back().mScreen;
        XCORE_ASSERT(currentstate>=Sk8::FE::eSk8HUDState_Idle && currentstate<Sk8::FE::eSk8HUDState_Max);

        eastl::vector<sStateStack, eastl::allocator>::iterator stateIterator;

        for (stateIterator = mStateStack.begin(); stateIterator != mStateStack.end(); ++stateIterator)
        {
            FE::eSk8HUDState state = stateIterator->mScreen;

            XCORE_ASSERT(state>=Sk8::FE::eSk8HUDState_Idle && state<Sk8::FE::eSk8HUDState_Max);

            if (state == currentstate || stateIterator->mInfo.mbKeepPreviousVisible)
            {
                mBackEndStates[state]->UpdateScreen();
                if (mBackEndStates[state]->IsScreenReady())
                {
                    mBackEndStates[state]->OnUpdate(dT);
                }
            }
        }

        // The USB keyboard types into the virtual keyboard.
        bool bCaps = false;
        int keyCode = FE::USBKeyboard::CheckKeyboard(bCaps);

        if (GetState() == FE::eSk8HUDState_VirtualKeyboard)
        {
            BackEndState_VirtualKeyboard *be_vkb = (BackEndState_VirtualKeyboard *)GetBackEndState(FE::eSk8HUDState_VirtualKeyboard);
            if (be_vkb->IsScreenReady() && !IsPopupActive())
            {
                if (keyCode > -1)
                {
                    be_vkb->ReceiveChar(keyCode, bCaps);
                }
            }
        }
    }
}


// 0x8389CA58
void StateManagerBackEnd::ExecuteActions()
{
    // Carries out the queued requests, HUD stack first, then the screen stack.
    eastl::vector<sStateStack, eastl::allocator> localStack;

    int ProcessCount = 2;
    bool bProcessHUD = true;

    eastl::vector<sStateStack, eastl::allocator> *pStack = NULL;

    bool bAnyChange = false;

    while (ProcessCount > 0)
    {
        localStack.empty(); // (sic) a test, not clear(): the copies left over are empty anyway.

        if (bProcessHUD)
        {
            bProcessHUD = false;

            pStack = &mHUDStateStack;

            while (mNextHUDStateStack.size() != 0)
            {
                sStateStack nextState = mNextHUDStateStack.back();
                localStack.push_back(nextState);
                mNextHUDStateStack.pop_back();
                bAnyChange = true;
            }
        }
        else
        {
            pStack = &mStateStack;

            while (mNextStateStack.size() != 0)
            {
                sStateStack nextState = mNextStateStack.back();
                localStack.push_back(nextState);
                mNextStateStack.pop_back();
                bAnyChange = true;
            }
        }

        // Screen stack pushes of Challenge101, MedicalBill or JackedOverlay (in that priority) drop the batch's
        // other pushes.
        FE::eSk8HUDState priorityPushState = FE::eSk8HUDState_Unknown;
        if (pStack == &mStateStack)
        {
            for (eastl::vector<sStateStack, eastl::allocator>::iterator nextState = localStack.begin(); nextState != localStack.end(); ++nextState)
            {
                if (nextState->mAction == eBEStateAction_Push)
                {
                    if (nextState->mScreen == FE::eSk8HUDState_Challenge101)
                    {
                        priorityPushState = FE::eSk8HUDState_Challenge101;
                    }
                    else if (nextState->mScreen == FE::eSk8HUDState_MedicalBill && priorityPushState != FE::eSk8HUDState_Challenge101)
                    {
                        priorityPushState = FE::eSk8HUDState_MedicalBill;
                    }
                    else if (nextState->mScreen == FE::eSk8HUDState_JackedOverlay && priorityPushState != FE::eSk8HUDState_Challenge101 && priorityPushState != FE::eSk8HUDState_MedicalBill)
                    {
                        priorityPushState = FE::eSk8HUDState_JackedOverlay;
                    }
                }
            }
        }

        while (localStack.size() != 0)
        {
            sStateStack nextState = localStack.back();

            switch (nextState.mAction)
            {
                case eBEStateAction_Pop:
                    ExecutePopState(pStack);
                    break;

                case eBEStateAction_Push:
                    if (pStack == &mStateStack)
                    {
                        if (priorityPushState == FE::eSk8HUDState_Unknown || priorityPushState == nextState.mScreen)
                        {
                            ExecutePushState(pStack, nextState.mScreen, nextState.mInfo);
                        }
                    }
                    else
                    {
                        ExecutePushState(pStack, nextState.mScreen, nextState.mInfo);
                    }

                    break;

                case eBEStateAction_Set:
                    ExecuteSetState(pStack, nextState.mScreen, nextState.mInfo.mSubState);
                    break;
                case eBEStateAction_PopTo:
                    ExecutePopToState(pStack, nextState.mScreen);
                    break;
                case eBEStateAction_PopToPrevious:
                    ExecutePopState(pStack, nextState.mScreen);
                    break;
            }

            localStack.pop_back();
        }

        ProcessCount--;
    }

    if (bAnyChange)
    {
        bAnyChange = false;

        GameModule *gameModule = QueryModule<GameModule>(SK8App->GetActiveModule());
        if (gameModule)
        {
            Presentation *presentation = Presentation::Get();
            if (presentation)
            {
                cMsgClearDebugStateStack msg;
                presentation->GetBroadcaster().SendMsg(msg);
            }

            eastl::vector<sStateStack, eastl::allocator>::iterator stackIterator;
            eastl::vector<sStateStack, eastl::allocator>::iterator hudStackIterator;
            for (stackIterator = mStateStack.begin(); stackIterator != mStateStack.end(); ++stackIterator)
            {
                AddBEStateToDebugList(&mStateStack, stackIterator->mScreen, stackIterator->mInfo.mSubState);
            }

            for (hudStackIterator = mHUDStateStack.begin(); hudStackIterator != mHUDStateStack.end(); ++hudStackIterator)
            {
                AddBEStateToDebugList(&mHUDStateStack, hudStackIterator->mScreen, hudStackIterator->mInfo.mSubState);
            }
        }
    }
}

















/// \return  The back-end state object of a state.
// 0x8389CFA8
BackEndState *StateManagerBackEnd::GetBackEndState(FE::eSk8HUDState state)
{
    return mBackEndStates[state];
}
/// \return  The state a back-end state object runs (eSk8HUDState_Unknown when none).
// 0x8389CFC8
FE::eSk8HUDState StateManagerBackEnd::GetBackEndState(BackEndState *pState)
{
    for (FE::eSk8HUDState i = FE::eSk8HUDState_Idle; i < FE::eSk8HUDState_Max; i++)
    {
        if (mBackEndStates[i] == pState)
            return i;
    }

    return FE::eSk8HUDState_Unknown;
}

/// Closes the popup with the given id: the top popup leaves (and the next one shows); the popup info is freed.
// 0x8389D040
void StateManagerBackEnd::ClosePopup(int Id)
{
    eastl::vector<FE::sPopupInfo *, eastl::allocator>::iterator popupIterator;

    bool bUpdateList = false;

    for (popupIterator = mPopupList.begin(); popupIterator != mPopupList.end(); ++popupIterator)
    {
        if ((*popupIterator)->GetId() == Id)
        {
            if (*popupIterator == mPopupList.back())
            {
                BackEndState *pPopup = GetBackEndState(FE::eSk8HUDState_Popup);
                pPopup->OnLeave();
                bUpdateList = true;

                SingletonHolder<Juice::SkateFEManager::JuiceSkateFEManager, DynamicMemorySingletonTypeTraits<Juice::SkateFEManager::JuiceSkateFEManager> >::Get().SetIsPopUpOpen(false);
            }

            delete *popupIterator;
            mPopupList.erase(popupIterator);

            if (bUpdateList)
            {
                UpdatePopupList();
            }
            return;
        }
    }



    XCORE_ASSERT(0);
}

/// Closes every popup (without freeing them).
// 0x8389D178
void StateManagerBackEnd::CloseAllPopups()
{
    while (!mPopupList.empty())
    {
        BackEndState *pPopup = GetBackEndState(FE::eSk8HUDState_Popup);
        pPopup->OnLeave();
        mPopupList.pop_back();
    }
    UpdatePopupList();

    SingletonHolder<Juice::SkateFEManager::JuiceSkateFEManager, DynamicMemorySingletonTypeTraits<Juice::SkateFEManager::JuiceSkateFEManager> >::Get().SetIsPopUpOpen(false);
}

/// \return  Whether the screen stack's top state pauses the game (never in an online mission; true with an empty
///          stack).
// 0x8389D200
bool StateManagerBackEnd::IsPaused() const
{
    if (BE::MissionBackEndManager::IsOnlineMission())
        return false;

    if (mStateStack.size() != 0)
    {
        FE::eSk8HUDState currentstate = mStateStack.back().mScreen;
        return gFEStateInfo[currentstate].mbPause;
    }
    else
    {
        return true;
    }
}

// 0x8389D280
void StateManagerBackEnd::UpdatePopupList()
{
    if (mPopupList.size() != 0)
    {
        BackEndState_Popup *pPopup = (BackEndState_Popup *)GetBackEndState(FE::eSk8HUDState_Popup);
        pPopup->SetPopupInfo(mPopupList.back());
        pPopup->OnEnter();
    }
}

// 0x8389D2F8
int StateManagerBackEnd::OpenPopup(FE::sPopupInfo *pInfo)
{
    BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);
    if (feBackEnd->GetIsNoProfilePopupOpen())
        return -1;

    // Running popup id, returned for ClosePopup.
    static int test = 0;

    FE::sPopupInfo *pPopup = new FE::sPopupInfo;
    memcpy(pPopup, pInfo, sizeof(FE::sPopupInfo));
    pPopup->SetId(test);

    test++;
    mPopupList.push_back(pPopup);
    UpdatePopupList();

    SingletonHolder<Juice::SkateFEManager::JuiceSkateFEManager, DynamicMemorySingletonTypeTraits<Juice::SkateFEManager::JuiceSkateFEManager> >::Get().SetIsPopUpOpen(true);

    return test - 1;
}

/// Switches the front end music for a state: a screen stack state uses its own music (Idle the HUD stack top's);
/// a HUD state changes it only for the leaderboard over at most one screen.
// 0x8389D3F8
void StateManagerBackEnd::ChangeFEMusicState(FE::eSk8HUDState newState)
{
    XCORE_ASSERT(newState >= FE::eSk8HUDState_Idle && newState < FE::eSk8HUDState_Max);

    if (!gFEStateInfo[newState].mbHUDStack)
    {
        if (newState == FE::eSk8HUDState_Idle)
        {
            if (mHUDStateStack.size() != 0)
            {
                newState = mHUDStateStack.back().mScreen;
                ChangeFEMusicState(gFEStateInfo[newState].mFEMusicState);
            }
        }
        else
        {
            ChangeFEMusicState(gFEStateInfo[newState].mFEMusicState);
        }
    }
    else
    {
        if (newState == FE::eSk8HUDState_LeaderBoard)
        {
            if (mStateStack.size() <= 1)
            {
                ChangeFEMusicState(gFEStateInfo[newState].mFEMusicState);
            }
        }
    }
}
/// Switches the front end music state (Ignore keeps it): going from Loading to InGame first restores the music
/// mode (the profile's, or party play's in a party play mission); the presentation is told
/// (cMsgFEMusicStateChange).
// 0x8389D530
void StateManagerBackEnd::ChangeFEMusicState(FE::eFEMusicState musicState)
{
    if (mFEMusicState != musicState && musicState != FE::eFEMusicState_Ignore)
    {
        if (mFEMusicState == FE::eFEMusicState_Loading && musicState == FE::eFEMusicState_InGame)
        {
            if (!BE::MissionBackEndManager::IsPartyPlayMission())
            {
                BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
                SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetMusicPlayerManager().SwitchMusicMode(profileBackEnd->GetMusicMode());
            }
            else
            {
                BackEndState_PartyPlay *be_pp = (BackEndState_PartyPlay *)GetBackEndState(FE::eSk8HUDState_PartyPlay);
                SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetMusicPlayerManager().SwitchMusicMode(be_pp->GetMusicMode());
            }
        }

        cMsgFEMusicStateChange msg(musicState);
        mFEMusicState = musicState;
        Presentation *presentation = Presentation::Get();
        if (presentation)
        {
            presentation->GetBroadcaster().SendMsg(msg);
        }
    }
}




/// Queues popping the screen stack down to state.
// 0x8389D648
void StateManagerBackEnd::PopToState(FE::eSk8HUDState state)
{
    XCORE_ASSERT(gFEStateInfo[ state ].mbHUDStack == false);

    DisableInputToScreenStackForCurrentFrame();

    sStateStack nextState;
    nextState.mAction = eBEStateAction_PopTo;
    nextState.mScreen = state;
    mNextStateStack.push_back(nextState);
}
/// Queues popping the HUD stack down to state.
// 0x8389D6D8
void StateManagerBackEnd::PopToHUDState(FE::eSk8HUDState state)
{
    DisableInputToHudForCurrentFrame();

    sStateStack nextState;
    nextState.mAction = eBEStateAction_PopTo;
    nextState.mScreen = state;
    mNextHUDStateStack.push_back(nextState);
}
/// Queues popping a given state (and those above it) off the screen stack.
// 0x8389D730
void StateManagerBackEnd::PopState(FE::eSk8HUDState stateId)
{
    XCORE_ASSERT(stateId!=Sk8::FE::eSk8HUDState_Popup);
    XCORE_ASSERT(gFEStateInfo[ stateId ].mbHUDStack == false);

    if (mStateStack.size() != 0)
    {



        XCORE_ASSERT(mStateStack.back().mScreen != Sk8::FE::eSk8HUDState_Idle);
        DisableInputToScreenStackForCurrentFrame();
    }

    sStateStack nextState;
    nextState.mAction = eBEStateAction_PopToPrevious;
    nextState.mScreen = stateId;
    mNextStateStack.push_back(nextState);
}

/// Queues popping a given state (and those above it) off the HUD stack.
// 0x8389D830
void StateManagerBackEnd::PopHUDState(FE::eSk8HUDState stateId)
{
    XCORE_ASSERT(stateId!=Sk8::FE::eSk8HUDState_Popup);

    XCORE_ASSERT(gFEStateInfo[ stateId ].mbHUDStack == true);

    DisableInputToHudForCurrentFrame();

    sStateStack nextState;
    nextState.mAction = eBEStateAction_PopToPrevious;
    nextState.mScreen = stateId;
    mNextHUDStateStack.push_back(nextState);
}
/// Queues pushing a screen stack state (ignored while SetDisablePushAndSet is on).
// 0x8389D8E8
void StateManagerBackEnd::PushState(FE::eSk8HUDState stateId)
{
    if (mbDisablePushAndSet)
        return;

    XCORE_ASSERT(stateId>=Sk8::FE::eSk8HUDState_Idle && stateId<Sk8::FE::eSk8HUDState_Max);
    XCORE_ASSERT(stateId!=Sk8::FE::eSk8HUDState_Popup);


    XCORE_ASSERT(gFEStateInfo[ stateId ].mbHUDStack == false);

    DisableInputToScreenStackForCurrentFrame();

    sStateStack nextState;
    nextState.mAction = eBEStateAction_Push;
    nextState.mScreen = stateId;
    mNextStateStack.push_back(nextState);
}

/// Queues popping the top of the screen stack.
// 0x8389D9E8
void StateManagerBackEnd::PopState()
{
    DisableInputToScreenStackForCurrentFrame();

    sStateStack nextState;
    nextState.mAction = eBEStateAction_Pop;
    mNextStateStack.push_back(nextState);
}
/// Pops the screen stack down to Idle at once.
// 0x8389DA30
void StateManagerBackEnd::PopAllStates()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.ResetTransitionFlags();

    PopToState(FE::eSk8HUDState_Idle);
    ExecuteActions();
}








/// Queues popping the top of the HUD stack.
// 0x8389DA78
void StateManagerBackEnd::PopHUDState()
{
    sStateStack nextState;
    nextState.mAction = eBEStateAction_Pop;
    mNextHUDStateStack.push_back(nextState);
}

/// Pops the whole HUD stack at once.
// 0x8389DAB8
void StateManagerBackEnd::PopAllHUDStates()
{
    while (!IsHUDStackEmpty())
    {
        sStateStack nextState;
        nextState.mAction = eBEStateAction_Pop;
        mNextHUDStateStack.push_back(nextState);

        ExecuteActions();
    }
}
/// Queues pushing a HUD state.
// 0x8389DB18
void StateManagerBackEnd::PushHUDState(FE::eSk8HUDState stateId)
{
    XCORE_ASSERT(stateId>=Sk8::FE::eSk8HUDState_Idle && stateId<Sk8::FE::eSk8HUDState_Max);
    XCORE_ASSERT(stateId!=Sk8::FE::eSk8HUDState_Popup);

    XCORE_ASSERT(gFEStateInfo[ stateId ].mbHUDStack == true);

    DisableInputToHudForCurrentFrame();

    sStateStack nextState;
    nextState.mAction = eBEStateAction_Push;
    nextState.mScreen = stateId;
    mNextHUDStateStack.push_back(nextState);
}

/// Queues pushing a screen stack state with its info (ignored while SetDisablePushAndSet is on).
// 0x8389DC08
void StateManagerBackEnd::PushState(FE::eSk8HUDState stateId, sBEStateInfo stateInfo)
{
    if (mbDisablePushAndSet)
        return;

    XCORE_ASSERT(stateId>=Sk8::FE::eSk8HUDState_Idle && stateId<Sk8::FE::eSk8HUDState_Max);
    XCORE_ASSERT(stateId!=Sk8::FE::eSk8HUDState_Popup);

    XCORE_ASSERT(gFEStateInfo[ stateId ].mbHUDStack == false);

    DisableInputToScreenStackForCurrentFrame();

    sStateStack nextState;
    nextState.mAction = eBEStateAction_Push;
    nextState.mScreen = stateId;
    nextState.mInfo = stateInfo;
    mNextStateStack.push_back(nextState);
}
/// Queues pushing a HUD state with its info.
// 0x8389DD28
void StateManagerBackEnd::PushHUDState(FE::eSk8HUDState stateId, sBEStateInfo stateInfo)
{
    XCORE_ASSERT(stateId>=Sk8::FE::eSk8HUDState_Idle && stateId<Sk8::FE::eSk8HUDState_Max);
    XCORE_ASSERT(stateId!=Sk8::FE::eSk8HUDState_Popup);

    XCORE_ASSERT(gFEStateInfo[ stateId ].mbHUDStack == true);

    DisableInputToHudForCurrentFrame();

    sStateStack nextState;
    nextState.mAction = eBEStateAction_Push;
    nextState.mScreen = stateId;
    nextState.mInfo = stateInfo;

    mNextHUDStateStack.push_back(nextState);
}


/// Queues setting a screen stack state with a sub state (ignored while SetDisablePushAndSet is on).
// 0x8389DE38
void StateManagerBackEnd::SetState(FE::eSk8HUDState stateId, int subState)
{
    if (mbDisablePushAndSet)
        return;

    XCORE_ASSERT(gFEStateInfo[ stateId ].mbHUDStack == false);

    if (mStateStack.size() != 0)
    {



        XCORE_ASSERT(mStateStack.back().mScreen != Sk8::FE::eSk8HUDState_Idle);

        DisableInputToScreenStackForCurrentFrame();
    }

    sStateStack nextState;
    nextState.mAction = eBEStateAction_Set;
    nextState.mScreen = stateId;

    nextState.mInfo.mSubState = subState;
    mNextStateStack.push_back(nextState);
}

/// Queues setting a HUD state with a sub state.
// 0x8389DF30
void StateManagerBackEnd::SetHUDState(FE::eSk8HUDState stateId, int subState)
{
    XCORE_ASSERT(gFEStateInfo[ stateId ].mbHUDStack == true);

    DisableInputToHudForCurrentFrame();

    sStateStack nextState;
    nextState.mAction = eBEStateAction_Set;
    nextState.mScreen = stateId;

    nextState.mInfo.mSubState = subState;
    mNextHUDStateStack.push_back(nextState);
}




// 0x8389DFD0
void StateManagerBackEnd::DisableInputToHudForCurrentFrame()
{
    if (mHUDStateStack.size() != 0)
    {
        mBackEndStates[mHUDStateStack.back().mScreen]->AllowInput(false);
    }
}

// 0x8389E028
void StateManagerBackEnd::DisableInputToScreenStackForCurrentFrame()
{
    if (mStateStack.size() != 0)
    {
        mBackEndStates[mStateStack.back().mScreen]->AllowInput(false);
    }
}


// 0x8389E080
void StateManagerBackEnd::AddBEStateToDebugList(eastl::vector<sStateStack, eastl::allocator> *pStack, FE::eSk8HUDState stateId, int substate)
{
    FE::BEStateDebug stateDebug;
    stateDebug.mState = stateId;
    stateDebug.mSubState = substate;

    if (pStack == &mHUDStateStack)
    {
        stateDebug.mIsHUD = true;
    }
    else
    {
        stateDebug.mIsHUD = false;
    }

    Presentation *presentation = Presentation::Get();
    if (presentation)
    {
        cMsgAddDebugBEStateStack msg(stateDebug);
        presentation->GetBroadcaster().SendMsg(msg);
    }
}

} // namespace Sk8

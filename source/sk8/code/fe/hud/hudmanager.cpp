// (c) Electronic Arts. All Rights Reserved.
/// \file
/// HudManager: opens, shows and closes the Apt HUD overlays (base, action, photo treatment, one per challenge type,
/// online event log and timer).

#include "hudmanager.h"

#include "be/be_cheats.h"
#include "be/be_fe.h"
#include "be/be_game.h"
#include "be/be_players.h"
#include "be/be_profile.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/filmchallenge/bestate_filmchallenge.h"
#include "be/missions/be_besttrickmission.h"
#include "be/missions/be_jammission.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_tutorialmission.h"
#include "challenge/progressionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/apt/aptvariableintegration.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsghudloaded.h"
#include "main/debugmenus/fedebugmenu.h"
#include "net/NetUtil.h"

static cVarBoolRef kbDisableHUD("FE", "kbDisableHUD", "Disable Loading HUD", false, NULL);

/// Screen states (the overlays' ActionScript events) HudManager sets with FrontEndManager::SetScreenState.
enum
{
    kHudBaseState_Hide = 0,               ///< HUD base overlay: hide the HUD.
    kHudBaseState_Show = 1,               ///< HUD base overlay: show the HUD.
    kHudBaseState_ShowTrickDisplay = 2,   ///< HUD base overlay: show the trick display.
    kHudBaseState_HideTrickDisplay = 3,   ///< HUD base overlay: hide the trick display.
    kHudBaseState_ShowMiniMap = 4,        ///< HUD base overlay: show the mini map (10/11; f ShowMiniMap 0x8244B4D8).
    kHudBaseState_HideMiniMap = 5,        ///< HUD base overlay: hide the mini map.
    kHudBaseState_RefreshMiniMap = 6,     ///< HUD base overlay: refresh the mini map (f Update 0x8244ADE0).
    kHudBaseState_ShowNoSkateZone = 7,    ///< HUD base overlay: show the no-skate-zone message.
    kHudBaseState_HideNoSkateZone = 8,    ///< HUD base overlay: hide the no-skate-zone message.
    kOnlineHudState_Visible = 0,          ///< Online event log / timer overlays: visible.
    kOnlineHudState_Hidden = 1,           ///< Online event log / timer overlays: hidden.
    kSpectatorHudState_Hide = 0,          ///< Online spectator overlay: hidden.
    kSpectatorHudState_Show = 1           ///< Online spectator overlay: shown.
};

/// Bits of HudManager::mOnlineHudUpdateFlag (UpdateOnlineHud / UnUpdateOnlineHud): which online overlays Update ticks.
enum
{
    kOnlineHudUpdate_EventLog = 4,
    kOnlineHudUpdate_Timer = 8
};

namespace Sk8 {
namespace FE {

/// The front-end manager singleton.
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;
/// The back-end state manager singleton (screen, HUD and popup states).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;
/// The Apt integration singleton.
typedef SingletonHolder<AptIntegration, DynamicMemorySingletonTypeTraits<AptIntegration> > TheAptIntegration;
/// The simulation singleton.
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;
/// The progression manager singleton.
typedef SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> > TheProgressionManager;

// 0x83805070
/**
  \brief Starts with no overlay open, the HUD hidden and the override allowing it to show.
*/
HudManager::HudManager()
: mEventLog(),
  mOnlineTimer(),
  mActiveHUD(eChallengeHud_Unknown)
{
    for (int i = 0; i < eChallengeHud_Max; ++i)
        mChallengeHUD[i] = -1;
    mHudBaseID = -1;
    mActionOverlay = -1;
    mPhotoTreatment = -1;
    mOnlineHUDEnabled = false;
    mOnlineEventLogOverlay = -1;
    mOnlineTimerOverlay = -1;
    mOnlineHudVisible = true;
    mOnlineHudUpdateFlag = 0;
    mbShow = false;
    mbMiniMapShown = false;     // f 0x8244A44C (10/11)
    mbRefreshMiniMap = false;
    mbShowSpectatorHUD = false;
    mbShowNoSkateZoneMsg = false;
    mbOverrideShow = true;
}

// 0x83805188
/**
  \brief Destructor; the overlays are closed by Shutdown.
*/
HudManager::~HudManager()
{
}

// 0x838051C0
/**
  \brief Opens the HUD base, action and photo treatment overlays that are not open yet (unless kbDisableHUD), and
  initializes the online event log.
*/
void HudManager::Initialize()
{
    FrontEndManager *fe = &TheFrontEndManager::Instance();

    if (!kbDisableHUD)
    {
        if (mHudBaseID == -1)
        {
            sScreenCallBack hudcallback;
            hudcallback.SetIdReference(&mHudBaseID);
            hudcallback.SetLoadedCallBack(HudManager::OverlayReady);
            fe->OpenScreen(eSk8FEScreenState_HUD_Base, &hudcallback, HUD_SCREEN_LAYER);
        }

        if (mActionOverlay == -1)
        {
            sScreenCallBack actionoverlayCallBack;
            actionoverlayCallBack.SetIdReference(&mActionOverlay);
            actionoverlayCallBack.SetLoadedCallBack(HudManager::OverlayReady);
            fe->OpenScreen(eSk8FEScreenState_ActionOverlay, &actionoverlayCallBack, HUD_SCREEN_LAYER);
        }

        if (mPhotoTreatment == -1)
        {
            sScreenCallBack phototreatmentCallback;
            phototreatmentCallback.SetIdReference(&mPhotoTreatment);
            phototreatmentCallback.SetLoadedCallBack(HudManager::OverlayReady);
            // The photo treatment goes on the screen layer, not the HUD layer.
            fe->OpenScreen(eSk8FEScreenState_PhotoTreatment, &phototreatmentCallback, DEFAULT_SCREEN_LAYER);
        }
    }

    mEventLog.Init();
}

// 0x83805308
/**
  \brief Whether the HUD base, action and photo treatment overlays are all loaded (always true with kbDisableHUD).
*/
bool HudManager::IsHudReady()
{
    if (kbDisableHUD == true)
        return true;
    if (mHudBaseID == -1)
        return false;
    if (mActionOverlay == -1)
        return false;
    if (mPhotoTreatment == -1)
        return false;
    return true;
}

// 0x83805398
/**
  \brief Shows the trick the best trick or jam mission calls ("#trick > trick ... - $cash") as the central message.
  \param trickId  Not used.
*/
void HudManager::StartTrickCallout(int trickId)
{
    int cash = 0;
    Sk8::Challenge::tTrickSequenceInfo info;
    char buf[128];

    if (Sk8::BE::MissionBackEndManager::GetActiveMissionType() == Sk8::Challenge::eChallengeTypes_BestTrick)
    {
        Sk8::BE::BestTrickMissionBackEnd *bestTrickBE = Sk8::BE::MissionBackEndManager::GetBestTrickMission();
        info = bestTrickBE->GetCalledTrick();
        cash = bestTrickBE->GetCalledTrickCash();
    }
    else if (Sk8::BE::MissionBackEndManager::GetActiveMissionType() == Sk8::Challenge::eChallengeTypes_Jam)
    {
        Sk8::BE::JamMissionBackEnd *jamBE = Sk8::BE::MissionBackEndManager::GetJamMission();
        info = jamBE->GetCalledTrick();
        cash = jamBE->GetCalledTrickCash();
    }
    else
    {
        return;
    }

    // Cases in the binary's order (longest sequence first).
    switch (info.intTrickNum)
    {
    case 4:
        rw::core::stdc::Snprintf(buf, sizeof(buf), "#%s > %s > %s >%s - $%d", info.TrickName1, info.TrickName2, info.TrickName3,
                                 info.TrickName4, cash);
        break;
    case 3:
        rw::core::stdc::Snprintf(buf, sizeof(buf), "#%s > %s > %s - $%d", info.TrickName1, info.TrickName2, info.TrickName3, cash);
        break;
    case 2:
        rw::core::stdc::Snprintf(buf, sizeof(buf), "#%s > %s - $%d", info.TrickName1, info.TrickName2, cash);
        break;
    case 1:
        rw::core::stdc::Snprintf(buf, sizeof(buf), "#%s - $%d", info.TrickName1, cash);
        break;
    default:
        return;
    }

    AptVariableIntegration::ShowCentralMessage(buf);
}

// 0x838055A8
/**
  \brief Shows "#player won $cash" for the called trick of the best trick or jam mission as the central message.
  \param playerId  Player who landed the called trick.
*/
void HudManager::EndTrickCallout(int playerId)
{
    char buf[128];

    const Sk8::BE::PlayersBackEnd *playersBE = (const Sk8::BE::PlayersBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS);
    int cash = 0;

    if (Sk8::BE::MissionBackEndManager::GetActiveMissionType() == Sk8::Challenge::eChallengeTypes_BestTrick)
    {
        const Sk8::BE::BestTrickMissionBackEnd *bestTrickBE = Sk8::BE::MissionBackEndManager::GetBestTrickMission();
        cash = bestTrickBE->GetCalledTrickCash();
    }
    else if (Sk8::BE::MissionBackEndManager::GetActiveMissionType() == Sk8::Challenge::eChallengeTypes_Jam)
    {
        const Sk8::BE::JamMissionBackEnd *jamBE = Sk8::BE::MissionBackEndManager::GetJamMission();
        cash = jamBE->GetCalledTrickCash();
    }
    else
    {
        return;
    }

    rw::core::stdc::Snprintf(buf, sizeof(buf), "#%s won $%d", playersBE->GetPlayerName(playerId), cash);
    AptVariableIntegration::ShowCentralMessage(buf);
}

// 0x83805668
/**
  \brief Screen id of a challenge HUD (-1 while it is not open).
*/
int HudManager::GetHUD(HudManager::eChallengeHud hud) const
{
    return mChallengeHUD[hud];
}

// 0x83805688
/**
  \brief Opens the HUD overlay of a challenge type, closing the previously active one. The spectator HUD opens on top
  of the active HUD; reopening the active HUD only resends cMsgHUDLoaded when it is already loaded.
  \param hud  Challenge HUD to open.
*/
void HudManager::OpenHUD(HudManager::eChallengeHud hud)
{
    FrontEndManager *fe = &TheFrontEndManager::Instance();

    if (hud == eChallengeHud_OnlineSpectator)
    {
        if (mChallengeHUD[hud] > -1)
            return;
    }
    else
    {
        if (hud == mActiveHUD)
        {
            if (mChallengeHUD[mActiveHUD] > -1)
            {
                cMsgHUDLoaded msgHUDLoaded;
                SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().SendMsg(msgHUDLoaded);
                return;
            }
            return;
        }

        if (mActiveHUD != hud && mActiveHUD != eChallengeHud_Unknown)
        {
            fe->DestroyScreen(mChallengeHUD[mActiveHUD]);
            mChallengeHUD[mActiveHUD] = -1;
        }
        mActiveHUD = hud;
    }

    sScreenCallBack callBack;
    callBack.SetIdReference(&mChallengeHUD[hud]);
    callBack.SetLoadedCallBack(HudManager::OverlayReady);

    switch (hud)
    {
    case eChallengeHud_FilmChallenge:
        if (mChallengeHUD[eChallengeHud_FilmChallenge] == -1)
            fe->OpenScreen(eSk8FEScreenState_HUD_FilmChallengeOverlay, &callBack, HUD_SCREEN_LAYER);
        break;
        break; // a second break (or return) here in the binary: one more branch to the end
    case eChallengeHud_PhotoChallenge:
        if (mChallengeHUD[eChallengeHud_PhotoChallenge] == -1)
            fe->OpenScreen(eSk8FEScreenState_HUD_Photo_Challenge_Overlay, &callBack, HUD_SCREEN_LAYER);
        break;
    case eChallengeHud_SpotChallenge:
        if (mChallengeHUD[eChallengeHud_SpotChallenge] == -1)
            fe->OpenScreen(eSk8FEScreenState_HUD_Spot_Challenge_Overlay, &callBack, HUD_SCREEN_LAYER);
        break;
    case eChallengeHud_SkateChallenge:
        if (mChallengeHUD[eChallengeHud_SkateChallenge] == -1)
            fe->OpenScreen(eSk8FEScreenState_HUD_Skate_Challenge_Overlay, &callBack, HUD_SCREEN_LAYER);
        break;
    case eChallengeHud_DeathRaceChallenge:
        if (mChallengeHUD[eChallengeHud_DeathRaceChallenge] == -1)
            fe->OpenScreen(eSk8FEScreenState_HUD_DeathRace_Challenge_Overlay, &callBack, HUD_SCREEN_LAYER);
        break;
    case eChallengeHud_SpotRaceChallenge:
        if (mChallengeHUD[eChallengeHud_SpotRaceChallenge] == -1)
            fe->OpenScreen(eSk8FEScreenState_HUD_SpotRace_Challenge_Overlay, &callBack, HUD_SCREEN_LAYER);
        break;
    case eChallengeHud_BestTrickChallenge:
        if (mChallengeHUD[eChallengeHud_BestTrickChallenge] == -1)
            fe->OpenScreen(eSk8FEScreenState_HUD_BestTrick_Challenge_Overlay, &callBack, HUD_SCREEN_LAYER);
        break;
    case eChallengeHud_JamChallenge:
        if (mChallengeHUD[eChallengeHud_JamChallenge] == -1)
            fe->OpenScreen(eSk8FEScreenState_HUD_Jam_Challenge_Overlay, &callBack, HUD_SCREEN_LAYER);
        break;
    case eChallengeHud_DemoChallenge:
        if (mChallengeHUD[eChallengeHud_DemoChallenge] == -1)
            fe->OpenScreen(eSk8FEScreenState_HUD_Demo_Challenge_Overlay, &callBack, HUD_SCREEN_LAYER);
        break;
    case eChallengeHud_FollowMeChallenge:
        if (mChallengeHUD[eChallengeHud_FollowMeChallenge] == -1)
            fe->OpenScreen(eSk8FEScreenState_HUD_FollowMe_Challenge, &callBack, HUD_SCREEN_LAYER);
        break;
    case eChallengeHud_ProChallenge:
        if (mChallengeHUD[eChallengeHud_ProChallenge] == -1)
            fe->OpenScreen(eSk8FEScreenState_HUD_Pro_Challenge_Overlay, &callBack, HUD_SCREEN_LAYER);
        break;
    case eChallengeHud_XGamesMegarampChallenge:
        if (mChallengeHUD[eChallengeHud_XGamesMegarampChallenge] == -1)
            fe->OpenScreen(eSk8FEScreenState_HUD_XGamesMegaramp_Challenge_Overlay, &callBack, HUD_SCREEN_LAYER);
        break;
    case eChallengeHud_XGamesStreetSkatingChallenge:
        if (mChallengeHUD[eChallengeHud_XGamesStreetSkatingChallenge] == -1)
            fe->OpenScreen(eSk8FEScreenState_HUD_XGamesStreetSkating_Challenge_Overlay, &callBack, HUD_SCREEN_LAYER);
        break;
    case eChallengeHud_TutorialChallenge:
        if (mChallengeHUD[eChallengeHud_TutorialChallenge] == -1)
            fe->OpenScreen(eSk8FEScreenState_HUD_Tutorial_Challenge_Overlay, &callBack, HUD_SCREEN_LAYER);
        break;
    case eChallengeHud_OnlineFreeskate:
        if (mChallengeHUD[eChallengeHud_OnlineFreeskate] == -1)
            fe->OpenScreen(eSk8FEScreenState_HUD_Online_Freeskate_Overlay, &callBack, HUD_SCREEN_LAYER);
        break;
    case eChallengeHud_OnlineSpectator:
        if (mChallengeHUD[eChallengeHud_OnlineSpectator] == -1)
            fe->OpenScreen(eSk8FEScreenState_OnlineSpectatorOverlay, &callBack, HUD_SCREEN_LAYER);
        break;
    }
}

// 0x83805B78
/**
  \brief Screen loaded callback that shows the HUD and puts the front end in game.
  \param screenId  Loaded screen (not used).
  \param pObject   Callback object (not used).
*/
void HudManager::TestReady(int screenId, void *pObject)
{
    FrontEndManager *fe = &TheFrontEndManager::Instance();
    fe->GetHudManager().Show(true);

    Sk8::BE::FEBackEnd *feBackEnd = (Sk8::BE::FEBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE);
    feBackEnd->SetFEState(Sk8::BE::FEBackEnd::eFE_STATE_IN_GAME);
}

// 0x83805BD0
/**
  \brief Screen loaded callback of every HUD overlay: the online overlays start updating; outside network games a
  loaded challenge HUD sends cMsgHUDLoaded (the film challenge state is told first).
  \param screenId  Loaded screen.
  \param pObject   Callback object (not used).
*/
void HudManager::OverlayReady(int screenId, void *pObject)
{
    FrontEndManager *fe = &TheFrontEndManager::Instance();

    // The update calls fetch the front end again instead of using fe (as the binary does).
    if (screenId == fe->GetHudManager().GetOnlineEventLogHUD())
    {
        TheFrontEndManager::Instance().GetHudManager().UpdateOnlineHud(kOnlineHudUpdate_EventLog);
    }
    else if (screenId == fe->GetHudManager().GetOnlineTimerHUD())
    {
        TheFrontEndManager::Instance().GetHudManager().UpdateOnlineHud(kOnlineHudUpdate_Timer);
    }
    else
    {
        const Sk8::BE::GameBackEnd *gameBackEnd = (const Sk8::BE::GameBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME);
        if (!gameBackEnd->GetIsNetworkGame()
            && screenId != fe->GetHudManager().GetHUDBaseOverlay()
            && screenId != fe->GetHudManager().GetActionOverlay()
            && screenId != fe->GetHudManager().GetPhotoTreatment())
        {
            if (screenId == fe->GetHudManager().GetHUD(eChallengeHud_FilmChallenge))
            {
                Sk8::BackEndState_FilmChallenge *pBEState =
                    (Sk8::BackEndState_FilmChallenge *)TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_MissionFilmChallenge);
                pBEState->FilmHUDLoaded();
            }

            cMsgHUDLoaded msgHUDLoaded;
            SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().SendMsg(msgHUDLoaded);
        }
    }
}

// 0x83805D28
/**
  \brief Shuts the online event log down and destroys every open HUD overlay.
*/
void HudManager::Shutdown()
{
    mEventLog.Shutdown();

    FrontEndManager *fe = &TheFrontEndManager::Instance();

    for (int i = 0; i < eChallengeHud_Max; ++i)
    {
        if (mChallengeHUD[i] != -1)
        {
            fe->DestroyScreen(mChallengeHUD[i]);
            mChallengeHUD[i] = -1;
        }
    }

    if (mHudBaseID != -1)
    {
        fe->DestroyScreen(mHudBaseID);
        mHudBaseID = -1;
    }

    if (mActionOverlay != -1)
    {
        fe->DestroyScreen(mActionOverlay);
        mActionOverlay = -1;
    }

    if (mPhotoTreatment != -1)
    {
        fe->DestroyScreen(mPhotoTreatment);
        mPhotoTreatment = -1;
    }

    mActiveHUD = eChallengeHud_Unknown;
}

// 0x83805E68
/**
  \brief Hides the HUD, pops every HUD state and destroys the challenge HUDs (the base overlays stay).
*/
void HudManager::CloseHUDs()
{
    Show(false);
    ShowMiniMap(false);         // f 0x8244AD70 (10/11; the 10/10 HUD2 mini map was its own screen)
    ShowNoSkateZoneMessage(false);

    Sk8::StateManagerBackEnd *be = &TheStateManagerBackEnd::Get();
    be->PopAllHUDStates();

    FrontEndManager *fe = &TheFrontEndManager::Instance();

    for (int i = 0; i < eChallengeHud_Max; ++i)
    {
        if (mChallengeHUD[i] != -1)
        {
            fe->DestroyScreen(mChallengeHUD[i]);
            mChallengeHUD[i] = -1;
        }
    }

    mbShowSpectatorHUD = false;
    mActiveHUD = eChallengeHud_Unknown;
}

// 0x83805F50
/**
  \brief Ticks the online overlays that are loaded and hides the HUD while the No HUD cheat is on.
  \param dT  Frame time (not used).
*/
void HudManager::Update(unsigned int dT)
{
    // f 0x8244ADF4 (10/11): a refresh asked for by RefreshMiniMap.
    if (mbRefreshMiniMap)
    {
        TheFrontEndManager::Instance().SetScreenState(mHudBaseID, kHudBaseState_RefreshMiniMap);
        mbRefreshMiniMap = false;
    }

    if (mOnlineHudUpdateFlag & kOnlineHudUpdate_EventLog)
        mEventLog.Update();
    if (mOnlineHudUpdateFlag & kOnlineHudUpdate_Timer)
        mOnlineTimer.Update();

    const Sk8::BE::CheatsBackEnd *cheatsBackEnd = (const Sk8::BE::CheatsBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_CHEATS);
    if (cheatsBackEnd->IsCheatActivated(Sk8::BE::CheatsBackEnd::eCheatItem_Skating_NoHUD))
        Show(false);
}

// 0x83805FE8
/**
  \brief Lets the back-end states prepare their input.
*/
void HudManager::PrepareInput()
{
    TheStateManagerBackEnd::Instance().PrepareInput();
}

// 0x83806010
/**
  \brief Passes HUD input to the back-end states.
  \param screenId    Screen the input came from (the states get -1).
  \param keycode     Apt input code.
  \param controller  Controller index.
*/
void HudManager::ReceiveInput(int screenId, int keycode, int controller)
{
    TheStateManagerBackEnd::Instance().ReceiveInput(-1, keycode, controller);
}

// 0x83806068
/**
  \brief Adds a message to the online event log and refreshes its overlay.
*/
void HudManager::AddEventLogMessage(const char *msg)
{
    mEventLog.AddEvent(msg);
    AptVariableIntegration::UpdateOnlineEventLog();
}

// 0x838060A0
/**
  \brief Opens the online event log and timer overlays (once).
*/
void HudManager::OpenOnlineHuds()
{
    if (!mOnlineHUDEnabled)
    {
        FrontEndManager *fe = &TheFrontEndManager::Instance();

        sScreenCallBack eventlogCallback;
        eventlogCallback.SetIdReference(&mOnlineEventLogOverlay);
        eventlogCallback.SetLoadedCallBack(HudManager::OverlayReady);
        fe->OpenScreen(eSk8FEScreenState_OnlineEventLog, &eventlogCallback, DEFAULT_SCREEN_LAYER);

        sScreenCallBack onlinetimerCallBack;
        onlinetimerCallBack.SetIdReference(&mOnlineTimerOverlay);
        onlinetimerCallBack.SetLoadedCallBack(HudManager::OverlayReady);
        fe->OpenScreen(eSk8FEScreenState_OnlineTimer, &onlinetimerCallBack, DEFAULT_SCREEN_LAYER);

        mOnlineHUDEnabled = true;
        mOnlineHudVisible = true;
    }
}

// 0x83806178
/**
  \brief Empties the online event log and resets the online timer.
*/
void HudManager::ClearOnlineHuds()
{
    if (mOnlineHUDEnabled)
    {
        mEventLog.Clear();
        mOnlineTimer.SetState(eOnlineTimerState_None);
    }
}

// 0x838061C8
/**
  \brief Closes the online overlays and tells ActionScript to disable the online HUD components.
*/
void HudManager::CloseOnlineHuds()
{
    AptIntegration *aptInt;

    if (mOnlineHUDEnabled)
    {
        ClearOnlineHuds();

        FrontEndManager *fe = &TheFrontEndManager::Instance();
        fe->CloseScreen(mOnlineEventLogOverlay);
        fe->CloseScreen(mOnlineTimerOverlay);

        UnUpdateOnlineHud(kOnlineHudUpdate_EventLog | kOnlineHudUpdate_Timer);
        mOnlineHUDEnabled = false;
    }

    aptInt = &TheAptIntegration::Get();
    aptInt->CallFunction(eASCall_DisableOnlineHUDComponents, true, NULL, NULL, 0);
}

// 0x83806268
/**
  \brief Shows or hides the online event log and timer overlays.
*/
void HudManager::SetOnlineHudsVisible(bool bVisible)
{
    if (!mOnlineHUDEnabled || mOnlineHudVisible == bVisible)
        return;

    FrontEndManager *fe = &TheFrontEndManager::Instance();
    if (bVisible)
    {
        fe->SetScreenState(mOnlineEventLogOverlay, kOnlineHudState_Visible);
        fe->SetScreenState(mOnlineTimerOverlay, kOnlineHudState_Visible);
    }
    else
    {
        fe->SetScreenState(mOnlineEventLogOverlay, kOnlineHudState_Hidden);
        fe->SetScreenState(mOnlineTimerOverlay, kOnlineHudState_Hidden);
    }

    mOnlineHudVisible = bVisible;
}

// 0x83806328
/**
  \brief Shows or hides the online spectator overlay (only once it is open).
*/
void HudManager::ShowSpectatorHUD(bool bShow)
{
    if (bShow == mbShowSpectatorHUD)
        return;

    FrontEndManager *fe = &TheFrontEndManager::Instance();
    if (mChallengeHUD[eChallengeHud_OnlineSpectator] == -1)
        return;

    if (bShow)
        fe->SetScreenState(mChallengeHUD[eChallengeHud_OnlineSpectator], kSpectatorHudState_Show);
    else
        fe->SetScreenState(mChallengeHUD[eChallengeHud_OnlineSpectator], kSpectatorHudState_Hide);
    mbShowSpectatorHUD = bShow;
}

// 0x838063C8
/**
  \brief Allows or forbids the HUD; allowing it shows it again if it was shown.
*/
void HudManager::OverrideShow(bool bOverrideShow)
{
    if (bOverrideShow == mbOverrideShow)
        return;

    mbOverrideShow = bOverrideShow;
    if (bOverrideShow && mbShow)
        Show(true);
    else
        Show(false);
}

// 0x83806448
/**
  \brief Shows or hides the HUD base overlay. In profile free skate showing follows the profile's HUD option; hiding
  closes the back end's session marker.
*/
void HudManager::Show(bool bShow)
{
    if (!mbOverrideShow && mbShow == bShow)
        return;

    const Sk8::BE::ProfileBackEnd *profileBackEnd = (const Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
    if (bShow)
    {
        Sk8::BE::GameBackEnd *gameBackEnd = (Sk8::BE::GameBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME);
        if (gameBackEnd->GetGameMode() == Sk8::BE::CommonBackEnd::GM_ProfileFreeSkate)
            bShow = profileBackEnd->GetHUD();
    }

    FrontEndManager *fe = &TheFrontEndManager::Instance();
    if (mbOverrideShow && bShow)
    {
        fe->SetScreenState(GetHUDBaseOverlay(), kHudBaseState_Show);
    }
    else
    {
        fe->SetScreenState(GetHUDBaseOverlay(), kHudBaseState_Hide);
        Sk8::StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
        be->SetSessionMarkerClosed();
    }

    mbShow = bShow;
}

// 0x83806548
/**
  \brief Whether the trick display may show: not before the basic tutorials are done (single player, tutorial), not
  for an observer or under the spectator HUD (online), never in S.K.A.T.E., and in a tutorial only for the pro
  tutorials other than Danny Way's.
*/
bool HudManager::IsTrickDisplayAllowed()
{
    Sk8::BE::GameBackEnd *gameBackEnd = (Sk8::BE::GameBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME);

    switch (gameBackEnd->GetGameMode())
    {
    case Sk8::BE::CommonBackEnd::GM_SinglePlayer:
    case Sk8::BE::CommonBackEnd::GM_Tutorial:
        if (!TheProgressionManager::Get().IsBasicTutorialsCompleted())
            return false;
        break;
    case Sk8::BE::CommonBackEnd::GM_OnlineFreeSkate:
    case Sk8::BE::CommonBackEnd::GM_OnlineChallenge:
        if (Sk8::Net::IsLocalPlayerObserver())
            return false;
        if (mbShowSpectatorHUD)
            return false;
        break;
    }

    Sk8::Challenge::eChallengeTypes chalType = Sk8::BE::MissionBackEndManager::GetActiveMissionType();
    if (chalType == Sk8::Challenge::eChallengeTypes_SKATE)
        return false;

    if (chalType == Sk8::Challenge::eChallengeTypes_Tutorial)
    {
        bool bProShowTrickDisplay = Sk8::BE::MissionBackEndManager::GetTutorialMission()->IsProTutorial();
        bool bIsDannyWay = Sk8::BE::MissionBackEndManager::GetTutorialMission()->IsDannyWayProTutorial();
        if (bIsDannyWay)
            bProShowTrickDisplay = false;
        return bProShowTrickDisplay;
    }

    return true;
}

// 0x83806680
/**
  \brief Shows the trick display on the HUD base overlay if it is allowed, else hides it (nothing without
  kbAllowTrickDisplay).
*/
void HudManager::ShowTrickDisplay(bool bShow)
{
    if (kbAllowTrickDisplay)
    {
        FrontEndManager *fe = &TheFrontEndManager::Instance();
        if (bShow)
        {
            if (!IsTrickDisplayAllowed())
                fe->SetScreenState(GetHUDBaseOverlay(), kHudBaseState_HideTrickDisplay);
            else
                fe->SetScreenState(GetHUDBaseOverlay(), kHudBaseState_ShowTrickDisplay);
        }
        else
        {
            fe->SetScreenState(GetHUDBaseOverlay(), kHudBaseState_HideTrickDisplay);
        }
    }
}

// 0x83806738
/**
  \brief Shows or hides the no-skate-zone message (never shown in online or party play missions).
*/
void HudManager::ShowNoSkateZoneMessage(bool bShow)
{
    if (bShow == mbShowNoSkateZoneMsg)
        return;

    FrontEndManager *fe = &TheFrontEndManager::Instance();
    if (bShow)
    {
        if (Sk8::BE::MissionBackEndManager::IsOnlineMission() || Sk8::BE::MissionBackEndManager::IsPartyPlayMission())
            return;
        fe->SetScreenState(GetHUDBaseOverlay(), kHudBaseState_ShowNoSkateZone);
    }
    else
    {
        fe->SetScreenState(GetHUDBaseOverlay(), kHudBaseState_HideNoSkateZone);
    }

    mbShowNoSkateZoneMsg = bShow;
}

// f 0x8244B4D8 (10/11; in the 10/10 link this was the HUD2 Sk8::HUD::MiniMap::Show on its own screen)
/**
  \brief Shows or hides the mini map on the HUD base overlay. Showing is refused in party play, and in single
         player and the tutorial until the basic tutorials are done; in other modes it follows the profile's mini
         map option (and does nothing when that is off). Showing also asks for a refresh.
  \param bShow  true to show the mini map.
*/
void HudManager::ShowMiniMap(bool bShow)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = (Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
    FrontEndManager *fe = &TheFrontEndManager::Instance();

    if (bShow)
    {
        Sk8::BE::GameBackEnd *gameBackEnd = (Sk8::BE::GameBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME);
        switch (gameBackEnd->GetGameMode())
        {
            case Sk8::BE::CommonBackEnd::GM_PartyPlay:
                break;

            case Sk8::BE::CommonBackEnd::GM_SinglePlayer:
            case Sk8::BE::CommonBackEnd::GM_Tutorial:
                if (TheProgressionManager::Get().IsBasicTutorialsCompleted())
                {
                    fe->SetScreenState(mHudBaseID, kHudBaseState_ShowMiniMap);
                    mbRefreshMiniMap = true;
                    mbMiniMapShown = true;
                    return;
                }
                break;

            default:
                if (profileBackEnd->GetMiniMap())
                {
                    fe->SetScreenState(mHudBaseID, kHudBaseState_ShowMiniMap);
                    mbRefreshMiniMap = true;
                    mbMiniMapShown = true;
                }
                return;
        }
    }

    fe->SetScreenState(mHudBaseID, kHudBaseState_HideMiniMap);
    mbMiniMapShown = false;
}

// f 0x8244B5C0 (10/11)
/**
  \brief Asks Update to refresh the mini map on the HUD base overlay.
*/
void HudManager::RefreshMiniMap()
{
    mbRefreshMiniMap = true;
}

} // namespace FE
} // namespace Sk8

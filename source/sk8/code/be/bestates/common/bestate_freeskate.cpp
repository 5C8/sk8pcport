// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_FreeSkate: free skating, its general HUD states (skate shop, train station, calls, sign ups,
/// teleporters) and the online lobby HUD.

#include "bestate_freeskate.h"

#include "bestate_teleporter.h"
#include "netattributes.h"
#include "netchallenge.h"
#include "audio/audiosystem.h"
#include "be/be_game.h"
#include "be/bestates/trainstation/bestate_transitmap.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/ihudcomponent.h"
#include "net/NetUtil.h"

namespace {

cVarIntRef kbFEIncomingCallsoverlayTimeout("FE", "kbFEIncomingCallsoverlayTimeout", "Action Overlay timeout for Incoming calls", 5000, 0, 15000, NULL);

} // namespace

/// Front end screen states set by free skate (FrontEndManager::SetScreenState).
enum
{
    kFreeSkateOverlay_Clear = 0,                ///< Action overlay: nothing shown.
    kFreeSkateOverlay_SkateShop = 10,           ///< Action overlay: enter the skate shop.
    kFreeSkateOverlay_TrainStation = 11,        ///< Action overlay: enter the train station.
    kFreeSkateOverlay_IncomingCall = 13,        ///< Action overlay: answer the incoming call.
    kFreeSkateOverlay_SignupRequest = 14,       ///< Action overlay: sign up for the challenge.
    kFreeSkateOverlay_Teleporter = 16,          ///< Action overlay: use the teleporter.
    kFreeSkateLobbyHUD_Lobby = 100,             ///< Challenge HUD: lobby view of an online challenge.
    kFreeSkateLobbyHUD_FreeskateShow = 1,       ///< Online free skate HUD: shown.
    kFreeSkateLobbyHUD_Hide = 0                 ///< Challenge HUDs without a _Hide state, online free skate HUD: hidden.
};

/// Camera man speech line played when entering the skate shop.
enum { kFreeSkateSpeech_EnterSkateShop = 914 };

namespace Sk8 {

// 0x8389E8A0
BackEndState_FreeSkate::BackEndState_FreeSkate()
: mGeneralChallengeState(FE::eSk8HUDGeneralState_Unknown)
{
}

// 0x8389E8E8
/**
  \brief Sets up the active mission type (online free skate in a network game, none offline, where the
         trick display is shown too), re-enters the current general HUD state and refreshes the mini map.
*/
void BackEndState_FreeSkate::OnEnter()
{
    OnScreenReady(-1);

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    OnEnterState(mGeneralChallengeState);

    const BE::GameBackEnd *gameBackEnd = static_cast<const BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));

    if (gameBackEnd->GetIsNetworkGame())
    {
        BE::MissionBackEndManager::SetActiveMissionType(Challenge::eChallengeTypes_OnlineFreeSkate);
    }
    else
    {
        BE::MissionBackEndManager::SetActiveMissionType(Challenge::eChallengeTypes_Unknown);
        fe.GetHudManager().ShowTrickDisplay(true);
    }

    fe.GetHudManager().RefreshMiniMap();   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Refresh();
}

// 0x8389E9A0
/**
  \brief Leaves the current general HUD state; in a network game also hides the lobby HUD of the session's
         challenge type and clears the online timer.
*/
void BackEndState_FreeSkate::OnLeave()
{
    OnLeaveState(mGeneralChallengeState);

    const BE::GameBackEnd *gameBackEnd = static_cast<const BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    if (gameBackEnd->GetIsNetworkGame())
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

        Net::ChallengeType challengeType = Net::GetChallengeType(Net::GetAttributeValue(Net::Attribute_ChallengeType));
        Challenge::eChallengeTypes eventType = Net::GetSk8ChallengeType(challengeType);
        HideLobbyHUD(eventType);

        fe.GetHudManager().GetOnlineTimer().SetState(FE::eOnlineTimerState_None);
    }
}

// 0x8389EA38
/**
  \brief Advances the state timer; while a call comes in, shows the call overlay once the incoming call
         manager asks for it and clears it after kbFEIncomingCallsoverlayTimeout.
  \param dT  Elapsed time.
*/
void BackEndState_FreeSkate::OnUpdate(unsigned int dT)
{
    mCurrentTimer += dT;

    switch (mGeneralChallengeState)
    {
        case FE::eSk8HUDGeneralState_IncomingCall:
        {
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            FE::IncomingCallManager *callMan = fe.GetIncomingCallManager();
            int actionOverlay = fe.GetHudManager().GetActionOverlay();

            if (callMan->GetShowHUDOverlay())
            {
                // The overlay (re)appears: restart the timeout.
                mCurrentTimer = 0;
                fe.SetScreenState(actionOverlay, kFreeSkateOverlay_IncomingCall);
                callMan->SetShowHUDOverlay(false);
            }

            if (mCurrentTimer >= (int)kbFEIncomingCallsoverlayTimeout)
            {
                fe.SetScreenState(actionOverlay, kFreeSkateOverlay_Clear);
                mGeneralChallengeState = FE::eSk8HUDGeneralState_Unknown;
            }
        }
    }
}

// 0x8389EB30
/**
  \brief Switches the general HUD state: leaves the current one, restarts the timer and enters the new one.
  \param state  The new FE::eSk8HUDGeneralState.
*/
void BackEndState_FreeSkate::SetState(int state)
{
    OnLeaveState(mGeneralChallengeState);

    mGeneralChallengeState = static_cast<FE::eSk8HUDGeneralState>(state);
    mCurrentTimer = 0;
    OnEnterState(mGeneralChallengeState);
}

// 0x8389EB90
/**
  \brief Shows the HUD of the current general HUD state: in an online mission first the lobby HUD, the
         spectator or trick display and the mini map; then the action overlay prompt of the state (skate
         shop, train station, sign up, teleporter) or the state it pushes (sign up poster).
  \param state  Unused: the switch reads mGeneralChallengeState.
*/
void BackEndState_FreeSkate::OnEnterState(FE::eSk8HUDGeneralState state)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int actionOverlay = fe.GetHudManager().GetActionOverlay();

    if (BE::MissionBackEndManager::IsOnlineMission())
    {
        Net::ChallengeType challengeType = Net::GetChallengeType(Net::GetAttributeValue(Net::Attribute_ChallengeType));
        Challenge::eChallengeTypes eventType = Net::GetSk8ChallengeType(challengeType);

        BE::MissionBackEndManager::SetActiveMissionType(Challenge::eChallengeTypes_OnlineFreeSkate);
        ShowLobbyHUD(eventType);

        // Observers get the spectator HUD instead of the trick display.
        if (Net::IsLocalPlayerObserver())
        {
            fe.GetHudManager().ShowSpectatorHUD(true);
            fe.GetHudManager().ShowTrickDisplay(false);
        }
        else
        {
            fe.GetHudManager().ShowSpectatorHUD(false);
            fe.GetHudManager().ShowTrickDisplay(true);
        }

        fe.GetHudManager().ShowMiniMap(true);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);
    }

    switch (mGeneralChallengeState)
    {
        case FE::eSk8HUDGeneralState_Clear:
            if (!BE::MissionBackEndManager::IsOnlineMission())
            {
                BE::MissionBackEndManager::SetActiveMissionType(Challenge::eChallengeTypes_Unknown);
            }
            break;

        case FE::eSk8HUDGeneralState_SkateShop:
        {
            BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
            if (gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_SinglePlayer)
            {
                fe.SetScreenState(actionOverlay, kFreeSkateOverlay_SkateShop);
            }
        }
            break;

        case FE::eSk8HUDGeneralState_TrainStation:
        {
            BackEndState_TransitMap *transitMapBE = static_cast<BackEndState_TransitMap *>(
                SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_TransitMap));
            transitMapBE->SkateIntoStation();
            fe.SetScreenState(actionOverlay, kFreeSkateOverlay_TrainStation);
        }
            break;

        case FE::eSk8HUDGeneralState_SignupRequest:
            fe.SetScreenState(actionOverlay, kFreeSkateOverlay_SignupRequest);
            break;

        case FE::eSk8HUDGeneralState_SignupPoster:
        {
            mGeneralChallengeState = FE::eSk8HUDGeneralState_Clear;
            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            be.PushState(FE::eSk8HUDState_SignUpPoster);
        }
            break;

        case FE::eSk8HUDGeneralState_Teleporter:
            if (!BE::MissionBackEndManager::IsOnlineMission() || !Net::IsLocalPlayerObserver())
            {
                BackEndState_Teleporter *beTeleporter = static_cast<BackEndState_Teleporter *>(
                    SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_Teleporter));
                beTeleporter->SetActiveTeleporterInfo(BE::MissionBackEndManager::GetActiveMissionKey());
                fe.SetScreenState(actionOverlay, kFreeSkateOverlay_Teleporter);
            }
            break;
    }
}

// 0x8389EDE0
/**
  \brief Clears the action overlay prompt of the current general HUD state (not for an online observer)
         and resets the state to unknown.
  \param state  Unused: the switch reads mGeneralChallengeState.
*/
void BackEndState_FreeSkate::OnLeaveState(FE::eSk8HUDGeneralState state)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int actionOverlay = fe.GetHudManager().GetActionOverlay();

    switch (mGeneralChallengeState)
    {
        case FE::eSk8HUDGeneralState_IncomingCall:
        case FE::eSk8HUDGeneralState_SignupPoster:
            break;

        case FE::eSk8HUDGeneralState_SkateShop:
        case FE::eSk8HUDGeneralState_TrainStation:
        case FE::eSk8HUDGeneralState_SignupRequest:
        case FE::eSk8HUDGeneralState_Teleporter:
            if (!BE::MissionBackEndManager::IsOnlineMission() || !Net::IsLocalPlayerObserver())
            {
                fe.SetScreenState(actionOverlay, kFreeSkateOverlay_Clear);
                mGeneralChallengeState = FE::eSk8HUDGeneralState_Unknown;
            }
            break;
    }
}

// 0x8389EEB8
/**
  \brief The option button acts on the current general HUD state (enters the skate shop or the transit
         map, accepts a sign up, uses a teleporter); the right shoulder starts a film challenge when one
         can start.
  \param ScreenId    Screen that received the input (unused).
  \param keycode     The Apt input (FE::eAptInput).
  \param controller  Controller port (unused).
  \return            false.
*/
bool BackEndState_FreeSkate::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (keycode == FE::eAptInput_AptOption)
    {
        StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();

        switch (mGeneralChallengeState)
        {
            case FE::eSk8HUDGeneralState_SkateShop:
                SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PlayMissionSpeech(Audio::eSk8Character_CameraMan, kFreeSkateSpeech_EnterSkateShop, 0);
                be.PushState(FE::eSk8HUDState_SkateShopClerk);
                return false;
                break;

            case FE::eSk8HUDGeneralState_TrainStation:
                be.PushState(FE::eSk8HUDState_TransitMap);
                return false;
                break;

            case FE::eSk8HUDGeneralState_IncomingCall:
                return false;

            case FE::eSk8HUDGeneralState_SignupRequest:
                SetState(FE::eSk8HUDGeneralState_Clear);
                {
                    cMsgHUDOverlay msg;
                    SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
                }
                break;

            case FE::eSk8HUDGeneralState_Teleporter:
                if (!BE::MissionBackEndManager::IsOnlineMission() || !Net::IsLocalPlayerObserver())
                {
                    OnEnterState(FE::eSk8HUDGeneralState_Clear);
                    SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_Teleporter);
                }
                break;
        }
    }

    if (keycode == FE::eAptInput_AptRShift1Released)
    {
        Simulation &sim = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get();
        if (sim.GetChallengeSys().GetActivityManager().GetFilmManager().CanStartFilmChallenge())
        {
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().SetHUDState(FE::eSk8HUDState_MissionFilmChallenge, 1);
        }
    }

    return false;
}

// 0x8389F078
/**
  \brief Shows the lobby view of a challenge type's HUD (the online free skate HUD for any other type).
  \param eventType  The session's challenge type.
*/
void BackEndState_FreeSkate::ShowLobbyHUD(Challenge::eChallengeTypes eventType)
{
    int hudId = -1;
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    switch (eventType)
    {
        case Challenge::eChallengeTypes_SKATE:
            hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_SkateChallenge);
            fe.SetScreenState(hudId, kFreeSkateLobbyHUD_Lobby);
            break;

        case Challenge::eChallengeTypes_BestTrick:
            hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_BestTrickChallenge);
            fe.SetScreenState(hudId, kFreeSkateLobbyHUD_Lobby);
            break;

        case Challenge::eChallengeTypes_OwnTheSpot:
            hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_SpotChallenge);
            fe.SetScreenState(hudId, kFreeSkateLobbyHUD_Lobby);
            break;

        case Challenge::eChallengeTypes_Jam:
            hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_JamChallenge);
            fe.SetScreenState(hudId, kFreeSkateLobbyHUD_Lobby);
            break;

        case Challenge::eChallengeTypes_SpotRace:
            hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_SpotRaceChallenge);
            fe.SetScreenState(hudId, kFreeSkateLobbyHUD_Lobby);
            break;

        case Challenge::eChallengeTypes_DeathRace:
            hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_DeathRaceChallenge);
            fe.SetScreenState(hudId, kFreeSkateLobbyHUD_Lobby);
            break;

        default:
            hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_OnlineFreeskate);
            fe.SetScreenState(hudId, kFreeSkateLobbyHUD_FreeskateShow);
            break;
    }
}

// 0x8389F240
/**
  \brief Hides the HUD ShowLobbyHUD showed for a challenge type.
  \param eventType  The session's challenge type.
*/
void BackEndState_FreeSkate::HideLobbyHUD(Challenge::eChallengeTypes eventType)
{
    int hudId = -1;
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    switch (eventType)
    {
        case Challenge::eChallengeTypes_SKATE:
            hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_SkateChallenge);
            fe.SetScreenState(hudId, kFreeSkateLobbyHUD_Hide);
            break;

        case Challenge::eChallengeTypes_BestTrick:
            hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_BestTrickChallenge);
            fe.SetScreenState(hudId, FE::eSk8HUDBestTrickState_Hide);
            break;

        case Challenge::eChallengeTypes_OwnTheSpot:
            hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_SpotChallenge);
            fe.SetScreenState(hudId, kFreeSkateLobbyHUD_Hide);
            break;

        case Challenge::eChallengeTypes_Jam:
            hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_JamChallenge);
            fe.SetScreenState(hudId, FE::eSk8HUDJamState_Hide);
            break;

        case Challenge::eChallengeTypes_SpotRace:
            hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_SpotRaceChallenge);
            fe.SetScreenState(hudId, FE::eSk8HUDSpotRaceState_Hide);
            break;

        case Challenge::eChallengeTypes_DeathRace:
            // 0, not eSk8HUDDeathRaceState_Hide (7): as the binary has it.
            hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_DeathRaceChallenge);
            fe.SetScreenState(hudId, kFreeSkateLobbyHUD_Hide);
            break;

        default:
            hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_OnlineFreeskate);
            fe.SetScreenState(hudId, kFreeSkateLobbyHUD_Hide);
            break;
    }
}

} // namespace Sk8

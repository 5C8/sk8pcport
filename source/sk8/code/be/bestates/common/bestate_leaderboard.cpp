// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_LeaderBoard: the leaderboard shown after a challenge round (retry, continue, replay, party play, quit).

#include "bestate_leaderboard.h"

#include "audio/audiosystem.h"
#include "be/be_fe.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/main/bestate_partyplay.h"
#include "be/bestates/replay/bestate_replay.h"
#include "be/missions/be_besttrickmission.h"
#include "be/missions/be_jammission.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsghudcontinue.h"
#include "generated/eventsys/messages/cmsghudretry.h"
#include "generated/eventsys/messages/cmsgpostchallengedisplayexit.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"

enum
{
    // Announcer speech lines of the leaderboard.
    kLeaderboardSpeech_Round = 411,             ///< Leaderboard after a round.
    kLeaderboardSpeech_Final = 412,             ///< Final leaderboard; + 1 when the local player ranks first.
    kLeaderboardSpeech_Overall = 415,           ///< Overall leaderboard (refresh).

    kLeaderboardScreen_Refresh = 1              ///< Leaderboard screen state that redraws it (SetScreenState).
};

namespace Sk8 {

// 0x8389FB40
BackEndState_LeaderBoard::BackEndState_LeaderBoard()
: mPlayingOutro(false),
  mRoundUpdateRedraw(false),
  mbToPartyPlay(false),
  mbQuitting(false),
  mbToReplay(false),
  mPopupId(-1)
{
}

// 0x8389FBC8
/**
  \brief Opens the leaderboard screen; offline, the commentator announces the round or final result of a
         best trick or jam challenge.
*/
void BackEndState_LeaderBoard::OnEnter()
{
    OpenScreen(FE::eSk8FEScreenState_DeathRace_Challenge_LeaderBoard, NULL);

    if (!BE::MissionBackEndManager::IsOnlineMission())
    {
        int eventid = 0;
        Audio::eSk8Characters character = Audio::eSk8Character_ESPN;
        BE::BaseMissionBackEnd *baseMission = BE::MissionBackEndManager::GetActiveMission();

        if (baseMission != NULL)
        {
            switch (BE::MissionBackEndManager::GetActiveMissionType())
            {
                case Challenge::eChallengeTypes_BestTrick:
                    character = Audio::eSk8Character_Announcer;
                    if (baseMission->GetLeaderboardType() == BE::eLeaderboardType_Round)
                    {
                        eventid = kLeaderboardSpeech_Round;
                    }
                    else
                    {
                        BE::BestTrickMissionBackEnd *bestTrickBE = BE::MissionBackEndManager::GetBestTrickMission();
                        if (bestTrickBE != NULL)
                        {
                            eventid = kLeaderboardSpeech_Final + (bestTrickBE->GetOverallRank(0) == 1);
                        }
                    }
                    // No break (binary bug, kept): falls into the jam case, which picks the line again
                    // from the jam mission.

                case Challenge::eChallengeTypes_Jam:
                    character = Audio::eSk8Character_Announcer;
                    if (baseMission->GetLeaderboardType() == BE::eLeaderboardType_Round)
                    {
                        eventid = kLeaderboardSpeech_Round;
                    }
                    else
                    {
                        BE::JamMissionBackEnd *jamBE = BE::MissionBackEndManager::GetJamMission();
                        if (jamBE != NULL)
                        {
                            eventid = kLeaderboardSpeech_Final + (jamBE->GetOverallRank(0) == 1);
                        }
                    }
                    break;
            }

            SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PlayMissionSpeech(character, eventid, 0);
        }
    }
}

// 0x8389FD60
void BackEndState_LeaderBoard::SetupLeaderboard()
{
}

// 0x8389FD68
/**
  \brief Locks input until the outro is done, closes an open popup and closes the screen.
*/
void BackEndState_LeaderBoard::OnLeave()
{
    SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().LockInput();

    if (mPopupId != -1)
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.ClosePopup(mPopupId);
        mPopupId = -1;
    }

    CloseScreen(false);
}

// 0x8389FDE8
/**
  \brief Once the screen has gone: goes on to party play, quits to the front end or opens the replay of
         the round, as the menu chose, and unlocks input.
*/
void BackEndState_LeaderBoard::OnOutroDone()
{
    if (mbToPartyPlay)
    {
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_PartyPlay);
        mbToPartyPlay = false;
    }

    if (mbQuitting)
    {
        BE::FEBackEnd *feBackEnd = static_cast<BE::FEBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_FE));
        feBackEnd->SetFEState(BE::FEBackEnd::eFE_STATE_EXIT_GAME);
        SK8App->EnterFE();
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().SetDisableBackpackAndPauseMenu(false);
        mbQuitting = false;
    }

    if (mbToReplay)
    {
        BackEndState_Replay *replay = static_cast<BackEndState_Replay *>(
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_Replay));
        replay->SetReplayBar(BackEndState_Replay::eReplayType_REPLAY_BUFFER);
        replay->SetIsFromLeaderboard();

        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_Replay);
        mbToReplay = false;
    }

    SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().UnlockInput();
}

// 0x8389FED8
void BackEndState_LeaderBoard::OpenLeaveEventPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mPopupId = fe.OpenPopup(FE::eSk8FEPopup_LeaveEventConfirmation, BackEndState_LeaderBoard::LeaveEventPopupCallback, NULL);
}

// 0x8389FF28
/**
  \brief Applies the chosen leaderboard option (offline only). The option list depends on the mission's
         GetLeaderboardOptions: party play final (retry / location / game / quit, only retry and quit in
         the downloadable demo), continue-retry or proceed (continue / replay / retry), retry-quit (retry /
         replay / exit). Retry and continue first let a mission that refreshes its leaderboard on the button
         press redraw it instead (CheckForRefresh).
  \param menuId     Menu that was selected from (unused).
  \param index      The chosen item.
  \param pItemText  Its text (unused).
*/
void BackEndState_LeaderBoard::OnMenuSelect(int menuId, int index, const char *pItemText)
{
    if (BE::MissionBackEndManager::IsOnlineMission())
        return;

    BE::BaseMissionBackEnd *baseMission = BE::MissionBackEndManager::GetActiveMission();

    if (baseMission->GetLeaderboardOptions() == BE::eSk8HUDLeaderboardOptions_PartyPlayFinal)
    {
        if (kbEnableDownloadableDEMO)
        {
            switch (index)
            {
                case 0:
                    if (CheckForRefresh())
                        return;

                    SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopHUDState();
                    {
                        cMsgHUDRetry msg;
                        SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
                    }
                    break;

                case 1:
                {
                    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
                    fe.OpenPopup(FE::eSk8FEPopup_QuitGameConfirmationNoDataLoss, this, BackEndState_LeaderBoard::PartyPlayQuitPopupCallback);
                }
            }
        }
        else
        {
            switch (index)
            {
                case 0:
                    if (CheckForRefresh())
                        return;

                    SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopHUDState();
                    {
                        cMsgHUDRetry msg;
                        SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
                    }
                    break;

                case 1:
                {
                    // Party play: choose a new location.
                    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
                    be.PopHUDState();

                    cMsgHUDContinue msg;
                    SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);

                    BackEndState_PartyPlay *be_pp = static_cast<BackEndState_PartyPlay *>(be.GetBackEndState(FE::eSk8HUDState_PartyPlay));
                    be_pp->SetSelection(ePartyPlaySelection_Location);
                    mbToPartyPlay = true;
                }
                    break;

                case 2:
                {
                    // Party play: choose a new game.
                    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
                    be.PopHUDState();

                    cMsgHUDContinue msg;
                    SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);

                    BackEndState_PartyPlay *be_pp = static_cast<BackEndState_PartyPlay *>(be.GetBackEndState(FE::eSk8HUDState_PartyPlay));
                    be_pp->SetSelection(ePartyPlaySelection_Game);
                    mbToPartyPlay = true;
                }
                    break;

                case 3:
                {
                    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
                    fe.OpenPopup(FE::eSk8FEPopup_QuitGameConfirmationNoDataLoss, this, BackEndState_LeaderBoard::PartyPlayQuitPopupCallback);
                }
            }
        }
    }
    else if (baseMission->GetLeaderboardOptions() == BE::eSk8HUDLeaderboardOptions_ContinueRetry || baseMission->GetLeaderboardOptions() == BE::eSk8HUDLeaderboardOptions_Proceed)
    {
        switch (index)
        {
            case 0:
                if (CheckForRefresh())
                    return;

                SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopHUDState();
                {
                    cMsgPostChallengeDisplayExit msg;
                    SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
                }
                break;

            case 1:
                SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopHUDState();
                mbToReplay = true;
                break;

            case 2:
                SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopHUDState();
                {
                    cMsgHUDRetry msg;
                    SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
                }
        }
    }
    else if (baseMission->GetLeaderboardOptions() == BE::eSk8HUDLeaderboardOptions_RetryQuit)
    {
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopHUDState();

        switch (index)
        {
            case 0:
            {
                cMsgHUDRetry msg;
                SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
            }
                break;

            case 1:
                mbToReplay = true;
                break;

            case 2:
            {
                cMsgPostChallengeDisplayExit msg;
                SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
            }
        }
    }
}

// 0x838A03C8
/**
  \brief Lets a mission that refreshes its leaderboard on the button press (GetLeaderboardDoRefreshOnButtonPress)
         update it: the mission refreshes, the announcer comments offline (final or overall leaderboard of a
         best trick or jam challenge) and the screen redraws.
  \return  true when the leaderboard was refreshed (the button press is used up).
*/
bool BackEndState_LeaderBoard::CheckForRefresh()
{
    BE::BaseMissionBackEnd *baseMission = BE::MissionBackEndManager::GetActiveMission();
    if (baseMission->GetLeaderboardDoRefreshOnButtonPress())
    {
        baseMission->OnLeaderboardRefresh();

        if (!BE::MissionBackEndManager::IsOnlineMission())
        {
            int eventid = 0;
            Audio::eSk8Characters character = Audio::eSk8Character_Announcer;

            if (BE::MissionBackEndManager::GetActiveMissionType() == Challenge::eChallengeTypes_BestTrick)
            {
                BE::BestTrickMissionBackEnd *bestTrickBE = BE::MissionBackEndManager::GetBestTrickMission();
                if (bestTrickBE != NULL)
                {
                    if (baseMission->GetLeaderboardType() == BE::eLeaderboardType_Final)
                        eventid = kLeaderboardSpeech_Final + (bestTrickBE->GetOverallRank(0) == 1);
                    else if (baseMission->GetLeaderboardType() == BE::eLeaderboardType_Overall)
                        eventid = kLeaderboardSpeech_Overall;
                }
            }
            else if (BE::MissionBackEndManager::GetActiveMissionType() == Challenge::eChallengeTypes_Jam)
            {
                BE::JamMissionBackEnd *jamBE = BE::MissionBackEndManager::GetJamMission();
                if (jamBE != NULL)
                {
                    if (baseMission->GetLeaderboardType() == BE::eLeaderboardType_Final)
                        eventid = kLeaderboardSpeech_Final + (jamBE->GetOverallRank(0) == 1);
                    else if (baseMission->GetLeaderboardType() == BE::eLeaderboardType_Overall)
                        eventid = kLeaderboardSpeech_Overall;
                }
            }

            SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PlayMissionSpeech(character, eventid, 0);
        }

        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, kLeaderboardScreen_Refresh);
        return true;
    }

    return false;
}

// 0x838A05C0
bool BackEndState_LeaderBoard::ReceiveInput(int ScreenId, int keycode, int controller)
{
    return false;
}

// 0x838A05D8
/**
  \brief Leave event popup: on yes (index 1) goes back to profile free skate, ends the challenge display
         and returns to the main front end with the smart phone open. Either way the leaderboard forgets
         the popup.
  \param popupid  The popup (unused).
  \param index    The chosen button.
  \param pObject  Unused.
*/
void BackEndState_LeaderBoard::LeaveEventPopupCallback(int popupid, int index, void *pObject)
{
    switch (index)
    {
        default:
            break;

        case 1:
        {
            BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
            BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
            gameBackEnd->SetGameMode(BE::CommonBackEnd::GM_ProfileFreeSkate);
            onlineBackEnd->UpdateData();

            cMsgPostChallengeDisplayExit msg;
            SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);

            SK8App->GetFlowMan().SendMessage(new Flow::StateMessage_EnterMainFE_OpenSmartPhone());
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopHUDState();
        }
    }

    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
    BackEndState_LeaderBoard *be_lb = static_cast<BackEndState_LeaderBoard *>(be.GetBackEndState(FE::eSk8HUDState_LeaderBoard));
    be_lb->MarkPopupClosed();
}

// 0x838A0708
/**
  \brief Party play quit popup: on yes (index 1) quits the challenge system to the front end; the
         leaderboard quits once its outro is done (OnOutroDone).
  \param popupid  The popup (unused).
  \param index    The chosen button.
  \param pObject  The BackEndState_LeaderBoard that opened the popup.
*/
void BackEndState_LeaderBoard::PartyPlayQuitPopupCallback(int popupid, int index, void *pObject)
{
    BackEndState_LeaderBoard *bestate_lb = static_cast<BackEndState_LeaderBoard *>(pObject);

    switch (index)
    {
        default:
            break;

        case 1:
        {
            SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().QuittingToFE();

            cMsgHUDContinue msg;
            SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);

            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopHUDState();
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().SetDisableBackpackAndPauseMenu(true);
            bestate_lb->mbQuitting = true;
        }
    }
}

} // namespace Sk8

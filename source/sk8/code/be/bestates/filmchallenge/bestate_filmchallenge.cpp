// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_FilmChallenge: back-end HUD state of the film challenge (film selection, recording, replay).

#include "bestate_filmchallenge.h"

#include "be/be_replay.h"
#include "be/bestates/bestate_manager.h"
#include "be/missions/be_filmmission.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/ihudcomponent.h"
#include "generated/eventsys/messages/cmsgreplaysetstate.h"
#include "main/modules/gamemodule.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/sk8appman.h"

namespace {

cVarIntRef kbFESelectFilmTimeout("FE", "kbFESelectFilmTimeout", "Timeout for Selecting Film Challenge", 5000, 0, 5000, NULL);

}

/// Screen states of the film challenge HUD movie (FrontEndManager::SetScreenState).
enum
{
    kFilmScreen_Hide = 0,                       ///< Hidden.
    kFilmScreen_SelectFilm = 1,                 ///< Shows the selected film.
    kFilmScreen_Record = 2,                     ///< Recording.
    kFilmScreen_ShowReplay = 3,                 ///< The replay of the recorded film.
    kFilmScreen_Failed = 4,                     ///< Failed message.
    kFilmScreen_Success = 5,                    ///< Success message.
    kFilmScreen_Countdown = 6,                  ///< Countdown before recording.
    kFilmScreen_UpdateObjectives = 7,
    kFilmScreen_UpdateObjectivesForReal = 8
};

/// Action overlay screen states the film challenge sets.
enum
{
    kFilmActionOverlay_Clear = 0,               ///< Nothing shown.
    kFilmActionOverlay_SelectFilm = 3           ///< The film selection prompt.
};

/// Timer units the failed message stays up before the end challenge options.
enum { kFilmFailedTime = 2700 };

namespace Sk8 {

#line 18
// 0x838BF4D8
BackEndState_FilmChallenge::BackEndState_FilmChallenge()
    : mFilmChallengeState(FE::eSk8HUDFilmState_Unknown), mActivatedReplay(false)
{
}

// 0x838BF530
void BackEndState_FilmChallenge::OnEnter()
{
    mbSelectingFilm = false;
    mFilmSelectIndex = 0;
    mMaxSelectableFilmChallenges = 0;
    OnScreenReady(-1);
    BE::MissionBackEndManager::SetActiveMissionType(Challenge::eChallengeTypes_Film);

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.GetHudManager().ShowMiniMap(true);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);
    mActivatedReplay = false;
}

/// Undoes what a HUD state showed: the film selection prompt, or the hidden trick display of the replay.
// 0x838BF5D0
void BackEndState_FilmChallenge::OnLeaveState(FE::eSk8HUDFilmState state)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    switch (mFilmChallengeState)
    {
        case FE::eSk8HUDFilmState_SelectFilm:
        {
            int actionOverlay = fe.GetHudManager().GetActionOverlay();
            fe.SetScreenState(actionOverlay, kFilmActionOverlay_Clear);
        }
        break;

        case FE::eSk8HUDFilmState_ShowReplay:
            fe.GetHudManager().ShowTrickDisplay(true);
            break;
    }
}



















/// The film challenge HUD has loaded: a pending film selection starts now.
// 0x838BF658
void BackEndState_FilmChallenge::FilmHUDLoaded()
{
    if (mbSelectingFilm == true)
    {
        mbSelectingFilm = false;
        SetState(FE::eSk8HUDFilmState_SelectFilm);
    }
}
/// Enters a HUD state of the film challenge (nothing while no mission is active).
// 0x838BF6B0
void BackEndState_FilmChallenge::OnEnterState(FE::eSk8HUDFilmState state)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
        return;

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int filmHUDOverlay = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_FilmChallenge);
    int actionOverlay = fe.GetHudManager().GetActionOverlay();

    mFilmChallengeState = state;

    switch (state)
    {
        case FE::eSk8HUDFilmState_Load:
        {
            fe.GetHudManager().OpenHUD(FE::HudManager::eChallengeHud_FilmChallenge);
        }
        break;

        case FE::eSk8HUDFilmState_SelectFilm:
        {
            int filmOverlay = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_FilmChallenge);
            mbSelectingFilm = true;

            if (filmOverlay == -1)
            {
                // The HUD is not loaded yet: load it; FilmHUDLoaded comes back here.
                SetState(FE::eSk8HUDFilmState_Load);
            }
            else
            {
                mFilmSelectIndex = 0;
                mMaxSelectableFilmChallenges = TheSimulation::Get().GetChallengeSys().GetActivityManager().GetFilmManager().ResetFilmChallengeList();


                fe.SetScreenState(actionOverlay, kFilmActionOverlay_SelectFilm);

                XCORE_ASSERT(filmOverlay!=-1);

                BE::MissionBackEndManager::GetFilmMission()->SetSelectedFilmIndex(mFilmSelectIndex);
                UpdateSelectedFilm();
            }
        }
        break;

        case FE::eSk8HUDFilmState_Hide:
        {
            fe.SetScreenState(filmHUDOverlay, kFilmScreen_Hide);
        }
        break;

        case FE::eSk8HUDFilmState_Countdown:
        {
            unsigned __int64 filmkey = BE::MissionBackEndManager::GetActiveMissionKey();
            BE::MissionBackEndManager::GetFilmMission()->SetFilmMissionKey(filmkey);

            int actionOverlay = fe.GetHudManager().GetActionOverlay();


            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            fe.GetHudManager().ShowMiniMap(true);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);

            int filmActionOverlay = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_FilmChallenge);
            fe.SetScreenState(filmActionOverlay, kFilmScreen_SelectFilm);


            fe.SetScreenState(actionOverlay, kFilmActionOverlay_Clear);
            fe.SetScreenState(filmHUDOverlay, kFilmScreen_Countdown);
        }
        break;

        case FE::eSk8HUDFilmState_Record:
        {
            fe.SetScreenState(filmHUDOverlay, kFilmScreen_Record);
        }
        break;

        case FE::eSk8HUDFilmState_Success:
        {
            mCurrentTimer = 0;

            BE::MissionBackEndManager::GetFilmMission()->SetWinState(true);

            fe.SetScreenState(filmHUDOverlay, kFilmScreen_Success);
        }
        break;

        case FE::eSk8HUDFilmState_Failed:
        {
            BE::MissionBackEndManager::GetFilmMission()->SetWinState(false);
            BE::MissionBackEndManager::GetFilmMission()->CheckRemoveContinuteFromOptions();

            fe.SetScreenState(filmHUDOverlay, kFilmScreen_Failed);
            fe.SetScreenState(actionOverlay, kFilmActionOverlay_Clear);
        }
        break;

        case FE::eSk8HUDFilmState_Options:
        {
            // Back to recording underneath the end challenge options.
            mFilmChallengeState = FE::eSk8HUDFilmState_Record;
            fe.SetScreenState(actionOverlay, kFilmActionOverlay_Clear);
            fe.SetScreenState(filmHUDOverlay, kFilmScreen_Hide);

            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            be.PushState(FE::eSk8HUDState_EndChallengeOptions);
        }
        break;

        case FE::eSk8HUDFilmState_ShowReplay:
        {
            fe.SetScreenState(actionOverlay, kFilmActionOverlay_Clear);
            fe.SetScreenState(filmHUDOverlay, kFilmScreen_ShowReplay);
            fe.GetHudManager().ShowTrickDisplay(false);
            fe.GetHudManager().ShowMiniMap(false);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(false);

            // Play the replay, unless the replay extras menu is open over it.
            BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
            if (!replayBackEnd->IsReplayExtrasOpen())
            {
                cMsgReplaySetState msg(ManualTimeController::kManualTimeControlState_Play);
                SK8App->GetPresThreadBroadcaster().SendMsg(msg);
            }
        }
        break;

        case FE::eSk8HUDFilmState_UpdateObjectives:
        {
            fe.SetScreenState(filmHUDOverlay, kFilmScreen_UpdateObjectives);
        }
        break;

        case FE::eSk8HUDFilmState_UpdateObjectivesForReal:
        {
            fe.SetScreenState(filmHUDOverlay, kFilmScreen_UpdateObjectivesForReal);
        }
        break;

        default:
            break;
    }
}

/**
  \brief Leaves the current HUD state and enters the given one (an FE::eSk8HUDFilmState).
*/
// 0x838BFAE8
void BackEndState_FilmChallenge::SetState(int state)
{
    OnLeaveState(mFilmChallengeState);

    mFilmChallengeState = (FE::eSk8HUDFilmState)state;
    mCurrentTimer = 0;

    OnEnterState(mFilmChallengeState);
}

/**
  \brief Times out the film selection (back to free skate) and the failed message (on to the options).
  \param dT  Elapsed time.
*/
// 0x838BFB48
void BackEndState_FilmChallenge::OnUpdate(unsigned int dT)
{
    switch (mFilmChallengeState)
    {
        // The binary keeps two empty case groups here; which states they named is not recoverable.
        case FE::eSk8HUDFilmState_Load:
            break;

        case FE::eSk8HUDFilmState_Record:
            break;

        case FE::eSk8HUDFilmState_Failed:
            mCurrentTimer += dT;
            if (mCurrentTimer >= kFilmFailedTime)
            {
                mCurrentTimer = 0;
                SetState(FE::eSk8HUDFilmState_Options);
            }
            break;

        case FE::eSk8HUDFilmState_SelectFilm:
            mCurrentTimer += dT;
            if (mCurrentTimer >= kbFESelectFilmTimeout)
            {
                SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().SetHUDState(FE::eSk8HUDState_FreeSkate, -1);
            }
            break;
    }
}

/**
  \brief Leaves the film challenge: ends the replay flag, leaves the HUD state, shows the mini map again and
         hides the film challenge HUD.
*/
// 0x838BFC40
void BackEndState_FilmChallenge::OnLeave()
{
    BE::MissionBackEndManager::GetFilmMission()->SetInReplay(false);

    OnLeaveState(mFilmChallengeState);

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.GetHudManager().ShowMiniMap(true);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);

    int filmHUD = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_FilmChallenge);
    fe.SetScreenState(filmHUD, kFilmScreen_Hide);
}

/**
  \brief Makes the selected film (mFilmSelectIndex) the film mission's challenge (not for a log book replay)
         and shows it on the film challenge HUD.
*/
// 0x838BFCD8
void BackEndState_FilmChallenge::UpdateSelectedFilm()
{
    if (!BE::MissionBackEndManager::GetLogbookReplayFlag())
    {
        mMaxSelectableFilmChallenges = TheSimulation::Get().GetChallengeSys().GetActivityManager().GetFilmManager().ResetFilmChallengeList();

        unsigned __int64 pFilmKey = TheSimulation::Get().GetChallengeSys().GetActivityManager().GetFilmManager().GetFilmChallenge(mFilmSelectIndex);
        BE::MissionBackEndManager::GetFilmMission()->SetFilmMissionKey(pFilmKey);
    }

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int filmActionOverlay = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_FilmChallenge);
    fe.SetScreenState(filmActionOverlay, kFilmScreen_SelectFilm);
}

/**
  \brief Film selection: RShift1 (released) cycles through the selectable films, Option starts the selected one.
         Replay: Previous stops the film challenge replay.
  \return True when the replay was stopped.
*/
// 0x838BFD98
bool BackEndState_FilmChallenge::ReceiveInput(int ScreenId, int keycode, int controller)
{
    switch (mFilmChallengeState)
    {
        // The binary keeps an empty case group here; which state it named is not recoverable.
        case FE::eSk8HUDFilmState_Load:
            break;

        case FE::eSk8HUDFilmState_SelectFilm:
            if (keycode == FE::eAptInput_AptRShift1Released)
            {
                if (mMaxSelectableFilmChallenges == 0)
                {
                    return false;
                }

                mCurrentTimer = 0;
                mFilmSelectIndex++;

                if (mFilmSelectIndex >= mMaxSelectableFilmChallenges)
                {
                    mFilmSelectIndex = 0;
                }

                FE::GlobalFEPlaySound(FE::FE_SOUND_MEDICAL_BILL_SCROLL);

                BE::MissionBackEndManager::GetFilmMission()->SetSelectedFilmIndex(mFilmSelectIndex);
                UpdateSelectedFilm();
            }
            else if (keycode == FE::eAptInput_AptOption)
            {
                unsigned __int64 pFilmKey = TheSimulation::Get().GetChallengeSys().GetActivityManager().GetFilmManager().GetFilmChallenge(mFilmSelectIndex);
                TheSimulation::Get().GetChallengeSys().GetActivityManager().StartMainChallenge(pFilmKey);
            }
            break;

        case FE::eSk8HUDFilmState_ShowReplay:
            if (BE::MissionBackEndManager::GetFilmMission()->GetInReplay())
            {
                if (keycode == FE::eAptInput_AptPrevious)
                {
                    AllowInput(false);

                    cMsgReplaySetState msg(ManualTimeController::kManualTimeControlState_Stop);
                    SK8App->GetPresThreadBroadcaster().SendMsg(msg);
                    cMsgReplaySetState msgtwo(ManualTimeController::kManualTimeControlState_None);
                    SK8App->GetPresThreadBroadcaster().SendMsg(msgtwo);
                    return true;
                }
            }
            break;
    }

    return false;
}

} // namespace Sk8

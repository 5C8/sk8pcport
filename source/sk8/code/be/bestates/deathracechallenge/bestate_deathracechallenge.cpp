// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_DeathRaceChallenge: the death race challenge HUD state.

#include "bestate_deathracechallenge.h"

#include "be/bestates/bestate_manager.h"
#include "be/missions/be_deathracemission.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/ihudcomponent.h"
#include "main/modules/gamemodule.h"
#include "net/NetUtil.h"

enum
{
    // Front end screen states of the death race HUD screen.
    kDeathRaceScreen_Hide = 0,                  ///< Nothing shown.
    kDeathRaceScreen_Active = 1,                ///< Racing.
    kDeathRaceScreen_GateComplete = 4,          ///< A gate was passed.
    kDeathRaceScreen_LeftArea = 5,              ///< The skater left the race area.
    kDeathRaceScreen_Countdown = 12,            ///< Count down before the start.
    kDeathRaceScreen_GateMissed = 13,           ///< A gate was missed.
    kDeathRaceScreen_RoundWon = 14,             ///< Round over, the local player came first.
    kDeathRaceScreen_RoundLost = 15,            ///< Round over, someone else came first.
    kDeathRaceScreen_TimeExpiringBehind = 16,   ///< Time running out and the local player is not leading.
    kDeathRaceScreen_Finished = 17,             ///< Crossed the finish line.
    kDeathRaceScreen_FinishedGatesMissed = 18   ///< Crossed the finish line with too many gates missed.
};

enum
{
    kDeathRaceActionOverlay_Clear = 0,          ///< Action overlay screen state: nothing shown.
    kDeathRaceLeaderboardDelay = 2700           ///< Time the round result shows before the leaderboard, in milliseconds.
};

namespace Sk8 {

bool BackEndState_DeathRaceChallenge::mRaceInfoIntroDone;
bool BackEndState_DeathRaceChallenge::mRaceInfoOutroDone;

#line 16
// 0x838C2408
BackEndState_DeathRaceChallenge::BackEndState_DeathRaceChallenge()
{
    mRaceInfoAccept = true;
    mDeathRaceIntroInfoOverlayId = -1;
    mDeathRaceCountDownId = -1;
}

// 0x838C2468
void BackEndState_DeathRaceChallenge::OnEnter()
{
    OnScreenReady(-1);

    BE::MissionBackEndManager::SetActiveMissionType(Challenge::eChallengeTypes_DeathRace);

    switch (mDeathRaceChallengeState)
    {
    case FE::eSk8HUDDeathRaceState_RoundSuccessLeaderboard:
    case FE::eSk8HUDDeathRaceState_RaceSuccessLeaderboard:
    case FE::eSk8HUDDeathRaceState_RaceFailedLeaderboard:
        // Back from the leaderboard: the round is over.
        SetState(FE::eSk8HUDDeathRaceState_Unknown);
        break;
    default:

        SetState(mDeathRaceChallengeState);
        break;
    }

    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHudManager().ShowMiniMap(true);   // 10/10 (HUD2): SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);
}

// 0x838C2538
void BackEndState_DeathRaceChallenge::OnLeaveState(FE::eSk8HUDDeathRaceState state)
{
}

// 0x838C2548
void BackEndState_DeathRaceChallenge::OnEnterState(FE::eSk8HUDDeathRaceState state)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int deathRaceHUD = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_DeathRaceChallenge);

    switch (mDeathRaceChallengeState)
    {
    case FE::eSk8HUDDeathRaceState_Load:

        fe.GetHudManager().OpenHUD(FE::HudManager::eChallengeHud_DeathRaceChallenge);

        break;

    case FE::eSk8HUDDeathRaceState_Introduce:


        mDeathRaceChallengeState = FE::eSk8HUDDeathRaceState_Unknown;

        break;

    case FE::eSk8HUDDeathRaceState_RaceInfoActive:
        {

            Challenge::ChallengePauseManager &pauseManager = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetPauseManager();
            pauseManager.PauseSimulation();

            XCORE_ASSERT(mDeathRaceIntroInfoOverlayId==-1);
        }
        break;

    case FE::eSk8HUDDeathRaceState_Countdown:

        BE::MissionBackEndManager::GetDeathRaceMission()->GrabDataFromDatabase();
        fe.SetScreenState(deathRaceHUD, kDeathRaceScreen_Countdown);

        break;

    case FE::eSk8HUDDeathRaceState_Active:

        fe.SetScreenState(deathRaceHUD, kDeathRaceScreen_Active);

        break;

    case FE::eSk8HUDDeathRaceState_RoundSuccessLeaderboard:
    case FE::eSk8HUDDeathRaceState_RaceSuccessLeaderboard:
    case FE::eSk8HUDDeathRaceState_RaceFailedLeaderboard:
        {
            int index = Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();

            int rank = BE::MissionBackEndManager::GetPlayerRoundRank(index);

            if (rank == 1)
                fe.SetScreenState(deathRaceHUD, kDeathRaceScreen_RoundWon);
            else
                fe.SetScreenState(deathRaceHUD, kDeathRaceScreen_RoundLost);
            // OnUpdate shows the leaderboard once the result has been up long enough.
            mCurrentTimer = 0;

            mDeathRaceChallengeState = FE::eSk8HUDDeathRaceState_RoundSuccessLeaderboard;
        }
        break;

    case FE::eSk8HUDDeathRaceState_Hide:


        fe.SetScreenState(fe.GetHudManager().GetActionOverlay(), kDeathRaceActionOverlay_Clear);

        break;

    case FE::eSk8HUDDeathRaceState_ActiveAndRaceComplete:



        break;

    case FE::eSk8HUDDeathRaceState_ActiveAndRaceFailed:



        break;

    case FE::eSk8HUDDeathRaceState_ActiveAndGateMissed:

        fe.SetScreenState(deathRaceHUD, kDeathRaceScreen_GateMissed);

        break;

    case FE::eSk8HUDDeathRaceState_LeftArea:

        fe.SetScreenState(deathRaceHUD, kDeathRaceScreen_LeftArea);

        break;

    case FE::eSk8HUDDeathRaceState_ActiveAndHideLeavingArea:

        fe.SetScreenState(deathRaceHUD, kDeathRaceScreen_Hide);

        break;

    case FE::eSk8HUDDeathRaceState_ActiveAndTimeExpiring:
        {
            fe.SetScreenState(deathRaceHUD, kDeathRaceScreen_Active);

            int index = Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();

            int rank = BE::MissionBackEndManager::GetPlayerRoundRank(index);

            if (rank > 1)
                fe.SetScreenState(deathRaceHUD, kDeathRaceScreen_TimeExpiringBehind);
        }


        break;

    case FE::eSk8HUDDeathRaceState_GateComplete:


        FE::GlobalFEPlaySound(FE::FE_SOUND_DEATHRACE_GATE_COMPLETE);
        fe.SetScreenState(deathRaceHUD, kDeathRaceScreen_GateComplete);


        break;

    case FE::eSk8HUDDeathRaceState_CrossFinishLine:
        {
            Challenge::cChallengeStatus &cs = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus();

            int index = Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();
            if (cs.GetSkaterInfo(index).GetWayPointMissed() > cs.GetMaxAllowedGateMissing())
            {

                fe.SetScreenState(deathRaceHUD, kDeathRaceScreen_FinishedGatesMissed);

            }
            else
            {
                fe.SetScreenState(deathRaceHUD, kDeathRaceScreen_Finished);
            }
        }
        break;

    case FE::eSk8HUDDeathRaceState_Spectator:
        {
            fe.GetHudManager().ShowTrickDisplay(false);
            fe.GetHudManager().ShowSpectatorHUD(true);

            if (Net::IsInOnlineGame())
            {
                // Online, a finished skater watches the others.
                GameModule *module = QueryModule<GameModule>(SK8App->GetActiveModule());
                XCORE_ASSERT(module);
                module->EnterSpectatorMode();
            }
        }
        break;

    default:
        break;
    }
}





// 0x838C28C8
void BackEndState_DeathRaceChallenge::SetState(int state)
{
    OnLeaveState(mDeathRaceChallengeState);

    mDeathRaceChallengeState = (FE::eSk8HUDDeathRaceState)state;

    mCurrentTimer = 0;

    OnEnterState(mDeathRaceChallengeState);
}

// 0x838C2928
void BackEndState_DeathRaceChallenge::OnUpdate(unsigned int dT)
{
    if (mDeathRaceChallengeState == FE::eSk8HUDDeathRaceState_RoundSuccessLeaderboard)
    {
        mCurrentTimer += dT;

        if (mCurrentTimer >= kDeathRaceLeaderboardDelay)
        {
            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();

            if (BE::MissionBackEndManager::IsOnlineMission())
                BE::MissionBackEndManager::GetDeathRaceMission()->SetLeaderboardType(BE::eLeaderboardType_Online);
            else
                BE::MissionBackEndManager::GetDeathRaceMission()->SetLeaderboardType(BE::eLeaderboardType_Final);

            be.PushHUDState(FE::eSk8HUDState_LeaderBoard);

            mCurrentTimer = 0;

            mDeathRaceChallengeState = FE::eSk8HUDDeathRaceState_Unknown;
        }
    }
}

// 0x838C2A10
void BackEndState_DeathRaceChallenge::OnLeave()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int deathRaceHUD = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_DeathRaceChallenge);

    fe.SetScreenState(deathRaceHUD, kDeathRaceScreen_Hide);
    fe.GetHudManager().GetOnlineTimer().SetState(FE::eOnlineTimerState_None);

    if (BE::MissionBackEndManager::IsOnlineMission() && !Net::IsLocalPlayerObserver())
    {
        fe.GetHudManager().ShowSpectatorHUD(false);
        fe.GetHudManager().ShowTrickDisplay(true);
    }
}

// 0x838C2AB0
bool BackEndState_DeathRaceChallenge::ReceiveInput(int ScreenId, int keycode, int controller)
{
    return false;
}

// 0x838C2AC8
void BackEndState_DeathRaceChallenge::RaceInfoIntroDone(int screenId, void *pObject)
{
    mRaceInfoIntroDone = true;
}
// 0x838C2AE8
void BackEndState_DeathRaceChallenge::RaceInfoOutroDone(int screenId, void *pObject)
{
    mRaceInfoOutroDone = true;
}

} // namespace Sk8

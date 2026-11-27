// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::BackEndState_SpotRaceChallenge: back end state of the spot race challenge HUD.
#include "bestate_spotracechallenge.h"
#include "be/bestates/bestate_manager.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_spotracemission.h"
#include "challenge/online/challengeonlinemanager.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/ihudcomponent.h"
#include "main/modules/gamemodule.h"
#include "net/NetUtil.h"

/// Screen states of the spot race challenge HUD movie (FrontEndManager::SetScreenState). The first ones follow
/// FE::eSk8HUDSpotRaceState (states 0, 1 and 8 to 10 pass their own value); from 14 on they differ.
enum
{
    kSpotRaceScreen_Countdown = 2,
    kSpotRaceScreen_Active = 3,
    kSpotRaceScreen_Hide = 7,
    kSpotRaceScreen_LeftArea = 11,
    kSpotRaceScreen_SpotComplete = 12,
    kSpotRaceScreen_TimeExpiring = 13,
    kSpotRaceScreen_RoundWon = 14,              ///< Round leaderboard, local player ranked first.
    kSpotRaceScreen_RoundLost = 15,             ///< Round leaderboard, local player not first.
    kSpotRaceScreen_NotLeading = 16,            ///< Time expiring while the local player is not first.
    kSpotRaceScreen_CrossFinishLine = 17
};

/// Timer units a round leaderboard stays up before the online leaderboard follows.
enum { kSpotRaceRoundLeaderboardTime = 2700 };

namespace Sk8 {

// 0x838C2B08
BackEndState_SpotRaceChallenge::BackEndState_SpotRaceChallenge()
{
}

/// Makes spot race the active mission type, re-enters the saved state (a leaderboard state becomes Unknown) and
/// shows the mini map.
// 0x838C2B48
void BackEndState_SpotRaceChallenge::OnEnter()
{
    OnScreenReady(-1);

    BE::MissionBackEndManager::SetActiveMissionType(Challenge::eChallengeTypes_SpotRace);

    switch (mSpotRaceState)
    {
        case FE::eSk8HUDSpotRaceState_RoundSuccessLeaderboard:
        case FE::eSk8HUDSpotRaceState_RaceSuccessLeaderboard:
        case FE::eSk8HUDSpotRaceState_RaceFailedLeaderboard:
            // The leaderboards are not re-entered.
            SetState(FE::eSk8HUDSpotRaceState_Unknown);
            break;

        default:
            SetState(mSpotRaceState);
            break;
    }

    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHudManager().ShowMiniMap(true);   // 10/10 (HUD2): SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);
}

/// Leaves a HUD state (nothing to do).
// 0x838C2C18
void BackEndState_SpotRaceChallenge::OnLeaveState(FE::eSk8HUDSpotRaceState state)
{
}

/// Shows the HUD screen of the current state; also opens the HUD (Load), restarts the timer of a completed spot or
/// a round leaderboard, and enters spectator mode online (Spectator).
// 0x838C2C28
#line 43
void BackEndState_SpotRaceChallenge::OnEnterState(FE::eSk8HUDSpotRaceState state)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int spotRaceHUD = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_SpotRaceChallenge);

    switch (mSpotRaceState)
    {

        case FE::eSk8HUDSpotRaceState_Active:
        {
            fe.SetScreenState(spotRaceHUD, kSpotRaceScreen_Active);
        }
        break;
        case FE::eSk8HUDSpotRaceState_Countdown:
        {
            fe.SetScreenState(spotRaceHUD, kSpotRaceScreen_Countdown);
        }
        break;
        case FE::eSk8HUDSpotRaceState_Hide:
        {
            fe.SetScreenState(spotRaceHUD, kSpotRaceScreen_Hide);
        }
        break;
        case FE::eSk8HUDSpotRaceState_Introduce:
        case FE::eSk8HUDSpotRaceState_RaceInfoActive:
        case FE::eSk8HUDSpotRaceState_ActiveAndRaceComplete:
        case FE::eSk8HUDSpotRaceState_ActiveAndRaceFailed:
        case FE::eSk8HUDSpotRaceState_ActiveAndGateMissed:
        {
            fe.SetScreenState(spotRaceHUD, state);
        }
        break;
        case FE::eSk8HUDSpotRaceState_LeftArea:
        {
            fe.SetScreenState(spotRaceHUD, kSpotRaceScreen_LeftArea);
            mSpotRaceState = FE::eSk8HUDSpotRaceState_Active;
        }
        break;
        case FE::eSk8HUDSpotRaceState_ActiveAndSpotComplete:
        {
            fe.SetScreenState(spotRaceHUD, kSpotRaceScreen_SpotComplete);
            FE::GlobalFEPlaySound(FE::FE_SOUND_OL_SPOT_COMPLETE);
            mCurrentTimer = 0;
        }
        break;
        case FE::eSk8HUDSpotRaceState_ActiveAndTimeExpiring:
        {
            fe.SetScreenState(spotRaceHUD, kSpotRaceScreen_TimeExpiring);

            int index = Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();

            int rank = BE::MissionBackEndManager::GetPlayerRoundRank(index);

            if (rank > 1)
                fe.SetScreenState(spotRaceHUD, kSpotRaceScreen_NotLeading);
        }
        break;
        case FE::eSk8HUDSpotRaceState_Load:
        {
            // Opens the spot race HUD movie.
            fe.GetHudManager().OpenHUD(FE::HudManager::eChallengeHud_SpotRaceChallenge);
        }
        break;
        case FE::eSk8HUDSpotRaceState_RoundSuccessLeaderboard:
        case FE::eSk8HUDSpotRaceState_RaceSuccessLeaderboard:
        case FE::eSk8HUDSpotRaceState_RaceFailedLeaderboard:
        {
            // Round result screen for the local player's rank.
            int index = Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();

            int rank = BE::MissionBackEndManager::GetPlayerRoundRank(index);

            if (rank == 1)
                fe.SetScreenState(spotRaceHUD, kSpotRaceScreen_RoundWon);
            else
                fe.SetScreenState(spotRaceHUD, kSpotRaceScreen_RoundLost);

            mCurrentTimer = 0;
            // Every leaderboard state counts as the round leaderboard, which OnUpdate times.
            mSpotRaceState = FE::eSk8HUDSpotRaceState_RoundSuccessLeaderboard;
        }
        break;
        case FE::eSk8HUDSpotRaceState_CrossFinishLine:
        {

            fe.SetScreenState(spotRaceHUD, kSpotRaceScreen_CrossFinishLine);
        }
        break;
        case FE::eSk8HUDSpotRaceState_Spectator:
        {
            // A spectator sees the spectator HUD in place of the trick display.
            fe.GetHudManager().ShowTrickDisplay(false);
            fe.GetHudManager().ShowSpectatorHUD(true);

            if (Net::IsInOnlineGame())
            {
                // Online, the game module switches to spectator mode as well.
                GameModule *module = QueryModule<GameModule>(SK8App->GetActiveModule());
                XCORE_ASSERT(module);
                module->EnterSpectatorMode();
            }
        }
        break;
        default:
        {
        }
        break;
    }
}
/// Leaves the current HUD state, enters the given one and restarts the state timer.
// 0x838C2EC0
void BackEndState_SpotRaceChallenge::SetState(int state)
{
    OnLeaveState(mSpotRaceState);

    mSpotRaceState = (FE::eSk8HUDSpotRaceState)state;

    mCurrentTimer = 0;

    OnEnterState(mSpotRaceState);
}

/// Returns to the Active HUD state MESSAGE_TIMEOUT timer units after a completed spot; pushes the online
/// leaderboard kSpotRaceRoundLeaderboardTime units after a round leaderboard.
// 0x838C2F20
void BackEndState_SpotRaceChallenge::OnUpdate(unsigned int dT)
{
    if (mSpotRaceState == FE::eSk8HUDSpotRaceState_ActiveAndSpotComplete)
    {
        mCurrentTimer += dT;
        if (mCurrentTimer > MESSAGE_TIMEOUT)
        {
            mCurrentTimer = 0;
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().SetHUDState(FE::eSk8HUDState_MissionSpotRaceChallenge, FE::eSk8HUDSpotRaceState_Active);
        }
    }
    else if (mSpotRaceState == FE::eSk8HUDSpotRaceState_RoundSuccessLeaderboard)
    {
        mCurrentTimer += dT;

        if (mCurrentTimer >= kSpotRaceRoundLeaderboardTime)
        {
            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();

            BE::MissionBackEndManager::GetSpotRaceMission()->SetLeaderboardType(BE::eLeaderboardType_Online);
            be.PushHUDState(FE::eSk8HUDState_LeaderBoard);

            mCurrentTimer = 0;
            mSpotRaceState = FE::eSk8HUDSpotRaceState_Unknown;
        }
    }
}

/// Hides the HUD and the online timer; in an online mission a playing (not observing) player gets the trick
/// display back in place of the spectator HUD.
// 0x838C3028
void BackEndState_SpotRaceChallenge::OnLeave()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int spotRaceHUD = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_SpotRaceChallenge);
    fe.SetScreenState(spotRaceHUD, kSpotRaceScreen_Hide);

    fe.GetHudManager().GetOnlineTimer().SetState(FE::eOnlineTimerState_None);

    if (BE::MissionBackEndManager::IsOnlineMission() && !Net::IsLocalPlayerObserver())
    {
        fe.GetHudManager().ShowSpectatorHUD(false);
        fe.GetHudManager().ShowTrickDisplay(true);
    }
}

/// Takes no input.
// 0x838C30C8
bool BackEndState_SpotRaceChallenge::ReceiveInput(int ScreenId, int keycode, int controller)
{
    return false;
}

} // namespace Sk8

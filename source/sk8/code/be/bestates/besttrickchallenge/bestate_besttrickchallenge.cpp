// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::BackEndState_BestTrickChallenge: back end state of the best trick challenge HUD.
#include "bestate_besttrickchallenge.h"

#include "be/bestates/bestate_manager.h"
#include "be/missions/be_besttrickmission.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/online/challengeonlinemanager.h"
#include "fe/apt/aptvariableintegration.h"
#include "fe/fe.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/ihudcomponent.h"

/// Screen states of the best trick challenge HUD movie (FrontEndManager::SetScreenState). States 0 to 13 follow
/// FE::eSk8HUDBestTrickState (Introduce, Active, Hide, LeftArea and Countdown pass their own value); from 20 on
/// they are the movie's own.
enum
{
    kBestTrickScreen_Hide = 3,                  ///< FE::eSk8HUDBestTrickState_Hide.
    kBestTrickScreen_RoundLeaderboard = 20,     ///< Leaderboard after a round that is not the last.
    kBestTrickScreen_ChallengeForfeit = 21,     ///< Forfeit message; also sent when the Countdown or Load state ends.
    kBestTrickScreen_FinalWon = 22,             ///< Leaderboard after the last round, local player ranked first.
    kBestTrickScreen_FinalLost = 23             ///< Leaderboard after the last round, local player not first.
};

/// Timer units the round leaderboard stays up before the next leaderboard is pushed.
enum { kBestTrickRoundLeaderboardTime = 2700 };

/// Seconds of the online post event timer started after a round that is not the last.
enum { kBestTrickPostEventTime = 10 };

namespace Sk8 {

// 0x838C3A68
BackEndState_BestTrickChallenge::BackEndState_BestTrickChallenge()
: mBestTrickState(FE::eSk8HUDBestTrickState_Unknown)
{
}

/// Makes best trick the active mission type, re-enters the saved HUD state and hides the mini map in a single
/// player mission.
// 0x838C3AB0
void BackEndState_BestTrickChallenge::OnEnter()
{
    OnScreenReady(-1);

    BE::MissionBackEndManager::SetActiveMissionType(Challenge::eChallengeTypes_BestTrick);
    if (mBestTrickState != FE::eSk8HUDBestTrickState_Unknown)
    {
        // Back from another state: show the HUD state it was left in.
        SetState(mBestTrickState);
    }

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    if (BE::MissionBackEndManager::IsSinglePlayerMission())
        fe.GetHudManager().ShowMiniMap(false);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(false);
}

/// Hides the best trick HUD, shows the mini map again and forgets the HUD state.
// 0x838C3B60
void BackEndState_BestTrickChallenge::OnLeave()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_BestTrickChallenge);

    fe.SetScreenState(hudId, kBestTrickScreen_Hide);

    fe.GetHudManager().ShowMiniMap(true);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);
    mBestTrickState = FE::eSk8HUDBestTrickState_Unknown;
}

/// Times the round leaderboard: after kBestTrickRoundLeaderboardTime units it picks the leaderboard type (round,
/// or final/online after a single round mission), then either starts the online post event timer and switches to
/// the leaderboard HUD (online, rounds left) or pushes the leaderboard over this state, and hides the HUD.
// 0x838C3BE8
void BackEndState_BestTrickChallenge::OnUpdate(unsigned int dT)
{
    if (mBestTrickState == FE::eSk8HUDBestTrickState_RoundLeaderboard)
    {
        mCurrentTimer += dT;

        if (mCurrentTimer >= kBestTrickRoundLeaderboardTime)
        {
            BE::BestTrickMissionBackEnd *bestTrickBE = BE::MissionBackEndManager::GetBestTrickMission();
            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();

            if (bestTrickBE->GetMaxRounds() == 1)
            {
                if (BE::MissionBackEndManager::IsOnlineMission())
                    bestTrickBE->SetLeaderboardType(BE::eLeaderboardType_Online);
                else
                    bestTrickBE->SetLeaderboardType(BE::eLeaderboardType_Final);
            }
            else
            {
                bestTrickBE->SetLeaderboardType(BE::eLeaderboardType_Round);
            }

            if (BE::MissionBackEndManager::IsOnlineMission() && bestTrickBE->GetCurrentRound() < bestTrickBE->GetMaxRounds())
            {
                BE::OnlineBackEnd *be_online = (BE::OnlineBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE);
                be_online->StartPostEventTimer(kBestTrickPostEventTime);

                be.SetHUDState(FE::eSk8HUDState_LeaderBoard, -1);
            }
            else
            {
                sBEStateInfo beInfo;
                beInfo.mbKeepPrevious = true;
                be.PushHUDState(FE::eSk8HUDState_LeaderBoard, beInfo);
            }
            mBestTrickState = FE::eSk8HUDBestTrickState_Unknown;

            // Hide the best trick HUD under the leaderboard.
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            int hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_BestTrickChallenge);
            fe.SetScreenState(hudId, kBestTrickScreen_Hide);

            mCurrentTimer = 0;
        }
    }
}

/// Leaves the current HUD state and enters the given one.
// 0x838C3DA0
void BackEndState_BestTrickChallenge::SetState(int state)
{
    OnLeaveState(mBestTrickState);

    mBestTrickState = (FE::eSk8HUDBestTrickState)state;

    OnEnterState(mBestTrickState);
}

/// Enters a HUD state: opens the HUD (Load), shows the HUD screen of the state, the round or final leaderboard
/// (restarting the timer OnUpdate checks), the sign up poster, the trick callout test message or the forfeit
/// message.
// 0x838C3DF0
void BackEndState_BestTrickChallenge::OnEnterState(FE::eSk8HUDBestTrickState state)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();

    BE::BestTrickMissionBackEnd *bestTrickBE = BE::MissionBackEndManager::GetBestTrickMission();

    int hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_BestTrickChallenge);

    switch (state)
    {
        case FE::eSk8HUDBestTrickState_Load:
        {
            fe.GetHudManager().OpenHUD(FE::HudManager::eChallengeHud_BestTrickChallenge);
        }
        break;

        case FE::eSk8HUDBestTrickState_Introduce:
        {
            fe.SetScreenState(hudId, state);
        }
        break;

        case FE::eSk8HUDBestTrickState_TrickCallout:
        {
            FE::AptVariableIntegration::ShowCentralMessage("#TEST TRICK CALLOUT YEA");
        }
        break;

        case FE::eSk8HUDBestTrickState_Active:
        case FE::eSk8HUDBestTrickState_Hide:
        case FE::eSk8HUDBestTrickState_LeftArea:
        case FE::eSk8HUDBestTrickState_Countdown:
        {
            fe.SetScreenState(hudId, state);
        }
        break;

        case FE::eSk8HUDBestTrickState_RoundLeaderboard:
        {
            mCurrentTimer = 0;
            if (bestTrickBE->GetCurrentRound() == bestTrickBE->GetMaxRounds())
            {
                // Last round: the final result for the local player's overall rank.
                int index = Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();

                if (bestTrickBE->GetOverallRank(index) == 1)
                    fe.SetScreenState(hudId, kBestTrickScreen_FinalWon);
                else
                    fe.SetScreenState(hudId, kBestTrickScreen_FinalLost);
            }
            else
            {
                fe.SetScreenState(hudId, kBestTrickScreen_RoundLeaderboard);
            }
            break;
        }
        break;

        case FE::eSk8HUDBestTrickState_SignUpPoster:
        {
            be.PushState(FE::eSk8HUDState_SignUpPoster);

            // The poster is a state of its own; nothing to re-enter afterwards.
            mBestTrickState = FE::eSk8HUDBestTrickState_Unknown;
            break;
        }
        break;

        case FE::eSk8HUDBestTrickState_MessageChallengeForfeit:
        {
            fe.SetScreenState(hudId, kBestTrickScreen_ChallengeForfeit);
        }
        break;

        default:
        {
        }
        break;
    }
}

/// Leaves a HUD state: the end of the Countdown and Load states sends HUD screen state 21.
// 0x838C3FB8
void BackEndState_BestTrickChallenge::OnLeaveState(FE::eSk8HUDBestTrickState state)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_BestTrickChallenge);

    switch (state)
    {
        case FE::eSk8HUDBestTrickState_Countdown:
        case FE::eSk8HUDBestTrickState_Load:
        {
            fe.SetScreenState(hudId, kBestTrickScreen_ChallengeForfeit);
        }
        break;

        default:
        {
        }
        break;
    }
}

} // namespace Sk8

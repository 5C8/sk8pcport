// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_JamChallenge: back end state of the jam challenge HUD.

#include "bestate_jamchallenge.h"

#include "be/be_game.h"
#include "be/bestates/bestate_manager.h"
#include "be/missions/be_jammission.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/online/challengeonlinemanager.h"
#include "fe/fe.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/ihudcomponent.h"

/// Screen states of the jam challenge HUD movie (FrontEndManager::SetScreenState). Most HUD states pass their own
/// FE::eSk8HUDJamState value; from 20 on they are the movie's own.
enum
{
    kJamScreen_Hide = 3,                    ///< FE::eSk8HUDJamState_Hide.
    kJamScreen_Countdown = 12,              ///< FE::eSk8HUDJamState_Countdown.
    kJamScreen_RoundLeaderboard = 20,       ///< Leaderboard after a round that is not the last.
    kJamScreen_ChallengeForfeit = 21,       ///< Forfeit message.
    kJamScreen_FinalWon = 22,               ///< Leaderboard after the last round, local player ranked first.
    kJamScreen_FinalLost = 23,              ///< Leaderboard after the last round, local player not first.
    kJamScreen_MultiRoundCountdown = 24     ///< Sent after the countdown of an offline jam with several rounds.
};

/// Timer units the round leaderboard stays up before the leaderboard state is pushed.
enum { kJamRoundLeaderboardTime = 2700 };

namespace Sk8 {

/**
  \brief Makes jam the active mission type, re-enters the saved HUD state and hides the mini map in a single player
         mission.
*/
// 0x838C4030
void BackEndState_JamChallenge::OnEnter()
{
    OnScreenReady(-1);

    BE::MissionBackEndManager::SetActiveMissionType(Challenge::eChallengeTypes_Jam);
    if (mJamState != FE::eSk8HUDJamState_Unknown)
    {
        // Back from another state: show the HUD state it was left in.
        SetState(mJamState);
    }

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    if (BE::MissionBackEndManager::IsSinglePlayerMission())
        fe.GetHudManager().ShowMiniMap(false);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(false);
}

/**
  \brief Hides the jam HUD, shows the mini map again and forgets the HUD state.
*/
// 0x838C40E0
void BackEndState_JamChallenge::OnLeave()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_JamChallenge);
    fe.SetScreenState(hudId, kJamScreen_Hide);
    fe.GetHudManager().ShowMiniMap(true);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);
    mJamState = FE::eSk8HUDJamState_Unknown;
}

/**
  \brief Times the round leaderboard: after kJamRoundLeaderboardTime units it picks the leaderboard type (online in a
         network game, final after a single round mission, else round), pushes the leaderboard over this state and
         hides the HUD.
  \param dT  Elapsed time.
*/
// 0x838C4168
void BackEndState_JamChallenge::OnUpdate(unsigned int dT)
{
    if (mJamState == FE::eSk8HUDJamState_RoundLeaderboard)
    {
        mCurrentTimer += dT;

        if (mCurrentTimer >= kJamRoundLeaderboardTime)
        {
            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            BE::JamMissionBackEnd *jamBE = BE::MissionBackEndManager::GetJamMission();

            const BE::GameBackEnd *gameBackEnd = static_cast<const BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
            if (gameBackEnd->GetIsNetworkGame())
            {
                jamBE->SetLeaderboardType(BE::eLeaderboardType_Online);
            }
            else if (jamBE->GetMaxRounds() == 1)
                jamBE->SetLeaderboardType(BE::eLeaderboardType_Final);
            else
                jamBE->SetLeaderboardType(BE::eLeaderboardType_Round);

            sBEStateInfo beInfo;
            beInfo.mbKeepPrevious = true;
            be.PushHUDState(FE::eSk8HUDState_LeaderBoard, beInfo);

            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            int hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_JamChallenge);
            fe.SetScreenState(hudId, kJamScreen_Hide);

            mJamState = FE::eSk8HUDJamState_Unknown;
        }
    }
}

/**
  \brief Enters a HUD state: opens the HUD (Load), shows the HUD screen of the state, the countdown, the round or
         final leaderboard (restarting the timer OnUpdate checks), the sign up poster or the forfeit message.
*/
// 0x838C42C0
void BackEndState_JamChallenge::OnEnterState(FE::eSk8HUDJamState state)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_JamChallenge);

    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
    BE::JamMissionBackEnd *jamBE = BE::MissionBackEndManager::GetJamMission();

    switch (mJamState)
    {
        case FE::eSk8HUDJamState_Load:
            fe.GetHudManager().OpenHUD(FE::HudManager::eChallengeHud_JamChallenge);
            break;

        case FE::eSk8HUDJamState_Introduce:
            fe.SetScreenState(hudId, state);
            break;

        case FE::eSk8HUDJamState_Active:
        case FE::eSk8HUDJamState_Hide:
        case FE::eSk8HUDJamState_Success:
        case FE::eSk8HUDJamState_Failed:
        case FE::eSk8HUDJamState_RoundBegin:
        case FE::eSk8HUDJamState_RoundComplete:
        case FE::eSk8HUDJamState_LeftArea:
            fe.SetScreenState(hudId, state);
            break;

        case FE::eSk8HUDJamState_Countdown:
            fe.SetScreenState(hudId, kJamScreen_Countdown);

            if (!BE::MissionBackEndManager::IsOnlineMission() && jamBE->GetMaxRounds() > 1)
            {
                fe.SetScreenState(hudId, kJamScreen_MultiRoundCountdown);
            }
            break;

        case FE::eSk8HUDJamState_SignUpPoster:
            be.PushState(FE::eSk8HUDState_SignUpPoster);

            // The poster is a state of its own; nothing to re-enter afterwards.
            mJamState = FE::eSk8HUDJamState_Unknown;
            break;

        case FE::eSk8HUDJamState_RoundLeaderboard:
            if (jamBE->GetCurrentRound() == jamBE->GetMaxRounds())
            {
                // Last round: the final result for the local player's overall rank.
                int index = Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();

                if (jamBE->GetOverallRank(index) == 1)
                    fe.SetScreenState(hudId, kJamScreen_FinalWon);
                else
                    fe.SetScreenState(hudId, kJamScreen_FinalLost);
            }
            else
            {
                fe.SetScreenState(hudId, kJamScreen_RoundLeaderboard);
            }

            mCurrentTimer = 0;
            break;

        // The binary keeps three empty case groups here; which states they named is not recoverable.
        case FE::eSk8HUDJamState_FinalLeaderboard:
        case FE::eSk8HUDJamState_OverallLeaderboard:
            break;

        case FE::eSk8HUDJamState_TrickCallout:
            break;

        case FE::eSk8HUDJamState_Forfeit:
            break;

        case FE::eSk8HUDJamState_MessageChallengeForfeit:
            fe.SetScreenState(hudId, kJamScreen_ChallengeForfeit);
            break;
    }
}

/**
  \brief Leaves a HUD state (nothing to undo).
*/
// 0x838C44D8
void BackEndState_JamChallenge::OnLeaveState(FE::eSk8HUDJamState state)
{
}

/**
  \brief Leaves the current HUD state and enters the given one (an FE::eSk8HUDJamState).
*/
// 0x838C44E8
void BackEndState_JamChallenge::SetState(int state)
{
    OnLeaveState(mJamState);
    mJamState = (FE::eSk8HUDJamState)state;
    OnEnterState(mJamState);
}

} // namespace Sk8

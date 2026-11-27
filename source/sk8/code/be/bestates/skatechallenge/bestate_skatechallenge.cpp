// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_SkateChallenge: back end state of the S.K.A.T.E. challenge HUD.

#include "bestate_skatechallenge.h"

#include "be/be_players.h"
#include "be/bestates/bestate_manager.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_skatemission.h"
#include "challenge/online/challengeonlinemanager.h"
#include "fe/fe.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/ihudcomponent.h"

/// Screen states of the S.K.A.T.E. challenge HUD movie (FrontEndManager::SetScreenState); names reconstructed from
/// the skate states that set them.
enum
{
    kSkateChallengeScreen_Hide = 0, kSkateChallengeScreen_StartRound = 1, kSkateChallengeScreen_StartLeader = 2,
    kSkateChallengeScreen_LeaderFail = 3, kSkateChallengeScreen_StartFollower = 4, kSkateChallengeScreen_FollowerFail = 5,
    kSkateChallengeScreen_RefreshTrickDisplay = 6, kSkateChallengeScreen_Setup = 7, kSkateChallengeScreen_SetTrick = 8,
    kSkateChallengeScreen_TrickSet = 9, kSkateChallengeScreen_CopyTrick = 10, kSkateChallengeScreen_TrickCopied = 11,
    kSkateChallengeScreen_TrickWrong = 12, kSkateChallengeScreen_TrickABD = 13, kSkateChallengeScreen_LeftArea = 14,
    kSkateChallengeScreen_RanOutOfTime = 15, kSkateChallengeScreen_Bailed = 16, kSkateChallengeScreen_LeaderSuccess = 17,
    kSkateChallengeScreen_FollowerSuccess = 18, kSkateChallengeScreen_Won = 22, kSkateChallengeScreen_Lost = 23,
    kSkateChallengeScreen_TrickNotSet = 24, kSkateChallengeScreen_TrickNotCopied = 25, kSkateChallengeScreen_AIBailed = 30,
    kSkateChallengeScreen_AIThinking = 31, kSkateChallengeScreen_SetupShow = 32
};

/// Timer units (OnUpdate dT sums) the result screen stays up before the leaderboard is pushed.
enum { kSkateChallengeLeaderboardDelay = 2700 };

namespace Sk8 {

#line 10
// 0x838C48C8
BackEndState_SkateChallenge::BackEndState_SkateChallenge()
{
    mSkateChallengeState = FE::eSk8HUDSkateState_Unknown;
}
/// Makes S.K.A.T.E. the active mission type and hides the mini map (single player) and the trick display.
// 0x838C4910
void BackEndState_SkateChallenge::OnEnter()
{
    OnScreenReady(-1);
    BE::MissionBackEndManager::SetActiveMissionType(Challenge::eChallengeTypes_SKATE);

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    if (BE::MissionBackEndManager::IsSinglePlayerMission())
        fe.GetHudManager().ShowMiniMap(false);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(false);

    fe.GetHudManager().ShowTrickDisplay(false);
}

/// Nothing to undo when a skate state is left.
// 0x838C49A0
void BackEndState_SkateChallenge::OnLeaveState(FE::eSk8HUDSkateState state)
{
}

// 0x838C49B0
void BackEndState_SkateChallenge::OnEnterState(FE::eSk8HUDSkateState state)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
        return;

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int skateHUDOverlay = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_SkateChallenge);

    mSkateChallengeState = state;

    BE::SkateMissionBackEnd *skateBE = BE::MissionBackEndManager::GetSkateMission();
    BE::PlayersBackEnd *playerBackEnd = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));

    switch (mSkateChallengeState)
    {
    case FE::eSk8HUDSkateState_Load:
        fe.GetHudManager().OpenHUD(FE::HudManager::eChallengeHud_SkateChallenge);
        break;

    case FE::eSk8HUDSkateState_Setup:
        mSkateChallengeState = FE::eSk8HUDSkateState_Unknown;
        fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_Setup);
        fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_SetupShow);
        break;

    case FE::eSk8HUDSkateState_SignUpPoster:
        {
            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            be.PushState(FE::eSk8HUDState_SignUpPoster);
        }
        mSkateChallengeState = FE::eSk8HUDSkateState_Unknown;
        break;

    case FE::eSk8HUDSkateState_StartRound:
        fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_StartRound);
        break;

    case FE::eSk8HUDSkateState_Leaderboard:
        // Result screen; OnUpdate pushes the leaderboard after kSkateChallengeLeaderboardDelay.
        mCurrentTimer = 0;
        if (BE::MissionBackEndManager::IsPartyPlayMission())
        {
            fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_Won);
        }
        else
        {
            int index = Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();
            if (playerBackEnd->GetPlayerRank(index) == 1)
                fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_Won);
            else
                fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_Lost);
        }
        break;

    case FE::eSk8HUDSkateState_StartLeader:
        fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_StartLeader);
        break;

    case FE::eSk8HUDSkateState_LeaderSuccess:
        fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_LeaderSuccess);
        break;

    case FE::eSk8HUDSkateState_LeaderFail:
        fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_LeaderFail);
        break;

    case FE::eSk8HUDSkateState_StartFollower:
        fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_StartFollower);
        break;

    case FE::eSk8HUDSkateState_FollowerSuccess:
        fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_FollowerSuccess);
        break;

    case FE::eSk8HUDSkateState_FollowerFail:
        fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_FollowerFail);
        break;

    case FE::eSk8HUDSkateState_Options:
        {
            // End of the challenge: record win or loss and offer the end-of-challenge options.
            mCurrentTimer = 0;
            fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_Hide);
            mSkateChallengeState = FE::eSk8HUDSkateState_Unknown;

            int index = Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();
            if (playerBackEnd->GetPlayerRank(index) == 1)
                BE::MissionBackEndManager::GetActiveMission()->SetWinState(true);
            else
                BE::MissionBackEndManager::GetActiveMission()->SetWinState(false);

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            be.PushState(FE::eSk8HUDState_EndChallengeOptions);
        }
        break;

    case FE::eSk8HUDSkateState_PressAToContinue:
        {
            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            be.PushState(FE::eSk8HUDState_PressA);
        }
        break;

    case FE::eSk8HUDSkateState_RefreshTrickDisplay:
        fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_RefreshTrickDisplay);
        break;

    case FE::eSk8HUDSkateState_MessageSetTrick:
        // An AI opponent's turn shows its own screen instead of the prompt.
        if (playerBackEnd->GetPlayerType(skateBE->GetActivePlayerIndex()) == BE::PT_AI_Challenge)
            fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_AIThinking);
        else
            fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_SetTrick);
        break;

    case FE::eSk8HUDSkateState_MessageTrickSet:
        fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_TrickSet);
        break;

    case FE::eSk8HUDSkateState_MessageCopyTrick:
        if (playerBackEnd->GetPlayerType(skateBE->GetActivePlayerIndex()) == BE::PT_AI_Challenge)
            fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_AIThinking);
        else
            fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_CopyTrick);
        break;

    case FE::eSk8HUDSkateState_MessageTrickCopied:
        fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_TrickCopied);
        break;

    case FE::eSk8HUDSkateState_MessageTrickWrong:
        fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_TrickWrong);
        break;

    case FE::eSk8HUDSkateState_MessageTrickABD:
        fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_TrickABD);
        break;

    case FE::eSk8HUDSkateState_MessageLeftArea:
        fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_LeftArea);
        break;

    case FE::eSk8HUDSkateState_MessageRanOutOfTime:
        fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_RanOutOfTime);
        break;

    case FE::eSk8HUDSkateState_MessageBailed:
        if (playerBackEnd->GetPlayerType(skateBE->GetActivePlayerIndex()) == BE::PT_AI_Challenge)
            fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_AIBailed);
        else
            fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_Bailed);
        break;

    case FE::eSk8HUDSkateState_MessageTrickNotSet:
        fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_TrickNotSet);
        break;

    case FE::eSk8HUDSkateState_MessageTrickNotCopied:
        fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_TrickNotCopied);
        break;
    }
}








































































/// Leaves the current skate state and enters another (timer restarted).
/// \param state  The new FE::eSk8HUDSkateState.
// 0x838C4E60
void BackEndState_SkateChallenge::SetState(int state)
{
    OnLeaveState(mSkateChallengeState);
    mSkateChallengeState = (FE::eSk8HUDSkateState)state;
    mCurrentTimer = 0;
    OnEnterState(mSkateChallengeState);
}

// 0x838C4EC0
void BackEndState_SkateChallenge::OnUpdate(unsigned int dT)
{
    if (mSkateChallengeState == FE::eSk8HUDSkateState_Leaderboard)
    {
        mCurrentTimer += dT;

        if (mCurrentTimer >= kSkateChallengeLeaderboardDelay)
        {
            bool isOnline = BE::MissionBackEndManager::IsOnlineMission();
            bool isPartyPlay = BE::MissionBackEndManager::IsPartyPlayMission();

            if (isOnline || isPartyPlay)
            {
                if (isOnline)
                    BE::MissionBackEndManager::GetSkateMission()->SetLeaderboardType(BE::eLeaderboardType_Online);
                else
                    BE::MissionBackEndManager::GetSkateMission()->SetLeaderboardType(BE::eLeaderboardType_Final);

                StateManagerBackEnd &be = TheBackEndStateManager::Instance();
                sBEStateInfo beInfo;
                beInfo.mbKeepPrevious = true;
                be.PushHUDState(FE::eSk8HUDState_LeaderBoard, beInfo);

                FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                int skateHUDOverlay = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_SkateChallenge);
                fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_Hide);

                mSkateChallengeState = FE::eSk8HUDSkateState_Unknown;
                mCurrentTimer = 0;
            }
        }
    }
}

/// Hides the challenge HUD and shows the mini map and trick display again.
// 0x838C5010
void BackEndState_SkateChallenge::OnLeave()
{
    OnLeaveState(mSkateChallengeState);

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int skateHUDOverlay = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_SkateChallenge);
    fe.SetScreenState(skateHUDOverlay, kSkateChallengeScreen_Hide);

    fe.GetHudManager().ShowMiniMap(true);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);
    fe.GetHudManager().ShowTrickDisplay(true);
}

// 0x838C50B0
bool BackEndState_SkateChallenge::ReceiveInput(int ScreenId, int keycode, int controller)
{
    return false;
}

} // namespace Sk8

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_XGamesStreetSkating: the HUD state of the X Games street skating challenge.

#include "bestate_xgames_streetskating.h"

#include "be/bestates/bestate_manager.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_streetskatingmission.h"
#include "challenge/online/challengeonlinemanager.h"
#include "fe/fe.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/ihudcomponent.h"

namespace Sk8 {

// Street skating HUD screen states past FE::eSk8HUDStreetSkatingState and the last round (names reconstructed),
// and how long (ms) the round leaderboard stays up before the X Games leaderboard follows.
enum
{
    kStreetSkatingScreenState_RoundLeaderboard = 20,
    kStreetSkatingScreenState_FinalLost = 21,
    kStreetSkatingScreenState_FinalWon = 22,
    kStreetSkatingFinalRound = 4,
    kStreetSkatingRoundLeaderboardTime = 2700
};

#line 4
// 0x838C5F38
BackEndState_XGamesStreetSkating::BackEndState_XGamesStreetSkating()
{
    mStreetSkatingState = FE::eSk8HUDStreetSkatingState_Unknown;
}
// 0x838C5F80
BackEndState_XGamesStreetSkating::~BackEndState_XGamesStreetSkating()
{
}
// 0x838C5FB8
void BackEndState_XGamesStreetSkating::OnEnter()
{
    OnScreenReady(-1);
    BE::MissionBackEndManager::SetActiveMissionType(Challenge::eChallengeTypes_StreetSkating);
    // The minimap is hidden during the challenge.
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHudManager().ShowMiniMap(false);   // 10/10 (HUD2): SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(false);
    // Back from another state: restore the HUD state.
    if (mStreetSkatingState != FE::eSk8HUDStreetSkatingState_Unknown)
    {
        SetState(mStreetSkatingState);
    }
}
// 0x838C6050
void BackEndState_XGamesStreetSkating::OnLeave()
{

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_XGamesStreetSkatingChallenge);


    if (mStreetSkatingState != FE::eSk8HUDStreetSkatingState_RoundLeaderboard)
        fe.SetScreenState(hudId, FE::eSk8HUDStreetSkatingState_Hide);
    else
        mStreetSkatingState = FE::eSk8HUDStreetSkatingState_Unknown;


    if (mStreetSkatingState != FE::eSk8HUDStreetSkatingState_Introduce)
        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHudManager().ShowMiniMap(true);   // 10/10 (HUD2): SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);

    fe.GetHudManager().ShowTrickDisplay(true);
}

// 0x838C6110
void BackEndState_XGamesStreetSkating::SetState(int state)
{
    mStreetSkatingState = (FE::eSk8HUDStreetSkatingState)state;

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_XGamesStreetSkatingChallenge);

    switch (mStreetSkatingState)
    {
    case FE::eSk8HUDStreetSkatingState_Introduce:

        fe.GetHudManager().ShowTrickDisplay(false);
        fe.SetScreenState(hudId, state);
        break;

    case FE::eSk8HUDStreetSkatingState_Countdown:

        fe.GetHudManager().ShowTrickDisplay(true);
        fe.SetScreenState(hudId, state);

        break;

    case FE::eSk8HUDStreetSkatingState_Active:
    case FE::eSk8HUDStreetSkatingState_Hide:
    case FE::eSk8HUDStreetSkatingState_Standings:
    case FE::eSk8HUDStreetSkatingState_IntroCompetitors:
    case FE::eSk8HUDStreetSkatingState_CurrentPlayerStandings:
    case FE::eSk8HUDStreetSkatingState_LeftArea:
        fe.SetScreenState(hudId, state);
        break;
    case FE::eSk8HUDStreetSkatingState_SignUpPoster:

        fe.SetScreenState(hudId, FE::eSk8HUDStreetSkatingState_Hide);

        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_SignUpPoster);


        mStreetSkatingState = FE::eSk8HUDStreetSkatingState_Unknown;
        break;
    case FE::eSk8HUDStreetSkatingState_RoundLeaderboard:
        {
            BE::StreetSkatingMissionBackEnd *streetSkatingBE = BE::MissionBackEndManager::GetStreetSkatingMission();
            mCurrentTimer = 0;
            if (streetSkatingBE->GetCurrentRound() == kStreetSkatingFinalRound)
            {
                // Final standings: has the local player won?
                int index = Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();

                if (streetSkatingBE->GetOverallRank(index) == 1)
                    fe.SetScreenState(hudId, kStreetSkatingScreenState_FinalWon);
                else
                    fe.SetScreenState(hudId, kStreetSkatingScreenState_FinalLost);
            }
            else
            {

                fe.SetScreenState(hudId, kStreetSkatingScreenState_RoundLeaderboard);
            }
        }
        break;

    case FE::eSk8HUDStreetSkatingState_Load:

        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHudManager().OpenHUD(FE::HudManager::eChallengeHud_XGamesStreetSkatingChallenge);
        break;
    }
}


/// Once the round leaderboard has been up long enough, the X Games leaderboard follows (showing the round).
// 0x838C62E8
void BackEndState_XGamesStreetSkating::OnUpdate(unsigned int dT)
{
    if (mStreetSkatingState == FE::eSk8HUDStreetSkatingState_RoundLeaderboard)
    {
        mCurrentTimer += dT;

        if (mCurrentTimer >= kStreetSkatingRoundLeaderboardTime)
        {
            BE::StreetSkatingMissionBackEnd *streetSkatingBE = BE::MissionBackEndManager::GetStreetSkatingMission();
            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();

            streetSkatingBE->SetLeaderboardType(BE::eLeaderboardType_Round);

            sBEStateInfo beInfo;
            beInfo.mbKeepPrevious = true;
            be.PushHUDState(FE::eSk8HUDState_XGamesLeaderBoard, beInfo);
            mStreetSkatingState = FE::eSk8HUDStreetSkatingState_Unknown;


            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            int hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_XGamesStreetSkatingChallenge);
            fe.SetScreenState(hudId, FE::eSk8HUDStreetSkatingState_Hide);

            mCurrentTimer = 0;
        }
    }
}

} // namespace Sk8

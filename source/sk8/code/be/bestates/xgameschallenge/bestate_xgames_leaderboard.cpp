// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_XGamesLeaderBoard: the leaderboard shown between and after X Games runs.

#include "bestate_xgames_leaderboard.h"

#include "audio/audiosystem.h"
#include "be/bestates/bestate_manager.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_streetskatingmission.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/ihudcomponent.h"
#include "generated/eventsys/messages/cmsghudretry.h"
#include "generated/eventsys/messages/cmsgpostchallengedisplayexit.h"

namespace Sk8 {

// ESPN commentary ids (Audio::AudioSystem::PlayMissionSpeech) of the street skating leaderboard; the names
// are reconstructions from their use.
enum
{
    kXGamesLeaderBoardSpeech_OtherLeads = 105,
    kXGamesLeaderBoardSpeech_SameLeader = 106,
    kXGamesLeaderBoardSpeech_PlayerLeads = 111,
    kXGamesLeaderBoardSpeech_PlayerWins = 209
};

#line 10
// 0x838C5A90
BackEndState_XGamesLeaderBoard::BackEndState_XGamesLeaderBoard() : mSelectedOption(0), mNumOptions(0), mLastLeader(-1)
{
}
/// Hides the minimap and opens the leaderboard with the first option selected.
// 0x838C5AF0
void BackEndState_XGamesLeaderBoard::OnEnter()
{
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHudManager().ShowMiniMap(false);   // 10/10 (HUD2): SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(false);
    OpenScreen(FE::eSk8FEScreenState_XGames_LeaderBoard, NULL);
    mSelectedOption = 0;
}

// 0x838C5B70
void BackEndState_XGamesLeaderBoard::OnLeave()
{
    CloseScreen(false);
}

// 0x838C5BB0
bool BackEndState_XGamesLeaderBoard::ReceiveInput(int ScreenId, int keycode, int controller)
{

    BE::BaseMissionBackEnd *baseMission = BE::MissionBackEndManager::GetActiveMission();
    if (baseMission->GetLeaderboardDoRefreshOnButtonPress())
    {
        if (keycode == FE::eAptInput_AptNext)
        {
            baseMission->OnLeaderboardRefresh();



            if (!BE::MissionBackEndManager::IsOnlineMission())
            {
                int eventid = 0;
                Audio::eSk8Characters character = Audio::eSk8Character_ESPN;
                if (BE::MissionBackEndManager::GetActiveMissionType() == Challenge::eChallengeTypes_StreetSkating)
                {
                    BE::StreetSkatingMissionBackEnd *streetBE = BE::MissionBackEndManager::GetStreetSkatingMission();
                    if (streetBE != NULL)
                    {
                        BE::eLeaderboardType type = streetBE->GetLeaderboardType();
                        // Who leads now: the same skater as last time, the player (index 0), or another one.
                        if (type == BE::eLeaderboardType_Overall)
                        {
                            int leaderid = streetBE->GetPlayerIndexByOverallRank(1);

                            eventid = (leaderid != mLastLeader) ? ((leaderid == 0) ? kXGamesLeaderBoardSpeech_PlayerLeads : kXGamesLeaderBoardSpeech_OtherLeads) : kXGamesLeaderBoardSpeech_SameLeader;
                            mLastLeader = leaderid;
                        }
                        else if (type == BE::eLeaderboardType_Final)
                        {

                            eventid = (streetBE->GetOverallRank(0) == 1) ? kXGamesLeaderBoardSpeech_PlayerWins : kXGamesLeaderBoardSpeech_OtherLeads;
                            mLastLeader = -1;
                        }
                    }
                }

                SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PlayMissionSpeech(character, eventid, 0);
            }

            // Screen state 1 refreshes the board.

            SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, 1);
            return false;
        }
    }
    else
    {
        if (BE::MissionBackEndManager::GetActiveMission()->GetLeaderboardOptions() == BE::eSk8HUDLeaderboardOptions_Proceed)
        {
            mNumOptions = 1;
        }
        else
        {
            mNumOptions = 2;
        }

        if (keycode == FE::eAptInput_AptNext)
        {
            // Option 0 exits the challenge, option 1 retries it.
            if (mSelectedOption == 0)
            {
                cMsgPostChallengeDisplayExit msg;
                TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
                SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopHUDState();
            }
            else
            {
                cMsgHUDRetry msg;
                TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
                SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopHUDState();
            }
        }
        else if (keycode == FE::eAptInput_AptDown)
        {
            mSelectedOption++;
            if (mSelectedOption >= mNumOptions)
                mSelectedOption = 0;

            SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, 2);
        }
        else if (keycode == FE::eAptInput_AptUp)
        {
            mSelectedOption--;
            if (mSelectedOption < 0)
                mSelectedOption = mNumOptions - 1;

            SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, 2);
        }
    }

    return false;
}
// 0x838C5F28
int BackEndState_XGamesLeaderBoard::GetSelectedOption() const
{
    return mSelectedOption;
}

} // namespace Sk8

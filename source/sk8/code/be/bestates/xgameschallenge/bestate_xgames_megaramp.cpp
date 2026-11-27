// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_XGamesMegaramp: the HUD state of the X Games megaramp challenge.

#include "bestate_xgames_megaramp.h"

#include "be/bestates/bestate_manager.h"
#include "be/missions/be_megarampmission.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/ihudcomponent.h"
#include "generated/eventsys/messages/cmsghudcontinue.h"

namespace Sk8 {

// Megaramp HUD screen states past FE::eSk8HUDMegarampState (names reconstructed), and how long (ms) the round
// leaderboard stays up before the X Games leaderboard follows.
enum
{
    kMegarampScreenState_RoundLost = 21,
    kMegarampScreenState_RoundWon = 22,
    kMegarampRoundLeaderboardTime = 2700
};

#line 5
// 0x838C55A8
BackEndState_XGamesMegaramp::BackEndState_XGamesMegaramp()
{
    mMegarampState = FE::eSk8HUDMegarampState_Unknown;
}
// 0x838C55F0
BackEndState_XGamesMegaramp::~BackEndState_XGamesMegaramp()
{
}
// 0x838C5628
void BackEndState_XGamesMegaramp::OnEnter()
{
    OnScreenReady(-1);
    BE::MissionBackEndManager::SetActiveMissionType(Challenge::eChallengeTypes_MegaRamp);

    // The minimap is hidden during the challenge.





    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHudManager().ShowMiniMap(false);   // 10/10 (HUD2): SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(false);
    // Back from another state: restore the HUD state.
    if (mMegarampState != FE::eSk8HUDMegarampState_Unknown)
    {
        SetState(mMegarampState);
    }
}
// 0x838C56C0
void BackEndState_XGamesMegaramp::OnLeave()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_XGamesMegarampChallenge);




    if (mMegarampState != FE::eSk8HUDMegarampState_RoundLeaderboard)
        fe.SetScreenState(hudId, FE::eSk8HUDMegarampState_Hide);
    else
        mMegarampState = FE::eSk8HUDMegarampState_Unknown;


    if (mMegarampState != FE::eSk8HUDMegarampState_Introduce)
        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHudManager().ShowMiniMap(true);   // 10/10 (HUD2): SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);

    fe.GetHudManager().ShowTrickDisplay(true);
}

// 0x838C5780
void BackEndState_XGamesMegaramp::SetState(int state)
{
    mMegarampState = (FE::eSk8HUDMegarampState)state;

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();


    int hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_XGamesMegarampChallenge);

    switch (mMegarampState)
    {
    case FE::eSk8HUDMegarampState_Introduce:
        {
            fe.GetHudManager().ShowTrickDisplay(false);
            fe.SetScreenState(hudId, state);
        }
        break;

    case FE::eSk8HUDMegarampState_Countdown:
        {
            fe.SetScreenState(hudId, state);
            fe.GetHudManager().ShowTrickDisplay(true);
        }
        break;

    case FE::eSk8HUDMegarampState_Active:
    case FE::eSk8HUDMegarampState_Hide:
    case FE::eSk8HUDMegarampState_Standings:
    case FE::eSk8HUDMegarampState_IntroCompetitors:
    case FE::eSk8HUDMegarampState_CurrentPlayerStandings:
        fe.SetScreenState(hudId, state);
        break;
    case FE::eSk8HUDMegarampState_SignUpPoster:

        fe.SetScreenState(hudId, FE::eSk8HUDMegarampState_Hide);

        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_SignUpPoster);


        mMegarampState = FE::eSk8HUDMegarampState_Unknown;
        break;
    case FE::eSk8HUDMegarampState_RoundLeaderboard:
        {
            BE::MegaRampMissionBackEnd *megarampBE = BE::MissionBackEndManager::GetMegaRampMission();
            mCurrentTimer = 0;

            fe.SetScreenState(hudId, FE::eSk8HUDMegarampState_Hide);

            // The player (index 0) leads the overall ranking or not.
            if (megarampBE->GetOverallRank(0) == 1)
                fe.SetScreenState(hudId, kMegarampScreenState_RoundWon);
            else
                fe.SetScreenState(hudId, kMegarampScreenState_RoundLost);
        }

        break;

    case FE::eSk8HUDMegarampState_Load:
        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHudManager().OpenHUD(FE::HudManager::eChallengeHud_XGamesMegarampChallenge);
        break;
    }
}


/// Once the round leaderboard has been up long enough, the X Games leaderboard follows.
// 0x838C5930
void BackEndState_XGamesMegaramp::OnUpdate(unsigned int dT)
{
    if (mMegarampState == FE::eSk8HUDMegarampState_RoundLeaderboard)
    {
        mCurrentTimer += dT;

        if (mCurrentTimer >= kMegarampRoundLeaderboardTime)
        {
            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();

            sBEStateInfo beInfo;
            beInfo.mbKeepPrevious = true;
            be.PushHUDState(FE::eSk8HUDState_XGamesLeaderBoard, beInfo);
            mMegarampState = FE::eSk8HUDMegarampState_Unknown;


            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            int hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_XGamesMegarampChallenge);
            fe.SetScreenState(hudId, FE::eSk8HUDMegarampState_Hide);

            mCurrentTimer = 0;
        }
    }
}
/// Next continues from the standings; the input is never consumed.
// 0x838C5A00
bool BackEndState_XGamesMegaramp::ReceiveInput(int ScreenId, int keycode, int controller)
{


    if ((mMegarampState == FE::eSk8HUDMegarampState_Standings || mMegarampState == FE::eSk8HUDMegarampState_CurrentPlayerStandings) && keycode == FE::eAptInput_AptNext)
    {

        cMsgHUDContinue msg;
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
    }

    return false;
}

} // namespace Sk8

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_SpotChallenge: back end state of the own-the-spot challenge HUD.

#include "bestate_spotchallenge.h"

#include "be/be_game.h"
#include "be/be_profile.h"
#include "be/bestates/bestate_manager.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_ownthespotmission.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/ihudcomponent.h"
#include "generated/eventsys/messages/cmsghudcomplete.h"
#include "generated/eventsys/messages/cmsghudrequestnis.h"

/// Screen states of the spot challenge HUD movie (FrontEndManager::SetScreenState); names reconstructed from the HUD
/// states that set them.
enum
{
    kSpotChallengeScreen_Hide = 0,                  ///< Nothing shown.
    kSpotChallengeScreen_Active = 1,                ///< Challenge running.
    kSpotChallengeScreen_Success = 2,               ///< Spot owned.
    kSpotChallengeScreen_Failed = 3,                ///< Challenge lost.
    kSpotChallengeScreen_LeftArea = 4,              ///< The skater left the spot.
    kSpotChallengeScreen_Leaderboard = 9,           ///< Under the leaderboard.
    kSpotChallengeScreen_Countdown = 10,            ///< Countdown.
    kSpotChallengeScreen_OnlineBoundaryWarning = 11, ///< Online: the skater is near the spot boundary.
    kSpotChallengeScreen_CountdownBeatABD = 14,     ///< Countdown to beat the best score.
    kSpotChallengeScreen_CountdownDone = 21         ///< Set when a countdown state is left.
};

enum
{
    kSpotChallengeActionOverlay_Hide = 0,           ///< Action overlay screen state: hidden.
    kSpotChallengeActionOverlay_Show = 2,           ///< Action overlay screen state: shown.
    kSpotChallengeOwnedOverlay_Outro = 1            ///< Spot owned overlay screen state: play the outro.
};

// kbFEGMissionFailedTimeout is defined in bestate_manager.cpp's anonymous namespace; the be_lib unity build (one TU)
// put that definition in front of this file. This redeclaration names the same variable there and lets the file
// compile on its own.
namespace {
extern cVarIntRef kbFEGMissionFailedTimeout;
}

#line 10
namespace {

cVarBoolRef kbShowNewSpotFoundScreen("FE", "kbShowNewSpotFoundScreen", "Show New Spot Found screen", true, NULL);
cVarIntRef kbFEGeneralSpotChallengeTimeout("FE", "kbFEGeneralSpotChallengeTimeout", "Spot timeout for several hud states", 3000, 0, 5000, NULL);

}

namespace Sk8 {
// 0x838C0AF8
BackEndState_SpotChallenge::BackEndState_SpotChallenge()
{
    mSpotMagazineOverlayId = -1;
    mSpotOwnedOverlayId = -1;
    mbActionOverlayUp = false;
    mSpotChallengeState = FE::eSk8HUDSpotState_Unknown;
    mbDoneAnySpotBefore = false;
}
/// Sets the console variable FE / kbShowNewSpotFoundScreen.
// 0x838C0B70
void BackEndState_SpotChallenge::SetShowNewSpotFoundScreenConfVar(bool newValue)
{

    kbShowNewSpotFoundScreen.Set(newValue);

}
/// \return  The console variable FE / kbShowNewSpotFoundScreen.
// 0x838C0BA0
bool BackEndState_SpotChallenge::GetShowNewSpotFoundScreenConfVar()
{
    return kbShowNewSpotFoundScreen;
}

// 0x838C0BC8
void BackEndState_SpotChallenge::OnLeaveState(FE::eSk8HUDSpotState state)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int spotHUDOverlay = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_SpotChallenge);

    switch (mSpotChallengeState)
    {
    case FE::eSk8HUDSpotState_Success:          // UNPROVEN enumerator: an empty case group the binary keeps





        break;

    case FE::eSk8HUDSpotState_Magazine:


        ClearMagazineOverlay();
        break;

    case FE::eSk8HUDSpotState_Failed:           // UNPROVEN enumerator: an empty case group the binary keeps





        break;

    case FE::eSk8HUDSpotState_OwnedOutro:


        ClearSpotOwnedOverlay();
        break;

    case FE::eSk8HUDSpotState_OwnedIntro:       // UNPROVEN enumerator: an empty case group the binary keeps




        break;

    case FE::eSk8HUDSpotState_Active:


        EnableActionOverlay(false);
        break;

    case FE::eSk8HUDSpotState_LeftArea:


        if (!UseMultiplayerHUD())
            fe.SetScreenState(spotHUDOverlay, kSpotChallengeScreen_Hide);
        break;

    case FE::eSk8HUDSpotState_Cash:             // UNPROVEN enumerator: an empty case group the binary keeps




        break;

    case FE::eSk8HUDSpotState_Leaderboard:      // UNPROVEN enumerator: an empty case group the binary keeps


        break;

    case FE::eSk8HUDSpotState_Countdown:
    case FE::eSk8HUDSpotState_CountdownBeatABD:


        fe.SetScreenState(spotHUDOverlay, kSpotChallengeScreen_CountdownDone);
        break;
    }
}











/// Makes own-the-spot the active mission type, re-enters the current spot state and refreshes the mini map.
// 0x838C0CF8
void BackEndState_SpotChallenge::OnEnter()
{
    OnScreenReady(-1);
    BE::MissionBackEndManager::SetActiveMissionType(Challenge::eChallengeTypes_OwnTheSpot);

    if (mSpotChallengeState != FE::eSk8HUDSpotState_Unknown)
    {

        OnEnterState(mSpotChallengeState);
    }

    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHudManager().RefreshMiniMap();   // 10/10 (HUD2): SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Refresh();
}

// 0x838C0D78
void BackEndState_SpotChallenge::OnEnterState(FE::eSk8HUDSpotState state)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int spotHUDOverlay = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_SpotChallenge);

    switch (mSpotChallengeState)
    {
    case FE::eSk8HUDSpotState_NIS:
        {


            cMsgHUDRequestNIS msg;
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
            mSpotChallengeState = FE::eSk8HUDSpotState_Unknown;
        }
        break;

    case FE::eSk8HUDSpotState_Load:

        fe.GetHudManager().OpenHUD(FE::HudManager::eChallengeHud_SpotChallenge);
        break;

    case FE::eSk8HUDSpotState_Information:
        {

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            be.PushState(FE::eSk8HUDState_ChallengeInfo);



            mSpotChallengeState = FE::eSk8HUDSpotState_Unknown;
        }
        break;

    case FE::eSk8HUDSpotState_Active:





        BE::MissionBackEndManager::GetActiveMission()->GrabDataFromDatabase();
        if (!UseMultiplayerHUD())
        {
            EnableActionOverlay(true);
        }

        fe.SetScreenState(spotHUDOverlay, kSpotChallengeScreen_Active);


        break;

    case FE::eSk8HUDSpotState_Success:

        BE::MissionBackEndManager::GetActiveMission()->SetWinState(true);
        fe.SetScreenState(spotHUDOverlay, kSpotChallengeScreen_Success);

        break;

    case FE::eSk8HUDSpotState_LeftArea:

        fe.SetScreenState(spotHUDOverlay, kSpotChallengeScreen_LeftArea);
        break;

    case FE::eSk8HUDSpotState_Failed:


        BE::MissionBackEndManager::GetActiveMission()->SetWinState(false);

        fe.SetScreenState(spotHUDOverlay, kSpotChallengeScreen_Failed);

        break;

    case FE::eSk8HUDSpotState_Cash:

        fe.SetScreenState(spotHUDOverlay, kSpotChallengeScreen_Hide);


        break;

    case FE::eSk8HUDSpotState_Magazine:
        {
            XCORE_ASSERT(mSpotMagazineOverlayId==-1);
            fe.SetScreenState(spotHUDOverlay, kSpotChallengeScreen_Hide);

            FE::sScreenCallBack scrcallback;
            scrcallback.SetIdReference(&mSpotMagazineOverlayId);
            fe.OpenScreen(FE::eSk8FEScreenState_Spot_Challenge_Magazine, &scrcallback, FE::DEFAULT_SCREEN_LAYER);
        }
        break;

    case FE::eSk8HUDSpotState_OwnedIntro:
        {
            XCORE_ASSERT(mSpotOwnedOverlayId==-1);
            fe.SetScreenState(spotHUDOverlay, kSpotChallengeScreen_Hide);

            FE::sScreenCallBack scrcallback;
            scrcallback.SetIdReference(&mSpotOwnedOverlayId);
            fe.OpenScreen(FE::eSk8FEScreenState_OwnTheSpot_OutroOverlay, &scrcallback, FE::DEFAULT_SCREEN_LAYER);
        }
        break;

    case FE::eSk8HUDSpotState_OwnedOutro:

        XCORE_ASSERT(mSpotOwnedOverlayId!=-1);
        fe.SetScreenState(mSpotOwnedOverlayId, kSpotChallengeOwnedOverlay_Outro);

        break;

    case FE::eSk8HUDSpotState_Leaderboard:
        {

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();

            BE::MissionBackEndManager::GetOwnTheSpotMission()->SetLeaderboardType(BE::eLeaderboardType_Final);

            fe.SetScreenState(spotHUDOverlay, kSpotChallengeScreen_Leaderboard);
            be.PushHUDState(FE::eSk8HUDState_LeaderBoard);


            mSpotChallengeState = FE::eSk8HUDSpotState_Unknown;
        }
        break;

    case FE::eSk8HUDSpotState_Countdown:

        fe.SetScreenState(spotHUDOverlay, kSpotChallengeScreen_Countdown);
        break;

    case FE::eSk8HUDSpotState_CountdownBeatABD:

        fe.SetScreenState(spotHUDOverlay, kSpotChallengeScreen_CountdownBeatABD);
        break;

    case FE::eSk8HUDSpotState_PressAToContinue:
        {

            fe.GetHudManager().ShowTrickDisplay(false);

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            be.PushState(FE::eSk8HUDState_PressA);
            mSpotChallengeState = FE::eSk8HUDSpotState_Unknown;
        }

        break;

    case FE::eSk8HUDSpotState_Options:
        {
            mSpotChallengeState = FE::eSk8HUDSpotState_Unknown;

            EnableActionOverlay(false);

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            be.PushState(FE::eSk8HUDState_EndChallengeOptions);
        }
        break;

    case FE::eSk8HUDSpotState_OnlineBoundaryWarning:

        fe.SetScreenState(spotHUDOverlay, kSpotChallengeScreen_OnlineBoundaryWarning);
        break;

    case FE::eSk8HUDSpotState_Setup:            // UNPROVEN enumerator: an empty case group the binary keeps



        break;

    case FE::eSk8HUDSpotState_FirstNewSpotFound:
        {
            BE::ProfileBackEnd *profileBE = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);

            // The first spot found shows the "new spot" Challenge 101 tutorial (when enabled).
            if (profileBE->GetFirstNewSpotFound() && kbShowNewSpotFoundScreen)
            {
                sBEStateInfo beInfo;
                beInfo.mSubState = eChallenge101_NewSpot;
                TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_Challenge101, beInfo);
                profileBE->SetFirstNewSpotFound(false);
            }
        }
        break;
    }
}






/// Closes the spot magazine overlay if it is open.
// 0x838C1250
void BackEndState_SpotChallenge::ClearMagazineOverlay()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    if (mSpotMagazineOverlayId != -1)
    {
        fe.CloseScreen(mSpotMagazineOverlayId);
        mSpotMagazineOverlayId = -1;
    }
}
/// Closes the spot owned overlay if it is open.
// 0x838C12A8
void BackEndState_SpotChallenge::ClearSpotOwnedOverlay()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    if (mSpotOwnedOverlayId != -1)
    {
        fe.CloseScreen(mSpotOwnedOverlayId);
        mSpotOwnedOverlayId = -1;
    }
}
/// Switches to another spot state (leaves the current one, restarts the timer, enters the new one).
// 0x838C1300
void BackEndState_SpotChallenge::SetState(int state)
{

    OnLeaveState(mSpotChallengeState);

    mSpotChallengeState = (FE::eSk8HUDSpotState)state;
    mCurrentTimer = 0;

    OnEnterState(mSpotChallengeState);
}

// 0x838C1360
void BackEndState_SpotChallenge::OnUpdate(unsigned int dT)
{
    if (UseMultiplayerHUD())
        return;


    switch (mSpotChallengeState)
    {
    case FE::eSk8HUDSpotState_Magazine:         // UNPROVEN enumerator: an empty case group the binary keeps




        break;

    case FE::eSk8HUDSpotState_OwnedIntro:

        mCurrentTimer += dT;

        if (mCurrentTimer >= kbFEGeneralSpotChallengeTimeout)
        {
            SetState(FE::eSk8HUDSpotState_OwnedOutro);
        }

        break;

    case FE::eSk8HUDSpotState_OwnedOutro:

        mCurrentTimer += dT;

        if (mCurrentTimer >= kbFEGeneralSpotChallengeTimeout)
        {
            mCurrentTimer = 0;
            {
                cMsgHUDComplete msg;
                TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
                SetState(FE::eSk8HUDSpotState_Active);
            }
        }
        break;

    case FE::eSk8HUDSpotState_Active:           // UNPROVEN enumerator: an empty case group the binary keeps













        break;

    case FE::eSk8HUDSpotState_LeftArea:

        TheBackEndStateManager::Instance().SetHUDState(FE::eSk8HUDState_FreeSkate, -1);

        break;

    case FE::eSk8HUDSpotState_Failed:

        mCurrentTimer += dT;

        if (mCurrentTimer >= kbFEGMissionFailedTimeout)
        {
            SetState(FE::eSk8HUDSpotState_Active);
        }

        break;

    case FE::eSk8HUDSpotState_Success:
    case FE::eSk8HUDSpotState_Cash:

        mCurrentTimer += dT;

        if (mCurrentTimer >= kbFEGeneralSpotChallengeTimeout)
        {
            SetState(FE::eSk8HUDSpotState_Active);
        }
        break;
    }
}





/// Shows or hides the HUD's action overlay.
// 0x838C15A0
void BackEndState_SpotChallenge::EnableActionOverlay(bool bEnable)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int actionOverlay = fe.GetHudManager().GetActionOverlay();

    mbActionOverlayUp = bEnable;

    if (mbActionOverlayUp)
    {
        fe.SetScreenState(actionOverlay, kSpotChallengeActionOverlay_Show);
    }
    else
    {
        fe.SetScreenState(actionOverlay, kSpotChallengeActionOverlay_Hide);
    }
}
/// Hides the action overlay and the HUD and closes the magazine and spot owned overlays.
// 0x838C1620
void BackEndState_SpotChallenge::OnLeave()
{
    EnableActionOverlay(false);


    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int spotHUDOverlay = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_SpotChallenge);
    fe.SetScreenState(spotHUDOverlay, kSpotChallengeScreen_Hide);

    ClearMagazineOverlay();
    ClearSpotOwnedOverlay();
}

// 0x838C1688
bool BackEndState_SpotChallenge::ReceiveInput(int ScreenId, int keycode, int controller)
{

    switch (mSpotChallengeState)
    {
    case FE::eSk8HUDSpotState_NIS:              // UNPROVEN enumerator: an empty case group the binary keeps














        break;

    case FE::eSk8HUDSpotState_Active:


        if (mbActionOverlayUp)
        {
            if (keycode == FE::eAptInput_AptOption)
            {
                EnableActionOverlay(false);
                StateManagerBackEnd &be = TheBackEndStateManager::Instance();
                be.SetHUDState(FE::eSk8HUDState_MissionSpotChallenge, 0);
            }
        }

        break;

    case FE::eSk8HUDSpotState_Magazine:

        if (keycode == FE::eAptInput_AptNext)
        {
            cMsgHUDComplete msg;
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
        }
        break;
    }

















    return false;
}
/// \return  true when the multiplayer HUD is used (party play or a network game).
// 0x838C1768
bool BackEndState_SpotChallenge::UseMultiplayerHUD()
{
    BE::GameBackEnd *gameBE = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
    return gameBE->GetGameMode() == BE::CommonBackEnd::GM_PartyPlay || gameBE->GetIsNetworkGame();
}

} // namespace Sk8

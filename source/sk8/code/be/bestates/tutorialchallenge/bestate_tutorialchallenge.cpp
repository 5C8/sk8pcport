// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_TutorialChallenge: the HUD state of the tutorial challenges.

#include "bestate_tutorialchallenge.h"

#include "be/bestates/bestate_manager.h"
#include "be/missions/be_followmemission.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_tutorialmission.h"
#include "fe/fe.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/ihudcomponent.h"
#include "generated/eventsys/messages/cmsgenabledirectionindicator.h"
#include "generated/eventsys/messages/cmsghudcomplete.h"
#include "presentation/presentation.h"

namespace Sk8 {

// Screen states of the tutorial HUD (eChallengeHud_TutorialChallenge), and how long (ms) the end messages stay up.
// The names are reconstructions from the tutorial states that set them.
enum
{
    kTutorialHUD_Hide = 0,
    kTutorialHUD_Active = 1,
    kTutorialHUD_ShowController = 2,
    kTutorialHUD_HideController = 3,
    kTutorialHUD_UpdateController = 4,
    kTutorialHUD_UpdateObjectives = 5,
    kTutorialHUD_ShowObjectives = 6,
    kTutorialHUD_HideObjectives = 7,
    kTutorialHUD_FailedObjectives = 8,
    kTutorialHUD_LeftArea = 9,
    kTutorialHUD_ShowTimer = 11,
    kTutorialHUD_HideTimer = 12,
    kTutorialHUD_Congratulations = 13,
    kTutorialHUD_Failed = 14,
    kTutorialHUD_TutorialComplete = 15,
    kTutorialHUD_MarkObjectivesComplete = 16,
    kTutorialHUD_ShowDistanceMeter = 17,
    kTutorialHUD_HideDistanceMeter = 18,
    kTutorialHUD_MessageGatePassed = 19,

    kTutorialCompleteMessageTime = 2700,
    kTutorialFailedMessageTime = 750,
    kTutorialObjectivesCompleteMessageTime = 1000
};

#line 13
// 0x838BFF90
BackEndState_TutorialChallenge::BackEndState_TutorialChallenge()
{
    mTutorialChallengeState = FE::eSk8HUDTutorialState_Unknown;
    mCompleteMsgTimer = 0;
}
/// Hides the minimap and makes the tutorial the active mission type.
// 0x838BFFE8
void BackEndState_TutorialChallenge::OnEnter()
{
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHudManager().ShowMiniMap(false);   // 10/10 (HUD2): SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(false);

    OnScreenReady(-1);
    BE::MissionBackEndManager::SetActiveMissionType(Challenge::eChallengeTypes_Tutorial);
}
/// Hook for leaving a tutorial state: the switch over the current state has no cases left in this build.
// 0x838C0050
void BackEndState_TutorialChallenge::OnLeaveState(FE::eSk8HUDTutorialState state)
{
    switch (mTutorialChallengeState)
    {
    default:
        break;
    }




























}

// 0x838C0068
void BackEndState_TutorialChallenge::SetupTrickDisplay()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.GetHudManager().ShowTrickDisplay(true);
}

// 0x838C00A0
void BackEndState_TutorialChallenge::OnEnterState(FE::eSk8HUDTutorialState state)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
        return;

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int tutorialHUDOverlay = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_TutorialChallenge);

    switch (mTutorialChallengeState)
    {
    case FE::eSk8HUDTutorialState_Load:
        {
            fe.GetHudManager().OpenHUD(FE::HudManager::eChallengeHud_TutorialChallenge);
        }
        break;

    case FE::eSk8HUDTutorialState_Active:
        {
            SetupTrickDisplay();
            fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_Active);
        }
        break;

    case FE::eSk8HUDTutorialState_ShowController:
        {
            fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_ShowController);
        }
        break;

    case FE::eSk8HUDTutorialState_HideController:
        {
            fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_HideController);
        }
        break;

    case FE::eSk8HUDTutorialState_UpdateController:
        {
            fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_UpdateController);
        }
        break;

    case FE::eSk8HUDTutorialState_UpdateObjectives:
        {
            fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_UpdateObjectives);
        }
        break;

    case FE::eSk8HUDTutorialState_ShowObjectives:
        {

            fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_ShowObjectives);
        }
        break;

    case FE::eSk8HUDTutorialState_HideObjectives:
        {

            fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_HideObjectives);
        }
        break;

    // Leaving the area hides the controller and objectives and shows the left-area message.
    case FE::eSk8HUDTutorialState_LeftArea:
        {
            fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_HideController);
            fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_HideObjectives);
            fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_LeftArea);
        }
        break;

    // Nothing to show on entering the area.
    case FE::eSk8HUDTutorialState_EnterArea:


        break;

    case FE::eSk8HUDTutorialState_SignUpPoster:
        {

            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();

            be.PushState(FE::eSk8HUDState_SignUpPoster);


            mTutorialChallengeState = FE::eSk8HUDTutorialState_Unknown;
        }
        break;

    case FE::eSk8HUDTutorialState_Congratulations:
        {
            BE::MissionBackEndManager::GetTutorialMission()->SetWinState(true);

            unsigned __int64 key = BE::MissionBackEndManager::GetActiveMissionKey();

            ChallengeRuntime::cActivity *pActivity = TheSimulation::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);

            // The last tutorial ends the tutorials.
            if (rw::core::stdc::StringCompare(pActivity->Name(), "fp_u2_tutorial05") == 0)
            {

                fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_TutorialComplete);
            }
            else
            {

                fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_Congratulations);
            }
        }

        break;

    case FE::eSk8HUDTutorialState_TutorialComplete:
        {
            BE::MissionBackEndManager::GetTutorialMission()->SetWinState(true);

            fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_TutorialComplete);
        }
        break;

    case FE::eSk8HUDTutorialState_ShowRetryDialog:
        {
            BE::MissionBackEndManager::GetTutorialMission()->SetWinState(false);
            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            be.PushState(FE::eSk8HUDState_EndChallengeOptions);
        }
        break;

    case FE::eSk8HUDTutorialState_FailedObjectives:
        {

            fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_FailedObjectives);
        }
        break;

    case FE::eSk8HUDTutorialState_Failed:
        {
            BE::MissionBackEndManager::GetTutorialMission()->SetWinState(false);

            fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_Failed);
        }
        break;

    case FE::eSk8HUDTutorialState_ShowTimer:
        {
            fe.GetHudManager().ShowTrickDisplay(true);
            fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_ShowTimer);
        }
        break;

    case FE::eSk8HUDTutorialState_HideTimer:
        {
            fe.GetHudManager().ShowTrickDisplay(false);
            fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_HideTimer);
        }
        break;

    case FE::eSk8HUDTutorialState_CompleteOverlay:
        {
            mCompleteMsgTimer = 0;
            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            be.PushState(FE::eSk8HUDState_TutorialComplete);
        }
        break;

    case FE::eSk8HUDTutorialState_MarkObjectivesComplete:
        {

            fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_MarkObjectivesComplete);
            mCompleteMsgTimer = 0;

            break;
        }


        break;

    case FE::eSk8HUDTutorialState_ShowDistanceMeter:
        {
            unsigned __int64 key = BE::MissionBackEndManager::GetActiveMissionKey();

            ChallengeRuntime::cActivity *pActivity = TheSimulation::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);
            XCORE_ASSERT(pActivity);
            BE::MissionBackEndManager::GetFollowMeMission()->SetMaxDistance(pActivity->FollowTheLeaderFailureDistance());

            fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_ShowDistanceMeter);
        }
        break;

    case FE::eSk8HUDTutorialState_HideDistanceMeter:
        {
            fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_HideDistanceMeter);
        }
        break;

    case FE::eSk8HUDTutorialState_ShowIndicator:
        {
            SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHudManager().ShowMiniMap(true);   // 10/10 (HUD2): SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);
            cMsgEnableDirectionIndicator msg(1, 1);
            Presentation::Get()->GetBroadcaster().SendMsg(msg);
        }
        break;

    case FE::eSk8HUDTutorialState_HideIndicator:
        {

            cMsgEnableDirectionIndicator msg(0, 0);
            Presentation::Get()->GetBroadcaster().SendMsg(msg);
        }
        break;

    case FE::eSk8HUDTutorialState_MessageGatePassed:
        {
            fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_MessageGatePassed);
        }
        break;
    }
}



/// Leaves the current tutorial state, enters state and restarts the state timer.
// 0x838C05E0
void BackEndState_TutorialChallenge::SetState(int state)
{
    OnLeaveState(mTutorialChallengeState);

    mTutorialChallengeState = (FE::eSk8HUDTutorialState)state;
    mCurrentTimer = 0;

    OnEnterState(mTutorialChallengeState);
}

// 0x838C0640
void BackEndState_TutorialChallenge::OnUpdate(unsigned int dT)
{
    // Only the end message states are timed (empty case groups: which states they name is a reconstruction).
    switch (mTutorialChallengeState)
    {
    case FE::eSk8HUDTutorialState_FailedObjectives:
    case FE::eSk8HUDTutorialState_ShowTimer:
    case FE::eSk8HUDTutorialState_HideTimer:



















        break;

    case FE::eSk8HUDTutorialState_Failed:
        mCompleteMsgTimer += dT;


        if (mCompleteMsgTimer >= kTutorialFailedMessageTime)
        {
            mCompleteMsgTimer = 0;
            cMsgHUDComplete msgComplete;
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msgComplete);
            mTutorialChallengeState = FE::eSk8HUDTutorialState_Unknown;
        }




        break;
    case FE::eSk8HUDTutorialState_CompleteOverlay:
        break;
    case FE::eSk8HUDTutorialState_Congratulations:
    case FE::eSk8HUDTutorialState_TutorialComplete:
        mCompleteMsgTimer += dT;
        if (mCompleteMsgTimer >= kTutorialCompleteMessageTime)
        {
            mCompleteMsgTimer = 0;
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().SetHUDState(FE::eSk8HUDState_MissionTutorialChallenge, FE::eSk8HUDTutorialState_CompleteOverlay);
        }

        break;

    case FE::eSk8HUDTutorialState_MarkObjectivesComplete:

        mCompleteMsgTimer += dT;


        if (mCompleteMsgTimer >= kTutorialObjectivesCompleteMessageTime)
        {
            mCompleteMsgTimer = 0;
            cMsgHUDComplete msgComplete;
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msgComplete);
            mTutorialChallengeState = FE::eSk8HUDTutorialState_Unknown;
        }

        break;
    }
}


// 0x838C07F8
void BackEndState_TutorialChallenge::EnableActionOverlay(bool bEnable)
{


















}
/// Hides the tutorial HUD and gives back the trick display, the minimap and the direction indicator.
// 0x838C0808
void BackEndState_TutorialChallenge::OnLeave()
{
    OnLeaveState(mTutorialChallengeState);

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int tutorialHUDOverlay = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_TutorialChallenge);
    fe.SetScreenState(tutorialHUDOverlay, kTutorialHUD_Hide);



    fe.GetHudManager().ShowTrickDisplay(true);
    fe.GetHudManager().ShowMiniMap(true);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);

    cMsgEnableDirectionIndicator msg(0, 0);
    Presentation::Get()->GetBroadcaster().SendMsg(msg);
}

// 0x838C08D8
bool BackEndState_TutorialChallenge::ReceiveInput(int ScreenId, int keycode, int controller)
{
    return false;
}

} // namespace Sk8

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_FollowMeChallenge: back-end HUD state of the follow me challenge.

#include "bestate_followmechallenge.h"

#include "be/bestates/bestate_manager.h"
#include "be/missions/be_basemission.h"
#include "be/missions/be_missionmanager.h"
#include "fe/fe.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/components/objectivehud.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/components/timerhud.h"
#include "generated/eventsys/messages/cmsgenabledirectionindicator.h"
#include "presentation/presentation.h"

/// Screen states of the follow me challenge HUD movie (FrontEndManager::SetScreenState).
enum
{
    kFollowMeScreen_Hide = 0,           ///< Hidden.
    kFollowMeScreen_Show = 1,           ///< Shown (action overlay, challenge in progress).
    kFollowMeScreen_Success = 2,        ///< Success message.
    kFollowMeScreen_Failed = 3,         ///< Failed message.
    kFollowMeScreen_Countdown = 4       ///< Countdown before the challenge.
};

/// Screen states of the follow me summary overlay (SummaryOverlayLoaded).
enum
{
    kFollowMeSummary_Success = 0,
    kFollowMeSummary_Failed = 1
};

/// cMsgEnableDirectionIndicator modes the follow me challenge sends (0 unregisters, as the chase manager's).
enum
{
    kFollowMeIndicator_Off = 0,         ///< Direction indicator off.
    kFollowMeIndicator_Follow = 1       ///< Direction indicator on (the challenge passes id 1).
};

namespace Sk8 {

bool BackEndState_FollowMeChallenge::mbChallengeSuccessful;

// 0x838C30E0
BackEndState_FollowMeChallenge::BackEndState_FollowMeChallenge()
    : mFollowMeChallengeState(FE::eSk8HUDFollowMeState_Unknown)
{
    mbChallengeSuccessful = false;
    mbPlayingNISI = false;
    mFollowMeSummaryOverlayId = -1;
}

/**
  \brief Nothing to update (the binary keeps an empty switch over the HUD state).
*/
// 0x838C3150
void BackEndState_FollowMeChallenge::OnUpdate(unsigned int dT)
{
    switch (mFollowMeChallengeState)
    {
        default:
            break;
    }
}

/**
  \brief Sets the follow me mission type and shows the mini map.
*/
// 0x838C3168
void BackEndState_FollowMeChallenge::OnEnter()
{
    OnScreenReady(-1);
    BE::MissionBackEndManager::SetActiveMissionType(Challenge::eChallengeTypes_Follow);

    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHudManager().ShowMiniMap(true);   // 10/10 (HUD2): SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);
}

/**
  \brief Hides and unloads the timer and objective HUDs, leaves the HUD state, turns the direction indicator
         off and hides the follow me HUD.
*/
// 0x838C31D0
void BackEndState_FollowMeChallenge::OnLeave()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_Timer).Show(false);
    // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_Objective).Show(false);

    // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): fe.GetHUDManager2().Unload(HUD::eHUDComponent_Timer);
    // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): fe.GetHUDManager2().Unload(HUD::eHUDComponent_Objective);

    OnLeaveState(mFollowMeChallengeState);

    cMsgEnableDirectionIndicator msg(kFollowMeIndicator_Off, 0);
    Presentation::Get()->GetBroadcaster().SendMsg(msg);

    int followMeHUDOverlayId = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHudManager().GetHUD(FE::HudManager::eChallengeHud_FollowMeChallenge);
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(followMeHUDOverlayId, kFollowMeScreen_Hide);
}

/**
  \brief Consumes all input (the binary keeps an empty switch over the HUD state).
  \return True.
*/
// 0x838C32E8
bool BackEndState_FollowMeChallenge::ReceiveInput(int ScreenId, int keycode, int controller)
{
    switch (mFollowMeChallengeState)
    {
        default:
            break;
    }

    return true;
}

/**
  \brief End of challenge menu (outro): after a success the first item ends the challenge and the second
         retries it; after a failure the first item retries.
  \param index  The chosen item.
*/
// 0x838C3310
void BackEndState_FollowMeChallenge::OnMenuSelect(int menuId, int index, const char *pItemText)
{
    if (mFollowMeChallengeState == FE::eSk8HUDFollowMeState_Outro)
    {
        if (mbChallengeSuccessful)
        {
            switch (index)
            {
                case 0:
                    SetState(FE::eSk8HUDFollowMeState_Unknown);
                    break;

                case 1:
                    SetState(FE::eSk8HUDFollowMeState_InProgress);
                    break;
            }
        }
        else
        {
            switch (index)
            {
                case 0:
                    SetState(FE::eSk8HUDFollowMeState_InProgress);
                    break;

                case 1:
                    SetState(FE::eSk8HUDFollowMeState_Unknown);
                    break;
            }
        }
    }
}

/**
  \brief Leaves the current HUD state and enters the given one (an FE::eSk8HUDFollowMeState).
*/
// 0x838C3438
void BackEndState_FollowMeChallenge::SetState(int state)
{
    OnLeaveState(mFollowMeChallengeState);

    mCurrentTimer = 0;
    mFollowMeChallengeState = (FE::eSk8HUDFollowMeState)state;

    OnEnterState(mFollowMeChallengeState);
}

/**
  \brief Nothing to undo (the binary keeps an empty switch over the state).
*/
// 0x838C3498
void BackEndState_FollowMeChallenge::OnLeaveState(FE::eSk8HUDFollowMeState state)
{
    switch (state)
    {
        default:
            break;
    }
}

/**
  \brief Enters a HUD state of the follow me challenge (nothing while no mission is active).
*/
// 0x838C34B0
void BackEndState_FollowMeChallenge::OnEnterState(FE::eSk8HUDFollowMeState state)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
        return;

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    int followMeHUDOverlayId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_FollowMeChallenge);

    switch (state)
    {
        case FE::eSk8HUDFollowMeState_Load:
        {
            fe.GetHudManager().OpenHUD(FE::HudManager::eChallengeHud_FollowMeChallenge);
            // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): fe.GetHUDManager2().Load(HUD::eHUDComponent_Timer);
            // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): fe.GetHUDManager2().Load(HUD::eHUDComponent_Objective);

            // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): HUD::TimerHUD &timer = static_cast<HUD::TimerHUD &>(fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_Timer));
            // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): timer.SetTimerMode(HUD::eTimerMode_Distance);
        }
        break;

        case FE::eSk8HUDFollowMeState_ActionOverlay:
            fe.SetScreenState(followMeHUDOverlayId, kFollowMeScreen_Show);
            break;

        case FE::eSk8HUDFollowMeState_Intro:
            fe.SetScreenState(followMeHUDOverlayId, kFollowMeScreen_Hide);
            // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_Objective).Show(false);
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_SignUpPoster);
            break;

        case FE::eSk8HUDFollowMeState_InProgress:
            fe.SetScreenState(followMeHUDOverlayId, kFollowMeScreen_Show);
            // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_Timer).Show(true);
            // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_Objective).Refresh();
            mbChallengeSuccessful = false;
            break;

        case FE::eSk8HUDFollowMeState_Success:
        {
            // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_Timer).Show(false);
            // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_Objective).Refresh();

            BE::MissionBackEndManager::GetActiveMission()->SetWinState(true);

            fe.SetScreenState(followMeHUDOverlayId, kFollowMeScreen_Success);
            mbChallengeSuccessful = true;

            cMsgEnableDirectionIndicator msg(kFollowMeIndicator_Off, 0);
            Presentation::Get()->GetBroadcaster().SendMsg(msg);
        }
        break;

        case FE::eSk8HUDFollowMeState_Countdown:
        {
            BE::MissionBackEndManager::GetActiveMission()->GrabDataFromDatabase();
            fe.SetScreenState(followMeHUDOverlayId, kFollowMeScreen_Countdown);   // f 0x82343C78: before the mini map (10/10: after the message)
            // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_Objective).Clear();
            // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_Objective).Show(true);
            // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_Objective).Refresh();
            // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_Timer).Show(false);
            fe.GetHudManager().ShowMiniMap(true);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);

            cMsgEnableDirectionIndicator msg(kFollowMeIndicator_Follow, 1);
            Presentation::Get()->GetBroadcaster().SendMsg(msg);

            // 10/10 position: fe.SetScreenState(followMeHUDOverlayId, kFollowMeScreen_Countdown);
        }
        break;

        case FE::eSk8HUDFollowMeState_Failed:
        {
            // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHUDManager2().GetHUD(HUD::eHUDComponent_Timer).Show(false);
            BE::MissionBackEndManager::GetActiveMission()->SetWinState(false);

            // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): HUD::ObjectiveHUD &objectiveHUD = static_cast<HUD::ObjectiveHUD &>(fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_Objective));
            // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): objectiveHUD.SetFailed(true);
            // 10/10 only (HUD2 timer / objective, absent from sk8_na_zd 10/11): objectiveHUD.Refresh();

            fe.SetScreenState(followMeHUDOverlayId, kFollowMeScreen_Failed);
            cMsgEnableDirectionIndicator msg(kFollowMeIndicator_Off, 0);
            Presentation::Get()->GetBroadcaster().SendMsg(msg);
        }
        break;

        case FE::eSk8HUDFollowMeState_Outro:
        {
            fe.SetScreenState(followMeHUDOverlayId, kFollowMeScreen_Hide);

            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            be.PushState(FE::eSk8HUDState_EndChallengeOptions);
        }
        break;
    }
}

/**
  \brief Destroys the summary overlay, if one is open.
*/
// 0x838C39A0
void BackEndState_FollowMeChallenge::ClearSummaryOverlay()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    if (mFollowMeSummaryOverlayId != -1)
    {
        fe.DestroyScreen(mFollowMeSummaryOverlayId);
        mFollowMeSummaryOverlayId = -1;
    }
}

/**
  \brief Loaded callback of the summary overlay: shows success or failure.
  \param screenId  The overlay's screen, -1 when it failed to load.
*/
// 0x838C39F8
void BackEndState_FollowMeChallenge::SummaryOverlayLoaded(int screenId, void *pObject)
{
    if (screenId != -1)
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

        if (mbChallengeSuccessful)
        {
            fe.SetScreenState(screenId, kFollowMeSummary_Success);
        }
        else
        {
            fe.SetScreenState(screenId, kFollowMeSummary_Failed);
        }
    }
}

} // namespace Sk8

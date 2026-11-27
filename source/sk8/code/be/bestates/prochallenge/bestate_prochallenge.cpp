// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_ProChallenge: back end state of the pro challenge HUD.

#include "bestate_prochallenge.h"

#include "be/bestates/bestate_manager.h"
#include "be/missions/be_basemission.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/ihudcomponent.h"
#include "generated/eventsys/messages/cmsghudoverlay.h"

/// Screen states of the pro challenge HUD movie (FrontEndManager::SetScreenState); names reconstructed from the HUD
/// states that set them.
enum
{
    kProScreen_Hide = 0,                ///< Nothing shown.
    kProScreen_Active = 1,              ///< Challenge running.
    kProScreen_Success = 2,             ///< Challenge won.
    kProScreen_Failed = 3,              ///< Challenge lost.
    kProScreen_LeftArea = 4,            ///< The skater left the challenge area.
    kProScreen_UpdateObjectives = 5     ///< Objective list refreshed.
};

// kbFEGMissionFailedTimeout is defined in bestate_manager.cpp's anonymous namespace; the be_lib unity build (one TU)
// put that definition in front of this file. This redeclaration names the same variable there and lets the file
// compile on its own.
namespace {
extern cVarIntRef kbFEGMissionFailedTimeout;
}

namespace Sk8 {

// 0x838C50C8
BackEndState_ProChallenge::BackEndState_ProChallenge()
{
    mProChallengeState = FE::eSk8HUDProState_Unknown;
}

// 0x838C5110
/**
  \brief Makes pro the active mission type and refreshes the mini map.
*/
void BackEndState_ProChallenge::OnEnter()
{
    OnScreenReady(-1);
    BE::MissionBackEndManager::SetActiveMissionType(Challenge::eChallengeTypes_Pro);

    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance()
        .GetHudManager().RefreshMiniMap();   // 10/10 (HUD2): .GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Refresh();
}

// 0x838C5170
/**
  \brief Hides the pro HUD when the state being left is LeftArea.
  \param state  The state being left (unused: the switch reads mProChallengeState).
*/
void BackEndState_ProChallenge::OnLeaveState(FE::eSk8HUDProState state)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    switch (mProChallengeState)
    {
    case FE::eSk8HUDProState_Active:    // UNPROVEN enumerator: an empty case group the binary keeps
        break;

    case FE::eSk8HUDProState_LeftArea:
        {
            int proHUDOverlay = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_ProChallenge);
            fe.SetScreenState(proHUDOverlay, kProScreen_Hide);
        }
        break;
    }
}

// 0x838C51E0
/**
  \brief Enters a pro HUD state: opens the HUD, sets its screen state, records the result in the active mission or
         pushes the sign up poster, end challenge options or challenge info state. Nothing happens while no mission
         is active.
  \param state  The state being entered.
*/
void BackEndState_ProChallenge::OnEnterState(FE::eSk8HUDProState state)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
        return;

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int proHUDOverlay = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_ProChallenge);

    mProChallengeState = state;

    switch (state)
    {
    case FE::eSk8HUDProState_Load:
        fe.GetHudManager().OpenHUD(FE::HudManager::eChallengeHud_ProChallenge);
        break;

    case FE::eSk8HUDProState_SignUpPoster:
        {
            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            be.PushState(FE::eSk8HUDState_SignUpPoster);

            // No pro HUD state until the poster's choice comes back.
            mProChallengeState = FE::eSk8HUDProState_Unknown;
        }
        break;

    case FE::eSk8HUDProState_Active:
        BE::MissionBackEndManager::GetActiveMission()->GrabDataFromDatabase();
        fe.SetScreenState(proHUDOverlay, kProScreen_Active);
        break;

    case FE::eSk8HUDProState_Success:
        BE::MissionBackEndManager::GetActiveMission()->SetWinState(true);
        fe.SetScreenState(proHUDOverlay, kProScreen_Success);
        break;

    case FE::eSk8HUDProState_Failed:
        BE::MissionBackEndManager::GetActiveMission()->SetWinState(false);
        fe.SetScreenState(proHUDOverlay, kProScreen_Failed);
        break;

    case FE::eSk8HUDProState_Hide:
        fe.SetScreenState(proHUDOverlay, kProScreen_Hide);
        break;

    case FE::eSk8HUDProState_LeftArea:
        fe.SetScreenState(proHUDOverlay, kProScreen_LeftArea);
        mProChallengeState = FE::eSk8HUDProState_Unknown;
        break;

    case FE::eSk8HUDProState_Options:
        {
            // The challenge carries on behind the end challenge options screen.
            mProChallengeState = FE::eSk8HUDProState_Active;

            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            be.PushState(FE::eSk8HUDState_EndChallengeOptions);
        }
        break;

    case FE::eSk8HUDProState_ChallengeInfo:
        {
            fe.SetScreenState(proHUDOverlay, kProScreen_Hide);

            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            be.PushState(FE::eSk8HUDState_ChallengeInfo);

            // Tell the challenge system the HUD overlay is up.
            cMsgHUDOverlay msg;
            SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get()
                .GetChallengeSys().GetBroadcaster().SendMsg(msg);
        }
        break;

    case FE::eSk8HUDProState_UpdateObjectives:
        fe.SetScreenState(proHUDOverlay, kProScreen_UpdateObjectives);
        break;
    }
}

// 0x838C5438
void BackEndState_ProChallenge::SetState(int state)
{
    OnLeaveState(mProChallengeState);

    mProChallengeState = (FE::eSk8HUDProState)state;
    mCurrentTimer = 0;

    OnEnterState(mProChallengeState);
}

// 0x838C5498
/**
  \brief Hides the HUD once the Failed state has lasted kbFEGMissionFailedTimeout.
  \param dT  Time since the last update.
*/
void BackEndState_ProChallenge::OnUpdate(unsigned int dT)
{
    switch (mProChallengeState)
    {
    case FE::eSk8HUDProState_Failed:
        mCurrentTimer += dT;

        if (mCurrentTimer >= kbFEGMissionFailedTimeout)
        {
            SetState(FE::eSk8HUDProState_Hide);
        }
        break;
    }
}

// 0x838C5530
void BackEndState_ProChallenge::OnLeave()
{
    OnLeaveState(mProChallengeState);

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int proHUDOverlay = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_ProChallenge);
    fe.SetScreenState(proHUDOverlay, kProScreen_Hide);
}

// 0x838C5590
bool BackEndState_ProChallenge::ReceiveInput(int ScreenId, int keycode, int controller)
{
    return false;
}

} // namespace Sk8

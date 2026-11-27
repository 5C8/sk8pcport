// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_DemoChallenge: the demo challenge HUD state.

#include "bestate_demochallenge.h"

#include "be/bestates/bestate_manager.h"
#include "be/missions/be_missionmanager.h"
#include "fe/fe.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/ihudcomponent.h"

enum
{
    // Front end screen states of the HUD's action overlay.
    kDemoActionOverlay_Clear = 0,   ///< Nothing shown.
    kDemoActionOverlay_Demo = 7     ///< The demo challenge's prompt.
};

namespace Sk8 {

#line 7
// 0x838C4538
BackEndState_DemoChallenge::BackEndState_DemoChallenge()
{
    mbEnableActionOverlay = false;
    mDemoState = FE::eSk8HUDDemoState_Unknown;
}

// 0x838C4590
void BackEndState_DemoChallenge::OnEnter()
{

    OnScreenReady(-1);
    BE::MissionBackEndManager::SetActiveMissionType(Challenge::eChallengeTypes_Demo);

    if (mDemoState != FE::eSk8HUDDemoState_Unknown)
    {
        SetState(mDemoState);
    }

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.GetHudManager().ShowMiniMap(false);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(false);
}

// 0x838C4630
void BackEndState_DemoChallenge::OnLeave()
{

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_DemoChallenge);
    fe.SetScreenState(hudId, FE::eSk8HUDDemoState_Hide);

    if (mbEnableActionOverlay)
    {
        EnableActionOverlay(false);
    }

    fe.GetHudManager().ShowMiniMap(true);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);
}

// 0x838C46C8
void BackEndState_DemoChallenge::SetState(int state)
{
    mDemoState = (FE::eSk8HUDDemoState)state;
    // The demo HUD screen takes the FE::eSk8HUDDemoState values as its screen states.
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();

    int hudId = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_DemoChallenge);

    switch (mDemoState)
    {
    case FE::eSk8HUDDemoState_Load:

        fe.GetHudManager().OpenHUD(FE::HudManager::eChallengeHud_DemoChallenge);

        break;

    case FE::eSk8HUDDemoState_Introduce:

        EnableActionOverlay(true);
        fe.SetScreenState(hudId, state);
        break;

    case FE::eSk8HUDDemoState_Active:
    case FE::eSk8HUDDemoState_Hide:
    case FE::eSk8HUDDemoState_Success:
    case FE::eSk8HUDDemoState_Failed:
    case FE::eSk8HUDDemoState_Countdown:
    case FE::eSk8HUDDemoState_LeftArea:
    case FE::eSk8HUDDemoState_DisplayTimeLeft:
        fe.SetScreenState(hudId, state);
        EnableActionOverlay(false);
        break;
    case FE::eSk8HUDDemoState_Poster:
        fe.SetScreenState(hudId, FE::eSk8HUDDemoState_Hide);
        EnableActionOverlay(false);
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_SignUpPoster);
        // No demo HUD state until the poster's choice comes back.

        mDemoState = FE::eSk8HUDDemoState_Unknown;
        break;
    case FE::eSk8HUDDemoState_Leaderboard:
        fe.SetScreenState(hudId, FE::eSk8HUDDemoState_Hide);


        be.PushHUDState(FE::eSk8HUDState_LeaderBoard);


        mDemoState = FE::eSk8HUDDemoState_Unknown;
        break;

    default:
        break;
    }
}

// 0x838C4838
void BackEndState_DemoChallenge::OnUpdate(unsigned int dT)
{
}













// 0x838C4848
/**
  \brief Shows or hides the demo challenge's prompt on the HUD's action overlay.
  \param bEnable  true to show it.
*/
void BackEndState_DemoChallenge::EnableActionOverlay(bool bEnable)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int actionOverlay = fe.GetHudManager().GetActionOverlay();

    mbEnableActionOverlay = bEnable;

    if (mbEnableActionOverlay)
    {
        fe.SetScreenState(actionOverlay, kDemoActionOverlay_Demo);
    }
    else
    {
        fe.SetScreenState(actionOverlay, kDemoActionOverlay_Clear);
    }
}

} // namespace Sk8

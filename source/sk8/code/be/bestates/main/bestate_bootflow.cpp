// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_BootFlow: the boot flow's legal and press start screens, with the attract movie timeout.

#include "bestate_bootflow.h"

#include "be/bestates/bestate_manager.h"
#include "fe/apt/aptintegration.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "net/xbox2/netutil.h"

/// Screen states of the press start movie (FrontEndManager::SetScreenState; names reconstructed from use).
enum
{
    kBootFlowScreen_PressStart = 0,     ///< Show the press start prompt.
    kBootFlowScreen_StartPressed = 1,   ///< Start was pressed (or a game invite skips the screen).
    kBootFlowScreen_ClearInfoText = 2   ///< Hide the info text.
};

/// Time without input on the press start screen before the attract movie plays (dT units, ms).
enum { kBootFlowDemoTimeout = 20000 };

namespace {

cVarIntRef kLegalTimeOut("FE", "kLegalTimeOut", "PressStart Legal Timeout", 0, 0, 10000, NULL);

}

namespace Sk8 {

/**
  \brief Switches to a boot step and opens its screen.
  \param state  The step, a BackEndState_BootFlow::eBootStates.
*/
// 0x838B2B40
void BackEndState_BootFlow::SetState(int state)
{
    mPressStartDone = false;
    mState = (eBootStates)state;

    switch (mState)
    {
        case eBootStates_Legal:
            OpenScreen(FE::eSk8FEScreenState_Loading_Legal, NULL);
            break;

        case eBootStates_PressStart:
            FE::GlobalFEPlaySound(FE::FE_SOUND_PRESS_START_INTRO);
            OpenScreen(FE::eSk8FEScreenState_Loading_PressStart, NULL);
            break;
    }
}

/// Opens the current step's screen and restarts the attract movie timeout.
// 0x838B2BF8
void BackEndState_BootFlow::OnEnter()
{
    mDemoTimeout = 0;

    switch (mState)
    {
        case eBootStates_Legal:
            OpenScreen(FE::eSk8FEScreenState_Loading_Legal, NULL);
            break;

        case eBootStates_PressStart:
            FE::GlobalFEPlaySound(FE::FE_SOUND_PRESS_START_INTRO);
            OpenScreen(FE::eSk8FEScreenState_Loading_PressStart, NULL);
            break;
    }
}

// 0x838B2CA0
void BackEndState_BootFlow::OnLeave()
{
    switch (mState)
    {
        case eBootStates_PressStart:
            FE::GlobalFEPlaySound(FE::FE_SOUND_PRESS_START_OUTRO);
            break;
    }

    CloseScreen(false);
}

/// The first press start screen starts the legal timer before showing the prompt; later ones show it at once.
// 0x838B2D00
void BackEndState_BootFlow::OnIntroDone()
{
    mDemoTimeout = 0;
    if (mFirstPressStartScreen)
    {
        mFirstPressStartScreen = false;
        mLegalTimer = 1;
    }
    else
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.SetScreenState(mScreenId, kBootFlowScreen_PressStart);
    }
}

/**
  \brief Runs the legal timer (then shows the press start prompt), plays the attract movie after
         kBootFlowDemoTimeout without input (unless the downloadable demo is enabled) and skips the
         screen when a game invite is pending.
  \param dT  Elapsed time.
*/
// 0x838B2D78
void BackEndState_BootFlow::OnUpdate(unsigned int dT)
{
    if (mLegalTimer > 0)
    {
        mLegalTimer += dT;
        if (mLegalTimer > kLegalTimeOut)
        {
            mLegalTimer = 0;
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            fe.SetScreenState(mScreenId, kBootFlowScreen_PressStart);
            mOkToPressStart = true;
        }
    }

    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();

    if (!kbEnableDownloadableDEMO)
    {
        mDemoTimeout += dT;
        if (!mPressStartDone && mDemoTimeout > kBootFlowDemoTimeout)
        {
            mDemoTimeout = 0;
            if (!be.IsPopupActive())
            {
                sBEStateInfo beInfo;
                beInfo.mSubState = FE::eMovie_Attract_Video;
                be.PushState(FE::eSk8HUDState_MoviePlayer, beInfo);
            }
        }
    }

    if (!mPressStartDone)
    {
        if (Net::IsPendingGameInviteCachedByBE())
        {
            mPressStartDone = true;
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            fe.SetScreenState(mScreenId, kBootFlowScreen_StartPressed);
        }
    }
}

/// On the press start screen: any input restarts the attract timeout; start (once the legal timer is
/// over) locks the controller port to the pad that pressed it.
// 0x838B2F10
bool BackEndState_BootFlow::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (mState == eBootStates_PressStart)
    {
        mDemoTimeout = 0;

        if (mOkToPressStart && keycode == FE::eAptInput_AptStart && !mPressStartDone)
        {
            FE::GlobalFEPlaySound(FE::FE_SOUND_PRESS_START_PRESSED);
            SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetControllerManager().LockControllerPort();
            mPressStartDone = true;

            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            fe.SetScreenState(mScreenId, kBootFlowScreen_StartPressed);
        }
    }

    return false;
}

/// Hides the press start screen's info text and tells the movie whether the downloadable demo is on.
// 0x838B2FD0
void BackEndState_BootFlow::ClearInfoText()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.SetScreenState(mScreenId, kBootFlowScreen_ClearInfoText);

    if (kbEnableDownloadableDEMO)
    {
        FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
        aptInt.CallFunction(FE::eASCall_UpdateDEMOMode, true, NULL, NULL, 1, "true");
    }
}

} // namespace Sk8

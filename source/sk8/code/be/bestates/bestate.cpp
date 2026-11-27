// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::BackEndState: base back-end state; opens, updates and closes its front-end screen.
#include "bestate.h"
#include "bestate_manager.h"
#include "fe/fe.h"

namespace Sk8 {

using namespace FE;


// 0x8389E130
BackEndState::BackEndState()
{
    mCurrentTimer = 0;
    mScreenId = -1;
    mpBEStateInfo = NULL;
    mScreenState = eScreenState_None;
    mbScreenDestroy = false;
    mbAllowInput = false;
    mScreenType = eSk8FEScreenState_Unknown;

}

// 0x8389E1C8
void BackEndState::OnScreenLoadedCallBack(int screenId, void *pObject)
{
    BackEndState *pBEState = (BackEndState *)pObject;
    pBEState->OnScreenLoaded(screenId);
}

// 0x8389E200
void BackEndState::OnScreenIntroCallBack(int screenId, void *pObject)
{
    BackEndState *pBEState = (BackEndState *)pObject;
    pBEState->OnScreenReady(screenId);
}

// 0x8389E238
void BackEndState::OnScreenOutroCallBack(int screenId, void *pObject)
{
    BackEndState *pBEState = (BackEndState *)pObject;
    pBEState->OnScreenOutroDone(screenId);
}

// 0x8389E270
void BackEndState::OnScreenLoaded(int screenId)
{
    mScreenId = screenId;
    OnLoaded();
}

// 0x8389E2B8
void BackEndState::OnScreenReady(int screenId)
{
    mbAllowInput = true;

    if (IsTransitionScreen())
    {
        FrontEndManager &fe = SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> >::Instance();
        fe.UpdateMultiTransitionIntroDone(mScreenType);
    }

    mScreenState = eScreenState_Ready;
    xcore::ConsolePrintFunction("BackEndState::OnScreenReady mScreenState is eScreenState_Ready\n");
    OnIntroDone();
}

// 0x8389E348
bool BackEndState::IsTransitionScreen()
{
    eSk8HUDState hudstate = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(this);

    XCORE_ASSERT(hudstate!= eSk8HUDState_Unknown);

    if (gFEStateInfo[hudstate].mbTransition == true)
        return true;

    return false;
}

// 0x8389E3D8
void BackEndState::OnScreenOutroDone(int screenId)
{
    FrontEndManager &fe = SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> >::Instance();

    if (IsTransitionScreen())
    {
        fe.UpdateMultiTransitionOutroDone(mScreenType);
    }

    if (mScreenState == eScreenState_Closing)
    {
        mScreenState = eScreenState_None;
        xcore::ConsolePrintFunction("BackEndState::OnScreenOutroDone mScreenState is eScreenState_None\n");
    }

    OnOutroDone();
}

// 0x8389E468
void BackEndState::OpenScreen(eSk8FEScreenState screen, const char *pScreenType)
{
    mScreenCallBack.SetCallBackObject(this);
    mScreenCallBack.SetLoadedCallBack(BackEndState::OnScreenLoadedCallBack);
    mScreenCallBack.SetIntroCallBack(BackEndState::OnScreenIntroCallBack);
    mScreenCallBack.SetOutroCallBack(BackEndState::OnScreenOutroCallBack);

    mScreenType = screen;
    mScreenLayer = pScreenType;

    eSk8HUDState hudstate = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(this);

    XCORE_ASSERT(hudstate!= eSk8HUDState_Unknown);

    if (mScreenLayer == NULL)
    {
        if (gFEStateInfo[hudstate].mbHUDStack == true)
        {
            mScreenLayer = HUD_SCREEN_LAYER;
        }
    }

    mScreenState = eScreenState_RequestLoad;
    xcore::ConsolePrintFunction("BackEndState::OpenScreen mScreenState is eScreenState_RequestLoad\n");
}

// 0x8389E598
void BackEndState::UpdateScreen()
{
    if (mScreenState == eScreenState_RequestLoad)
    {
        FrontEndManager &fe = SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> >::Instance();

        fe.OpenScreen(mScreenType, &mScreenCallBack, mScreenLayer);
        mScreenState = eScreenState_Loading;
        xcore::ConsolePrintFunction("BackEndState::UpdateScreen mScreenState is eScreenState_Loading\n");
    }
}

// 0x8389E608
void BackEndState::RemoveScreen()
{
    if (mScreenId > -1)
    {
        FrontEndManager &fe = SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> >::Instance();

        if (mbScreenDestroy)
        {
            fe.DestroyScreen(mScreenId);
        }
        else
        {
            fe.CloseScreen(mScreenId);
        }
    }
}

// 0x8389E678
void BackEndState::UpdateScreenTransition(eSk8HUDState targetstate)
{
    if (IsTransitionScreen()) // The condition below tests Idle twice, as the binary does.
    {
        if (targetstate == eSk8HUDState_Idle || (targetstate != eSk8HUDState_Idle && (targetstate == eSk8HUDState_Max || !gFEStateInfo[targetstate].mbTransition)))
        {
            RemoveScreen();
        }
    }
}

// 0x8389E700
void BackEndState::CloseScreen(bool bForceDestroy)
{
    mScreenState = eScreenState_Closing;
    xcore::ConsolePrintFunction("BackEndState::CloseScreen mScreenState is eScreenState_Closing\n");
    mbScreenDestroy = bForceDestroy;
}

// 0x8389E748
bool BackEndState::IsScreenReady()
{
    return mScreenState == eScreenState_Ready;
}

// 0x8389E768
eScreenState BackEndState::GetScreenState()
{
    return mScreenState;
}

// 0x8389E778
void BackEndState::Show(bool bEnable)
{
    if (bEnable == true)
    {
        OnScreenReady(mScreenId);
    }

    FrontEndManager &fe = SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> >::Instance();
    fe.ShowScreen(mScreenId, bEnable);

    if (bEnable == true)
    {
        OnGainFocus();
        eSk8HUDState currentstate = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(this);
        if (!gFEStateInfo[currentstate].mbHUDStack && gFEStateInfo[currentstate].mbEnableChyron)
        {
            if (!fe.GetChyron().IsEnabled())
            {
                fe.GetChyron().Enable(true);

                fe.GetChyron().DisplayCurrentPlayingSong();
            }
        }
        else
        {
            fe.GetChyron().Enable(false);
        }
    }
}

} // namespace Sk8

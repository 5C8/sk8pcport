// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Popup: back-end state that shows a front-end popup and reports the chosen option.

#include "bestate_popup.h"

#include "be/beMemoryCard/dev/include/sk8memcardinterface.hpp"
#include "be/bestates/bestate_manager.h"
#include "fe/fe.h"
#include "fe/fe_popup.h"

#include <string.h>

enum
{
    // Apt screen states of the popup screens.
    kPopupScreenState_Refresh = 0,   ///< Re-read the popup data (title, description, options).
    kPopupScreenState_Open = 1       ///< Lay the popup out for a new FE::sPopupInfo.
};

namespace Sk8 {

// The be_lib unity build saw FE names unqualified (bestate.cpp's using namespace FE;): the assert
// in GetOption spells FE_POPUP_BUTTONS bare.
using FE::FE_POPUP_BUTTONS;

#line 13
// 0x838A0A50
BackEndState_Popup::BackEndState_Popup()
: BackEndState(),
      mElapsedTime(0)
{
    mPopupInfo = new (kMemCategory_FE, "sPopupInfo", 1) FE::sPopupInfo();
}

// 0x838A0AF0
BackEndState_Popup::~BackEndState_Popup()
{
    if (mPopupInfo != NULL)
    {
        delete mPopupInfo;
        mPopupInfo = NULL;
    }
}

// 0x838A0B58
void BackEndState_Popup::Initialise()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    // Open both popup screens on the popup layer; OnEnter shows the one the popup's style needs.
    FE::sScreenCallBack sidekickpop;
    sidekickpop.SetIdReference(&mSidekickPopupScreenId);
    fe.OpenScreen(FE::eSk8FEScreenState_SidekickPopup, &sidekickpop, FE::POPUP_SCREEN_LAYER);

    // The default style uses the Sk8 popup screen.
    FE::sScreenCallBack normalpopup;
    normalpopup.SetIdReference(&mSk8PopupScreenId);
    fe.OpenScreen(FE::eSk8FEScreenState_Sk8Popup, &normalpopup, FE::POPUP_SCREEN_LAYER);
}

// 0x838A0BE8
void BackEndState_Popup::Shutdown()
{
}


// 0x838A0BF0
void BackEndState_Popup::OnEnter()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    // Hide both popup screens, then lay out and show the one for the popup's style (both stay
    // loaded; only one is visible at a time).
    fe.ShowScreen(mSk8PopupScreenId, false);
    fe.ShowScreen(mSidekickPopupScreenId, false);

    FE::eSk8FEPopupStyle style = mPopupInfo->GetStyle();
    if (style == FE::eSk8FEPopupStyle_Default)
    {
        mScreenId = mSk8PopupScreenId;
    }
    else
    {
        mScreenId = mSidekickPopupScreenId;
    }

    fe.SetScreenState(mScreenId, kPopupScreenState_Open);
    fe.ShowScreen(mScreenId, true);
    OnScreenReady(mScreenId);

    mElapsedTime = 0;
}

// 0x838A0CC8
void BackEndState_Popup::OnUpdate(unsigned int dT)
{
    mElapsedTime += dT;

    // The update callback runs every frame, the timeout callback once the timeout has passed. Both
    // get -1 as the selected option: nothing was chosen.
    void (*pcb)(int, int, void *) = mPopupInfo->GetUpdateCallBack();
    if (pcb != NULL)
    {
        pcb(mPopupInfo->GetId(), -1, mPopupInfo->GetUserData());
    }


    pcb = mPopupInfo->GetTimeoutCallBack();
    if (pcb != NULL)
    {
        unsigned int timeout = mPopupInfo->GetTimeoutMs();

        if (timeout <= mElapsedTime)
        {
            pcb(mPopupInfo->GetId(), -1, mPopupInfo->GetUserData());

            // Fire the timeout only once.
            mPopupInfo->SetTimeoutCallBack(NULL);
        }
    }
}

// 0x838A0DD8
void BackEndState_Popup::Refresh()
{

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.SetScreenState(mScreenId, kPopupScreenState_Refresh);
}

// 0x838A0E18
void BackEndState_Popup::OnLeave()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.ShowScreen(mScreenId, false);
}


// 0x838A0E58
void BackEndState_Popup::OnMenuSelect(int menuId, int index, const char *pItemText)
{
    void (*pcb)(int, int, void *) = mPopupInfo->GetSelectCallBack();
    int popupId = mPopupInfo->GetId();
    if (pcb != NULL)
    {
        pcb(popupId, index, mPopupInfo->GetUserData());
    }

    // The select callback has handled the chosen option: close the popup.

    {

        StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
        be.ClosePopup(popupId);
    }

    // Tell the memory card front end the popup closed on its own, so it does not close it again.

    EA::Memcard::Sk8IFEMemcard::Get()->SetPopupClosedItself(popupId);
}


// 0x838A0F00
const char *BackEndState_Popup::GetTitle()
{
    return mPopupInfo->GetTitle();
}

// 0x838A0F30
const char *BackEndState_Popup::GetDescription()
{
    return mPopupInfo->GetDescription();
}

// 0x838A0F60
void BackEndState_Popup::SetDescription(char *pDescription)
{
    mPopupInfo->SetDescription(pDescription);
}

// 0x838A0F98
unsigned char BackEndState_Popup::GetNumOptions()
{
    return mPopupInfo->GetNumOptions();
}

// 0x838A0FC8
int BackEndState_Popup::GetDefaultSelection()
{
    return mPopupInfo->GetDefaultSelection();
}

// 0x838A0FF8
const char *BackEndState_Popup::GetOption(int index)
{
    XCORE_ASSERT(index>=0 && index<FE_POPUP_BUTTONS);
    return mPopupInfo->GetOption(index);
}

// 0x838A1060
void BackEndState_Popup::SetPopupInfo(FE::sPopupInfo *pPopupInfo)
{
    memcpy(mPopupInfo, pPopupInfo, sizeof(FE::sPopupInfo));
}


// 0x838A1098
bool BackEndState_Popup::GetIsPopupCancelable()
{
    return mPopupInfo->GetIsCancellable();
}
// 0x838A10C8
int BackEndState_Popup::GetPopupId()
{
    XCORE_ASSERT(mPopupInfo);
    return mPopupInfo->GetId();
}

} // namespace Sk8

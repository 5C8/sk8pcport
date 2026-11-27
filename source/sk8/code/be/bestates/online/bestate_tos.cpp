// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_TOS: the online terms of service screen.

#include "bestate_tos.h"

#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "fe/online/common/tosmanager.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"

namespace Sk8 {

enum
{
    // Buttons of the eSk8FEPopup_Online_TOS_SignIn popup.
    kSignInButton_SignIn = 0,
    kSignInButton_Cancel = 1
};

// 0x838D49F0
BackEndState_TOS::BackEndState_TOS()
: mTOSman(NULL)
{
}

// 0x838D4A38
void BackEndState_TOS::OnEnter()
{
    OpenScreen(FE::eSk8FEScreenState_ToSScreen, FE::POPUP_SCREEN_LAYER);
}

// 0x838D4A80
/**
  \brief Closes the screen, leaves the online back end in the plain viewing TOS state and frees the
         terms of service text.
*/
void BackEndState_TOS::OnLeave()
{
    BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
    onlineBackEnd->SetTOSState(BE::eTOS_VIEW);
    CloseScreen(false);

    if (mTOSman != NULL)
    {
        delete mTOSman;
        mTOSman = NULL;
    }
}

// 0x838D4B30
void BackEndState_TOS::OnUpdate(unsigned int dT)
{
    mCurrentTimer += dT;
}

// 0x838D4B58
bool BackEndState_TOS::GetTOSClosed()
{
    return mScreenState == FE::eScreenState_None;
}

// 0x838D4B78
void BackEndState_TOS::SetTOSClosed()
{
    mScreenState = FE::eScreenState_None;
}

// 0x838D4B90
/**
  \brief B leaves the screen (declining the terms when they are shown for account creation, which
         disconnects), A accepts them during account creation; both answer the flow with a
         StateMessage_FE_TOS_Response.
  \return  false: the input is never consumed.
*/
bool BackEndState_TOS::ReceiveInput(int ScreenId, int keycode, int controller)
{
    BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
    switch (keycode)
    {
    case FE::eAptInput_AptPrevious:
    {
        FE::GlobalFEPlaySound(FE::FE_SOUND_BACK);
        if (onlineBackEnd->GetTOSState() == BE::eTOS_VIEW)
        {
#line 90
            XCORE_PRINT("FE", "[ HUDState:TOS ] User hit Previous (Xbox2:B)\n");
        }
        else
        {
#line 94
            XCORE_PRINT("FE", "[ HUDState:TOS ] User Declined TOS (Xbox2:B)\n");
            onlineBackEnd->SetOnlineConnectionState(BE::eONLINE_DISCONNECTED);
        }

        Flow::Manager &manager = SK8App->GetFlowMan();
        Flow::StateMessage_FE_TOS_Response *tosresponse = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_TOS_Response();
        tosresponse->mAccepted = false;
        manager.SendMessage(tosresponse);
        break;
    }
    case FE::eAptInput_AptNext:
        if (onlineBackEnd->GetTOSState() == BE::eTOS_ACCOUNT_CREATION)
        {
            FE::GlobalFEPlaySound(FE::FE_SOUND_ACCEPT);
#line 111
            XCORE_PRINT("FE", "[ HUDState:TOS ] User Accepted TOS (Xbox2:A)\n");
            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage_FE_TOS_Response *tosresponse = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_TOS_Response();
            tosresponse->mAccepted = true;
            manager.SendMessage(tosresponse);
        }
        break;
    }

    return false;
}

// 0x838D4DE0
/**
  \brief Creates the terms of service text with its header.
*/
void BackEndState_TOS::Open(const char *headerString, const char *tos)
{
    mTOSman = new (kMemCategory_FE, "TermsOfServiceManager", 0) FE::TOSManager(headerString, tos);
}

// 0x838D4E68
void BackEndState_TOS::ShowSignInPromptPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.OpenPopup(FE::eSk8FEPopup_Online_TOS_SignIn, SignInPromptCallback, NULL);
}

// 0x838D4EA8
/**
  \brief Sign-in popup callback: sign in enters the online flow, cancel returns to the screen.
  \param popupId      The popup (unused).
  \param buttonIndex  The selected button.
  \param pObject      User data (unused).
*/
void BackEndState_TOS::SignInPromptCallback(int popupId, int buttonIndex, void *pObject)
{
    switch (static_cast<unsigned int>(buttonIndex))
    {
    case kSignInButton_SignIn:
    {
#line 148
        XCORE_PRINT("FE", "[TOS] Sign in selected, sending message\n");
        Flow::Manager &manager = SK8App->GetFlowMan();
        Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_EnterOnline();
        manager.SendMessage(message);
        break;
    }
    case kSignInButton_Cancel:
    {
#line 157
        XCORE_PRINT("FE", "[TOS] Cancel selected, returning to screen\n");
        Flow::Manager &manager = SK8App->GetFlowMan();
        Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_CancelSignIn();
        manager.SendMessage(message);
        break;
    }
    }
}

} // namespace Sk8

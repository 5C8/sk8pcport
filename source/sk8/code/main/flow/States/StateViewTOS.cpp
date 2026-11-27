// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateViewTOS: the flow state that fetches the online terms of service and shows them (signing in first when the
/// player is not connected).

#include "stateviewtos.h"

#include "StateOnlineSignIn.h"
#include "be/be_online.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/online/bestate_tos.h"
#include "main/flow/FlowFactory.h"
#include "main/flow/flowman.h"
#include "net/net.h"
#include "net/NetUtil.h"
#include "net/netoutputevent.h"
#include "net/nettransactions.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization.
#line 25
static StateRegObject sRegStateViewTOS(STATE_ViewTOS, CreateHelper<StateViewTOS>);

/**
  \brief Makes the terms of service state, with no terms received yet.
  \param manager  The flow manager.
*/
// 0x82C45590
#line 30
StateViewTOS::StateViewTOS(Manager *manager) : StateOnlineBase(manager)
{
    mTOSReceived = false;
    mTOSResponseReceived = false;
    mDoSignIn = false;
}

/** \brief Forgets the received terms, the player's answer and the sign-in request. */
// 0x82C24808
#line 36
void StateViewTOS::Reset()
{
    mTOSReceived = false;
    mTOSResponseReceived = false;
    mDoSignIn = false;
}

/**
  \brief The state is entered with MESSAGE_ViewTOS.
  \param msg  The message.
  \return     True for MESSAGE_ViewTOS.
*/
// 0x82C37828
#line 44
bool StateViewTOS::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return msg->mType == MESSAGE_ViewTOS;
}

/**
  \brief Takes the sign-in request of the sign-in prompt (MESSAGE_EnterOnline), the player's answer to the terms
         (MESSAGE_FE_TOS_Response), a repeated MESSAGE_ViewTOS and the cancelled sign in (which ends the state).
  \param msg  The message.
  \return     FR_Filtered for those messages, else FR_NotFiltered.
*/
// 0x82C378A8
#line 60
FilterResult StateViewTOS::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_EnterOnline:
            // The sign-in prompt's answer (SignInPopupOpen).
            mDoSignIn = true;
            return FR_Filtered;

        case MESSAGE_FE_TOS_Response:
            mTOSResponseReceived = true;
            return FR_Filtered;

        case MESSAGE_ViewTOS:
            return FR_Filtered;

        case MESSAGE_CancelSignIn:
            RequestExit();
            return FR_Filtered;
    }

    return FR_NotFiltered;
}

/** \brief Starts showing the terms of service: they are fetched first. */
// 0x82C9A438
#line 93
void StateViewTOS::DoViewTOS()
{
    TransitionTo(&StateViewTOS::GetTOS);
}

/**
  \brief Entered with MESSAGE_ViewTOS: fetches the terms of service.
  \param msg  The message.
*/
// 0x82C9A480
#line 101
void StateViewTOS::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));

    switch (msg->mType)
    {
        case MESSAGE_ViewTOS:
            TransitionTo(&StateViewTOS::GetTOS);
            break;

        default:









#line 115
            XCORE_ASSERT(xFAIL);
            TransitionToFail();
            break;
    }
}

/**
  \brief State function that fetches the terms of service when connected (a GetTermsOfService transaction this
         state listens to, then ViewTOS); otherwise the terms of service screen asks the player to sign in first.
  \param event  The flow event.
*/
// 0x82C99570
#line 119
void StateViewTOS::GetTOS(EventType event)
{
    switch (event)
    {
        case Event_Update:
            if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
            {
                StatePrintHelper(this).Print("Starting an online transaction for the terms of service\n");
                Net::Ptr<Net::ITransaction> transaction1 = new ("Transaction_GetTermsOfService") Net::Transaction_GetTermsOfService();
                SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().StartTransaction(transaction1, this);
                TransitionTo(&StateViewTOS::ViewTOS);
            }
            else
            {
                BackEndState_TOS *tosScreen = static_cast<BackEndState_TOS *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_TermsOfService));
                tosScreen->ShowSignInPromptPopup();
                TransitionTo(&StateViewTOS::SignInPopupOpen);
            }
            break;

        case Event_RequestExit:
            TransitionToExit();
            break;
    }
}

/**
  \brief State function of the sign-in prompt: once the player chooses to sign in (MESSAGE_EnterOnline), the online
         sign in runs as the sub state.
  \param event  The flow event.
*/
// 0x82C98910
#line 166
void StateViewTOS::SignInPopupOpen(EventType event)
{
    switch (event)
    {
        case Event_Update:
            if (mDoSignIn)
            {
                mDoSignIn = false;









                StateOnlineSignIn *signIn = GetState<StateOnlineSignIn>();
#line 184
                XCORE_ASSERT(signIn);
                signIn->DoSignIn(false, true);
                TransitionToSubState(&StateViewTOS::SignInSubState, signIn);
            }
            break;

        case Event_RequestExit:
            TransitionToExit();
            break;
    }
}

/**
  \brief State function that waits for the sign in (the sub state): connected, the terms are fetched; otherwise the
         state exits.
  \param event  The flow event.
*/
// 0x82C99728
#line 203
void StateViewTOS::SignInSubState(EventType event)
{
    switch (event)
    {
        case Event_SubstateExit:
            if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
            {
                TransitionTo(&StateViewTOS::GetTOS);
                break;
            }
            TransitionToExit();
            break;

        case Event_RequestExit:
            TransitionToExit();
            break;
    }
}

/**
  \brief State function that shows the terms of service once received; the state exits when the player answers,
         when the connection is lost, or when the screen was closed (which pushes the terms of service screen again
         in its view mode). Leaving pops the terms of service screen.
  \param event  The flow event.
*/
// 0x82C5A7F8
#line 240
void StateViewTOS::ViewTOS(EventType event)
{
    switch (event)
    {
        case Event_Update:
        {
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                TransitionToExit();
            }

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_TOS *tosScreen = static_cast<BackEndState_TOS *>(be.GetBackEndState(FE::eSk8HUDState_TermsOfService));
            if (tosScreen->GetTOSClosed())
            {
                // Show the terms again over the current screen, in view mode.
                sBEStateInfo beInfo;
                beInfo.mbKeepPrevious = true;
                beInfo.mbKeepPreviousVisible = true;
                static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->SetTOSState(BE::eTOS_VIEW);
                be.PushState(FE::eSk8HUDState_TermsOfService, beInfo);
            }
            else if (mTOSReceived)
            {
                tosScreen->Open("ID_COMMON_TOS", mTos.c_str());
                mTOSReceived = false;
            }
            else if (mTOSResponseReceived)
            {
                TransitionToExit();
            }
            break;
        }

        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Exit:
        {
            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            if (be.GetState() == FE::eSk8HUDState_TermsOfService)
            {
                be.PopState();
            }
            Reset();
            break;
        }
    }
}

/**
  \brief The completed GetTermsOfService transaction hands over the terms (ViewTOS shows them).
  \param event  The network event.
*/
// 0x82C5A978
#line 306
void StateViewTOS::OnEvent(const Sk8::Net::OutputEvent &event)
{
    if (event.mType == Net::OE_OnTransactionCompleted)
    {
        Net::Ptr<Net::ITransaction> ptr = static_cast<const Net::OutputEvent_OnTransactionComplete &>(event).mTransaction;
        if (ptr->GetType() == Net::TT_GetTermsOfService)
        {
            StatePrintHelper(this).Print("Online TOS received.\n");
            mTOSReceived = true;
            Net::CastPtr<Net::Transaction_GetTermsOfService> tosData(ptr);
            mTos = tosData->GetTermsOfService();
        }
    }
}

} // namespace Flow
} // namespace Sk8

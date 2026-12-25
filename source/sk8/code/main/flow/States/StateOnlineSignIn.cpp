// (c) Electronic Arts. All Rights Reserved.
/// \file
/// StateOnlineSignIn: signs the player in to the online service (Plasma): connects, creates the account when
/// the service asks for one (terms of service, EA and partner contact permissions), loads the recent players and
/// checks the skate celebrity achievement, with the signing-in popup up meanwhile.
#include "StateOnlineSignIn.h"
#include "StateOnlineAchievements.h"
#include "StateOnlineRecentSkaters.h"
#include "be/be_online.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/common/bestate_popup.h"
#include "be/bestates/online/bestate_tos.h"
#include "be/bestates/options/bestate_optionsbase.h"
#include "fe/fe.h"
#include "main/flow/FlowFactory.h"
#include "main/flow/flowman.h"
#include "main/modules/debugfe.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "net/net.h"
#include "net/netinputevent.h"
#include "net/netoutputevent.h"
#include "net/NetUtil.h"
#include "eathread/eathread.h"

namespace Sk8 {
namespace Flow {

typedef SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> > TheNetwork;
typedef SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> > TheFrontEndManager;

// Registers the state with the flow factory at static initialization.
#line 45
static StateRegObject sRegStateOnlineSignIn(STATE_OnlineSignIn, CreateHelper<StateOnlineSignIn>);

/**
  \brief Makes the sign-in state, not signed in (Reset).
  \param manager  The flow manager.
*/
// 0x82C60980
#line 49
StateOnlineSignIn::StateOnlineSignIn(Manager *manager) : StateOnlineBase(manager)
{
    Reset();
}

/**
  \brief Takes the terms of service answers and the cancel request; drops the smartphone messages while signing in.
  \param msg  The message.
  \return     FR_Filtered for a taken message, else FR_NotFiltered.
*/
// 0x82C4E5F8
#line 54
FilterResult StateOnlineSignIn::FilterImpl(const Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_FE_TOS_Response:
            // CreateAccount handles the answer on its next update.
            mpTOSResponse = static_cast<StateMessage_FE_TOS_Response *>(msg.get());
            return FR_Filtered;

        case MESSAGE_FE_ConfirmTOSResponse:
            // Kept, and also left to the other states.

            mpConfirmTOSResponse = static_cast<StateMessage_FE_ConfirmTOSResponse *>(msg.get());
            return FR_NotFiltered;

        // The smartphone stays closed while signing in.
        case MESSAGE_CloseSmartPhone:
        case MESSAGE_SetSmartPhoneState:
        case MESSAGE_SmartPhoneSelection:
        case MESSAGE_FE_GoBack:
            return FR_Filtered;

















        case MESSAGE_CancelSignIn:
            // The signing-in popup was cancelled: disconnect.
            mPopupShown = false;
            mIsCancelled = true;
            TheNetwork::Get().PostEvent(Net::InputEvent_Disconnect());

            return FR_Filtered;
        default:
            break;
    }
    return FR_NotFiltered;
}

/** \brief Forgets the sign-in: not connected, no popup, no terms of service answers. mIsCancelled is kept. */
// 0x82C4E800
#line 105
void StateOnlineSignIn::Reset()
{
    mSlientLogin = false;
    mWaitForAccount = false;
    mConnected = false;
    mConnectionFailed = false;
    mConnectionError = 0;
    mPopupId = -1;
    mPopupShown = false;
    mDisplayTOS = false;
    mAllowCancel = true;
    mEAContactAllowed = false;
    mPartnerContactAllowed = false;
    mContinueAccountSetup = false;
    mpTOSResponse = NULL;
    mpConfirmTOSResponse = NULL;




}

/**
  \brief Signs in.
  \param slientLogin  Sign in silently (no signing-in popup).
  \param allowCancel  The signing-in popup can be cancelled.
*/
// 0x82C979F8
#line 129
void StateOnlineSignIn::DoSignIn(bool slientLogin, bool allowCancel)
{
    Reset();

    mSlientLogin = slientLogin;
    mAllowCancel = allowCancel;
    mIsCancelled = false;
    TransitionTo(&StateOnlineSignIn::ConnectToPlasma);
}

/** \brief Leaving the state: the options screen shows the new online status; stops listening to the network. */
// 0x82C4E968
#line 141
void StateOnlineSignIn::OnLeaveState()
{
    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
    if (beManager.IsStateInStack(FE::eSk8HUDState_Options))
    {
        BackEndState_OptionsBase *be_options = static_cast<BackEndState_OptionsBase *>(beManager.GetBackEndState(FE::eSk8HUDState_Options));
        be_options->UpdateOnlineStatus();
    }
    StateOnlineBase::OnLeaveState();
}

/**
  \brief State function: connects to the online service, with the signing-in popup (cancellable or not, the
         smartphone's when the smartphone is up) unless signing in silently; then goes on to the account
         creation or the connected state, or ends on failure.
  \param event  The flow event.
*/
// 0x82C96F48
#line 204
void StateOnlineSignIn::ConnectToPlasma(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Flow: Connecting To Plasma\n");
            DEBUG_SetOnlineStatus("Connecting To Plasma");
            SK8_ONLINE(if (Sk8Online::AskSignInName(mSlientLogin)) break;)   // PC: a name of the player's own first
            TheNetwork::Get().PostEvent(Net::InputEvent_Connect(mSlientLogin));

            if (!mSlientLogin)
            {

                FE::FrontEndManager &feManager = TheFrontEndManager::Get();
                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                bool onSmartphone = false;
                if (!beManager.IsStackEmpty() && beManager.GetState() == FE::eSk8HUDState_Sidekick)

                    onSmartphone = true;

                if (mAllowCancel)
                {


                    if (onSmartphone)
                        mPopupId = feManager.OpenPopup(FE::eSk8FEPopup_Online_SigningIn_SK, this, CancelPopupCallback, SetSignInStatus);
                    else

                        mPopupId = feManager.OpenPopup(FE::eSk8FEPopup_Online_SigningIn, this, CancelPopupCallback, SetSignInStatus);
                }

                else
                {

                    // No cancel button.

                    FE::eSk8FEPopup popup = FE::eSk8FEPopup_Online_SigningIn_NoCancel_SK;
                    if (!onSmartphone)
                        popup = FE::eSk8FEPopup_Online_SigningIn_NoCancel;

                    mPopupId = feManager.OpenPopup(popup, this, NULL, SetSignInStatus);
                }


                mPopupShown = true;
            }
            break;
        }


        case Event_Update:
        {
            EA::Thread::ThreadSleep(1);
            SK8_ONLINE(if (WaitForName()) break;)   // PC: the name's keyboard is open, or closed just now

            if (mConnected)
            {
                TransitionTo(&StateOnlineSignIn::ConnectedToPlasma);
            }
            else if (mWaitForAccount)
            {
                TransitionTo(&StateOnlineSignIn::CreateAccount);
            }
            else if (mConnectionFailed)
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
            if (!mSlientLogin)
            {

                ClosePopup();
            }
            break;
        }
    }
}

/**
  \brief State function: creates the account: shows the terms of service (a debug front end skips them and
         creates the account right away); on acceptance asks the contact permissions, on refusal shows why and
         asks again, and a confirmed refusal disconnects and ends the sign-in.
  \param event  The flow event.
*/
// 0x82C95C10
#line 293
void StateOnlineSignIn::CreateAccount(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Flow: Creating Plasma Account State\n");
            DEBUG_SetOnlineStatus("Creating Plasma Account");

            DebugFE *debugFE = QueryModule<DebugFE>(SK8App->GetActiveModule());
            if (debugFE != NULL)
            {
                StatePrintHelper(this).Print("Warning! Skipping account creation, debug only!!");

                TheNetwork::Get().PostEvent(Net::InputEvent_CreateAccount(false, false));
            }
            else
            {

                StatePrintHelper(this).Print("Flow: Bringing up the Terms of Service screen\n");

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_TOS *be_tos = static_cast<BackEndState_TOS *>(beManager.GetBackEndState(FE::eSk8HUDState_TermsOfService));

                // The terms of service screen over the current one, which stays visible.
                sBEStateInfo beInfo;
                beInfo.mbKeepPrevious = true;
                beInfo.mbKeepPreviousVisible = true;
                static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->SetTOSState(BE::eTOS_ACCOUNT_CREATION);
                beManager.PushState(FE::eSk8HUDState_TermsOfService, beInfo);
                be_tos->Open("ID_COMMON_TOS", mTos.c_str());
            }
            break;
        }



        case Event_Update:
        {
            EA::Thread::ThreadSleep(1);






            if (mContinueAccountSetup)
            {


                // The terms were accepted: the contact permissions next.
                mContinueAccountSetup = false;
                TransitionTo(&StateOnlineSignIn::GetEAContactPermission);
            }

            else if (mConnectionFailed)
            {

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                if (beManager.IsStateInStack(FE::eSk8HUDState_TermsOfService))
                {
                    beManager.PopState();
                }
                TransitionToExit();
            }
            else if (mpTOSResponse)
            {
                if (mpTOSResponse->mAccepted)
                {
                    mContinueAccountSetup = true;
                }
                else
                {

                    static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->OpenTOSDeclinedPopup();
                }
                mpTOSResponse = NULL;
                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                beManager.PopState();
            }
            else if (mpConfirmTOSResponse)
            {
                if (mpConfirmTOSResponse->mTOSRejected)
                {
                    TheNetwork::Get().PostEvent(Net::InputEvent_Disconnect());

                    if (Net::IsInMainMenu())
                    {

                        SK8App->GetFlowMan().SendMessage(new StateMessage_SignInFailedCallback());
                    }
                    TransitionToExit();
                }
                else
                {
                    // Show the terms again.
                    mDisplayTOS = true;
                }
                mpConfirmTOSResponse = NULL;
            }
            else if (mDisplayTOS)
            {
                mDisplayTOS = false;
                TransitionTo(&StateOnlineSignIn::CreateAccount);
            }
            break;
        }

        case Event_RequestExit:
            TransitionToExit();
            break;






    }
}

/**
  \brief State function: asks whether EA may contact the player (EAContactCallback answers), then the partner
         permission.
  \param event  The flow event.
*/
// 0x82C945A0
#line 526
void StateOnlineSignIn::GetEAContactPermission(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Flow: GetEAContactPermission State\n");
            FE::FrontEndManager &feManager = TheFrontEndManager::Get();
            mPopupId = feManager.OpenPopup(FE::eSk8FEPopup_Online_EAContactPermission, this, EAContactCallback);
            break;
        }


        case Event_Update:
        {
            EA::Thread::ThreadSleep(1);
            if (mContinueAccountSetup)
            {
                mContinueAccountSetup = false;
                TransitionTo(&StateOnlineSignIn::GetPartnerContactPermission);
            }
            else if (mConnectionFailed)
            {
                FE::FrontEndManager &feManager = TheFrontEndManager::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
                feManager.ClosePopup(mPopupId);
                mPopupId = -1;
                TransitionToExit();
            }


            break;
        }
        case Event_RequestExit:
            TransitionToExit();
            break;
    }





}

/**
  \brief State function: asks whether EA's partners may contact the player (PartnerContactCallback answers),
         then creates the account with both answers; goes on once connected.
  \param event  The flow event.
*/
// 0x82C8A2D8
#line 571
void StateOnlineSignIn::GetPartnerContactPermission(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Flow: GetPartnerContactPermission State\n");
            FE::FrontEndManager &feManager = TheFrontEndManager::Get();
            mPopupId = feManager.OpenPopup(FE::eSk8FEPopup_Online_PartnerShareInfo, this, PartnerContactCallback);
            break;
        }


        case Event_Update:
        {
            EA::Thread::ThreadSleep(1);
            if (mConnected)
            {
                TransitionTo(&StateOnlineSignIn::ConnectedToPlasma);
            }
            else if (mContinueAccountSetup)
            {
                mContinueAccountSetup = false;
                TheNetwork::Get().PostEvent(Net::InputEvent_CreateAccount(mEAContactAllowed, mPartnerContactAllowed));
            }
            else if (mConnectionFailed)
            {
                FE::FrontEndManager &feManager = TheFrontEndManager::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
                feManager.ClosePopup(mPopupId);
                mPopupId = -1;
                TransitionToExit();
            }


            break;
        }
        case Event_RequestExit:
            TransitionToExit();
            break;
    }





}

/**
  \brief State function: connected; loads the recent players (StateOnlineRecentSkaters as a sub state).
  \param event  The flow event.
*/
// 0x82C88778
#line 620
void StateOnlineSignIn::ConnectedToPlasma(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Flow: Connected to Plasma\n");
            DEBUG_SetOnlineStatus("Connected");
            break;
        }


        case Event_Update:
        {


            if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
            {
                StateOnlineRecentSkaters *recentSkaters = GetState<StateOnlineRecentSkaters>();
                XCORE_ASSERT(recentSkaters);
                recentSkaters->LoadRecentPlayers();
                TransitionToSubState(&StateOnlineSignIn::GetRecentPlayers, recentSkaters);
            }
            else
            {
                TransitionToExit();
            }
            break;
        }

        case Event_RequestExit:
            TransitionToExit();
            break;
    }






}

/**
  \brief State function: waits for the recent players, then checks the skate celebrity achievement
         (StateOnlineAchievements as a sub state).
  \param event  The flow event.
*/
// 0x82C6F920
#line 664
void StateOnlineSignIn::GetRecentPlayers(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering OnlineGetRecentPlayers...\n");
            break;
        }

        case Event_SubstateExit:
        {
            if (mConnectionFailed)
            {
                TransitionToExit();
            }
            else
            {

                StateOnlineAchievements *achievements = GetState<StateOnlineAchievements>();
                achievements->DoCheckSkateCelebrity();
                TransitionToSubState(&StateOnlineSignIn::CheckSkateCelebrityAchievement, achievements);
            }

            break;
        }



        case Event_RequestExit:

            TransitionToExit();

            break;
    }




}

/**
  \brief State function: waits for the achievement check; then the sign-in is done.
  \param event  The flow event.
*/
// 0x82C40108
#line 707
void StateOnlineSignIn::CheckSkateCelebrityAchievement(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering CheckSkateCelebrityAchievement...\n");
            break;
        }



        case Event_SubstateExit:
        {







            TransitionToExit();
            break;
        }

        case Event_RequestExit:
            TransitionToExit();
            break;
    }
}

/**
  \brief Select callback of the signing-in popup: its cancel button (-1) sends MESSAGE_CancelSignIn.
  \param popupId      The popup.
  \param buttonIndex  The button pressed (-1: cancel).
  \param pObject      The state.
*/
// 0x82C6F9F8
#line 740
void StateOnlineSignIn::CancelPopupCallback(int popupId, int buttonIndex, void *pObject)
{
    if (buttonIndex == -1)
    {


        Net::Ptr<StateMessage> msg = new (kMemCategory_System, "FlowMessage", 1) StateMessage_CancelSignIn();
        SK8App->GetFlowMan().SendMessage(msg);
    }




}

/**
  \brief Select callback of the EA contact permission popup: yes (0) or no (1).
  \param popupId      The popup.
  \param buttonIndex  The button pressed.
  \param pObject      The state.
*/
// 0x82C34160
#line 783
void StateOnlineSignIn::EAContactCallback(int popupId, int buttonIndex, void *pObject)
{
    StateOnlineSignIn *signIn = static_cast<StateOnlineSignIn *>(pObject);
    switch (buttonIndex)
    {
        case 0:
            signIn->SetEAContactPermission(true);
            break;



        case 1:
            signIn->SetEAContactPermission(false);
            break;
    }



}

/**
  \brief Select callback of the partner contact permission popup: yes (0) or no (1).
  \param popupId      The popup.
  \param buttonIndex  The button pressed.
  \param pObject      The state.
*/
// 0x82C341A0
#line 806
void StateOnlineSignIn::PartnerContactCallback(int popupId, int buttonIndex, void *pObject)
{
    StateOnlineSignIn *signIn = static_cast<StateOnlineSignIn *>(pObject);
    switch (buttonIndex)
    {
        case 0:
            signIn->SetPartnerContactPermission(true);
            break;



        case 1:
            signIn->SetPartnerContactPermission(false);
            break;
    }



}

/**
  \brief Stores the EA contact answer; the account setup goes on.
  \param allowed  EA may contact the player.
*/
// 0x82C1F978
#line 838
void StateOnlineSignIn::SetEAContactPermission(bool allowed)
{
    mEAContactAllowed = allowed;
    mContinueAccountSetup = true;
}

/**
  \brief Stores the partner contact answer; the account setup goes on.
  \param allowed  EA's partners may contact the player.
*/
// 0x82C1F990
#line 846
void StateOnlineSignIn::SetPartnerContactPermission(bool allowed)
{
    mPartnerContactAllowed = allowed;
    mContinueAccountSetup = true;
}

/**
  \brief Update callback of the signing-in popup: shows the connection's progress as its description.
  \param screenId     The popup.
  \param buttonIndex  Unused.
  \param pObject      Unused.
*/
// 0x82C4EA00
#line 854
void StateOnlineSignIn::SetSignInStatus(int screenId, int buttonIndex, void *pObject)
{
    FE::FrontEndManager &feManager = TheFrontEndManager::Instance();
    switch (Fesl::HubSingle::ConnInstance()->GetStatus())
    {







        case Fesl::CONNECTION_STARTED:
        case Fesl::CONNECTION_CONNECTING:

            feManager.GetActivePopup()->SetDescription("ID_ONLINE_SIGNING_IN");
            break;

        case Fesl::CONNECTION_NON_AUTH_READY:

            feManager.GetActivePopup()->SetDescription("ID_ONLINE_LOGGING_IN");
            break;

        case Fesl::CONNECTION_CONNECTED:
        case Fesl::CONNECTION_READY:

            feManager.GetActivePopup()->SetDescription("ID_ONLINE_INIT_SUBSYSTEMS");
            break;

        default:
            break;

    }

    feManager.GetActivePopup()->Refresh();
}

/** \brief Closes the signing-in popup, if it is up. */
// 0x82C40188
#line 891
void StateOnlineSignIn::ClosePopup()
{
    if (mPopupShown)
    {

        FE::FrontEndManager &feManager = TheFrontEndManager::Get();
        feManager.ClosePopup(mPopupId);
        mPopupShown = false;
        mPopupId = -1;
    }
}

/**
  \brief Network events of the sign-in: connected, the account creation request with its terms of service, an
         error or a disconnection (failed).
  \param event  The network event.
*/
// 0x82C4EB08
#line 905
void StateOnlineSignIn::OnEvent(const Net::OutputEvent &event)
{
    switch (event.mType)
    {
        case Net::OE_Connected:

            mConnected = true;
            break;

        case Net::OE_Error:


            mConnectionFailed = true;
            mConnectionError = static_cast<const Net::OutputEvent_Error &>(event).mCode;
            break;

        case Net::OE_DisplayCreateAccount:


            mWaitForAccount = true;
            mTos = static_cast<const Net::OutputEvent_DisplayCreateAccount &>(event).mTos;
            break;

        case Net::OE_Disconnected:

            mConnectionFailed = true;
            break;
    }
}

} // namespace Flow
} // namespace Sk8

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMessenger: the flow state behind the guide's messenger: opens and closes the messenger, shows a
/// profile picked in it and joins the game a messenger invite names (saving first when asked).

#include "statemessenger.h"

#include "stateonlineprofile.h"
#include "be/be.h"
#include "be/be_game.h"
#include "be/be_online.h"
#include "be/be_profile.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "fe/fe.h"
#include "main/flow/FlowFactory.h"
#include "main/flow/States/memcard/statememcard.hpp"
#include "main/modules/gamemodule.h"
#include "net/net.h"
#include "net/NetUtil.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization.
#line 23
static StateRegObject sRegStateMessenger(STATE_Messenger, CreateHelper<StateMessenger>);

/**
  \brief Makes the messenger state with no game details and no pending messages.
  \param manager  The flow manager.
*/
// 0x82C67890
#line 28
StateMessenger::StateMessenger(Manager *manager) : StateOnlineBase(manager)
{
    Reset();
}

/** \brief Clears every request and the held view-profile and join-game messages. */
// 0x82C5A1F8
#line 33
void StateMessenger::Reset()
{
    StatePrintHelper(this).Print("Reseting flow state\n");
    mViewProfile = false;
    mFromProfile = false;
    mGameInfoReceived = false;
    mRequestClose = false;
    mpViewProfileMsg = NULL;
    mpJoinGameMsg = NULL;
    mWaitingForClose = false;
    mViewProfileFromGuide = false;
    mGotoProfileFootage = false;
    mSaveComplete = false;
}

/** \brief Opens the messenger. */
// 0x82C9DAE8
#line 48
void StateMessenger::DoMessenger()
{
    StatePrintHelper(this).Print("DoMessenger\n");
    TransitionTo(&StateMessenger::MessengerOpen);
}

/** \brief Opens the messenger from a profile screen: a profile picked then closes the messenger again. */
// 0x82C452C8
#line 54
void StateMessenger::DoMessengerFromProfile()
{
    StatePrintHelper(this).Print("DoMessengerFromProfile\n");

    mFromProfile = true;
    TransitionTo(&StateMessenger::MessengerOpen);
}

/** \brief Leaving the state: stops listening to the network and clears every request. */
// 0x82C5A360
#line 61
void StateMessenger::OnLeaveState()
{
    StateOnlineBase::OnLeaveState();
    Reset();
}

/**
  \brief The messenger is entered through DoMessenger only, never by a message.
  \param msg  The message.
  \return     False.
*/
// 0x82C247C0
#line 70
bool StateMessenger::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/**
  \brief Handles the messenger's messages: closing it, kicking a player, viewing a profile (queued until
         the sidekick shows the messenger), and the join-game request of an invite.
  \param msg  The message.
  \return     FR_Filtered for those messages, FR_Queue for a profile request that has to wait, else
              FR_NotFiltered.
*/
// 0x82C5A3C0
#line 76
FilterResult StateMessenger::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_ToggleMessenger:
#line 82
            mRequestClose = true;
            return FR_Filtered;

        case MESSAGE_KickPlayer:
        {
            const StateMessage_KickPlayer *kick = static_cast<const StateMessage_KickPlayer *>(msg.get());
#line 90
            Sk8::Net::KickPlayer(kick->mPeerId);
            return FR_Filtered;
        }

        // Front end messages the messenger swallows while it is open.
        case MESSAGE_SetSmartPhoneState:
        case MESSAGE_SmartPhoneSelection:
        case MESSAGE_FE_GoBack:
        case MESSAGE_FE_GetGameInviteDetails:
        case MESSAGE_FE_GameInviteResponse:
            return FR_Filtered;

        case MESSAGE_FE_ViewProfile:
        {
#line 115
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick));
            if (!be_sk->IsMessengerOn())
                return FR_Queue;   // until the sidekick shows the messenger

#line 119
            mViewProfile = true;
            if (mFromProfile)
            {
                // Opened from a profile: MessengerOpen forwards the message once the messenger is closed.
#line 123
                mpViewProfileMsg = static_cast<StateMessage_FE_ViewProfile *>(msg.get());
            }
            else
            {
#line 127
                const StateMessage_FE_ViewProfile *viewProfile = static_cast<const StateMessage_FE_ViewProfile *>(msg.get());
                mUserId = viewProfile->mUserId;
                strncpy(mProfileName, viewProfile->mProfileName, sizeof(mProfileName) - 1);
                mProfileName[sizeof(mProfileName) - 1] = '\0';
            }
#line 132
            return FR_Filtered;
        }

        case MESSAGE_FE_ViewProfileFromGuide:
        {
#line 160
            mViewProfileFromGuide = true;
            const StateMessage_FE_ViewProfileFromGuide *viewProfile = static_cast<const StateMessage_FE_ViewProfileFromGuide *>(msg.get());
#line 163
            mUserId = viewProfile->mUserId;
            strncpy(mProfileName, viewProfile->mProfileName, sizeof(mProfileName) - 1);
            mProfileName[sizeof(mProfileName) - 1] = '\0';
            mGotoProfileFootage = viewProfile->mGoToFootage;
#line 167
            return FR_Filtered;
        }

        case MESSAGE_MessengerJoinGame:
#line 171
            mpJoinGameMsg = static_cast<StateMessage_MessengerJoinGame *>(msg.get());
            return FR_Filtered;
    }

#line 178
    return FR_NotFiltered;
}

/** \brief The messenger is never entered by a message (AcceptImpl takes none): fails. */
// 0x82C5A690
#line 183
void StateMessenger::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(xFAIL);
    TransitionToFail();
}

/**
  \brief State function while the messenger is open: asks for the skating-with list in an online game,
         then each update closes the messenger when the connection is lost or a close was requested,
         ends the state once the sidekick has closed it, opens the requested profile, and joins the
         game of a messenger invite: saved first (as the invite asks, or by the auto save of a single
         player game), then MemcardState sets mSaveComplete and the next update joins.
  \param event  The flow event.
*/
// 0x82C9D270
#line 193
void StateMessenger::MessengerOpen(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 199
            if (Sk8::Net::IsInOnlineGame())
            {
#line 201
                StatePrintHelper(this).Print("Asking for skating with list\n");
                SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().PostEvent(Sk8::Net::InputEvent_GetSkatingWith());
            }

#line 205
            StatePrintHelper(this).Print("Opening Messenger\n");
            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);

#line 210
            be_sk->SetMessengerOn(true);
            break;
        }

        case Event_Update:
        {
#line 217
            EA::Thread::ThreadSleep(1);
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                mRequestClose = true;
            }
            if (mRequestClose && !mWaitingForClose)
            {
                CloseMessenger();
            }

#line 227
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick));
            if (!be_sk->IsMessengerOn() && mRequestClose)
            {
                if (mpViewProfileMsg)   // a profile request held for the profile screen: pass it on
                {
#line 233
                    BE::OnlineBackEnd::SetProfileType(BE::eONLINE_PROFILE_EXTERNAL);
                    Manager &flowMan = SK8App->GetFlowMan();
                    flowMan.SendMessage(mpViewProfileMsg);
                    mpViewProfileMsg = NULL;
                }
#line 238
                RequestExit();
            }
            if (mViewProfile)
            {
                mViewProfile = false;
                if (mFromProfile)
                {
                    mRequestClose = true;
                }
                else
                {
#line 249
                    BE::OnlineBackEnd::SetProfileType(BE::eONLINE_PROFILE_EXTERNAL);

                    StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                    XCORE_ASSERT(profile);
                    if (profile->DoProfile(mUserId, mProfileName, true, false))
                    {
#line 257
                        TransitionToSubState(&StateMessenger::ProfileOpen, profile);
                    }
                }
            }
#line 259
            else if (mViewProfileFromGuide)
            {
                mViewProfileFromGuide = false;
                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

#line 265
                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, true, false))
                {
                    TransitionToSubState(&StateMessenger::ProfileOpen, profile);
                }
            }

#line 270
            if (mGameInfoReceived)
            {
                // Details of the invited game: the messenger shows whether it can be watched.
#line 282
                mGameInfoReceived = false;
                if (mGameInfo.isWatchable)
                {
                    FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                    FE::MessengerManager *mm = &fe->GetMessengerManager();
                    mm->SetWatchable();
                }
            }
            else if (mpJoinGameMsg && !mSaveComplete)
            {
                if (mpJoinGameMsg->mDoManualSave)
                {
#line 295
                    StateMemcard *state = GetState<StateMemcard>();
                    XCORE_ASSERT(state);
                    state->DoMemcardFlow(EA::Memcard::MEMCARD_SAVE, EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile());
                    TransitionToSubState(&StateMessenger::MemcardState, state);
                }
                else
                {
#line 304
                    BE::ProfileBackEnd *profileBackEnd = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
                    if (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode == BE::CommonBackEnd::GM_SinglePlayer
                        && profileBackEnd->GetAutoSave())
                    {
#line 308
                        StateMemcard *state = GetState<StateMemcard>();
                        XCORE_ASSERT(state);
                        state->DoMemcardFlow(EA::Memcard::MEMCARD_AUTO_SAVE, EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile());
                        TransitionToSubState(&StateMessenger::MemcardState, state);
                    }
                    else
                    {
                        // Nothing to save.
#line 316
                        mSaveComplete = true;
                    }
                }
            }
            else if (mSaveComplete)
            {
                mSaveComplete = false;
                Manager &flowMan = SK8App->GetFlowMan();
                StateMessage_JoinGameByUserId *joinGame = new (kMemCategory_System, "FlowMessage", 1) StateMessage_JoinGameByUserId(mpJoinGameMsg->mUserId, mpJoinGameMsg->mIsParticipant);
                flowMan.SendMessage(joinGame);
                mpJoinGameMsg = NULL;
                mRequestClose = true;
                CloseMessenger();
            }
            break;
        }

        case Event_RequestExit:
#line 335
            TransitionToExit();
            break;
    }
#line 344
}

/**
  \brief State function while the profile screen opened from the messenger runs as the sub state;
         returns to MessengerOpen when it is done.
  \param event  The flow event.
*/
// 0x82C37780
#line 348
void StateMessenger::ProfileOpen(EventType event)
{
    switch (event)
    {
        case Event_SubstateExit:
#line 358
            TransitionTo(&StateMessenger::MessengerOpen);
            break;

        case Event_Update:
#line 363
            EA::Thread::ThreadSleep(1);
            break;

        case Event_RequestExit:
#line 368
            TransitionToExit();
            break;
    }
#line 376
}

/**
  \brief State function while the memory card flow saves before a join: back to MessengerOpen, which
         then joins the game, when the save is done.
  \param event  The flow event.
*/
// 0x82C45348
#line 378
void StateMessenger::MemcardState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 384
            StatePrintHelper(this).Print("FLOW: StateMessenger:: enter MemcardState\n");
            break;

        case Event_SubstateExit:
#line 389
            StatePrintHelper(this).Print("MemcardState Complete\n");
            mSaveComplete = true;
            TransitionTo(&StateMessenger::MessengerOpen);
            break;

        case Event_RequestExit:
#line 400
            TransitionToExit();
            break;

        case Event_Exit:
#line 405
            StatePrintHelper(this).Print("FLOW: StateMessenger:: exit MemcardState\n");
            break;
    }
#line 409
}

/** \brief Gives up the rest of the time slice (one millisecond). */
// 0x82C247D0
#line 413
void StateMessenger::ThreadSleep()
{
#line 416
    EA::Thread::ThreadSleep(1);
}

/** \brief Asks the front end to close the messenger (once: mWaitingForClose). */
// 0x82C5A700
#line 419
void StateMessenger::CloseMessenger()
{
    mWaitingForClose = true;
    StatePrintHelper(this).Print("Closing Messenger\n");
    FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    FE::MessengerManager *mm = &fe->GetMessengerManager();
    mm->CloseMessenger();
}

/**
  \brief Network events: the details of an invited game are kept for MessengerOpen; a failed friends
         request shows the generic online error.
  \param event  The network event.
*/
// 0x82C45478
#line 430
void StateMessenger::OnEvent(const Sk8::Net::OutputEvent &event)
{
    switch (event.mType)
    {
        case Sk8::Net::OE_GameDetail:
        {
#line 436
            StatePrintHelper(this).Print("Game details received\n");
            mGameInfoReceived = true;
            const Sk8::Net::OutputEvent_GameDetail gameDetail = static_cast<const Sk8::Net::OutputEvent_GameDetail &>(event);
            mGameInfo = gameDetail.mGameInfo;
#line 441
            break;
        }

        case Sk8::Net::OE_Error:
        {
            const Sk8::Net::OutputEvent_Error error = static_cast<const Sk8::Net::OutputEvent_Error &>(event);
            if (error.mErrorType == Sk8::Net::OE_ERROR_ONLINE_FRIENDS_REQUEST_FAILED)
            {
#line 448
                static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->ShowErrorDialog(BE::eONLINE_ERROR_GENERIC);
            }
            break;
        }
    }
#line 455
}

} // namespace Flow
} // namespace Sk8

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardPlat: the Xenon memory card state; a memory card flow runs only once a player is signed in.

#include "statememcardxenon.hpp"

#include "fe/fe.h"
#include "fe/systemhud.hpp"
#include "main/flow/FlowFactory.h"

namespace Sk8 {
namespace Flow {

// Registers the Xenon state as the flow manager's STATE_Memcard (see StateMemcardDeleteFlow).
#line 17
static StateRegObject sRegStateMemcardPlat(STATE_Memcard, CreateHelper<StateMemcardPlat>);

/** \brief Makes the Xenon memory card state. */
// 0x82C249D8
#line 22
StateMemcardPlat::StateMemcardPlat(Manager *manager) : StateMemcard(manager)
{
}

/**
  \brief Starts memory card operation memcardEntryState on file once a player is signed in: signed in, the
         memory card manager takes that player's index and StateMemcard runs the operation; else the player
         is asked to sign in first (unless the controlling player just signed out) and the state waits in
         MemcardXenonSignin.
  \param memcardEntryState  The memory card operation.
  \param file               The file it works on.
*/
// 0x82C882D0
#line 28
void StateMemcardPlat::DoMemcardFlow(EA::Memcard::MemcardEntryState memcardEntryState, EA::Memcard::IMemcardFile *file)
{
    const bool started = StartFlow();
    mEntryState = memcardEntryState;    // after StartFlow: its DefaultData clears mEntryState
    mCurrentFile = file;

    if (started)
    {
        if (XenonSystemHudMonitor::IsCurrentUserSignedIn(false))
        {
            // The memory card works for the signed in player.
            EA::Memcard::MemcardManager::Get()->SetUserIndex(XenonSystemHudMonitor::GetUserIndex());
#line 43
            StateMemcard::DoMemcardFlow(mEntryState, mCurrentFile);
            return;
        }

        FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
        SetFlowState(FLOW_PROMPT_FOR_XENON_SIGNIN);
        if (!XenonSystemHudMonitor::GetDidControllingUserSignOut())
        {
            // MemcardMessageSignInCallback signs the player in or ends the flow.
            fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_GamerTagSignIn, this, MemcardMessageSignInCallback);
        }
    }

    // Wait for the sign in (FilterImpl restarts the operation on MESSAGE_Memcard_BootFlow_SignedIn)
    // or for the flow to exit.
#line 63
    TransitionTo(&StateMemcardPlat::MemcardXenonSignin);
#line 66
}

/**
  \brief Accepts the sign in message while waiting for the player to sign in, and the messages StateMemcard
         accepts.
  \param msg  The message.
  \return     True when the state takes the message.
*/
// 0x82C382E0
#line 70
bool StateMemcardPlat::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_Memcard_BootFlow_SignedIn:
            // Only while the state waits for the player to sign in.
            if (GetFlowState() != FLOW_XENON_SIGNIN)
                break;
            // EnterImpl restarts the operation the player signed in for.
            return true;
    }

    // Everything else as the platform-independent state.
#line 88
    return StateMemcard::AcceptImpl(msg);
}

/**
  \brief Restarts the waiting operation once the player signed in; other messages go to StateMemcard.
  \param msg  The message.
  \return     FR_Filtered for the sign in message while waiting for it, else StateMemcard's result.
*/
// 0x82C68D28
#line 93
FilterResult StateMemcardPlat::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_Memcard_BootFlow_SignedIn:
            // Only while the state waits for the player to sign in.
            if (GetFlowState() != FLOW_XENON_SIGNIN)
                break;

            // Signed in now: DoMemcardFlow finds the player signed in and starts the operation.
            DoMemcardFlow(mEntryState, mCurrentFile);
            return FR_Filtered;
    }

    // Everything else as the platform-independent state.
#line 118
    return StateMemcard::FilterImpl(msg);
}

/** \brief Enters the state with an accepted message: the sign in message (while waiting for it) restarts the
    operation; anything else needs nothing more. */
// 0x82C5BFB0
#line 123
void StateMemcardPlat::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));
    if (GetFlowState() == FLOW_XENON_SIGNIN)
    {
        // Only AcceptImpl's sign in message gets here in this flow state.
#line 132
        TransitionTo(&StateMemcardPlat::MemcardXenonSignin);
#line 135
        FilterImpl(msg);
    }
#line 142
}

/** \brief State function while the player is asked to sign in: ends the flow once it is to exit (the player
    declined). */
// 0x82C462A0
#line 146
void StateMemcardPlat::MemcardXenonSignin(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 152
            StatePrintHelper(this).Print("Entering Memcard Xenon Signin...\n");
#line 160
            break;

#line 164
        case Event_Update:
            if (ShouldExitFlow())
            {
                TransitionToExit();
                EndFlow();
            }
#line 170
            break;

#line 175
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 185
}

/** \brief State function of a memory card sign in: ends the flow once it is to exit. */
// 0x82C46398
#line 189
void StateMemcardPlat::MemcardSignIn(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 195
            StatePrintHelper(this).Print("Entering Memcard Signin...\n");
#line 203
            break;

#line 207
        case Event_Update:
            if (ShouldExitFlow())
            {
                TransitionToExit();
                EndFlow();
            }
#line 213
            break;

#line 218
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 228
}

/**
  \brief Popup callback of the sign in prompt: yes opens the system sign in (the state then waits for
         MESSAGE_Memcard_BootFlow_SignedIn); no fails the flow.
  \param popupId  The popup.
  \param index    The option picked (1: yes).
  \param pObject  The StateMemcardPlat that opened the popup.
*/
// 0x82C24B08
#line 232
void StateMemcardPlat::MemcardMessageSignInCallback(int popupId, int index, void *pObject)
{
    StateMemcardPlat *memcardState = static_cast<StateMemcardPlat *>(pObject);

    if (index == 1)
    {
        memcardState->SetFlowState(FLOW_XENON_SIGNIN);
        XenonSystemHudMonitor::SignInUser();
    }
    else
    {
        // No sign in: the operation cannot run.

        memcardState->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
    }
}

} // namespace Flow
} // namespace Sk8

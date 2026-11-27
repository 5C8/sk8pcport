// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateBootFlow: the boot flow state: loads the boot flow module, plays the legal and splash screens, waits
/// for press start, runs the memory card boot flow and then enters the main front end.

#include "statebootflow.h"

#include "be/be.h"
#include "be/be_fe.h"
#include "be/be_online.h"
#include "be/be_profile.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/main/bestate_bootflow.h"
#include "be/bestates/main/bestate_esrb.h"
#include "fe/fe.h"
#include "fe/systemhud.hpp"
#include "main/flow/FlowFactory.h"
#include "main/flow/States/memcard/statememcard.hpp"
#include "main/modules/bootflowmodule.h"
#include "main/modules/gamemodule.h"
#include "net/net.h"
#include "net/NetUtil.h"
#include "net/xbox2/netutil.h"
#include "render/graphicsman.h"

namespace {

// Console variables of the splash screen timings (seconds); only kbFESplash2Timeout is read here (Splash3State).
#line 40
cVarFloatRef kbFESplash1Timeout("FE", "kbFESplash1Timeout", "Splash screen 1 timeout", 8.0, 0.0, 10.0, NULL);
cVarFloatRef kbFEMovieTimeout("FE", "kbFEMovieTimeout", "Intro movie timeout", 3.0, 0.0, 10.0, NULL);
cVarFloatRef kbFESplash2Timeout("FE", "kbFESplash2Timeout", "Splash screen 2 timeout", 4.0, 0.0, 10.0, NULL);

} // namespace

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization (see StateMemcardDeleteFlow).
#line 49
static StateRegObject sRegStateBootFlow(STATE_BootFlow, CreateHelper<StateBootFlow>);

/** \brief Makes the boot flow state: the splash screens are shown unless MESSAGE_EnterBootFlow says not to. */
// 0x82C35000
#line 55
StateBootFlow::StateBootFlow(Manager *manager)
: State(manager), mMemcardBootFlowDone(false), mMemcardContinueWithNoDevice(false), mShowSplashScreens(true), mError(false)
{
}

/**
  \brief Accepts the boot flow request and the end of the memory card boot flow.
  \param msg  The message.
  \return     True for MESSAGE_EnterBootFlow and a MESSAGE_Memcard_Operation_Complete of the boot flow.
*/
// 0x82C35128
#line 62
bool StateBootFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_EnterBootFlow:
            // EnterImpl starts the boot flow.
            return true;

        case MESSAGE_Memcard_Operation_Complete:
        {
            // The memory card boot flow that Splash4State started is over.
            const StateMessage_Memcard_Operation_Complete *complete = static_cast<const StateMessage_Memcard_Operation_Complete *>(msg.get());
            if (complete->mFlowType == EA::Memcard::MEMCARD_BOOTFLOW)
                return true;
            break;
        }
    }

#line 81
    return false;
}

/**
  \brief Handles the memory card messages of the boot flow: the end of the memory card boot flow lets
         MemcardBootFlow go on to the main front end (with the loading skipped when there is no storage
         device); a boot flow request or the end of another memory card flow while booting clears the front
         end's screen states and makes the flow exit.
  \param msg  The message.
  \return     FR_Filtered for the memory card boot flow messages, else FR_NotFiltered.
*/
// 0x82C41EE8
#line 86
FilterResult StateBootFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_Memcard_BootFlow_Complete:
            return FR_Filtered;

        case MESSAGE_Memcard_Operation_Complete:
        {
            const StateMessage_Memcard_Operation_Complete *complete = static_cast<const StateMessage_Memcard_Operation_Complete *>(msg.get());
            if (complete->mFlowType == EA::Memcard::MEMCARD_BOOTFLOW)
            {
                mMemcardBootFlowDone = true;

                // Failed: the player chose to go on without a storage device.
                if (complete->mResult == EA::Memcard::MEMCARD_RESULT_FAIL)
#line 103
                    mMemcardContinueWithNoDevice = true;

                return FR_Filtered;
            }

            // Another memory card flow ended: falls through (handled as a boot flow request).
        }

        case MESSAGE_EnterBootFlow:
        {
            // MemcardBootFlow exits on the next RequestExit.
#line 115
            SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().ClearStates();
            mError = true;
            break;
        }
    }

#line 124
    return FR_NotFiltered;
}

/** \brief Enters the boot flow on MESSAGE_EnterBootFlow (which says whether to show the splash screens): the
    boot flow module is loaded first. */
// 0x82C973B8
#line 129
void StateBootFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));

    switch (msg->mType)
    {
        case MESSAGE_EnterBootFlow:
        {
            // A boot flow without the splash screens goes from SetupState straight to press start.
            mShowSplashScreens = static_cast<const StateMessage_EnterBootFlow *>(msg.get())->mShowSplash;

            TransitionTo(&StateBootFlow::LoadBootFlow);
            break;
        }

        default:
            // AcceptImpl takes nothing else to enter with.
            XCORE_ASSERT(xFAIL);
            TransitionToFail();
            break;
    }
}

/** \brief Entering the boot flow: an online connection is closed, the presence says main menu and the front
    end renders its background. */
// 0x82C52118
#line 150
void StateBootFlow::OnEnterState()
{
    // Back at the boot flow (a sign out, a reboot of the flow): leave the online service.
    if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
    {
        SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().PostEvent(Net::InputEvent_Disconnect());
    }
#line 159
    mPresenceHandler = Net::PushPresence("stateBootFlow");
    if (mPresenceHandler)
    {
        mPresenceHandler->SetPresence(Net::NP_InMainMenu);
    }

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.EnableRenderBackground(true);
}

/** \brief Leaving the boot flow: the background rendering stops and the presence is popped. */
// 0x82C522E8
#line 169
void StateBootFlow::OnLeaveState()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.EnableRenderBackground(false);

    mPresenceHandler = NULL;
}

/** \brief State function that loads the boot flow module (unless it is the active module already), then goes on
    to SetupState once it is active. */
// 0x82C96380
#line 179
void StateBootFlow::LoadBootFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
            // Load the boot flow module unless it runs already.
            if (QueryModule<BootFlowModule>(SK8App->GetActiveModule()) == NULL)
            {
                SK8App->SetNextModule(new BootFlowModule());
            }
            break;

        // Wait for the application manager to switch to it.

#line 196
        case Event_Update:
            if (QueryModule<BootFlowModule>(SK8App->GetActiveModule()) != NULL)
            {
                // Running: wait for the front end next.
                TransitionTo(&StateBootFlow::SetupState);
            }
            break;
    }
#line 214
}

/** \brief State function that waits for the front end's screen templates, then starts the splash screens (the
    legal screen first in the demo; the EA intro movie only in high definition) or, without them, press start. */
// 0x82C95248
#line 218
void StateBootFlow::SetupState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            // The front end comes up (unless it is up already).
            BE::FEBackEnd *feBackEnd = static_cast<BE::FEBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_FE));
            if (feBackEnd->GetFEState() != BE::FEBackEnd::eFE_STATE_IN_FE)
            {
                feBackEnd->SetFEState(BE::FEBackEnd::eFE_STATE_ENTER_FE);
            }
            break;
        }

#line 234
        case Event_Update:
        {
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            if (fe.AreTemplatesRegistered())
            {
                // Nothing on the back-end state stack under the splash screens.
#line 242
                TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_Idle);
#line 245
                if (mShowSplashScreens)
                {
#line 249
                    if (kbEnableDownloadableDEMO)
                    {
                        TransitionTo(&StateBootFlow::SplashLegal);
                    }
                    else if (Render::GfxMan->IsHighDef())
                    {
                        TransitionTo(&StateBootFlow::Splash1State);
                    }
                    else
                    {
                        TransitionTo(&StateBootFlow::Splash2State);
                    }
                }
                else
                {
                    // No splash screens: straight to press start.
                    TransitionTo(&StateBootFlow::Splash4State);
                }
            }
#line 269
            break;
        }
    }
#line 281
}

/** \brief State function of the legal (ESRB) screen of the demo, then the intro movies. */
// 0x82C8CFF8
#line 285
void StateBootFlow::SplashLegal(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            be.PushState(FE::eSk8HUDState_ESRB);
            break;
        }

        // Once the legal screen is done: the EA intro movie in high definition, else the
        // skate intro movie.

#line 300
        case Event_Update:
        {
            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_ESRB *esrb = static_cast<BackEndState_ESRB *>(be.GetBackEndState(FE::eSk8HUDState_ESRB));

            if (esrb->IsDone())
            {
                be.PopState();
                if (Render::GfxMan->IsHighDef())
                {
                    TransitionTo(&StateBootFlow::Splash1State);
                }
                else
                {
                    TransitionTo(&StateBootFlow::Splash2State);
                }
            }
#line 330
            break;
        }

        case Event_RequestExit:
#line 333
            TransitionToExit();
            break;
    }
#line 342
}

/** \brief State function of the EA intro movie: plays it (back-end movie player state), then the skate intro. */
// 0x82C89600
#line 346
void StateBootFlow::Splash1State(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            sBEStateInfo beInfo;
            beInfo.mSubState = FE::eMovie_EA_Intro;

            mMovieInitialized = false;
            be.PushState(FE::eSk8HUDState_MoviePlayer, beInfo);
            break;
        }

        // The movie is over once it went from initialized to done.

#line 364
        case Event_Update:
        {
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            if (fe.GetMoviePlayer().GetMovieState() == FE::FEMoviePlayer::eMovieState_Initialized)
                mMovieInitialized = true;

            if (mMovieInitialized)
            {
                if (fe.GetMoviePlayer().GetMovieState() == FE::FEMoviePlayer::eMovieState_Done)
                {
                    // Over: the skate intro movie.
                    TransitionTo(&StateBootFlow::Splash2State);
                }
            }
            break;
        }

        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 390
}

/** \brief State function of the skate intro movie, then press start. */
// 0x82C83358
#line 395
void StateBootFlow::Splash2State(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            mMovieInitialized = false;

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();

            sBEStateInfo beInfo;
            beInfo.mSubState = FE::eMovie_Skate_EA_Intro;
            be.PushState(FE::eSk8HUDState_MoviePlayer, beInfo);
            break;
        }

        // The movie is over once it went from initialized to done.

#line 414
        case Event_Update:
        {
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            if (fe.GetMoviePlayer().GetMovieState() == FE::FEMoviePlayer::eMovieState_Initialized)
                mMovieInitialized = true;

            if (mMovieInitialized)
            {
                if (fe.GetMoviePlayer().GetMovieState() == FE::FEMoviePlayer::eMovieState_Done)
                {
                    // Over: press start.
                    TransitionTo(&StateBootFlow::Splash4State);
                }
            }
            break;
        }

        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 440
}

/** \brief State function of a timed splash screen (the boot flow back-end state's legal step), then press start;
    no state goes to it. */
// 0x82C83478
#line 445
void StateBootFlow::Splash3State(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            sBEStateInfo bestate;
            bestate.mSubState = BackEndState_BootFlow::eBootStates_Legal;
            TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_BootFlow, bestate);
            break;
        }

#line 461
        case Event_Update:
            // Shown for kbFESplash2Timeout seconds.
            if (GetSecondsInState() >= kbFESplash2Timeout)
            {
                TransitionTo(&StateBootFlow::Splash4State);
            }
            break;

        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 480
}

/**
  \brief State function of press start. On entering it the game module starts loading behind the screen (and a
         game invite accepted from the dashboard locks the invited player's controller). Once press start is
         cleared (or at once for a cached game invite) the profile is reset and the memory card boot flow runs as
         the sub state (the demo has none: straight to the main front end).
*/
// 0x82C7E0B0
#line 485
void StateBootFlow::Splash4State(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            sBEStateInfo bestate;
            bestate.mSubState = BackEndState_BootFlow::eBootStates_PressStart;
            TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_BootFlow, bestate);

            // A game invite accepted before the game started: the invited player is the controlling player.
            if (Net::IsPendingGameInviteCachedByBE())
            {
                BE::OnlineBackEnd *online = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
                XenonSystemHudMonitor::Reset();
                SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetControllerManager().LockControllerPort(online->mGameInvite.mUserIndex);
                XenonSystemHudMonitor::SetUserIndex(online->mGameInvite.mUserIndex);
                XenonSystemHudMonitor::SetPastSplash(true);
                XenonSystemHudMonitor::InitSignedInUsers();
            }

            // Load the game module while press start is up (unless it is loaded or loading).

#line 508
            if (QueryModule<GameModule>(SK8App->GetActiveModule()) == NULL && QueryModule<GameModule>(SK8App->GetNextModule()) == NULL)
            {
                SK8App->SetNextModule(new (kMemCategory_System, "GameModule", 1) GameModule());
            }
            break;
        }

#line 521
        case Event_Update:
            // A cached game invite skips press start.
            if (Net::IsPendingGameInviteCachedByBE())
            {
                StateMemcard *memcard = GetState<StateMemcard>();
                XCORE_ASSERT(memcard);

                mMemcardBootFlowDone = false;
                memcard->DoMemcardFlow(EA::Memcard::MEMCARD_BOOTFLOW, NULL);
                TransitionToSubState(&StateBootFlow::MemcardBootFlow, memcard);
            }
            else
            {
                StateManagerBackEnd &be = TheBackEndStateManager::Instance();
                BackEndState_BootFlow *bootFlow = static_cast<BackEndState_BootFlow *>(be.GetBackEndState(FE::eSk8HUDState_BootFlow));
                if (bootFlow->PressStartCleared())
                {
                    EA::Memcard::MemcardManager::Get()->SetProcessingBootFlow(true);    // the memory card boot flow comes
#line 542
                    static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE))->ResetProfile();
#line 545
                    // The player who pressed start is the controlling player.
                    XenonSystemHudMonitor::SetUserIndex(SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetControllerManager().GetLockedControllerPort());
                    XenonSystemHudMonitor::SetPastSplash(true);
#line 550
                    XenonSystemHudMonitor::InitSignedInUsers();

                    // The demo has no memory card boot flow.
                    if (kbEnableDownloadableDEMO)
                    {
                        TransitionTo(&StateBootFlow::MainFEState);
                    }
                    else
                    {
#line 559
                        StateMemcard *memcard = GetState<StateMemcard>();
                        XCORE_ASSERT(memcard);

                        mMemcardBootFlowDone = false;
                        memcard->DoMemcardFlow(EA::Memcard::MEMCARD_BOOTFLOW, NULL);
                        TransitionToSubState(&StateBootFlow::MemcardBootFlow, memcard);
                    }
                }
            }
            break;

        case Event_RequestExit:
#line 572
            TransitionToExit();
            break;
    }
#line 581
}

/** \brief State function while the memory card boot flow runs as the sub state: the main front end follows once
    it is done (FilterImpl); a failed boot (FilterImpl set mError) exits on RequestExit. */
// 0x82C793F0
#line 585
void StateBootFlow::MemcardBootFlow(EventType event)
{
    switch (event)
    {
#line 599
        case Event_Update:
            // FilterImpl saw the memory card boot flow end.
            if (mMemcardBootFlowDone)
            {
                TransitionTo(&StateBootFlow::MainFEState);
            }
            break;

        case Event_RequestExit:
            // Only after an error (FilterImpl).
            if (mError)
            {
                mError = false;
                TransitionToExit();
            }
            break;
    }
}

/** \brief State function that ends the boot flow: sends MESSAGE_EnterMainFE (skipping the loading screen when
    the player goes on without a storage device or is not signed in). */
// 0x82C72650
#line 626
void StateBootFlow::MainFEState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            // The flow manager takes the message (a Net::Ptr holds it).
            StateMessage_EnterMainFE *message = new StateMessage_EnterMainFE();

            if (mMemcardContinueWithNoDevice)
            {
                message->mSkipLoading = true;
                EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
            }
            else
                message->mSkipLoading = !XenonSystemHudMonitor::IsCurrentUserSignedIn(false);

            GetManager().SendMessage(message);
            break;
        }

#line 656
        case Event_RequestExit:
            // The flow manager leaves the boot flow for the main front end.
            TransitionToExit();
            break;
    }
#line 667
}

/** \brief State function that leaves the boot flow for the debug front end (no state goes to it). */
// 0x82C727F0
#line 671
void StateBootFlow::DebugFEState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 678
            GetManager().SendMessage(new StateMessage_EnterDebugFE());
            break;

#line 692
        case Event_RequestExit:
            // The flow manager leaves the boot flow for the debug front end.
            TransitionToExit();
            break;
    }
#line 702
}

} // namespace Flow
} // namespace Sk8

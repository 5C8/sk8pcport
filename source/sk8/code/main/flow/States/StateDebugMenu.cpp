// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateDebugMenu: the debug front end flow state: loads the front end and the DebugFE module, and runs the
/// online test flows (sign in, play now, upload, download, ...) the debug menus request.

#include "statedebugmenu.h"

#include "StateOnlineAdidas.h"
#include "StateOnlineDownload.h"
#include "StateOnlinePlayNow.h"
#include "StateOnlineRecipe.h"
#include "StateOnlineSignIn.h"
#include "StateOnlineSkateTV.h"
#include "StateOnlineUpload.h"
#include "fe/fe.h"
#include "main/flow/FlowFactory.h"
#include "main/flow/States/memcard/statememcard.hpp"
#include "main/modules/debugfe.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "net/NetUtil.h"

namespace {

// Time step (milliseconds, one 60 Hz frame) the front end is updated with while it registers its templates.
enum { kLoadFEUpdateTimeMs = 16 };

} // namespace

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization.
#line 29
static StateRegObject sRegStateDebugMenu(STATE_DebugFE, CreateHelper<StateDebugMenu>);

/**
  \brief Makes the debug menu state: busy (not idle) until the online debug front end runs.
  \param manager  The flow manager.
*/
// 0x82C351E0
#line 33
StateDebugMenu::StateDebugMenu(Manager *manager)
: State(manager), mIsIdle(false)
{
    // No presence until OnEnterState.
}

/**
  \brief Accepts the debug front end request.
  \param msg  The message.
  \return     True for MESSAGE_EnterDebugFE.
*/
// 0x82C352F8
#line 41
bool StateDebugMenu::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return msg->mType == MESSAGE_EnterDebugFE;
#line 53
}

/**
  \brief Starts the online flows the debug menus request, each as a sub state that OnlineTestState waits for:
         MESSAGE_EnterOnline signs in (or goes straight to the online debug front end when connected); the
         others need the online debug front end to be idle and are queued until it is.
  \param msg  The message.
  \return     FR_Filtered when a flow started, FR_Queue to retry later, else FR_NotFiltered.
*/
// 0x82C98D50
#line 57
FilterResult StateDebugMenu::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_EnterOnline:
        {
            StatePrintHelper(this).Print("FLOW: StateDebugMenu:: FilterImpl MESSAGE_EnterOnline\n");
            const StateMessage_EnterOnline *enterOnline = static_cast<const StateMessage_EnterOnline *>(msg.get());
            if (QueryModule<DebugFE>(SK8App->GetActiveModule()) != NULL)
            {
                if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
                {
                    TransitionTo(&StateDebugMenu::OnlineDebugFEState);
                }
                else
                {
                    StateOnlineSignIn *signIn = GetState<StateOnlineSignIn>();
                    signIn->DoSignIn(enterOnline->mSilentLogin, true);
                    TransitionToSubState(&StateDebugMenu::OnlineTestState, signIn);
                }
                return FR_Filtered;
            }

            // The DebugFE module is still loading.
#line 81
            return FR_Queue;
        }

        case MESSAGE_Adidas:
        {
#line 87
            if (mIsIdle)
            {
                // Fetch the key of the Adidas offer in the message's slot.
                StateOnlineAdidas *adidas = GetState<StateOnlineAdidas>();
                XCORE_ASSERT(adidas);

#line 94
                adidas->GetAdidasKey(static_cast<const StateMessage_AdidasOffer *>(msg.get())->mSlot);

                TransitionToSubState(&StateDebugMenu::OnlineTestState, adidas);

                return FR_Filtered;
            }
            return FR_Queue;
        }

        case MESSAGE_UploadFile:
        {
#line 108
            if (mIsIdle)
            {
                const StateMessage_UploadFile *uploadFile = static_cast<const StateMessage_UploadFile *>(msg.get());

                StateOnlineUpload *upload = GetState<StateOnlineUpload>();
                XCORE_ASSERT(upload);

                upload->DoFileUpload(uploadFile->mUploadable);
                TransitionToSubState(&StateDebugMenu::OnlineTestState, upload);

                return FR_Filtered;
            }
            return FR_Queue;
        }

        case MESSAGE_DownloadContent:
        {
#line 128
            if (mIsIdle)
            {
                const StateMessage_DownloadContent *downloadContent = static_cast<const StateMessage_DownloadContent *>(msg.get());
                StateOnlineDownload *download = GetState<StateOnlineDownload>();
                XCORE_ASSERT(download);

                download->DoFileDownload(downloadContent->mContentType, downloadContent->mContentSlot, downloadContent->mDownloadable);
                TransitionToSubState(&StateDebugMenu::OnlineTestState, download);

                return FR_Filtered;
            }
            return FR_Queue;
        }

        case MESSAGE_UploadRecipe:
        {
#line 147
            if (mIsIdle)
            {
                // Upload the current skater's recipe.
                StateOnlineRecipe *recipe = GetState<StateOnlineRecipe>();
                XCORE_ASSERT(recipe);

                recipe->DoUploadRecipe();
                TransitionToSubState(&StateDebugMenu::OnlineTestState, recipe);
                return FR_Filtered;
            }
            return FR_Queue;
        }

        case MESSAGE_EnterOnlineGame:
        {
            // The text names StateSmartPhone, where this handler was copied from.
#line 166
            if (mIsIdle)
            {
                StatePrintHelper(this).Print("INFO:: StateSmartPhone::MESSAGE_EnterOnlineGame (PlayNow) \n");

                const StateMessage_EnterOnlineGame *enterGame = static_cast<const StateMessage_EnterOnlineGame *>(msg.get());

#line 172
                StateOnlinePlayNow *playNow = GetState<StateOnlinePlayNow>();
                XCORE_ASSERT(playNow);
                if (enterGame->mIsQuickMatch)
                {
                    playNow->DoQuickMatch(enterGame->mWorldFile.c_str(), enterGame->mDevVersion, true);
                }
                else
                {
                    playNow->DoPlayNow(enterGame->mChallengeType, enterGame->mChallengeKey, enterGame->mIsPrivate,
                                       enterGame->mIsRanked, enterGame->mWorldFile.c_str(), enterGame->mDevVersion);
                }

                // PlayNow joins or hosts the game; OnlineTestState waits for it.
#line 185
                TransitionToSubState(&StateDebugMenu::OnlineTestState, playNow);

                return FR_Filtered;
            }
            return FR_Queue;
        }

        case MESSAGE_FindAndWatchGame:
        {
#line 197
            if (mIsIdle)
            {
                StatePrintHelper(this).Print("INFO:: StateSmartPhone::MESSAGE_FindAndWatchGame \n");

                const StateMessage_FindAndWatchGame *findAndWatch = static_cast<const StateMessage_FindAndWatchGame *>(msg.get());
                SkateOnlineSkateTV *skateTV = GetState<SkateOnlineSkateTV>();
                XCORE_ASSERT(skateTV);
                skateTV->DoFindAndWatchGame(findAndWatch->mFilter);
                TransitionToSubState(&StateDebugMenu::OnlineTestState, skateTV);

                return FR_Filtered;
            }
            return FR_Queue;
        }

        case MESSAGE_Memcard_Start_Flow:
        {
            // Memory card test from the debug menus: no file is passed on, and the message is not filtered.
#line 218
            StateMemcard *memcard = GetState<StateMemcard>();
            memcard->DoMemcardFlow(static_cast<const StateMessage_Memcard_Start_Flow *>(msg.get())->mEntryState, NULL);
            TransitionToSubState(&StateDebugMenu::MemcardFEState, memcard);
            break;
        }
    }

#line 226
    return FR_NotFiltered;
}

/** \brief Enters the debug front end on MESSAGE_EnterDebugFE: the front end is loaded first. */
// 0x82C6C0A8
#line 231
void StateDebugMenu::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_EnterDebugFE:
        {
            StatePrintHelper(this).Print("FLOW: StateDebugMenu:: EnterImpl MESSAGE_EnterDebugFE\n");
            TransitionTo(&StateDebugMenu::LoadFEState);
            break;
        }

        default:
            // AcceptImpl takes nothing else to enter with.
            XCORE_ASSERT(xFAIL);
            TransitionToFail();
            break;
    }
}

/** \brief Entering the debug front end: the presence says main menu. */
// 0x82C523E0
#line 248
void StateDebugMenu::OnEnterState()
{
    mPresenceHandler = Net::PushPresence("StateDebugMenu");
    if (mPresenceHandler)
    {
        mPresenceHandler->SetPresence(Net::NP_InMainMenu);
    }
}

/** \brief Leaving the debug front end: the presence is popped. */
// 0x82C52508
#line 258
void StateDebugMenu::OnLeaveState()
{
    mPresenceHandler = NULL;
}

/**
  \brief State function that updates the front end until its screen templates are registered, then loads the
         DebugFE module.
  \param event  The flow event.
*/
// 0x82C631E8
#line 265
void StateDebugMenu::LoadFEState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("FLOW: StateDebugMenu:: enter LoadFEState\n");

            break;
        }

        case Event_Update:
        {
            // No module updates the front end yet: do it here.
#line 280
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            fe.Update(kLoadFEUpdateTimeMs);

            if (fe.AreTemplatesRegistered())
            {
                // The debug menus need the screen templates.
#line 289
                TransitionTo(&StateDebugMenu::LoadDebugFEState);
            }

            break;
        }

        case Event_RequestExit:
            TransitionToExit();

            break;

        case Event_Exit:
        {
#line 300
            StatePrintHelper(this).Print("FLOW: StateDebugMenu:: exit LoadFEState\n");
            break;
        }
    }
}

/**
  \brief State function that makes the DebugFE module the next app module (unless it runs already), then goes
         on to DebugFEState once it is active.
  \param event  The flow event.
*/
// 0x82C525A0
#line 308
void StateDebugMenu::LoadDebugFEState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("FLOW: StateDebugMenu:: enter LoadDebugFEState\n");
            if (QueryModule<DebugFE>(SK8App->GetActiveModule()) == NULL)
            {
                SK8App->SetNextModule(new DebugFE);
            }
            break;
        }

        case Event_Update:
        {
            // Wait for the app manager to switch modules.
#line 327
            if (QueryModule<DebugFE>(SK8App->GetActiveModule()) != NULL)
            {
                TransitionTo(&StateDebugMenu::DebugFEState);
            }
            break;
        }

        case Event_RequestExit:
#line 335
            TransitionToExit();
            break;

        case Event_Exit:
        {
#line 340
            StatePrintHelper(this).Print("FLOW: StateDebugMenu:: exit LoadDebugFEState\n");
            break;
        }
    }
}

/**
  \brief State function of the running debug front end (offline): the DebugFE module's menus do the work.
  \param event  The flow event.
*/
// 0x82C42078
#line 348
void StateDebugMenu::DebugFEState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 354
            StatePrintHelper(this).Print("FLOW: StateDebugMenu:: enter DebugFEState\n");
            break;

        case Event_RequestExit:
#line 369
            TransitionToExit();
            break;

        case Event_Exit:
#line 374
            StatePrintHelper(this).Print("FLOW: StateDebugMenu:: exit DebugFEState\n");
            break;
    }
}

/**
  \brief State function of the online debug front end: the DebugFE module shows "Online" and the state is idle,
         so FilterImpl starts the online flows the menus request.
  \param event  The flow event.
*/
// 0x82C42110
#line 382
void StateDebugMenu::OnlineDebugFEState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("FLOW: StateDebugMenu:: enter OnlineDebugFEState\n");
            DebugFE *debugFE = QueryModule<DebugFE>(SK8App->GetActiveModule());
            if (debugFE)
            {
                debugFE->SetOnlineStatus("Online");
            }
            mIsIdle = true;
            break;
        }

        case Event_RequestExit:
#line 410
            TransitionToExit();
            break;

        case Event_Exit:
        {
#line 415
            StatePrintHelper(this).Print("FLOW: StateDebugMenu:: exit OnlineDebugFEState\n");
            mIsIdle = false;
            break;
        }
    }
}

/**
  \brief State function that waits for the online flow FilterImpl started (a sub state), then returns to the
         online debug front end.
  \param event  The flow event.
*/
// 0x82C42200
#line 424
void StateDebugMenu::OnlineTestState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("FLOW: StateDebugMenu:: enter OnlineTestState\n");
            break;
        }

        case Event_SubstateExit:
#line 435
            TransitionTo(&StateDebugMenu::OnlineDebugFEState);
            break;

        case Event_RequestExit:
#line 446
            TransitionToExit();
            break;

        case Event_Exit:
        {
#line 451
            StatePrintHelper(this).Print("FLOW: StateDebugMenu:: exit OnlineTestState\n");
            break;
        }
    }
}

/**
  \brief State function that waits for the memory card flow FilterImpl started (a sub state), then returns to
         the debug front end.
  \param event  The flow event.
*/
// 0x82C422E0
#line 459
void StateDebugMenu::MemcardFEState(EventType event)
{
    switch (event)
    {
        case Event_SubstateExit:
#line 469
            TransitionTo(&StateDebugMenu::DebugFEState);
            break;

        case Event_RequestExit:
#line 480
            TransitionToExit();
            break;
    }
}

} // namespace Flow
} // namespace Sk8

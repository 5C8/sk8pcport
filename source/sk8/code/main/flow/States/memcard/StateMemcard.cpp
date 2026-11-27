// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcard: starts the flow state of a memory card operation as its sub state.

#include "statememcard.hpp"

#include "statememcardautoloadflow.hpp"
#include "statememcardautosaveflow.hpp"
#include "statememcardbootflow.hpp"
#include "statememcardchangedeviceflow.hpp"
#include "statememcarddeleteflow.hpp"
#include "statememcarddeleteprofileanddataflow.hpp"
#include "statememcardfindentryflow.hpp"
#include "statememcardloadallheadersflow.hpp"
#include "statememcardloadallmediathumbconversionflow.hpp"
#include "statememcardloadallreplayheadersflow.hpp"
#include "statememcardloadflow.hpp"
#include "statememcardonlinefootageloadflow.hpp"
#include "statememcardonlinefootagesaveflow.hpp"
#include "statememcardonlinephotoloadflow.hpp"
#include "statememcardonlinephotosaveflow.hpp"
#include "statememcardphotoloadflow.hpp"
#include "statememcardphotosaveflow.hpp"
#include "statememcardreplayloadflow.hpp"
#include "statememcardreplaysaveflow.hpp"
#include "statememcardsaveflow.hpp"

namespace Sk8 {
namespace Flow {

#line 36
/**
  \brief Makes the memory card state, with no operation and no flow state.
  \param manager  The flow manager that owns the state.
*/
// 0x82C20EC8
StateMemcard::StateMemcard(Manager *manager)
    : State(manager),
      mEntryState(EA::Memcard::MEMCARD_NONE)
{
    ResetFlowState();
}

/** \brief Starts memory card operation memcardEntryState on file: its flow state runs as the sub state. */
// 0x82C84720
void StateMemcard::DoMemcardFlow(EA::Memcard::MemcardEntryState memcardEntryState, EA::Memcard::IMemcardFile *file)
{
    const bool started = StartFlow();
    mEntryState = memcardEntryState;    // after StartFlow: its DefaultData clears mEntryState
    mCurrentFile = file;
    if (started) {
        SetFlowState(FLOW_RUNNING_SUBSTATE);
        XCORE_ASSERT(EA::Memcard::MemcardManager::Get());
        EA::Memcard::MemcardManager::Get()->OnStartFlow();
        EA::Memcard::MemcardManager::Get()->ShowMessages(true);

        switch (memcardEntryState)
        {
            // Each operation's flow state is prepared, then run as the sub state.
            case EA::Memcard::MEMCARD_BOOTFLOW:
            {
                StateMemcardBootFlow *bootFlow = GetState<StateMemcardBootFlow>();
                XCORE_ASSERT(bootFlow);

                bootFlow->DoBootFlow();
                TransitionToSubState(&StateMemcard::MemcardBootFlow, bootFlow);
                break;
            }

            case EA::Memcard::MEMCARD_REPLAY_SAVE:
            {
                StateMemcardReplaySaveFlow *saveFlow = GetState<StateMemcardReplaySaveFlow>();
                XCORE_ASSERT(saveFlow);

                saveFlow->DoSaveFlow(file);
                TransitionToSubState(&StateMemcard::MemcardSaveFlow, saveFlow);
                break;
            }

            case EA::Memcard::MEMCARD_PHOTO_SAVE:
            {
                StateMemcardPhotoSaveFlow *saveFlow = GetState<StateMemcardPhotoSaveFlow>();
                XCORE_ASSERT(saveFlow);

                saveFlow->DoSaveFlow(file);
                TransitionToSubState(&StateMemcard::MemcardSaveFlow, saveFlow);
                break;
            }

            case EA::Memcard::MEMCARD_ONLINEPHOTO_SAVE:
            {
                StateMemcardOnlinePhotoSaveFlow *saveFlow = GetState<StateMemcardOnlinePhotoSaveFlow>();
                XCORE_ASSERT(saveFlow);

                saveFlow->DoSaveFlow(file);
                TransitionToSubState(&StateMemcard::MemcardSaveFlow, saveFlow);
                break;
            }

            case EA::Memcard::MEMCARD_ONLINEFOOTAGE_SAVE:
            {
                StateMemcardOnlineFootageSaveFlow *saveFlow = GetState<StateMemcardOnlineFootageSaveFlow>();
                XCORE_ASSERT(saveFlow);

                saveFlow->DoSaveFlow(file);
                TransitionToSubState(&StateMemcard::MemcardSaveFlow, saveFlow);
                break;
            }

            case EA::Memcard::MEMCARD_MUSICPLAYER_SAVE:
            {
                StateMemcardSaveFlow *saveFlow = GetState<StateMemcardSaveFlow>();
                XCORE_ASSERT(saveFlow);
                saveFlow->SetFlowType(EA::Memcard::MEMCARD_MUSICPLAYER_SAVE);

                saveFlow->DoSaveFlow(file);
                TransitionToSubState(&StateMemcard::MemcardSaveFlow, saveFlow);
                break;
            }

            case EA::Memcard::MEMCARD_NEWSKATER_SAVE:
            {
                EA::Memcard::MemcardManager::Get()->SetAutosaveDefault();   // a new skater starts with autosave off

                StateMemcardSaveFlow *saveFlow = GetState<StateMemcardSaveFlow>();
                XCORE_ASSERT(saveFlow);
                saveFlow->SetFlowType(EA::Memcard::MEMCARD_NEWSKATER_SAVE);

                saveFlow->DoSaveFlow(file);
                TransitionToSubState(&StateMemcard::MemcardSaveFlow, saveFlow);
                break;
            }

            case EA::Memcard::MEMCARD_OPTIONS_SAVE:
            {
                StateMemcardSaveFlow *saveFlow = GetState<StateMemcardSaveFlow>();
                XCORE_ASSERT(saveFlow);
                saveFlow->SetFlowType(EA::Memcard::MEMCARD_OPTIONS_SAVE);

                saveFlow->DoSaveFlow(file);
                TransitionToSubState(&StateMemcard::MemcardSaveFlow, saveFlow);
                break;
            }

            case EA::Memcard::MEMCARD_SAVE:
            {
                StateMemcardSaveFlow *saveFlow = GetState<StateMemcardSaveFlow>();
                XCORE_ASSERT(saveFlow);
                saveFlow->SetFlowType(EA::Memcard::MEMCARD_SAVE);

                saveFlow->DoSaveFlow(file);
                TransitionToSubState(&StateMemcard::MemcardSaveFlow, saveFlow);
                break;
            }

            case EA::Memcard::MEMCARD_AUTO_SAVE:
            {
                StateMemcardAutoSaveFlow *autoSaveFlow = GetState<StateMemcardAutoSaveFlow>();
                XCORE_ASSERT(autoSaveFlow);

                autoSaveFlow->DoAutoSaveFlow();
                TransitionToSubState(&StateMemcard::MemcardAutoSaveFlow, autoSaveFlow);
                break;
            }

            case EA::Memcard::MEMCARD_LOAD:
            {
                StateMemcardLoadFlow *loadFlow = GetState<StateMemcardLoadFlow>();
                XCORE_ASSERT(loadFlow);

                loadFlow->DoLoadFlow(file);
                TransitionToSubState(&StateMemcard::MemcardLoadFlow, loadFlow);
                break;
            }

            case EA::Memcard::MEMCARD_REPLAY_LOAD:
            {
                StateMemcardReplayLoadFlow *loadFlow = GetState<StateMemcardReplayLoadFlow>();
                XCORE_ASSERT(loadFlow);

                loadFlow->DoLoadFlow(file);
                TransitionToSubState(&StateMemcard::MemcardLoadFlow, loadFlow);
                break;
            }

            case EA::Memcard::MEMCARD_PHOTO_LOAD:
            {
                StateMemcardPhotoLoadFlow *loadFlow = GetState<StateMemcardPhotoLoadFlow>();
                XCORE_ASSERT(loadFlow);

                loadFlow->DoLoadFlow(file);
                TransitionToSubState(&StateMemcard::MemcardLoadFlow, loadFlow);
                break;
            }

            case EA::Memcard::MEMCARD_ONLINEPHOTO_LOAD:
            {
                StateMemcardOnlinePhotoLoadFlow *loadFlow = GetState<StateMemcardOnlinePhotoLoadFlow>();
                XCORE_ASSERT(loadFlow);

                loadFlow->DoLoadFlow(file);
                TransitionToSubState(&StateMemcard::MemcardLoadFlow, loadFlow);
                break;
            }
            case EA::Memcard::MEMCARD_ONLINEFOOTAGE_LOAD:
            {
                StateMemcardOnlineFootageLoadFlow *loadFlow = GetState<StateMemcardOnlineFootageLoadFlow>();
                XCORE_ASSERT(loadFlow);

                loadFlow->DoLoadFlow(file);
                TransitionToSubState(&StateMemcard::MemcardLoadFlow, loadFlow);
                break;
            }
            case EA::Memcard::MEMCARD_LOAD_ALL_HEADERS:
            {
                StateMemcardLoadAllHeadersFlow *loadFlow = GetState<StateMemcardLoadAllHeadersFlow>();
                XCORE_ASSERT(loadFlow);

                loadFlow->DoLoadAllHeadersFlow(file);
                TransitionToSubState(&StateMemcard::MemcardLoadFlow, loadFlow);
                break;
            }
            case EA::Memcard::MEMCARD_CHANGE_SKATER:
            {
                StateMemcardLoadAllHeadersFlow *loadFlow = GetState<StateMemcardLoadAllHeadersFlow>();
                XCORE_ASSERT(loadFlow);

                loadFlow->DoChangeSkatersLoadAllHeadersFlow(file);
                TransitionToSubState(&StateMemcard::MemcardLoadFlow, loadFlow);
                break;
            }
            case EA::Memcard::MEMCARD_LOAD_ALL_MEDIA_THUMB_CONVERSION:
            {
                StateMemcardLoadAllMediaThumbConversionFlow *loadAllMediaFlow = GetState<StateMemcardLoadAllMediaThumbConversionFlow>();
                XCORE_ASSERT(loadAllMediaFlow);

                loadAllMediaFlow->DoLoadAllHeadersFlow(file);
                TransitionToSubState(&StateMemcard::MemcardLoadFlow, loadAllMediaFlow);
                break;
            }

            case EA::Memcard::MEMCARD_LOAD_ALL_REPLAY_HEADERS:
            {
                StateMemcardLoadAllReplayHeadersFlow *loadAllReplayHeadersFlow = GetState<StateMemcardLoadAllReplayHeadersFlow>();
                XCORE_ASSERT(loadAllReplayHeadersFlow);

                loadAllReplayHeadersFlow->DoLoadAllHeadersFlow(file);
                TransitionToSubState(&StateMemcard::MemcardLoadFlow, loadAllReplayHeadersFlow);
                break;
            }

            case EA::Memcard::MEMCARD_AUTO_LOAD:
            {
                StateMemcardAutoLoadFlow *autoLoadFlow = GetState<StateMemcardAutoLoadFlow>();
                XCORE_ASSERT(autoLoadFlow);

                autoLoadFlow->DoAutoLoadFlow();
                TransitionToSubState(&StateMemcard::MemcardAutoLoadFlow, autoLoadFlow);
                break;
            }

            case EA::Memcard::MEMCARD_FIND_ENTRY:
            {
                StateMemcardFindEntryFlow *findEntryFlow = GetState<StateMemcardFindEntryFlow>();
                XCORE_ASSERT(findEntryFlow);

                findEntryFlow->DoFindEntryFlow(file);
                TransitionToSubState(&StateMemcard::MemcardFindEntryFlow, findEntryFlow);
                break;
            }

            case EA::Memcard::MEMCARD_FIND_ALL_ENTRY:
            {
                StateMemcardFindEntryFlow *findEntryFlow = GetState<StateMemcardFindEntryFlow>();
                XCORE_ASSERT(findEntryFlow);

                findEntryFlow->DoFindAllEntryFlow(file);
                TransitionToSubState(&StateMemcard::MemcardFindEntryFlow, findEntryFlow);
                break;
            }

            case EA::Memcard::MEMCARD_DELETE:
            {
                StateMemcardDeleteFlow *deleteFlow = GetState<StateMemcardDeleteFlow>();
                XCORE_ASSERT(deleteFlow);

                deleteFlow->DoDeleteFlow(file);
                TransitionToSubState(&StateMemcard::MemcardDeleteflow, deleteFlow);
                break;
            }

            case EA::Memcard::MEMCARD_DELETE_PROFILE_AND_DATA:
            {
                StateMemcardDeleteProfileAndDataFlow *deleteFlow = GetState<StateMemcardDeleteProfileAndDataFlow>();
                XCORE_ASSERT(deleteFlow);

                deleteFlow->DoDeleteFlow(file);
                TransitionToSubState(&StateMemcard::MemcardDeleteflow, deleteFlow);
                break;
            }

            case EA::Memcard::MEMCARD_CHANGE_DEVICE:
            {
                StateMemcardChangeDeviceFlow *devicechange = GetState<StateMemcardChangeDeviceFlow>();
                XCORE_ASSERT(devicechange);

                devicechange->DoChangeDeviceFlow();
                TransitionToSubState(&StateMemcard::MemcardLoadFlow, devicechange);
                break;
            }

            default:
                TransitionToExit();
                break;
        }
    }
    else
    {
        // The memory card is disabled: StartFlow has set the flow to exit, so the local
        // flow ends the state and reports the operation as complete (EndFlow) on its
        // first update.
        // The memory card manager is not told of the flow, and the flow state stays
        // FLOW_NONE.
        TransitionTo(&StateMemcard::MemcardLocalFlow);
    }
}

/** \brief Nothing to do when the state is entered. */
// 0x82C21040
void StateMemcard::OnEnterState()
{
}

/** \brief Accepts the messages that start a memory card flow.
    \return True for MESSAGE_Memcard_BootFlow and MESSAGE_Memcard_Start_Flow. */
// 0x82C35D10
bool StateMemcard::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_Memcard_BootFlow:
        case MESSAGE_Memcard_Start_Flow:
            // FilterImpl handles both: it starts the boot flow, and a flow started
            // through DoMemcardFlow needs nothing more.
            return true;
    }

    return false;
}

/**
  \brief Handles the memory card messages: a boot flow request starts the boot flow.
  \param msg  The message.
  \return     FR_Filtered for MESSAGE_Memcard_BootFlow and MESSAGE_Memcard_Start_Flow, else FR_NotFiltered.
*/
// 0x82C64448
FilterResult StateMemcard::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_Memcard_BootFlow:
        {
            // Handled here rather than through Accept and Enter: the boot flow starts at once.
            StateMemcardBootFlow *bootFlow = GetState<StateMemcardBootFlow>();
            XCORE_ASSERT(bootFlow);

            bootFlow->DoBootFlow();
            TransitionToSubState(&StateMemcard::MemcardBootFlow, bootFlow);
            return FR_Filtered;
        }

        case MESSAGE_Memcard_Start_Flow:
            return FR_Filtered;
    }

    return FR_NotFiltered;
}

#line 390
/** \brief Nothing to do with the message the state is entered with. */
// 0x82C21048
void StateMemcard::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
}

// The state functions below wait for the flow state of the operation (the sub state); they yield the
// thread while it runs and reset the flow when the state is left.

#line 396
/** \brief State function while the boot flow runs. */
// 0x82C43230
void StateMemcard::MemcardBootFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
            StatePrintHelper(this).Print("Entering memcard bootflow...\n");
            break;

        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Update:
            ThreadSleep();
            break;

        case Event_Exit:
            ResetFlowState();
            break;
    }
}

#line 437
/** \brief State function while a save flow runs. */
// 0x82C43318
void StateMemcard::MemcardSaveFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
            StatePrintHelper(this).Print("Entering memcard saveflow...\n");
            break;

        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Update:
            ThreadSleep();
            break;

        case Event_Exit:
            ResetFlowState();
            break;
    }
}

#line 477
/** \brief State function while the auto save flow runs. */
// 0x82C43400
void StateMemcard::MemcardAutoSaveFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
            StatePrintHelper(this).Print("Entering memcard auto save flow...\n");
            break;

        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Update:
            ThreadSleep();
            break;

        case Event_Exit:
            ResetFlowState();
            break;
    }
}

#line 517
/** \brief State function while a load flow runs (also the header loads and the device change). */
// 0x82C434E8
void StateMemcard::MemcardLoadFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
            StatePrintHelper(this).Print("Entering memcardload flow...\n");
            break;

        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Update:
            ThreadSleep();
            break;

        case Event_Exit:
            ResetFlowState();
            break;
    }
}

#line 557
/** \brief State function for the load all headers flow (no operation starts it). */
// 0x82C435D0
void StateMemcard::MemcardLoadAllHeadersFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
            StatePrintHelper(this).Print("Entering memcard load all headers flow...\n");
            break;

        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Update:
            ThreadSleep();
            break;

        case Event_Exit:
            ResetFlowState();
            break;
    }
}

#line 597
/** \brief State function while the auto load flow runs. */
// 0x82C436B8
void StateMemcard::MemcardAutoLoadFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
            StatePrintHelper(this).Print("Entering memcard auto load flow...\n");
            break;

        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Update:
            ThreadSleep();
            break;

        case Event_Exit:
            ResetFlowState();
            break;
    }
}

#line 637
/** \brief State function while a find entry flow runs. */
// 0x82C437A0
void StateMemcard::MemcardFindEntryFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
            StatePrintHelper(this).Print("Entering memcard Find entry flow...\n");
            break;

        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Update:
            ThreadSleep();
            break;

        case Event_Exit:
            ResetFlowState();
            break;
    }
}

#line 678
/** \brief State function while a delete flow runs. */
// 0x82C43888
void StateMemcard::MemcardDeleteflow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
            StatePrintHelper(this).Print("Entering memcard Delete flow...\n");
            break;

        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Update:
            ThreadSleep();
            break;

        case Event_Exit:
            ResetFlowState();
            break;
    }
}

#line 718
/** \brief State function with the memory card disabled: ends the state and the flow once the flow is to exit. */
// 0x82C43970
void StateMemcard::MemcardLocalFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
            StatePrintHelper(this).Print("Entering memcard local flow...\n");
            break;

        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Update:
            ThreadSleep();
            if (ShouldExitFlow())
            {
                TransitionToExit();
                EndFlow();
            }
            break;

        case Event_Exit:
            ResetFlowState();
            break;
    }
}

#line 778
/** \brief Yields the thread (ThreadSleep(1)) while the flow state of the operation runs. */
// 0x82C21050
void StateMemcard::ThreadSleep()
{
    // Called on every update while the state waits (the Memcard*Flow state functions).
    EA::Thread::ThreadSleep(1);
}

} // namespace Flow
} // namespace Sk8

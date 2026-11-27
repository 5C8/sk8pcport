// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardReplayLoadFlow: loads a replay file from the memory card after a card check; a card
/// removed meanwhile makes it reload the media thumbnails of the active profile.

#include "statememcardreplayloadflow.hpp"

#include "statememcardloadflow.hpp"
#include "be/be.h"
#include "be/be_profile.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "fe/fe.h"
#include "main/flow/FlowFactory.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization (see StateMemcardDeleteFlow).
#line 18
static StateRegObject sRegStateMemcardReplayLoadFlow(STATE_Memcard_ReplayLoadFlow, CreateHelper<StateMemcardReplayLoadFlow>);

/** \brief Makes the flow state, with no file, no thumbnail reload pending and no flow state. */
// 0x82C22608
#line 22
StateMemcardReplayLoadFlow::StateMemcardReplayLoadFlow(Manager *manager) : State(manager)
{
    mMemcardFile = NULL; mReloadThumbnails = false;
    ResetFlowState();
}

/**
  \brief Starts loading a file: profiles and replays are loaded after a card check (OnCardCheckDone);
         other kinds of file are not loaded (the flow waits for an exit request).
  \param memcardFile  The file to load.
*/
// 0x82C7F248
#line 28
void StateMemcardReplayLoadFlow::DoLoadFlow(EA::Memcard::IMemcardFile *memcardFile)
{
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);

    StartFlow();
    // After StartFlow, which clears the file (DefaultData).
    mMemcardFile = memcardFile;
    switch (memcardFile->GetSaveType())
    {
        // Only profiles and files of this flow's own kind are loaded; MemcardCallback hears when the
        // card is checked.
        case EA::Memcard::SAVETYPE_PROFILE:
        case EA::Memcard::SAVETYPE_REPLAY:
            SetFlowState(FLOW_CHECK_CARD);
            EA::Memcard::MemcardManager::Get()->CheckCard(RealmcIface::CARD_UNKNOWN);
            break;
    }

#line 53
    TransitionTo(&StateMemcardReplayLoadFlow::MemcardLoadFlow);
}

/** \brief Accepts no message. */
// 0x82C22778
#line 57
bool StateMemcardReplayLoadFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/** \brief Handles no message. */
// 0x82C22788
#line 63
FilterResult StateMemcardReplayLoadFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return FR_NotFiltered;
}

/** \brief Enters the state with an accepted message (none is: AcceptImpl accepts nothing). */
// 0x82C7F348
#line 70
void StateMemcardReplayLoadFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));
#line 76
    TransitionTo(&StateMemcardReplayLoadFlow::MemcardLoadFlow);
#line 79
    FilterImpl(msg);
}

/**
  \brief The card check is done: after a card removal the profile's media files are dropped and the
         thumbnails reloaded (MemcardLoadFlow); else a replay file is loaded.
*/
// 0x82C22798
#line 85
void StateMemcardReplayLoadFlow::OnCardCheckDone()
{
    if (EA::Memcard::MemcardManager::Get()->WasCardRemoved())
    {
        EA::Memcard::MemcardManager::Get()->ClearCardRemoved();

        // The media files listed so far may be gone with the card.
        static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->ClearMediaFiles();

        mReloadThumbnails = true;
    }
    else if (mMemcardFile->GetSaveType() == EA::Memcard::SAVETYPE_REPLAY)
    {
        SetFlowState(FLOW_LOADING);
        EA::Memcard::MemcardManager::Get()->Load(mMemcardFile);
    }
}

/** \brief State function of the load: ends the flow once it is to exit, or reloads the thumbnails of the
    active profile in a StateMemcardLoadFlow substate (ThumbnailRefresh) after a card removal. */
// 0x82C79FC0
#line 106
void StateMemcardReplayLoadFlow::MemcardLoadFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 112
            StatePrintHelper(this).Print("Entering memcard REPLAY Load flow...\n");
            break;

        // Update: the load is done or failed (MemcardCallback called ExitFlow), or the card was removed
        // (OnCardCheckDone).
#line 123
        case Event_Update:
            if (ShouldExitFlow())
            {
#line 130
                EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                TransitionToExit();
                EndFlow();
            }
            else if (mReloadThumbnails)
            {
                mReloadThumbnails = false;
                StateMemcardLoadFlow *loadFlow = GetState<StateMemcardLoadFlow>();
                XCORE_ASSERT(loadFlow);

                loadFlow->DoThumbnailRefreshLoadFlow(EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile());
                TransitionToSubState(&StateMemcardReplayLoadFlow::ThumbnailRefresh, loadFlow);
            }
            break;

#line 147
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 159
}

/** \brief State function of the thumbnail reload: when the load flow substate is done, takes the memory card
    callback back, refreshes the sidekick's media thumbnails and ends the flow with success. */
// 0x82C65088
#line 163
void StateMemcardReplayLoadFlow::ThumbnailRefresh(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 169
            StatePrintHelper(this).Print("Entering memcard Replay Load ThumbnailRefresh flow...\n");
#line 172
            break;

        // The load flow registered its own callback: register this flow's again.
#line 175
        case Event_SubstateExit:
        {
            EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);
#line 180
            BackEndState_Sidekick *sidekick = static_cast<BackEndState_Sidekick *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick));
            sidekick->RefreshMediaThumbnails();
            ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
#line 184
            break;
        }

#line 187
        case Event_Update:
            if (ShouldExitFlow())
            {
#line 191
                EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                TransitionToExit();
                EndFlow();
            }
#line 196
            break;

#line 200
        case Event_RequestExit:
            TransitionToExit();
#line 203
            break;

#line 206
        case Event_Exit:
            StatePrintHelper(this).Print("Exiting memcard Replay Load ThumbnailRefresh flow...\n");
            break;
    }
#line 212
}

/**
  \brief Memory card callback of the load: the card is checked, the file is loaded, autosave was switched
         on, or the load failed (a removed card also refreshes the media thumbnails).
  \param type    What the memory card manager reports.
  \param object  The StateMemcardReplayLoadFlow that registered the callback.
*/
// 0x82C56728
#line 217
void StateMemcardReplayLoadFlow::MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object)
{
    XCORE_ASSERT(object);
    StateMemcardReplayLoadFlow *flow = static_cast<StateMemcardReplayLoadFlow *>(object);
    switch (type)
    {
        // The file is loaded; autosave may still have to be switched on.
        case EA::Memcard::eMemcardCallback_On_Load_Done:
            if (flow->GetFlowState() == FLOW_LOADING)
            {
                if (EA::Memcard::MemcardManager::Get()->NeedToEnableAutosave())
                {
                    flow->SetFlowState(FLOW_ENABLE_AUTOSAVE_FOR_LOAD);
                    EA::Memcard::MemcardManager::Get()->SetAutosave(RealmcIface::AUTOSAVE_ENABLE);
                }
                else
                {
                    flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
                }
            }
            break;

        // The card was removed: close the loading message, drop the media files, refresh the sidekick's
        // thumbnails and fail.
#line 241
        case EA::Memcard::eMemcardCallback_On_Failed:
            if (EA::Memcard::MemcardManager::Get()->WasCardRemoved())
            {
                if (EA::Memcard::MemcardManager::Get()->GetCloseLoadPopup())
                {
                    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                }
                EA::Memcard::MemcardManager::Get()->SetCloseLoadPopup(true);

                EA::Memcard::MemcardManager::Get()->ClearCardRemoved();

#line 253
                static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->ClearMediaFiles();

                BackEndState_Sidekick *sidekick = static_cast<BackEndState_Sidekick *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick));
                sidekick->RefreshMediaThumbnails();

                flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            }
            // Any other failure while the flow runs ends it.
#line 264
            else if (flow->GetFlowState() != FLOW_NONE)
            {
                flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            }
            break;

        // Autosave was being switched on after the load.
#line 272
        case EA::Memcard::eMemcardCallback_On_Set_Autosave_Done:
            if (flow->GetFlowState() == FLOW_ENABLE_AUTOSAVE_FOR_LOAD)
            {
                // Done when it is on; else the player is asked again (load profile message).
                if (EA::Memcard::MemcardManager::Get()->IsAutosaveEnabledInLibrary())
                {
                    flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
                }
                else
                {
                    // Its callback (MemcardMessageAutoSaveDisableCallback) ends the flow.
#line 284
                    FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                    fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_LoadProfile, object, MemcardMessageAutoSaveDisableCallback);
                    flow->SetFlowState(FLOW_PROMPT_DISABLE_AUTOSAVE);
                }
            }
            break;

        case EA::Memcard::eMemcardCallback_On_ShowMessage:
        case EA::Memcard::eMemcardCallback_On_ShowMessage_Response:
            // Messages are shown by the front end.
            break;

#line 296
        case EA::Memcard::eMemcardCallback_On_Card_Check_done:
            flow->OnCardCheckDone();
            break;

#line 306
        default:
            // No other callback is expected during this flow.
            XCORE_ASSERT(false);
            break;
    }
#line 311
}

/**
  \brief Popup callback of the destructive load message: yes loads the file, no fails the flow.
  \param popupId  The popup.
  \param index    The option picked (1: yes).
  \param pObject  The StateMemcardReplayLoadFlow that opened the popup.
*/
// 0x82C22880
#line 315
void StateMemcardReplayLoadFlow::MemcardMessageDestrcutiveLoadCallback(int popupId, int index, void *pObject)
{
    StateMemcardReplayLoadFlow *flow = static_cast<StateMemcardReplayLoadFlow *>(pObject);

    // Nothing in the binary opens this popup: OnCardCheckDone loads without asking.
    if (index == 1)
    {
        flow->SetFlowState(FLOW_LOADING);
        EA::Memcard::MemcardManager::Get()->Load(flow->mMemcardFile);
    }
    else
    {
        flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
    }
}

/** \brief Popup callback of the autosave message (pObject: the flow): the load fails. */
// 0x82C22910
#line 333
void StateMemcardReplayLoadFlow::MemcardMessageAutoSaveDisableCallback(int popupId, int index, void *pObject)
{
    // Whatever the choice, the flow ends with MEMCARD_RESULT_FAIL.
    static_cast<StateMemcardReplayLoadFlow *>(pObject)->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
}

} // namespace Flow
} // namespace Sk8

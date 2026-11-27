// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardPhotoLoadFlow: loads a photo file from the memory card after a card check; a card
/// removed meanwhile makes it reload the media thumbnails of the active profile.

#include "statememcardphotoloadflow.hpp"

#include "statememcardloadflow.hpp"
#include "be/be.h"
#include "be/be_profile.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/replay/bestate_replay.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "fe/fe.h"
#include "main/flow/FlowFactory.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization (see StateMemcardDeleteFlow).
#line 18
static StateRegObject sRegStateMemcardPhotoLoadFlow(STATE_Memcard_PhotoLoadFlow, CreateHelper<StateMemcardPhotoLoadFlow>);

/** \brief Makes the flow state, with no file, no thumbnail reload pending and no flow state. */
// 0x82C22930
#line 22
StateMemcardPhotoLoadFlow::StateMemcardPhotoLoadFlow(Manager *manager) : State(manager)
{
    mMemcardFile = NULL; mReloadThumbnails = false;
    ResetFlowState();
}

/**
  \brief Starts loading a file: profiles and photos are loaded after a card check (OnCardCheckDone);
         other kinds of file are not loaded (the flow waits for an exit request).
  \param memcardFile  The file to load.
*/
// 0x82C7F410
#line 28
void StateMemcardPhotoLoadFlow::DoLoadFlow(EA::Memcard::IMemcardFile *memcardFile)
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
        case EA::Memcard::SAVETYPE_PHOTO:
            SetFlowState(FLOW_CHECK_CARD);
            EA::Memcard::MemcardManager::Get()->CheckCard(RealmcIface::CARD_UNKNOWN);
            break;
    }

#line 53
    TransitionTo(&StateMemcardPhotoLoadFlow::MemcardLoadFlow);
#line 55
}

/** \brief Accepts no message. */
// 0x82C22AA0
#line 58
bool StateMemcardPhotoLoadFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/** \brief Handles no message. */
// 0x82C22AB0
#line 64
FilterResult StateMemcardPhotoLoadFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return FR_NotFiltered;
}

/** \brief Enters the state with an accepted message (none is: AcceptImpl accepts nothing). */
// 0x82C7F520
#line 71
void StateMemcardPhotoLoadFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));
#line 77
    TransitionTo(&StateMemcardPhotoLoadFlow::MemcardLoadFlow);
#line 80
    FilterImpl(msg);
}

/**
  \brief The card check is done: after a card removal the profile's media files are dropped and the
         thumbnails reloaded (MemcardLoadFlow); else a photo file is loaded.
*/
// 0x82C22AC0
#line 85
void StateMemcardPhotoLoadFlow::OnCardCheckDone()
{
    if (EA::Memcard::MemcardManager::Get()->WasCardRemoved())
    {
        EA::Memcard::MemcardManager::Get()->ClearCardRemoved();

        // The media files listed so far may be gone with the card.
        static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->ClearMediaFiles();

        mReloadThumbnails = true;
    }
    else if (mMemcardFile->GetSaveType() == EA::Memcard::SAVETYPE_PHOTO)
    {
        SetFlowState(FLOW_LOADING);
        EA::Memcard::MemcardManager::Get()->Load(mMemcardFile);
    }
}

/** \brief State function of the load: ends the flow once it is to exit, or reloads the thumbnails of the
    active profile in a StateMemcardLoadFlow substate (ThumbnailRefresh) after a card removal. */
// 0x82C7A180
#line 107
void StateMemcardPhotoLoadFlow::MemcardLoadFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 113
            StatePrintHelper(this).Print("Entering memcard Photo Load flow...\n");
            break;

        // Update: the load is done or failed (MemcardCallback called ExitFlow), or the card was removed
        // (OnCardCheckDone).
#line 124
        case Event_Update:
            if (ShouldExitFlow())
            {
#line 131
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
                TransitionToSubState(&StateMemcardPhotoLoadFlow::ThumbnailRefresh, loadFlow);
            }
            break;

#line 148
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 160
}

/** \brief State function of the thumbnail reload: when the load flow substate is done, takes the memory card
    callback back, refreshes the sidekick's media thumbnails and ends the flow with success. */
// 0x82C65228
#line 164
void StateMemcardPhotoLoadFlow::ThumbnailRefresh(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 170
            StatePrintHelper(this).Print("Entering memcard Photo Load ThumbnailRefresh flow...\n");
#line 173
            break;

        // The load flow registered its own callback: register this flow's again.
#line 176
        case Event_SubstateExit:
        {
            EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);
#line 181
            BackEndState_Sidekick *sidekick = static_cast<BackEndState_Sidekick *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick));
            sidekick->RefreshMediaThumbnails();
            ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
#line 185
            break;
        }

#line 188
        case Event_Update:
            if (ShouldExitFlow())
            {
#line 192
                EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                TransitionToExit();
                EndFlow();
            }
#line 197
            break;

#line 201
        case Event_RequestExit:
            TransitionToExit();
#line 204
            break;

#line 207
        case Event_Exit:
            StatePrintHelper(this).Print("Exiting memcard Photo Load ThumbnailRefresh flow...\n");
            break;
    }
#line 213
}

/**
  \brief Memory card callback of the load: the card is checked, the file is loaded, autosave was switched
         on, or the load failed (a removed card also refreshes the media thumbnails).
  \param type    What the memory card manager reports.
  \param object  The StateMemcardPhotoLoadFlow that registered the callback.
*/
// 0x82C56A68
#line 217
void StateMemcardPhotoLoadFlow::MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object)
{
    XCORE_ASSERT(object);
    StateMemcardPhotoLoadFlow *flow = static_cast<StateMemcardPhotoLoadFlow *>(object);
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

#line 239
        case EA::Memcard::eMemcardCallback_On_Failed:
        {
            BackEndState_Replay *replay = static_cast<BackEndState_Replay *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay));
            replay->UnlockPhotoSwitching();
            // The card was removed: close the loading message, drop the media files, refresh the sidekick's
            // thumbnails and fail.
            if (EA::Memcard::MemcardManager::Get()->WasCardRemoved())
            {
                if (EA::Memcard::MemcardManager::Get()->GetCloseLoadPopup())
                {
                    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                }
                EA::Memcard::MemcardManager::Get()->SetCloseLoadPopup(true);

                EA::Memcard::MemcardManager::Get()->ClearCardRemoved();

#line 256
                static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->ClearMediaFiles();

                BackEndState_Sidekick *sidekick = static_cast<BackEndState_Sidekick *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick));
                sidekick->RefreshMediaThumbnails();

                flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            }
            // Any other failure while the flow runs ends it.
#line 267
            else if (flow->GetFlowState() != FLOW_NONE)
            {
                flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            }
            break;
        }

        // Autosave was being switched on after the load.
#line 275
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
#line 287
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

#line 299
        case EA::Memcard::eMemcardCallback_On_Card_Check_done:
            flow->OnCardCheckDone();
            break;

#line 309
        default:
            // No other callback is expected during this flow.
            XCORE_ASSERT(false);
            break;
    }
#line 314
}

/**
  \brief Popup callback of the destructive load message: yes loads the file, no fails the flow.
  \param popupId  The popup.
  \param index    The option picked (1: yes).
  \param pObject  The StateMemcardPhotoLoadFlow that opened the popup.
*/
// 0x82C22BA8
#line 318
void StateMemcardPhotoLoadFlow::MemcardMessageDestrcutiveLoadCallback(int popupId, int index, void *pObject)
{
    StateMemcardPhotoLoadFlow *flow = static_cast<StateMemcardPhotoLoadFlow *>(pObject);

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
// 0x82C22C38
#line 336
void StateMemcardPhotoLoadFlow::MemcardMessageAutoSaveDisableCallback(int popupId, int index, void *pObject)
{
    // Whatever the choice, the flow ends with MEMCARD_RESULT_FAIL.
    static_cast<StateMemcardPhotoLoadFlow *>(pObject)->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
}

} // namespace Flow
} // namespace Sk8

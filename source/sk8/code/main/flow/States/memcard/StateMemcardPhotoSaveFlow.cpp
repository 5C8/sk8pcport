// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardPhotoSaveFlow: saves a photo file to the memory card, with autosave switched
/// off during the save and back on afterwards.

#include "statememcardphotosaveflow.hpp"

#include "fe/fe.h"
#include "main/flow/FlowFactory.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization (see StateMemcardDeleteFlow).
#line 25
static StateRegObject sRegStateMemcardPhotoSaveFlow(STATE_Memcard_PhotoSaveFlow, CreateHelper<StateMemcardPhotoSaveFlow>);

/** \brief Makes the flow state, with no file and no flow state. */
// 0x82C218B8
#line 29
StateMemcardPhotoSaveFlow::StateMemcardPhotoSaveFlow(Manager *manager) : State(manager)
{
    mFile = NULL;
    ResetFlowState();
}

/**
  \brief Starts saving a photo file (this flow saves nothing else); MemcardCallback runs the rest of the flow.
  \param file  The file to save.
*/
// 0x82C64780
#line 36
void StateMemcardPhotoSaveFlow::DoSaveFlow(EA::Memcard::IMemcardFile *file)
{
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);
    // StartFlow clears the file (DefaultData): it is set after it.
    StartFlow();
    mFile = file;
    if (file->GetSaveType() == EA::Memcard::SAVETYPE_PHOTO)
    {
        StartSaving();
    }
    else
    {
        XCORE_ASSERT(xFAIL);
    }
    TransitionTo(&StateMemcardPhotoSaveFlow::SaveFlow);
}

/** \brief Accepts no message. */
// 0x82C21A28
#line 55
bool StateMemcardPhotoSaveFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/** \brief Handles no message. */
// 0x82C21A38
#line 62
FilterResult StateMemcardPhotoSaveFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return FR_NotFiltered;
}

/** \brief Enters the state with an accepted message (none is: AcceptImpl accepts nothing). */
// 0x82C55460
#line 69
void StateMemcardPhotoSaveFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));
#line 75
    TransitionTo(&StateMemcardPhotoSaveFlow::SaveFlow);
#line 78
    FilterImpl(msg);
}

/** \brief State function of the save: once the flow is to exit, drops the file's header, closes the memory
    card message and ends the flow. */
// 0x82C43E00
#line 84
void StateMemcardPhotoSaveFlow::SaveFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 90
            StatePrintHelper(this).Print("Entering memcard saveflow...\n");
#line 98
            break;

        // Update: the save is done or failed (MemcardCallback called ExitFlow).
#line 101
        case Event_Update:
            if (ShouldExitFlow())
            {
#line 105
                mFile->ClearHeader();
#line 108
                EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                TransitionToExit();
                EndFlow();
            }
#line 113
            break;

#line 116
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 128
}

/** \brief Starts the save: switches autosave off (the card is checked when that is
    done) with the memory card messages shown. */
// 0x82C21A48
#line 132
void StateMemcardPhotoSaveFlow::StartSaving()
{
    SetFlowState(FLOW_DISABLING_AUTOSAVE_FOR_SAVE);
    EA::Memcard::MemcardManager::Get()->ShowMessages(true);
    EA::Memcard::MemcardManager::Get()->SetAutosave(RealmcIface::AUTOSAVE_DISABLE);
}

/**
  \brief Memory card callback of the save: autosave off -> card check -> save -> autosave back on, and the
         end of the flow.
  \param type    What the memory card manager reports.
  \param object  The StateMemcardPhotoSaveFlow that registered the callback.
*/
// 0x82C55528
#line 141
void StateMemcardPhotoSaveFlow::MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object)
{
    XCORE_ASSERT(object);
    StateMemcardPhotoSaveFlow *flow = static_cast<StateMemcardPhotoSaveFlow *>(object);
    switch (type)
    {
        case EA::Memcard::eMemcardCallback_On_Set_Autosave_Done:
#line 149
            switch (flow->GetFlowState())
            {
                // Autosave is off for the save: check the card first.
                case FLOW_DISABLING_AUTOSAVE_FOR_SAVE:
#line 158
                    flow->SetFlowState(FLOW_CARD_CHECK);
                    EA::Memcard::MemcardManager::Get()->CheckCard(RealmcIface::CARD_UNKNOWN);
                    break;

                // Autosave was being switched back on after the save.
                case FLOW_ENABLE_AUTOSAVE_FOR_SAVE:
#line 166
                    if (EA::Memcard::MemcardManager::Get()->IsAutosaveEnabledInLibrary())
                    {
                        flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
                    }
                    else
                    {
                        // Its callback (MemcardMessageAutoSaveDisableCallback) ends the flow.
#line 172
                        FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                        fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_AutoSaveDisable, object, MemcardMessageAutoSaveDisableCallback);
                        flow->SetFlowState(FLOW_PROMPT_DISABLE_AUTOSAVE);
                    }
                    break;
            }
            break;

#line 183
        case EA::Memcard::eMemcardCallback_On_Failed:
            // Any failure while the flow runs ends it.
            if (flow->GetFlowState() != FLOW_NONE)
            {
                flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            }
            break;

#line 192
        case EA::Memcard::eMemcardCallback_On_Save_Done:
            // The file is saved; autosave may have to be switched back on.
            if (flow->GetFlowState() == FLOW_SAVING_PROFILE)
            {
                if (EA::Memcard::MemcardManager::Get()->NeedToEnableAutosave())
                {
                    flow->SetFlowState(FLOW_ENABLE_AUTOSAVE_FOR_SAVE);
                    EA::Memcard::MemcardManager::Get()->SetAutosave(RealmcIface::AUTOSAVE_ENABLE);
                }
                else
                {
#line 203
                    flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
                }
            }
            break;

        // Save on a good card; else tell the player the card is gone (its callback saves again).
#line 213
        case EA::Memcard::eMemcardCallback_On_Card_Check_done:
#line 215
            if (EA::Memcard::MemcardManager::Get()->GetCardStatus() == RealmcIface::STATUS_OK)
            {
                flow->SetFlowState(FLOW_SAVING_PROFILE);
                EA::Memcard::MemcardManager::Get()->Save(flow->mFile);
            }
            else
            {
#line 220
                flow->SetFlowState(FLOW_CARD_REMOVED);
                FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_Removed, object, MemcardMessageCardRemovedCallback);
            }
            break;

        case EA::Memcard::eMemcardCallback_On_ShowMessage:
        case EA::Memcard::eMemcardCallback_On_ShowMessage_Response:
            // Messages are shown by the front end.
            break;

#line 235
        default:
            // No other callback is expected during this flow.
            XCORE_ASSERT(false);
            break;
    }
#line 240
}

/**
  \brief Popup callback of the save prompt: yes starts the save, no ends the flow (nothing to save is no
         failure).
  \param popupId  The popup.
  \param index    The option picked (1: yes).
  \param pObject  The StateMemcardPhotoSaveFlow that opened the popup.
*/
// 0x82C21AE0
#line 244
void StateMemcardPhotoSaveFlow::MemcardMessageSavePromptCallback(int popupId, int index, void *pObject)
{
#line 249
    if (index == 1)
        static_cast<StateMemcardPhotoSaveFlow *>(pObject)->StartSaving();
    else
    {
        // No: the flow ends without saving.
#line 255
        static_cast<StateMemcardPhotoSaveFlow *>(pObject)->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
    }
}

/** \brief Popup callback of the autosave message (pObject: the flow): the flow ends, the file being saved. */
// 0x82C21B18
#line 261
void StateMemcardPhotoSaveFlow::MemcardMessageAutoSaveDisableCallback(int popupId, int index, void *pObject)
{
#line 264
    static_cast<StateMemcardPhotoSaveFlow *>(pObject)->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
}

/** \brief Popup callback of the card removed message (pObject: the flow): saves again. */
// 0x82C21B38
#line 269
void StateMemcardPhotoSaveFlow::MemcardMessageCardRemovedCallback(int popupId, int index, void *pObject)
{
    StateMemcardPhotoSaveFlow *flow = static_cast<StateMemcardPhotoSaveFlow *>(pObject);
#line 273
    flow->SetFlowState(FLOW_SAVING_PROFILE);
    EA::Memcard::MemcardManager::Get()->Save(flow->mFile);
}

} // namespace Flow
} // namespace Sk8

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardReplaySaveFlow: saves a replay file to the memory card, with autosave switched
/// off during the save and back on afterwards.

#include "statememcardreplaysaveflow.hpp"

#include "fe/fe.h"
#include "main/flow/FlowFactory.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization (see StateMemcardDeleteFlow).
#line 26
static StateRegObject sRegStateMemcardReplaySaveFlow(STATE_Memcard_ReplaySaveFlow, CreateHelper<StateMemcardReplaySaveFlow>);

/** \brief Makes the flow state, with no file and no flow state. */
// 0x82C215C0
#line 30
StateMemcardReplaySaveFlow::StateMemcardReplaySaveFlow(Manager *manager) : State(manager)
{
    mFile = NULL;
    ResetFlowState();
}

/**
  \brief Starts saving a replay file (this flow saves nothing else); MemcardCallback runs the rest of the flow.
  \param file  The file to save.
*/
// 0x82C64670
#line 37
void StateMemcardReplaySaveFlow::DoSaveFlow(EA::Memcard::IMemcardFile *file)
{
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);
    // StartFlow clears the file (DefaultData): it is set after it.
    StartFlow();
    mFile = file;
    SetFlowState(FLOW_PROMPT_SAVE);
    if (file->GetSaveType() == EA::Memcard::SAVETYPE_REPLAY)
    {
        StartSaving();
    }
#line 50
    else
    {
        // No other kind of file is saved by this flow.

        XCORE_ASSERT(xFAIL);
    }
    TransitionTo(&StateMemcardReplaySaveFlow::SaveFlow);
}

/** \brief Accepts no message. */
// 0x82C21730
#line 61
bool StateMemcardReplaySaveFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/** \brief Handles no message. */
// 0x82C21740
#line 68
FilterResult StateMemcardReplaySaveFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return FR_NotFiltered;
}

/** \brief Enters the state with an accepted message (none is: AcceptImpl accepts nothing). */
// 0x82C55028
#line 75
void StateMemcardReplaySaveFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));
#line 81
    TransitionTo(&StateMemcardReplaySaveFlow::SaveFlow);
#line 84
    FilterImpl(msg);
}

/** \brief State function of the save: once the flow is to exit, drops the file's header, closes the memory
    card message and ends the flow. */
// 0x82C43CC8
#line 90
void StateMemcardReplaySaveFlow::SaveFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 96
            StatePrintHelper(this).Print("Entering memcard saveflow...\n");
#line 104
            break;

        // Update: the save is done or failed (MemcardCallback called ExitFlow).
#line 107
        case Event_Update:
            if (ShouldExitFlow())
            {
#line 111
                mFile->ClearHeader();
#line 114
                EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                TransitionToExit();
                EndFlow();
            }
#line 119
            break;

#line 122
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 134
}

/** \brief Starts the save: switches autosave off (the card is checked when that is
    done) with the memory card messages shown. */
// 0x82C21750
#line 138
void StateMemcardReplaySaveFlow::StartSaving()
{
    SetFlowState(FLOW_DISABLING_AUTOSAVE_FOR_SAVE);
    EA::Memcard::MemcardManager::Get()->ShowMessages(true);
    EA::Memcard::MemcardManager::Get()->SetAutosave(RealmcIface::AUTOSAVE_DISABLE);
}

/**
  \brief Memory card callback of the save: autosave off -> card check -> save -> autosave back on, and the
         end of the flow.
  \param type    What the memory card manager reports.
  \param object  The StateMemcardReplaySaveFlow that registered the callback.
*/
// 0x82C550F0
#line 147
void StateMemcardReplaySaveFlow::MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object)
{
    XCORE_ASSERT(object);
    StateMemcardReplaySaveFlow *flow = static_cast<StateMemcardReplaySaveFlow *>(object);
    switch (type)
    {
        case EA::Memcard::eMemcardCallback_On_Set_Autosave_Done:
#line 155
            switch (flow->GetFlowState())
            {
                // Autosave is off for the save: check the card first.
                case FLOW_DISABLING_AUTOSAVE_FOR_SAVE:
#line 164
                    flow->SetFlowState(FLOW_CARD_CHECK);
                    EA::Memcard::MemcardManager::Get()->CheckCard(RealmcIface::CARD_UNKNOWN);
                    break;

                // Autosave was being switched back on after the save.
                case FLOW_ENABLE_AUTOSAVE_FOR_SAVE:
#line 172
                    if (EA::Memcard::MemcardManager::Get()->IsAutosaveEnabledInLibrary())
                    {
                        flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
                    }
                    else
                    {
                        // Its callback (MemcardMessageAutoSaveDisableCallback) ends the flow.
#line 178
                        FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                        fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_AutoSaveDisable, object, MemcardMessageAutoSaveDisableCallback);
                        flow->SetFlowState(FLOW_PROMPT_DISABLE_AUTOSAVE);
                    }
                    break;
            }
            break;

#line 189
        case EA::Memcard::eMemcardCallback_On_Failed:
            // Any failure while the flow runs ends it.
            if (flow->GetFlowState() != FLOW_NONE)
            {
                flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            }
            break;

#line 198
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
#line 209
                    flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
                }
            }
            break;

        // Save on a good card; else tell the player the card is gone (its callback saves again).
#line 219
        case EA::Memcard::eMemcardCallback_On_Card_Check_done:
#line 221
            if (EA::Memcard::MemcardManager::Get()->GetCardStatus() == RealmcIface::STATUS_OK)
            {
                flow->SetFlowState(FLOW_SAVING_PROFILE);
                EA::Memcard::MemcardManager::Get()->Save(flow->mFile);
            }
            else
            {
#line 226
                flow->SetFlowState(FLOW_CARD_REMOVED);
                FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_Removed, object, MemcardMessageCardRemovedCallback);
            }
            break;

        case EA::Memcard::eMemcardCallback_On_ShowMessage:
        case EA::Memcard::eMemcardCallback_On_ShowMessage_Response:
            // Messages are shown by the front end.
            break;

#line 241
        default:
            // No other callback is expected during this flow.
            XCORE_ASSERT(false);
            break;
    }
#line 246
}

/**
  \brief Popup callback of the save prompt: yes starts the save, no ends the flow (nothing to save is no
         failure).
  \param popupId  The popup.
  \param index    The option picked (1: yes).
  \param pObject  The StateMemcardReplaySaveFlow that opened the popup.
*/
// 0x82C217E8
#line 250
void StateMemcardReplaySaveFlow::MemcardMessageSavePromptCallback(int popupId, int index, void *pObject)
{
#line 255
    if (index == 1)
        static_cast<StateMemcardReplaySaveFlow *>(pObject)->StartSaving();
    else
    {
        // No: the flow ends without saving.
#line 261
        static_cast<StateMemcardReplaySaveFlow *>(pObject)->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
    }
}

/** \brief Popup callback of the autosave message (pObject: the flow): the flow ends, the file being saved. */
// 0x82C21820
#line 267
void StateMemcardReplaySaveFlow::MemcardMessageAutoSaveDisableCallback(int popupId, int index, void *pObject)
{
#line 270
    static_cast<StateMemcardReplaySaveFlow *>(pObject)->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
}

/** \brief Popup callback of the card removed message (pObject: the flow): saves again. */
// 0x82C21840
#line 275
void StateMemcardReplaySaveFlow::MemcardMessageCardRemovedCallback(int popupId, int index, void *pObject)
{
    StateMemcardReplaySaveFlow *flow = static_cast<StateMemcardReplaySaveFlow *>(pObject);
#line 279
    flow->SetFlowState(FLOW_SAVING_PROFILE);
    EA::Memcard::MemcardManager::Get()->Save(flow->mFile);
}

} // namespace Flow
} // namespace Sk8

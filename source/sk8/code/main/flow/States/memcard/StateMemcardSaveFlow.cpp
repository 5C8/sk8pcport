// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardSaveFlow: saves the profile to the memory card (asking first whether to autosave), with
/// autosave switched off during the save and back on afterwards.

#include "statememcardsaveflow.hpp"

#include "be/be.h"
#include "be/be_profile.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/options/bestate_options.h"
#include "fe/fe.h"
#include "main/flow/FlowFactory.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization (see StateMemcardDeleteFlow).
#line 26
static StateRegObject sRegStateMemcardSaveFlow(STATE_Memcard_SaveFlow, CreateHelper<StateMemcardSaveFlow>);

/** \brief Makes the flow state, with no file, saving the profile (MEMCARD_SAVE) and no flow state. */
// 0x82C21240
#line 30
StateMemcardSaveFlow::StateMemcardSaveFlow(Manager *manager) : State(manager)
{
    mFile = NULL; mMemcardState = EA::Memcard::MEMCARD_SAVE;
    ResetFlowState();
}

/**
  \brief Starts saving a file. A profile save while autosave still has to be enabled on the memory card
         first asks the player whether to autosave; anything else is saved at once. MemcardCallback runs the
         rest of the flow.
  \param file  The file to save.
*/
// 0x82C64558
#line 37
void StateMemcardSaveFlow::DoSaveFlow(EA::Memcard::IMemcardFile *file)
{
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);
    // StartFlow clears the file (DefaultData): it is set after it.
    StartFlow();
    mFile = file;
    if (file->GetSaveType() == EA::Memcard::SAVETYPE_PROFILE && EA::Memcard::MemcardManager::Get()->NeedToEnableAutosave())
    {
        FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
        fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_SaveProfile, this, MemcardMessageSavePromptCallback);
    }
    else
    {
        // Autosave goes off first, then the card is checked.
        StartSaving();
    }
    TransitionTo(&StateMemcardSaveFlow::SaveFlow);
}

/** \brief Accepts no message. */
// 0x82C213B0
#line 59
bool StateMemcardSaveFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/** \brief Handles no message. */
// 0x82C213C0
#line 66
FilterResult StateMemcardSaveFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return FR_NotFiltered;
}

/** \brief Enters the state with an accepted message (none is: AcceptImpl accepts nothing). */
// 0x82C54B98
#line 72
void StateMemcardSaveFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));
#line 78
    TransitionTo(&StateMemcardSaveFlow::SaveFlow);
#line 81
    FilterImpl(msg);
}

/** \brief Leaving the state tells the options screen that the save is over. */
// 0x82C54C60
#line 86
void StateMemcardSaveFlow::OnLeaveState()
{
    BackEndState_Options *options = static_cast<BackEndState_Options *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Options));
    options->OnSaveDone();
}

/** \brief State function of the save: once the flow is to exit, drops the file's header, closes the memory
    card message and ends the flow. */
// 0x82C43B90
#line 94
void StateMemcardSaveFlow::SaveFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 100
            StatePrintHelper(this).Print("Entering memcard saveflow...\n");
#line 108
            break;

        // Update: the save is done or failed (MemcardCallback called ExitFlow).
#line 111
        case Event_Update:
            if (ShouldExitFlow())
            {
#line 115
                mFile->ClearHeader();
#line 118
                EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                TransitionToExit();
                EndFlow();
            }
#line 123
            break;

#line 126
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 138
}

/** \brief Starts the save: switches autosave off (the card is checked when that is done) with the memory card
    messages shown. */
// 0x82C213D0
#line 142
void StateMemcardSaveFlow::StartSaving()
{
    SetFlowState(FLOW_DISABLING_AUTOSAVE_FOR_SAVE);
    EA::Memcard::MemcardManager::Get()->ShowMessages(true);
    EA::Memcard::MemcardManager::Get()->SetAutosave(RealmcIface::AUTOSAVE_DISABLE);
}

/**
  \brief Memory card callback of the save: autosave off -> card check -> save -> autosave back on, and the
         end of the flow.
  \param type    What the memory card manager reports.
  \param object  The StateMemcardSaveFlow that registered the callback.
*/
// 0x82C54C98
#line 151
void StateMemcardSaveFlow::MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object)
{
    XCORE_ASSERT(object);
    StateMemcardSaveFlow *flow = static_cast<StateMemcardSaveFlow *>(object);
    switch (type)
    {
        case EA::Memcard::eMemcardCallback_On_Set_Autosave_Done:
#line 159
            switch (flow->GetFlowState())
            {
                // Autosave is off for the save: check the card first.
                case FLOW_DISABLING_AUTOSAVE_FOR_SAVE:
#line 168
                    flow->SetFlowState(FLOW_CARD_CHECK);
                    EA::Memcard::MemcardManager::Get()->CheckCard(RealmcIface::CARD_UNKNOWN);
                    break;

                // Autosave was being switched back on after the save.
                case FLOW_ENABLE_AUTOSAVE_FOR_SAVE:
#line 176
                    if (EA::Memcard::MemcardManager::Get()->IsAutosaveEnabledInLibrary())
                    {
                        flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
                    }
                    else
                    {
                        // Its callback (MemcardMessageAutoSaveDisableCallback) ends the flow.
#line 182
                        FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                        fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_AutoSaveDisable, object, MemcardMessageAutoSaveDisableCallback);
                        flow->SetFlowState(FLOW_PROMPT_DISABLE_AUTOSAVE);
                    }
                    break;
            }
            break;

#line 193
        case EA::Memcard::eMemcardCallback_On_Failed:
            // Any failure while the flow runs ends it (ExitFlow frees the file buffers again).
            if (flow->GetFlowState() != FLOW_NONE)
            {
#line 202
                EA::Memcard::MemcardManager::Get()->DeleteCurrentFileBuffers();
                flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            }
            break;

#line 209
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
#line 220
                    flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
                }
            }
            break;

        // Save on a good card; else tell the player the card is gone (its callback saves again).
#line 230
        case EA::Memcard::eMemcardCallback_On_Card_Check_done:
#line 232
            if (EA::Memcard::MemcardManager::Get()->GetCardStatus() == RealmcIface::STATUS_OK)
            {
                flow->SetFlowState(FLOW_SAVING_PROFILE);
                EA::Memcard::MemcardManager::Get()->Save(flow->mFile);
            }
            else
            {
#line 237
                flow->SetFlowState(FLOW_CARD_REMOVED);
                FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_Removed, object, MemcardMessageCardRemovedCallback);
            }
            break;

        case EA::Memcard::eMemcardCallback_On_ShowMessage:
        case EA::Memcard::eMemcardCallback_On_ShowMessage_Response:
            // Messages are shown by the front end.
            break;

#line 252
        default:
            // No other callback is expected during this flow.
            XCORE_ASSERT(false);
            break;
    }
#line 257
}

/**
  \brief Popup callback of the autosave prompt: yes switches autosave on in the profile and starts the save;
         no switches it off and ends the flow without saving (no failure).
  \param popupId  The popup.
  \param index    The option picked (1: yes).
  \param pObject  The StateMemcardSaveFlow that opened the popup.
*/
// 0x82C21468
#line 261
void StateMemcardSaveFlow::MemcardMessageSavePromptCallback(int popupId, int index, void *pObject)
{
    StateMemcardSaveFlow *flow = static_cast<StateMemcardSaveFlow *>(pObject);
    if (index == 1)
    {
        // Yes: the profile autosaves from now on.
        static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->SetAutoSave(true);

        flow->StartSaving();
    }
    else
    {
        // No: nothing is saved; the file's data is dropped.
        static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->SetAutoSave(false);
        EA::Memcard::MemcardManager::Get()->DeleteCurrentFileBuffers();
        flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
    }
}

/** \brief Popup callback of the autosave message (pObject: the flow): the flow ends, the file being saved. */
// 0x82C21528
#line 282
void StateMemcardSaveFlow::MemcardMessageAutoSaveDisableCallback(int popupId, int index, void *pObject)
{
#line 285
    static_cast<StateMemcardSaveFlow *>(pObject)->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
}

/** \brief Popup callback of the card removed message (pObject: the flow): saves again. */
// 0x82C21548
#line 290
void StateMemcardSaveFlow::MemcardMessageCardRemovedCallback(int popupId, int index, void *pObject)
{
    StateMemcardSaveFlow *flow = static_cast<StateMemcardSaveFlow *>(pObject);
#line 294
    flow->SetFlowState(FLOW_SAVING_PROFILE);
    EA::Memcard::MemcardManager::Get()->Save(flow->mFile);
}

} // namespace Flow
} // namespace Sk8

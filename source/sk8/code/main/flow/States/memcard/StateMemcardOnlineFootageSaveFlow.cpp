// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardOnlineFootageSaveFlow: saves an online footage file (or a profile, after asking) to the memory
/// card, with autosave switched off during the save and back on afterwards.

#include "statememcardonlinefootagesaveflow.hpp"

#include "fe/fe.h"
#include "main/flow/FlowFactory.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization (see StateMemcardDeleteFlow).
#line 25
static StateRegObject sRegStateMemcardOnlineFootageSaveFlow(STATE_Memcard_OnlineFootageSaveFlow, CreateHelper<StateMemcardOnlineFootageSaveFlow>);

/** \brief Makes the flow state, with no file and no flow state. */
// 0x82C21EA8
#line 29
StateMemcardOnlineFootageSaveFlow::StateMemcardOnlineFootageSaveFlow(Manager *manager) : State(manager)
{
    mFile = NULL;
    ResetFlowState();
}

/**
  \brief Starts saving a file: a profile is saved only once the player agrees (save prompt), any other file
         at once. MemcardCallback runs the rest of the flow.
  \param file  The file to save.
*/
// 0x82C64A00
#line 36
void StateMemcardOnlineFootageSaveFlow::DoSaveFlow(EA::Memcard::IMemcardFile *file)
{
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);
    // StartFlow clears the file (DefaultData): it is set after it.
    StartFlow();
    mFile = file;
    SetFlowState(FLOW_PROMPT_SAVE);
    if (file->GetSaveType() == EA::Memcard::SAVETYPE_PROFILE)
    {
        FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
        fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_SaveProfile, this, MemcardMessageSavePromptCallback);
    }
    else
    {
        // As StartSaving (written out here in the original): autosave goes off first, then the card is checked.
        SetFlowState(FLOW_DISABLING_AUTOSAVE_FOR_SAVE);
        EA::Memcard::MemcardManager::Get()->ShowMessages(true);
        EA::Memcard::MemcardManager::Get()->SetAutosave(RealmcIface::AUTOSAVE_DISABLE);
    }
    TransitionTo(&StateMemcardOnlineFootageSaveFlow::SaveFlow);
}

/** \brief Accepts no message. */
// 0x82C22018
#line 60
bool StateMemcardOnlineFootageSaveFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/** \brief Handles no message. */
// 0x82C22028
#line 67
FilterResult StateMemcardOnlineFootageSaveFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return FR_NotFiltered;
}

/** \brief Enters the state with an accepted message (none is: AcceptImpl accepts nothing). */
// 0x82C55CD0
#line 74
void StateMemcardOnlineFootageSaveFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));
#line 80
    TransitionTo(&StateMemcardOnlineFootageSaveFlow::SaveFlow);
#line 83
    FilterImpl(msg);
}

/** \brief State function of the save: once the flow is to exit, drops the file's header, closes the memory
    card message and ends the flow. */
// 0x82C44070
#line 89
void StateMemcardOnlineFootageSaveFlow::SaveFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 95
            StatePrintHelper(this).Print("Entering memcard saveflow...\n");
#line 103
            break;

        // Update: the save is done or failed (MemcardCallback called ExitFlow).
#line 106
        case Event_Update:
            if (ShouldExitFlow())
            {
#line 110
                mFile->ClearHeader();
#line 113
                EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                TransitionToExit();
                EndFlow();
            }
#line 118
            break;

#line 121
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 133
}

/** \brief Starts the save once the player agreed: switches autosave off (the card is checked when that is
    done) with the memory card messages shown. */
// 0x82C22038
#line 137
void StateMemcardOnlineFootageSaveFlow::StartSaving()
{
    SetFlowState(FLOW_DISABLING_AUTOSAVE_FOR_SAVE);
    EA::Memcard::MemcardManager::Get()->ShowMessages(true);
    EA::Memcard::MemcardManager::Get()->SetAutosave(RealmcIface::AUTOSAVE_DISABLE);
}

/**
  \brief Memory card callback of the save: autosave off -> card check -> save -> autosave back on, and the
         end of the flow.
  \param type    What the memory card manager reports.
  \param object  The StateMemcardOnlineFootageSaveFlow that registered the callback.
*/
// 0x82C55D98
#line 146
void StateMemcardOnlineFootageSaveFlow::MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object)
{
    XCORE_ASSERT(object);
    StateMemcardOnlineFootageSaveFlow *flow = static_cast<StateMemcardOnlineFootageSaveFlow *>(object);
    switch (type)
    {
        case EA::Memcard::eMemcardCallback_On_Set_Autosave_Done:
#line 154
            switch (flow->GetFlowState())
            {
                // Autosave is off for the save: check the card first.
                case FLOW_DISABLING_AUTOSAVE_FOR_SAVE:
#line 163
                    flow->SetFlowState(FLOW_CARD_CHECK);
                    EA::Memcard::MemcardManager::Get()->CheckCard(RealmcIface::CARD_UNKNOWN);
                    break;

                // Autosave was being switched back on after the save.
                case FLOW_ENABLE_AUTOSAVE_FOR_SAVE:
#line 171
                    if (EA::Memcard::MemcardManager::Get()->IsAutosaveEnabledInLibrary())
                    {
                        flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
                    }
                    else
                    {
                        // Its callback (MemcardMessageAutoSaveDisableCallback) ends the flow.
#line 177
                        FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                        fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_AutoSaveDisable, object, MemcardMessageAutoSaveDisableCallback);
                        flow->SetFlowState(FLOW_PROMPT_DISABLE_AUTOSAVE);
                    }
                    break;
            }
            break;

#line 188
        case EA::Memcard::eMemcardCallback_On_Failed:
            // Any failure while the flow runs ends it.
            if (flow->GetFlowState() != FLOW_NONE)
            {
                flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            }
            break;

#line 197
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
#line 208
                    flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
                }
            }
            break;

        // Save on a good card; else tell the player the card is gone (its callback saves again).
#line 218
        case EA::Memcard::eMemcardCallback_On_Card_Check_done:
#line 220
            if (EA::Memcard::MemcardManager::Get()->GetCardStatus() == RealmcIface::STATUS_OK)
            {
                flow->SetFlowState(FLOW_SAVING_PROFILE);
                EA::Memcard::MemcardManager::Get()->Save(flow->mFile);
            }
            else
            {
#line 225
                flow->SetFlowState(FLOW_CARD_REMOVED);
                FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_Removed, object, MemcardMessageCardRemovedCallback);
            }
            break;

        case EA::Memcard::eMemcardCallback_On_ShowMessage:
        case EA::Memcard::eMemcardCallback_On_ShowMessage_Response:
            // Messages are shown by the front end.
            break;

#line 240
        default:
            // No other callback is expected during this flow.
            XCORE_ASSERT(false);
            break;
    }
#line 245
}

/**
  \brief Popup callback of the save prompt: yes starts the save, no ends the flow (nothing to save is no
         failure).
  \param popupId  The popup.
  \param index    The option picked (1: yes).
  \param pObject  The StateMemcardOnlineFootageSaveFlow that opened the popup.
*/
// 0x82C220D0
#line 249
void StateMemcardOnlineFootageSaveFlow::MemcardMessageSavePromptCallback(int popupId, int index, void *pObject)
{
#line 254
    if (index == 1)
        static_cast<StateMemcardOnlineFootageSaveFlow *>(pObject)->StartSaving();
    else
    {
        // No: the flow ends without saving.
#line 260
        static_cast<StateMemcardOnlineFootageSaveFlow *>(pObject)->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
    }
}

/** \brief Popup callback of the autosave message (pObject: the flow): the flow ends, the file being saved. */
// 0x82C22108
#line 266
void StateMemcardOnlineFootageSaveFlow::MemcardMessageAutoSaveDisableCallback(int popupId, int index, void *pObject)
{
#line 269
    static_cast<StateMemcardOnlineFootageSaveFlow *>(pObject)->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
}

/** \brief Popup callback of the card removed message (pObject: the flow): saves again. */
// 0x82C22128
#line 274
void StateMemcardOnlineFootageSaveFlow::MemcardMessageCardRemovedCallback(int popupId, int index, void *pObject)
{
    StateMemcardOnlineFootageSaveFlow *flow = static_cast<StateMemcardOnlineFootageSaveFlow *>(pObject);
#line 278
    flow->SetFlowState(FLOW_SAVING_PROFILE);
    EA::Memcard::MemcardManager::Get()->Save(flow->mFile);
}

} // namespace Flow
} // namespace Sk8

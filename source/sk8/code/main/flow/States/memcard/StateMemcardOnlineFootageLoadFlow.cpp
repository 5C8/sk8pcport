// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardOnlineFootageLoadFlow: loads an online footage file from the memory card, switching autosave on
/// afterwards when needed.

#include "statememcardonlinefootageloadflow.hpp"

#include "fe/fe.h"
#include "main/flow/FlowFactory.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization (see StateMemcardDeleteFlow).
#line 18
static StateRegObject sRegStateMemcardOnlineFootageLoadFlow(STATE_Memcard_OnlineFootageLoadFlow, CreateHelper<StateMemcardOnlineFootageLoadFlow>);

/** \brief Makes the flow state, with no file and no flow state. */
// 0x82C22F80
#line 22
StateMemcardOnlineFootageLoadFlow::StateMemcardOnlineFootageLoadFlow(Manager *manager) : State(manager)
{
    mMemcardFile = NULL;
    ResetFlowState();
}

/**
  \brief Starts loading a file: a profile or an online footage file is loaded at once, then MemcardCallback
         runs the rest of the flow. Other kinds of file are not loaded (the flow waits for an exit request).
  \param memcardFile  The file to load.
*/
// 0x82C65568
#line 28
void StateMemcardOnlineFootageLoadFlow::DoLoadFlow(EA::Memcard::IMemcardFile *memcardFile)
{
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);

    StartFlow();

    // After StartFlow, which clears the file (DefaultData).
    mMemcardFile = memcardFile;
    int saveType = memcardFile->GetSaveType();
    if (saveType == EA::Memcard::SAVETYPE_PROFILE || saveType == EA::Memcard::SAVETYPE_ONLINE_FOOTAGE)
    {
        // No destructive load confirmation (FLOW_CONFIRM_DESTRUCTIVE_LOAD) for these: load
        // straight away.
#line 40
        SetFlowState(FLOW_LOADING);
        EA::Memcard::MemcardManager::Get()->Load(mMemcardFile);
    }

#line 48
    TransitionTo(&StateMemcardOnlineFootageLoadFlow::MemcardLoadFlow);
}

/** \brief Accepts no message. */
// 0x82C230F0
#line 53
bool StateMemcardOnlineFootageLoadFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/** \brief Handles no message. */
// 0x82C23100
#line 59
FilterResult StateMemcardOnlineFootageLoadFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return FR_NotFiltered;
}

/** \brief Enters the state with an accepted message (none is: AcceptImpl accepts nothing). */
// 0x82C57100
#line 65
void StateMemcardOnlineFootageLoadFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));
#line 71
    TransitionTo(&StateMemcardOnlineFootageLoadFlow::MemcardLoadFlow);
#line 74
    FilterImpl(msg);
}

/** \brief State function of the load: once the flow is to exit, closes the memory card message and ends it. */
// 0x82C442A0
#line 80
void StateMemcardOnlineFootageLoadFlow::MemcardLoadFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 86
            StatePrintHelper(this).Print("Entering memcard ONLINE FOOTAGE Load flow...\n");
#line 94
            break;

        // Update: the load is done or failed (MemcardCallback called ExitFlow).
#line 97
        case Event_Update:
            if (ShouldExitFlow())
            {
#line 104
                EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                TransitionToExit();
                EndFlow();
            }
#line 109
            break;

#line 112
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 124
}

/**
  \brief Memory card callback of the load: the file is loaded, the load failed, or autosave was switched on.
  \param type    What the memory card manager reports.
  \param object  The StateMemcardOnlineFootageLoadFlow that registered the callback.
*/
// 0x82C571C8
#line 128
void StateMemcardOnlineFootageLoadFlow::MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object)
{
    XCORE_ASSERT(object);
    StateMemcardOnlineFootageLoadFlow *flow = static_cast<StateMemcardOnlineFootageLoadFlow *>(object);
    switch (type)
    {
        case EA::Memcard::eMemcardCallback_On_Load_Done:
            // The file is loaded; autosave may still have to be switched on.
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

#line 150
        case EA::Memcard::eMemcardCallback_On_Failed:
            // Any failure while the flow runs ends it.
            if (flow->GetFlowState() != FLOW_NONE)
            {
                flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            }
            break;

#line 158
        case EA::Memcard::eMemcardCallback_On_Set_Autosave_Done:
            // Autosave was being switched on after the load.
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
#line 171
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

#line 186
        default:
            // No other callback is expected during this flow.
            XCORE_ASSERT(false);
            break;
    }
#line 191
}

/**
  \brief Popup callback of the destructive load message: yes loads the file, no fails the flow.
  \param popupId  The popup.
  \param index    The option picked (1: yes).
  \param pObject  The StateMemcardOnlineFootageLoadFlow that opened the popup.
*/
// 0x82C23110
#line 195
void StateMemcardOnlineFootageLoadFlow::MemcardMessageDestrcutiveLoadCallback(int popupId, int index, void *pObject)
{
    StateMemcardOnlineFootageLoadFlow *flow = static_cast<StateMemcardOnlineFootageLoadFlow *>(pObject);

    // Nothing in the binary opens this popup: DoLoadFlow loads without asking.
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
// 0x82C23198
#line 213
void StateMemcardOnlineFootageLoadFlow::MemcardMessageAutoSaveDisableCallback(int popupId, int index, void *pObject)
{
    // Whatever the choice, the flow ends with MEMCARD_RESULT_FAIL.
    static_cast<StateMemcardOnlineFootageLoadFlow *>(pObject)->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
}

} // namespace Flow
} // namespace Sk8

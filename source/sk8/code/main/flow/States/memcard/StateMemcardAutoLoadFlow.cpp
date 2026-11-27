// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardAutoLoadFlow: finds the autosave profile on the memory card and loads it.

#include "statememcardautoloadflow.hpp"

#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "fe/fe.h"
#include "main/flow/FlowFactory.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization:
// Manager creates it through CreateHelper<StateMemcardAutoLoadFlow> for
// STATE_Memcard_AutoLoadFlow (the factory asserts that the type is still
// free).
static StateRegObject sRegStateMemcardAutoLoadFlow(STATE_Memcard_AutoLoadFlow, CreateHelper<StateMemcardAutoLoadFlow>);

/** \brief Makes the auto load flow state, with no flow state. */
// 0x82C231B8
StateMemcardAutoLoadFlow::StateMemcardAutoLoadFlow(Manager *manager) : State(manager)
{
    ResetFlowState();
}

/** \brief Starts the auto load: looks for the entries of the active profile, then runs MemcardAutoLoadFlow. */
// 0x82C65678
void StateMemcardAutoLoadFlow::DoAutoLoadFlow()
{
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);

    StartFlow();

    SetFlowState(FLOW_AUTOLOAD_FIND_ENTRIES);
    EA::Memcard::MemcardManager::Get()->FindAllEntries(EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile());

    TransitionTo(&StateMemcardAutoLoadFlow::MemcardAutoLoadFlow);
}

/** \brief Accepts no message. */
// 0x82C23318
bool StateMemcardAutoLoadFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/** \brief Handles no message. */
// 0x82C23328
FilterResult StateMemcardAutoLoadFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return FR_NotFiltered;
}

/** \brief Enters the state with an accepted message (none is: AcceptImpl accepts nothing). */
// 0x82C57420
void StateMemcardAutoLoadFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));


    TransitionTo(&StateMemcardAutoLoadFlow::MemcardAutoLoadFlow);


    FilterImpl(msg);
}

/** \brief State function of the auto load: waits for the memory card callbacks (MemcardCallback) to
    end the flow. */
// 0x82C443B8
void StateMemcardAutoLoadFlow::MemcardAutoLoadFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
            StatePrintHelper(this).Print("Entering memcard Load flow...\n");
            break;

#line 89
        case Event_Update:
            if (ShouldExitFlow())
            {
                // Done or failed (a callback called ExitFlow): drop the profile's header,
                EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile()->ClearHeader();
                // close a popup still open (the autosave disable message), end the state and
                // report the result.
                EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                TransitionToExit();
                EndFlow();
            }
            break;

        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
}

/**
  \brief Memory card callback of the auto load: steps the flow on (find entries, load, enable autosave).
  \param type    What the memory card manager reports.
  \param object  The StateMemcardAutoLoadFlow that registered the callback.
*/
// 0x82C574E8
#line 120
void StateMemcardAutoLoadFlow::MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object)
{
    XCORE_ASSERT(object);
    StateMemcardAutoLoadFlow *flow = static_cast<StateMemcardAutoLoadFlow *>(object);
    switch (type)
    {
        case EA::Memcard::eMemcardCallback_On_Find_Entries_Done:
            // Exactly one entry is the profile to load; none or several fail the auto load.
            if (flow->GetFlowState() == FLOW_AUTOLOAD_FIND_ENTRIES)
            {
                // (the entries of the active profile, from DoAutoLoadFlow)
                if (EA::Memcard::MemcardManager::Get()->GetNumEntries() == 1)
                {
                    EA::Memcard::IMemcardFile *profile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();

                    // Load the profile from the entry found.
                    profile->InitFilename((*EA::Memcard::MemcardManager::Get()->GetEntries()->begin())->mFilename);
                    flow->SetFlowState(FLOW_LOADING);
                    EA::Memcard::MemcardManager::Get()->Load(profile);
                }
                else
                {
                    // Nothing to load automatically.
                    flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
                }
            }
            break;

        case EA::Memcard::eMemcardCallback_On_Load_Done:
            // The profile is loaded; autosave may still have to be switched on.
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

        case EA::Memcard::eMemcardCallback_On_Failed:
            // Any failure while the flow runs ends it.
            if (flow->GetFlowState() != FLOW_NONE)
            {
                flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            }
            break;

        case EA::Memcard::eMemcardCallback_On_Set_Autosave_Done:
            // Autosave was being switched on after the load.
            if (flow->GetFlowState() == FLOW_ENABLE_AUTOSAVE_FOR_LOAD)
            {
                // Done when it is on; else the player gets the autosave disable message.
                if (EA::Memcard::MemcardManager::Get()->IsAutosaveEnabledInLibrary())
                {
                    flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
                }
                else
                {
                    // Its callback (MemcardMessageAutoSaveDisableCallback) ends the
                    // flow.
                    FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                    fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_AutoSaveDisable, object, MemcardMessageAutoSaveDisableCallback);
                    flow->SetFlowState(FLOW_PROMPT_DISABLE_AUTOSAVE);
                }
            }
            break;

        case EA::Memcard::eMemcardCallback_On_ShowMessage:
        case EA::Memcard::eMemcardCallback_On_ShowMessage_Response:
            // Messages are shown by the front end.
            break;

        default:
#line 201
            XCORE_ASSERT(false);
            break;
    }
}

/** \brief Popup callback of the autosave disable message (pObject: the flow): the auto load fails. */
// 0x82C23338
void StateMemcardAutoLoadFlow::MemcardMessageAutoSaveDisableCallback(int popupId, int index, void *pObject)
{
    // Whatever the choice, the flow ends with MEMCARD_RESULT_FAIL.
    static_cast<StateMemcardAutoLoadFlow *>(pObject)->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
}

} // namespace Flow
} // namespace Sk8

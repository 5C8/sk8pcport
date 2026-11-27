// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardFindEntryFlow: looks for the memory card entries of a file (one entry or all of them).

#include "statememcardfindentryflow.hpp"

#include "main/flow/FlowFactory.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization:
// Manager creates it through CreateHelper<StateMemcardFindEntryFlow> for
// STATE_Memcard_FindEntryFlow (the factory asserts that the type is still
// free).
#line 19
static StateRegObject sRegStateMemcardFindEntryFlow(STATE_Memcard_FindEntryFlow, CreateHelper<StateMemcardFindEntryFlow>);

/** \brief Makes the find entry flow state, with no file and no flow state. */
// 0x82C23358
#line 24
StateMemcardFindEntryFlow::StateMemcardFindEntryFlow(Manager *manager) : State(manager)
{
    mMemcardFile = NULL;
    ResetFlowState();
}

/**
  \brief Starts looking for all the entries of a file (reported as MEMCARD_FIND_ALL_ENTRY).
  \param memcardFile  The file whose entries are wanted.
*/
// 0x82C57850
#line 31
void StateMemcardFindEntryFlow::DoFindAllEntryFlow(EA::Memcard::IMemcardFile *memcardFile)
{
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);

    StartFlow();

    mMemcardFile = memcardFile;
    mEntryState = EA::Memcard::MEMCARD_FIND_ALL_ENTRY;
    EA::Memcard::MemcardManager::Get()->FindAllEntries(memcardFile);
    TransitionTo(&StateMemcardFindEntryFlow::MemcardFindEntryFlow);
}

/**
  \brief Starts looking for the entries of a file (reported as MEMCARD_FIND_ENTRY).
  \param memcardFile  The file whose entries are wanted.
*/
// 0x82C57918
#line 45
void StateMemcardFindEntryFlow::DoFindEntryFlow(EA::Memcard::IMemcardFile *memcardFile)
{
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);

    StartFlow();

    mMemcardFile = memcardFile;
    mEntryState = EA::Memcard::MEMCARD_FIND_ENTRY;
    EA::Memcard::MemcardManager::Get()->FindEntries(memcardFile);
    TransitionTo(&StateMemcardFindEntryFlow::MemcardFindEntryFlow);
}

/** \brief Accepts no message. */
// 0x82C234D8
#line 58
bool StateMemcardFindEntryFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/** \brief Handles no message. */
// 0x82C234E8
#line 65
FilterResult StateMemcardFindEntryFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return FR_NotFiltered;
}

/** \brief Enters the state with an accepted message (none is: AcceptImpl accepts nothing). */
// 0x82C579E0
#line 72
void StateMemcardFindEntryFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));
#line 78
    TransitionTo(&StateMemcardFindEntryFlow::MemcardFindEntryFlow);
#line 81
    FilterImpl(msg);
}

/** \brief State function of the search: ends the flow once MemcardCallback has a result. */
// 0x82C444F0
#line 87
void StateMemcardFindEntryFlow::MemcardFindEntryFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 93
            StatePrintHelper(this).Print("Entering memcard Find Entry flow...\n");
            break;

#line 104
        case Event_Update:
            if (ShouldExitFlow())
            {
                TransitionToExit();
                EndFlow();
            }
            break;

#line 114
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
}

/**
  \brief Memory card callback of the find entry flow: the search finished (the entries are in the
         memory card manager) or failed.
  \param type    What the memory card manager reports.
  \param object  The StateMemcardFindEntryFlow that registered the callback.
*/
// 0x82C234F8
#line 130
void StateMemcardFindEntryFlow::MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object)
{
    XCORE_ASSERT(object);
    StateMemcardFindEntryFlow *flow = static_cast<StateMemcardFindEntryFlow *>(object);
    switch (type)
    {
        case EA::Memcard::eMemcardCallback_On_Find_Entries_Done:
            // The caller reads the entries found from the memory card manager.
            flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
            break;

        // A failure counts only in a flow state; the Do functions never leave FLOW_NONE, so it is
        // ignored (as in the binary).
#line 142
        case EA::Memcard::eMemcardCallback_On_Failed:
            if (flow->GetFlowState() != FLOW_NONE)
            {
                flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            }
            break;

        case EA::Memcard::eMemcardCallback_On_ShowMessage:
        case EA::Memcard::eMemcardCallback_On_ShowMessage_Response:
            // Messages are shown by the front end.
            break;

        default:
#line 160
            XCORE_ASSERT(false);
            break;
    }
}

} // namespace Flow
} // namespace Sk8

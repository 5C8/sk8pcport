// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardDeleteFlow: deletes one file from the memory card.

#include "statememcarddeleteflow.hpp"

#include "main/flow/FlowFactory.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization:
// Manager creates it through CreateHelper<StateMemcardDeleteFlow> for
// STATE_Memcard_Delete (the factory asserts that the type is still free).
#line 26
static StateRegObject sRegStateMemcardDeleteFlow(STATE_Memcard_Delete, CreateHelper<StateMemcardDeleteFlow>);

/** \brief Makes the delete flow state, with no file and no flow state. */
// 0x82C23D08
#line 30
StateMemcardDeleteFlow::StateMemcardDeleteFlow(Manager *manager) : State(manager)
{
    mFile = NULL;
    ResetFlowState();
}

/**
  \brief Starts deleting a file, then runs DeleteFlow until MemcardCallback ends the flow.
  \param file  The memory card file to delete.
*/
// 0x82C58580
#line 37
void StateMemcardDeleteFlow::DoDeleteFlow(EA::Memcard::IMemcardFile *file)
{
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);

    StartFlow();

    mFile = file;
    EA::Memcard::MemcardManager::Get()->Delete(file);
    SetFlowState(FLOW_DELETE);
    TransitionTo(&StateMemcardDeleteFlow::DeleteFlow);
}

/** \brief Accepts no message. */
// 0x82C23E78
#line 51
bool StateMemcardDeleteFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/** \brief Handles no message. */
// 0x82C23E88
#line 58
FilterResult StateMemcardDeleteFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return FR_NotFiltered;
}

/** \brief Enters the state with an accepted message (none is: AcceptImpl accepts nothing). */
// 0x82C58660
#line 65
void StateMemcardDeleteFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));
#line 71
    TransitionTo(&StateMemcardDeleteFlow::DeleteFlow);
#line 74
    FilterImpl(msg);
}

/** \brief State function of the delete: once the flow is to exit, closes the messages and ends it. */
// 0x82C449D0
#line 80
void StateMemcardDeleteFlow::DeleteFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 86
            StatePrintHelper(this).Print("Entering memcard saveflow...\n");
            break;

#line 97
        case Event_Update:
            if (ShouldExitFlow())
            {
                // Done or failed (MemcardCallback called ExitFlow).
#line 101
                EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                TransitionToExit();
                EndFlow();
            }
            break;

#line 109
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
}

/**
  \brief Memory card callback of the delete flow: the delete finished or failed.
  \param type    What the memory card manager reports.
  \param object  The StateMemcardDeleteFlow that registered the callback.
*/
// 0x82C23E98
#line 125
void StateMemcardDeleteFlow::MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object)
{
    XCORE_ASSERT(object);
    StateMemcardDeleteFlow *flow = static_cast<StateMemcardDeleteFlow *>(object);
    switch (type)
    {
        case EA::Memcard::eMemcardCallback_On_Delete_Done:
            // The file is gone.
            if (flow->GetFlowState() == FLOW_DELETE)
            {
                flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
            }
            break;

#line 140
        case EA::Memcard::eMemcardCallback_On_Failed:
            flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            break;

        case EA::Memcard::eMemcardCallback_On_ShowMessage:
        case EA::Memcard::eMemcardCallback_On_ShowMessage_Response:
            // Messages are shown by the front end.
            break;

        default:
#line 155
            XCORE_ASSERT(false);
            break;
    }
}

} // namespace Flow
} // namespace Sk8

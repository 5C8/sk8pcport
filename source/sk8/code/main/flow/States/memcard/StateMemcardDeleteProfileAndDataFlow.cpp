// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardDeleteProfileAndDataFlow: deletes a profile file from the memory card
/// (reported as MEMCARD_DELETE_PROFILE_AND_DATA).

#include "statememcarddeleteprofileanddataflow.hpp"

#include "main/flow/FlowFactory.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization:
// Manager creates it through CreateHelper<StateMemcardDeleteProfileAndDataFlow> for
// STATE_Memcard_Delete_Profile_And_Data_Flow (the factory asserts that the
// type is still free).
#line 27
static StateRegObject sRegStateMemcardDeleteProfileAndDataFlow(STATE_Memcard_Delete_Profile_And_Data_Flow, CreateHelper<StateMemcardDeleteProfileAndDataFlow>);

/** \brief Makes the profile delete flow state, with no file and no flow state. */
// 0x82C23FC0
#line 31
StateMemcardDeleteProfileAndDataFlow::StateMemcardDeleteProfileAndDataFlow(Manager *manager) : State(manager)
{
    mFile = NULL;
    ResetFlowState();
}

/**
  \brief Starts deleting a file, then runs DeleteFlow until MemcardCallback ends the flow.
  \param file  The memory card file to delete.
*/
// 0x82C58728
#line 38
void StateMemcardDeleteProfileAndDataFlow::DoDeleteFlow(EA::Memcard::IMemcardFile *file)
{
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);

    StartFlow();

    mFile = file;
    EA::Memcard::MemcardManager::Get()->Delete(file);
    SetFlowState(FLOW_DELETE);
    TransitionTo(&StateMemcardDeleteProfileAndDataFlow::DeleteFlow);
}

/** \brief Accepts no message. */
// 0x82C24130
#line 52
bool StateMemcardDeleteProfileAndDataFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/** \brief Handles no message. */
// 0x82C24140
#line 59
FilterResult StateMemcardDeleteProfileAndDataFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return FR_NotFiltered;
}

/** \brief Enters the state with an accepted message (none is: AcceptImpl accepts nothing). */
// 0x82C58808
#line 66
void StateMemcardDeleteProfileAndDataFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));
#line 72
    TransitionTo(&StateMemcardDeleteProfileAndDataFlow::DeleteFlow);
#line 75
    FilterImpl(msg);
}

/** \brief State function of the delete: once the flow is to exit, closes the messages and ends it. */
// 0x82C44AE8
#line 81
void StateMemcardDeleteProfileAndDataFlow::DeleteFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 87
            StatePrintHelper(this).Print("Entering memcard saveflow...\n");
            break;

#line 98
        case Event_Update:
            if (ShouldExitFlow())
            {
                // Done or failed (MemcardCallback called ExitFlow).
#line 102
                EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                TransitionToExit();
#line 105
                EndFlow();
            }
            break;

#line 111
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
}

/**
  \brief Memory card callback of the delete flow: the delete finished or failed.
  \param type    What the memory card manager reports.
  \param object  The StateMemcardDeleteProfileAndDataFlow that registered the callback.
*/
// 0x82C24150
#line 127
void StateMemcardDeleteProfileAndDataFlow::MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object)
{
    XCORE_ASSERT(object);
    StateMemcardDeleteProfileAndDataFlow *flow = static_cast<StateMemcardDeleteProfileAndDataFlow *>(object);
    switch (type)
    {
        case EA::Memcard::eMemcardCallback_On_Delete_Done:
            // The file is gone.
            if (flow->GetFlowState() == FLOW_DELETE)
            {
                flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
            }
            break;

#line 142
        case EA::Memcard::eMemcardCallback_On_Failed:
            flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            break;

        case EA::Memcard::eMemcardCallback_On_ShowMessage:
        case EA::Memcard::eMemcardCallback_On_ShowMessage_Response:
            // Messages are shown by the front end.
            break;

        default:
#line 157
            XCORE_ASSERT(false);
            break;
    }
}

} // namespace Flow
} // namespace Sk8

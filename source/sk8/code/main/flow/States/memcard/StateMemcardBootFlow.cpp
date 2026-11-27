// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardBootFlow: the memory card check run at boot (the memory card manager's BootupCheck).

#include "statememcardbootflow.hpp"

#include "main/flow/FlowFactory.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization:
// Manager creates it through CreateHelper<StateMemcardBootFlow> for
// STATE_Memcard_BootFlow (the factory asserts that the type is still
// free).
#line 27
static StateRegObject sRegStateMemcardBootFlow(STATE_Memcard_BootFlow, CreateHelper<StateMemcardBootFlow>);

/** \brief Makes the boot flow state (the flow state is set by StartFlow). */
// 0x82C21088
#line 31
StateMemcardBootFlow::StateMemcardBootFlow(Manager *manager) : State(manager)
{
    // No ResetFlowState here: DoBootFlow's StartFlow sets the flow state.
    mBootFlowDone = false;
}

/** \brief Starts the boot flow: runs the memory card manager's boot check, then MemcardBootFlow. */
// 0x82C54A00
#line 38
void StateMemcardBootFlow::DoBootFlow()
{
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);

    StartFlow();

    XCORE_ASSERT(EA::Memcard::MemcardManager::Get());
    EA::Memcard::MemcardManager::Get()->BootupCheck();
    TransitionTo(&StateMemcardBootFlow::MemcardBootFlow);
}

/** \brief Accepts MESSAGE_Memcard_BootFlow_Complete while the flow still runs. */
// 0x82C35E28
#line 51
bool StateMemcardBootFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_Memcard_BootFlow_Complete:
            // Not once the flow is to exit (a callback failed it).
            return !ShouldExitFlow();
    }

#line 71
    return false;
}

/** \brief MESSAGE_Memcard_BootFlow_Complete ends the flow with success. */
// 0x82C35EE8
#line 76
FilterResult StateMemcardBootFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_Memcard_BootFlow_Complete:
            // The boot check is over.
            ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
            return FR_Filtered;
    }

#line 90
    return FR_NotFiltered;
}

/** \brief Enters the state with an accepted message: runs MemcardBootFlow. */
// 0x82C54AF8
#line 95
void StateMemcardBootFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));

    TransitionTo(&StateMemcardBootFlow::MemcardBootFlow);
}

/** \brief State function of the boot flow: ends the flow once it is to exit. */
// 0x82C43A98
#line 105
void StateMemcardBootFlow::MemcardBootFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Entering memcard bootflow...\n");
#line 118
            break;

#line 120
        case Event_Update:
            if (ShouldExitFlow())
            {
                TransitionToExit();
                EndFlow();
            }

            break;

#line 130
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
}

/**
  \brief Memory card callback of the boot flow: a failure ends the flow; messages are left to the
         front end.
  \param type    What the memory card manager reports.
  \param object  The StateMemcardBootFlow that registered the callback.
*/
// 0x82C21190
#line 144
void StateMemcardBootFlow::MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object)
{
    XCORE_ASSERT(object);

    switch (type)
    {
        case EA::Memcard::eMemcardCallback_On_Failed:
            // The boot check failed.
            static_cast<StateMemcardBootFlow *>(object)->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            break;

        case EA::Memcard::eMemcardCallback_On_ShowMessage:
        case EA::Memcard::eMemcardCallback_On_ShowMessage_Response:
            // Messages are shown by the front end.
            break;

        default:
#line 168
            XCORE_ASSERT(false);
            break;
    }
}

} // namespace Flow
} // namespace Sk8

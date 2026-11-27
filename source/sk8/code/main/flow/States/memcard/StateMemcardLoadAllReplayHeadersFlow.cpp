// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardLoadAllReplayHeadersFlow: finds the replay entries of the memory card and loads the header of each.

#include "statememcardloadallreplayheadersflow.hpp"

#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "main/flow/FlowFactory.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization (see StateMemcardDeleteFlow).
#line 22
static StateRegObject sRegStateMemcardLoadAllReplayHeadersFlow(STATE_Memcard_LoadAllReplayHeadersFlow, CreateHelper<StateMemcardLoadAllReplayHeadersFlow>);

// The most entries the flow loads; with none or more on the card it loads nothing.
enum { kMaxReplayHeaderEntries = 40 };

/** \brief Makes the flow state: no file, no entries yet. */
// 0x82C23B70
#line 25
StateMemcardLoadAllReplayHeadersFlow::StateMemcardLoadAllReplayHeadersFlow(Manager *manager) : State(manager)
{
    // DefaultData runs on the StateMemcardBase subobject (the binary stores through it).
    mMemcardFile = NULL; DefaultData();
    ResetFlowState();
}

/**
  \brief Starts the flow: finds every entry of the file, then MemcardCallback loads them one by one.
  \param memcardFile  The file the entries are loaded into.
*/
// 0x82C583B0
#line 33
void StateMemcardLoadAllReplayHeadersFlow::DoLoadAllHeadersFlow(EA::Memcard::IMemcardFile *memcardFile)
{
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);

    StartFlow();
    mMemcardFile = memcardFile;
    SetFlowState(FLOW_FINDING);
    EA::Memcard::MemcardManager::Get()->ShowMessages(false);
    EA::Memcard::MemcardManager::Get()->FindAllEntries(mMemcardFile);
    TransitionTo(&StateMemcardLoadAllReplayHeadersFlow::MemcardLoadAllHeadersFlow);
#line 44
}

/** \brief Accepts no message. */
// 0x82C23CE0
#line 48
bool StateMemcardLoadAllReplayHeadersFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/** \brief Handles no message. */
// 0x82C23CF0
#line 55
FilterResult StateMemcardLoadAllReplayHeadersFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return FR_NotFiltered;
}

/** \brief Enters the state with an accepted message (none is: AcceptImpl accepts nothing). */
// 0x82C584B8
#line 62
void StateMemcardLoadAllReplayHeadersFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));
#line 68
    TransitionTo(&StateMemcardLoadAllReplayHeadersFlow::MemcardLoadAllHeadersFlow);
#line 71
    FilterImpl(msg);
}

/** \brief State function of the flow: once the flow is to exit, closes the loading message, shows the
    memory card messages again and ends the flow. */
// 0x82C44868
#line 76
void StateMemcardLoadAllReplayHeadersFlow::MemcardLoadAllHeadersFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 82
            StatePrintHelper(this).Print("Entering memcard Load All Headers flow...\n");
            break;

        // Update: every header loaded, or the flow failed (MemcardCallback called ExitFlow).
#line 93
        case Event_Update:
            if (ShouldExitFlow())
            {
                if (mShowingPopup)
                {
                    // The loading message is the manager's current message popup, unless it keeps it.
                    if (EA::Memcard::MemcardManager::Get()->GetCloseLoadPopup())
                    {
                        EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                    }
#line 103
                    EA::Memcard::MemcardManager::Get()->SetCloseLoadPopup(true);
#line 107
                    mShowingPopup = false;
                }
#line 109
                EA::Memcard::MemcardManager::Get()->ShowMessages(true);
                TransitionToExit();
                EndFlow();
            }
            break;

#line 117
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 129
}

/** \brief Loads the header of the next entry; past the last one (or the entry limit) ends the flow. */
// 0x82C36F00
#line 133
void StateMemcardLoadAllReplayHeadersFlow::LoadNextEntry()
{
    if (mCurrentEntry == 0)
    {
        mShowingPopup = true;
    }
    else if (mCurrentEntry > kMaxReplayHeaderEntries || mCurrentEntry >= mNumEntries)
    {
        ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
        return;
    }

    // Only the header is read (the replay data is not loaded).
#line 147
    mMemcardFile->SetDontLoad(true);
    SetFlowState(FLOW_LOADING);

    eastl::vector<EA::Memcard::MemcardEntry *, eastl::allocator> *entries = EA::Memcard::MemcardManager::Get()->GetEntries();
    const char *filename = entries->at(mCurrentEntry)->mFilename;
    mMemcardFile->InitFilename(filename);
    XCORE_PRINT("FE", "Fielname was:%s", filename);
    EA::Memcard::MemcardManager::Get()->Load(mMemcardFile);
}

/** \brief Saves no header (empty). */
// 0x82C23D00
#line 159
void StateMemcardLoadAllReplayHeadersFlow::SaveHeader()
{
}

/**
  \brief Memory card callback of the flow: entries found, a header loaded, or the load failed.
  \param type    What the memory card manager reports.
  \param object  The StateMemcardLoadAllReplayHeadersFlow that registered the callback.
*/
// 0x82C37060
#line 165
void StateMemcardLoadAllReplayHeadersFlow::MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object)
{
    XCORE_ASSERT(object);
    StateMemcardLoadAllReplayHeadersFlow *flow = static_cast<StateMemcardLoadAllReplayHeadersFlow *>(object);
    switch (type)
    {
        case EA::Memcard::eMemcardCallback_On_Find_Entries_Done:
            // The entries are known: load them, or end the flow when there are none or too many.
#line 173
            if (flow->GetFlowState() == FLOW_FINDING)
            {
                int numEntries = EA::Memcard::MemcardManager::Get()->GetNumEntries();

                flow->mNumEntries = numEntries;

                // None, or more entries than the flow loads: end the flow and close the loading
                // message. Two branches with the same body (merged in the binary): one condition
                // with || compiles to another block order.
#line 184
                if (numEntries == 0)
                {
                    flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
                    if (EA::Memcard::MemcardManager::Get()->GetCloseLoadPopup())
                    {
                        EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                    }
                    EA::Memcard::MemcardManager::Get()->SetCloseLoadPopup(true);
                }
                else if (numEntries > kMaxReplayHeaderEntries)
                {
                    flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
                    if (EA::Memcard::MemcardManager::Get()->GetCloseLoadPopup())
                    {
                        EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                    }
                    EA::Memcard::MemcardManager::Get()->SetCloseLoadPopup(true);
                }
                else
                {
                    flow->LoadNextEntry();
                }
            }
            break;

#line 203
        case EA::Memcard::eMemcardCallback_On_Failed:
            // A header that fails to load is skipped; any other failure ends the flow.
            if (flow->GetFlowState() == FLOW_LOADING)
            {
                // The same code as eMemcardCallback_On_Load_Done (merged in the binary).
#line 212
                flow->mCurrentEntry++; flow->LoadNextEntry();
            }
            else
            {
                flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            }
            break;

#line 218
        case EA::Memcard::eMemcardCallback_On_Load_Done:
            // One header loaded: on to the next entry.
            if (flow->GetFlowState() == FLOW_LOADING)
            {
                // Both statements on one line, as the PDB has them.
#line 225
                flow->mCurrentEntry++; flow->LoadNextEntry();
            }
            break;

        case EA::Memcard::eMemcardCallback_On_ShowMessage:
        case EA::Memcard::eMemcardCallback_On_ShowMessage_Response:
            // Messages are shown by the front end.
            break;

#line 237
        default:
            // No other callback is expected during this flow.
            XCORE_ASSERT(false);
            break;
    }
#line 242
}

} // namespace Flow
} // namespace Sk8

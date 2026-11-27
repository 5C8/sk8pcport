// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardLoadAllOnlinePhotoFlow: finds the online photo entries of the memory card and loads each one.

#include "statememcardloadallonlinephotoflow.hpp"

#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "main/flow/FlowFactory.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization (see StateMemcardDeleteFlow).
#line 22
static StateRegObject sRegStateMemcardLoadAllOnlinePhotoFlow(STATE_Memcard_LoadAllOnlinePhotoFlow, CreateHelper<StateMemcardLoadAllOnlinePhotoFlow>);

// The most entries the flow loads; with none or more on the card it loads nothing.
enum { kMaxOnlinePhotoEntries = 40 };

/** \brief Makes the flow state: no file, no entries yet. */
// 0x82C239D8
#line 25
StateMemcardLoadAllOnlinePhotoFlow::StateMemcardLoadAllOnlinePhotoFlow(Manager *manager) : State(manager)
{
    // DefaultData runs on the StateMemcardBase subobject (the binary stores through it).
    mMemcardFile = NULL; DefaultData();
    ResetFlowState();
}

/**
  \brief Starts the flow: finds every entry of the file, then MemcardCallback loads them one by one.
  \param memcardFile  The file the entries are loaded into.
*/
// 0x82C581E0
#line 33
void StateMemcardLoadAllOnlinePhotoFlow::DoLoadAllHeadersFlow(EA::Memcard::IMemcardFile *memcardFile)
{
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);

    StartFlow();
    mMemcardFile = memcardFile;
    SetFlowState(FLOW_FINDING);
    EA::Memcard::MemcardManager::Get()->ShowMessages(false);
    EA::Memcard::MemcardManager::Get()->FindAllEntries(mMemcardFile);
    TransitionTo(&StateMemcardLoadAllOnlinePhotoFlow::MemcardLoadAllHeadersFlow);
}

/** \brief Accepts no message. */
// 0x82C23B48
#line 47
bool StateMemcardLoadAllOnlinePhotoFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/** \brief Handles no message. */
// 0x82C23B58
#line 54
FilterResult StateMemcardLoadAllOnlinePhotoFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return FR_NotFiltered;
}

/** \brief Enters the state with an accepted message (none is: AcceptImpl accepts nothing). */
// 0x82C582E8
#line 61
void StateMemcardLoadAllOnlinePhotoFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));
#line 67
    TransitionTo(&StateMemcardLoadAllOnlinePhotoFlow::MemcardLoadAllHeadersFlow);
#line 70
    FilterImpl(msg);
}

/** \brief State function of the flow: once the flow is to exit, shows the memory card messages again and
    ends the flow. */
// 0x82C44728
#line 75
void StateMemcardLoadAllOnlinePhotoFlow::MemcardLoadAllHeadersFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 81
            StatePrintHelper(this).Print("Entering memcard Load All Headers flow...\n");
#line 89
            break;

        // Update: every entry loaded, or the flow failed (MemcardCallback called ExitFlow). This flow
        // opens no popup (unlike StateMemcardLoadAllHeadersFlow): only the flag is cleared.
#line 92
        case Event_Update:
            if (ShouldExitFlow())
            {
                if (mShowingPopup)
                {
                    mShowingPopup = false;
                }
                EA::Memcard::MemcardManager::Get()->ShowMessages(true);
                TransitionToExit();
                EndFlow();
            }
#line 104
            break;

#line 107
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 119
}

/** \brief Loads the next entry; past the last one (or the entry limit) ends the flow. */
// 0x82C36B80
#line 123
void StateMemcardLoadAllOnlinePhotoFlow::LoadNextEntry()
{
    if (mCurrentEntry == 0)
    {
        mShowingPopup = true;
    }
    else if (mCurrentEntry > kMaxOnlinePhotoEntries || mCurrentEntry >= mNumEntries)
    {
        ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
        return;
    }

#line 135
    SetFlowState(FLOW_LOADING);

    eastl::vector<EA::Memcard::MemcardEntry *, eastl::allocator> *entries = EA::Memcard::MemcardManager::Get()->GetEntries();
    EA::Memcard::MemcardEntry *entry = entries->at(mCurrentEntry);
    mMemcardFile->InitFilename(entry->mFilename);
    EA::Memcard::MemcardManager::Get()->Load(mMemcardFile);
#line 142
}

/** \brief Saves no header (empty). */
// 0x82C23B68
#line 146
void StateMemcardLoadAllOnlinePhotoFlow::SaveHeader()
{
}

/**
  \brief Memory card callback of the flow: entries found, an entry loaded, or the load failed.
  \param type    What the memory card manager reports.
  \param object  The StateMemcardLoadAllOnlinePhotoFlow that registered the callback.
*/
// 0x82C36C98
#line 152
void StateMemcardLoadAllOnlinePhotoFlow::MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object)
{
    XCORE_ASSERT(object);
    StateMemcardLoadAllOnlinePhotoFlow *flow = static_cast<StateMemcardLoadAllOnlinePhotoFlow *>(object);
    switch (type)
    {
        case EA::Memcard::eMemcardCallback_On_Find_Entries_Done:
            // The entries are known: load them, or end the flow when there are none or too many.
#line 160
            if (flow->GetFlowState() == FLOW_FINDING)
            {
                int numEntries = EA::Memcard::MemcardManager::Get()->GetNumEntries();

                flow->mNumEntries = numEntries;

                // Two branches with the same call (merged in the binary): one condition with ||
                // compiles to another block order.
                if (numEntries == 0)
                {
                    flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
                }
                else if (numEntries > kMaxOnlinePhotoEntries)
                {
                    // More entries than the flow loads: none is loaded.
                    flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
                }
                else
                {
                    flow->LoadNextEntry();
                }
            }
            break;

#line 180
        case EA::Memcard::eMemcardCallback_On_Failed:
            // An entry that fails to load is skipped; any other failure ends the flow.
            if (flow->GetFlowState() == FLOW_LOADING)
            {
                // The same code as eMemcardCallback_On_Load_Done (merged in the binary).
#line 189
                flow->mCurrentEntry++; flow->LoadNextEntry();
            }
            else
            {
                flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            }
            break;

#line 195
        case EA::Memcard::eMemcardCallback_On_Load_Done:
            // One entry loaded: on to the next one.
            if (flow->GetFlowState() == FLOW_LOADING)
            {
                // Both statements on one line, as the PDB has them.
#line 202
                flow->mCurrentEntry++; flow->LoadNextEntry();
            }
            break;

        case EA::Memcard::eMemcardCallback_On_ShowMessage:
        case EA::Memcard::eMemcardCallback_On_ShowMessage_Response:
            // Messages are shown by the front end.
            break;

#line 214
        default:
            // No other callback is expected during this flow.
            XCORE_ASSERT(false);
            break;
    }
#line 219
}

} // namespace Flow
} // namespace Sk8

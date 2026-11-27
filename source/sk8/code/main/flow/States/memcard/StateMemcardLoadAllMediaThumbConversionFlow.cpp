// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardLoadAllMediaThumbConversionFlow: finds the media entries of the memory card and loads each one, so
/// its thumbnail can be converted.

#include "statememcardloadallmediathumbconversionflow.hpp"

#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "main/flow/FlowFactory.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization (see StateMemcardDeleteFlow).
#line 22
static StateRegObject sRegStateMemcardLoadAllMediaThumbConversionFlow(STATE_Memcard_LoadAllMediaThumbConversionFlow, CreateHelper<StateMemcardLoadAllMediaThumbConversionFlow>);

// The most entries the flow loads; with none or more on the card it loads nothing.
enum { kMaxMediaEntries = 40 };

/** \brief Makes the flow state: no file, no entries yet. */
// 0x82C23820
#line 25
StateMemcardLoadAllMediaThumbConversionFlow::StateMemcardLoadAllMediaThumbConversionFlow(Manager *manager) : State(manager)
{
    // DefaultData runs on the StateMemcardBase subobject (the binary stores through it).
    mMemcardFile = NULL; DefaultData();
    ResetFlowState();
}

/**
  \brief Starts the flow: finds every entry of the file, then MemcardCallback loads them one by one.
  \param memcardFile  The file the entries are loaded into.
*/
// 0x82C58010
#line 33
void StateMemcardLoadAllMediaThumbConversionFlow::DoLoadAllHeadersFlow(EA::Memcard::IMemcardFile *memcardFile)
{
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);

    StartFlow();
    mMemcardFile = memcardFile;
    SetFlowState(FLOW_FINDING);
    EA::Memcard::MemcardManager::Get()->ShowMessages(false);
    EA::Memcard::MemcardManager::Get()->FindAllEntries(mMemcardFile);
    TransitionTo(&StateMemcardLoadAllMediaThumbConversionFlow::MemcardLoadAllHeadersFlow);
}

/** \brief Accepts no message. */
// 0x82C23990
#line 47
bool StateMemcardLoadAllMediaThumbConversionFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/** \brief Handles no message. */
// 0x82C239A0
#line 54
FilterResult StateMemcardLoadAllMediaThumbConversionFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return FR_NotFiltered;
}

/** \brief Enters the state with an accepted message (none is: AcceptImpl accepts nothing). */
// 0x82C58118
#line 61
void StateMemcardLoadAllMediaThumbConversionFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));
#line 67
    TransitionTo(&StateMemcardLoadAllMediaThumbConversionFlow::MemcardLoadAllHeadersFlow);
#line 70
    FilterImpl(msg);
}

/** \brief State function of the flow: once the flow is to exit, shows the memory card messages again and
    ends the flow. */
// 0x82C445E8
#line 75
void StateMemcardLoadAllMediaThumbConversionFlow::MemcardLoadAllHeadersFlow(EventType event)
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
// 0x82C36800
#line 123
void StateMemcardLoadAllMediaThumbConversionFlow::LoadNextEntry()
{
    if (mCurrentEntry == 0)
    {
        mShowingPopup = true;
    }
    else if (mCurrentEntry > kMaxMediaEntries || mCurrentEntry >= mNumEntries)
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
// 0x82C239B0
#line 146
void StateMemcardLoadAllMediaThumbConversionFlow::SaveHeader()
{
}

/**
  \brief Memory card callback of the flow: entries found, an entry loaded, or the load failed.
  \param type    What the memory card manager reports.
  \param object  The StateMemcardLoadAllMediaThumbConversionFlow that registered the callback.
*/
// 0x82C36918
#line 152
void StateMemcardLoadAllMediaThumbConversionFlow::MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object)
{
    XCORE_ASSERT(object);
    StateMemcardLoadAllMediaThumbConversionFlow *flow = static_cast<StateMemcardLoadAllMediaThumbConversionFlow *>(object);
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
                else if (numEntries > kMaxMediaEntries)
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

#line 179
        case EA::Memcard::eMemcardCallback_On_Load_Done:
            // One entry loaded: on to the next one.
            if (flow->GetFlowState() == FLOW_LOADING)
            {
                // Both statements on one line, as the PDB has them.
#line 186
                flow->mCurrentEntry++; flow->LoadNextEntry();
            }
            break;

#line 191
        case EA::Memcard::eMemcardCallback_On_Failed:
            // An entry that fails to load is skipped; any other failure ends the flow.
            if (flow->GetFlowState() == FLOW_LOADING)
            {
#line 200
                flow->mCurrentEntry++; flow->LoadNextEntry();
            }
            else
            {
                flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            }
            break;

        case EA::Memcard::eMemcardCallback_On_ShowMessage:
        case EA::Memcard::eMemcardCallback_On_ShowMessage_Response:
            // Messages are shown by the front end.
            break;

#line 215
        default:
            // No other callback is expected during this flow.
            XCORE_ASSERT(false);
            break;
    }
#line 220
}

} // namespace Flow
} // namespace Sk8

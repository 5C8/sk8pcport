// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardLoadAllHeadersFlow: finds the profile entries of the memory card and loads their headers.

#include "statememcardloadallheadersflow.hpp"

#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "fe/fe.h"
#include "fe/systemhud.hpp"
#include "main/flow/FlowFactory.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization (see StateMemcardDeleteFlow).
#line 19
static StateRegObject sRegStateMemcardLoadAllHeadersFlow(STATE_Memcard_LoadAllHeaders, CreateHelper<StateMemcardLoadAllHeadersFlow>);

// The most profiles the flow loads; with more on the card it warns and loads none.
enum { kMaxProfileEntries = 6 };

/** \brief Makes the flow state: no file, not changing the skater, no entries yet. */
// 0x82C23620
#line 22
StateMemcardLoadAllHeadersFlow::StateMemcardLoadAllHeadersFlow(Manager *manager) : State(manager)
{
    // DefaultData runs on the StateMemcardBase subobject (the binary stores through it).
    mMemcardFile = NULL; mChangingSkater = false; DefaultData();
    ResetFlowState();
}

/**
  \brief Starts loading the headers: finds every entry of the file, then MemcardCallback loads them one by one.
  \param memcardFile  The file whose entries are loaded.
*/
// 0x82C65768
#line 30
void StateMemcardLoadAllHeadersFlow::DoLoadAllHeadersFlow(EA::Memcard::IMemcardFile *memcardFile)
{
    EA::Memcard::MemcardManager::Get()->SetProcessingBootFlow(true);
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);
    mChangingSkater = false;
    StartFlow();
    mMemcardFile = memcardFile;
    SetFlowState(FLOW_FINDING);
    EA::Memcard::MemcardManager::Get()->ShowMessages(false);

    EA::Memcard::MemcardManager::Get()->EnableMonitor();

    EA::Memcard::MemcardManager::Get()->FindAllEntries(mMemcardFile);
    TransitionTo(&StateMemcardLoadAllHeadersFlow::MemcardLoadAllHeadersFlow);
}

/**
  \brief Starts loading the headers to change the skater: lets the player pick the device first;
         the entries are found once it is set (OnSetActiveDeviceDone).
  \param memcardFile  The file whose entries are loaded.
*/
// 0x82C658A8
#line 48
void StateMemcardLoadAllHeadersFlow::DoChangeSkatersLoadAllHeadersFlow(EA::Memcard::IMemcardFile *memcardFile)
{
    EA::Memcard::MemcardManager::Get()->SetProcessingBootFlow(true);
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);
    mChangingSkater = true;
    StartFlow();
    mMemcardFile = memcardFile;
    SetFlowState(FLOW_FINDING);
    EA::Memcard::MemcardManager::Get()->ShowMessages(false);

    EA::Memcard::MemcardManager::Get()->EnableMonitor();

    if (XenonSystemHudMonitor::IsCurrentUserSignedIn(false))
    {
        // Bring up the device selector for the signed-in player, even when only one device
        // is attached.
        EA::Memcard::MemcardManager::Get()->SetUserIndex(XenonSystemHudMonitor::GetUserIndex());
        EA::Memcard::MemcardManager::Get()->SetForceShowHUD();
    }

    // The entries are found once the device is set (MemcardCallback calls
    // OnSetActiveDeviceDone).

    TransitionTo(&StateMemcardLoadAllHeadersFlow::MemcardLoadAllHeadersFlow);
}

/** \brief The device is set: when changing the skater, finds the entries on it. */
// 0x82C23778
#line 76
void StateMemcardLoadAllHeadersFlow::OnSetActiveDeviceDone()
{
    if (mChangingSkater)
    {
        EA::Memcard::MemcardManager::Get()->FindAllEntries(mMemcardFile);
    }
}

/** \brief The operation reported to the flow manager: changing the skater or loading all headers. */
// 0x82C237B8
#line 86
EA::Memcard::MemcardEntryState StateMemcardLoadAllHeadersFlow::GetFlowType()
{
    if (mChangingSkater)
    {
        return EA::Memcard::MEMCARD_CHANGE_SKATER;
    }
    else
    {
        return EA::Memcard::MEMCARD_LOAD_ALL_HEADERS;
    }
}

/** \brief Entering the state does nothing (the front end manager is fetched and not used). */
// 0x82C57AA8
#line 100
void StateMemcardLoadAllHeadersFlow::OnEnterState()
{
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
}

/** \brief Leaving the state does nothing (the front end manager is fetched and not used). */
// 0x82C57AB0
#line 107
void StateMemcardLoadAllHeadersFlow::OnLeaveState()
{
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
}

/** \brief Accepts no message. */
// 0x82C237D8
#line 114
bool StateMemcardLoadAllHeadersFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/** \brief Handles no message. */
// 0x82C237E8
#line 121
FilterResult StateMemcardLoadAllHeadersFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return FR_NotFiltered;
}

/** \brief Enters the state with an accepted message (none is: AcceptImpl accepts nothing). */
// 0x82C65A20
#line 128
void StateMemcardLoadAllHeadersFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));
#line 134
    TransitionTo(&StateMemcardLoadAllHeadersFlow::MemcardLoadAllHeadersFlow);
#line 137
    FilterImpl(msg);
}

/** \brief State function of the flow: once the flow is to exit, closes the loading popup, shows the
    memory card messages again and ends the flow. */
// 0x82C57AB8
#line 142
void StateMemcardLoadAllHeadersFlow::MemcardLoadAllHeadersFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 148
            StatePrintHelper(this).Print("Entering memcard Load All Headers flow...\n");
#line 156
            break;

        case Event_Update:
            // Every header loaded, or the flow failed (MemcardCallback / PopupCallback called ExitFlow).
            if (ShouldExitFlow())
            {
                if (mShowingPopup)
                {
                    FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                    fe->ClosePopup(mPopupID);
                    mShowingPopup = false;
                }
#line 168
                EA::Memcard::MemcardManager::Get()->ShowMessages(true);
                TransitionToExit();
                EndFlow();
            }
#line 173
            break;

#line 176
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 188
}

/** \brief Loads the header of the next entry; past the last one (or the profile limit) ends the flow.
    The first call opens the loading popup. */
// 0x82C57C08
#line 192
void StateMemcardLoadAllHeadersFlow::LoadNextEntry()
{
    if (mCurrentEntry == 0)
    {
        FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

        mPopupID = fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_Loading);
        mShowingPopup = true;

        // The boot flow part is over once the entries are found.
#line 203
        EA::Memcard::MemcardManager::Get()->SetProcessingBootFlow(false);
    }
    else if (mCurrentEntry > kMaxProfileEntries || mCurrentEntry >= mNumEntries)
    {
        // Every entry is loaded.
        EA::Memcard::MemcardManager::Get()->SetProcessingBootFlow(false);
        ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
        return;
    }

    // Only the header is wanted: the file is not loaded, its name is enough.
#line 215
    mMemcardFile->SetDontLoad(true); SetFlowState(FLOW_LOADING);

    eastl::vector<EA::Memcard::MemcardEntry *, eastl::allocator> *entries = EA::Memcard::MemcardManager::Get()->GetEntries();
    EA::Memcard::MemcardEntry *entry = entries->at(mCurrentEntry);
    mMemcardFile->InitFilename(entry->mFilename);

    // Nothing is read from the card: report the load as done at once, which moves on to the
    // next entry.
#line 226
    MemcardCallback(EA::Memcard::eMemcardCallback_On_Load_Done, this);
#line 228
}

/** \brief Saves no header (empty). */
// 0x82C237F8
#line 232
void StateMemcardLoadAllHeadersFlow::SaveHeader()
{
}

/**
  \brief Popup callback of the no profiles / too many profiles messages: ends the flow.
  \param popupid  The popup.
  \param index    The option picked.
  \param pObject  The StateMemcardLoadAllHeadersFlow that opened the popup.
*/
// 0x82C23800
#line 238
void StateMemcardLoadAllHeadersFlow::PopupCallback(int popupid, int index, void *pObject)
{
    StateMemcardLoadAllHeadersFlow *flow = static_cast<StateMemcardLoadAllHeadersFlow *>(pObject);
    flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
}

/**
  \brief Memory card callback of the flow: entries found, a header loaded, the load failed, or the device set.
  \param type    What the memory card manager reports.
  \param object  The StateMemcardLoadAllHeadersFlow that registered the callback.
*/
// 0x82C57D50
#line 246
void StateMemcardLoadAllHeadersFlow::MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object)
{
    XCORE_ASSERT(object);
    StateMemcardLoadAllHeadersFlow *flow = static_cast<StateMemcardLoadAllHeadersFlow *>(object);
    switch (type)
    {
        case EA::Memcard::eMemcardCallback_On_Find_Entries_Done:
            // The entries are known: load them, or tell the player there are none or too many.
            if (flow->GetFlowState() == FLOW_FINDING)
            {
                flow->mNumEntries = EA::Memcard::MemcardManager::Get()->GetNumProfileEntries();

                if (flow->mNumEntries == 0)
                {
                    flow->SetFlowState(FLOW_NO_ENTRIES_FOUND_MESSAGE);
                    FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                    flow->mPopupID = fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_NoProfilesFound, flow, PopupCallback);
                    EA::Memcard::MemcardManager::Get()->SetProcessingBootFlow(false);
                }
                else if (flow->mNumEntries > kMaxProfileEntries)
                {
                    flow->SetFlowState(FLOW_TOO_MANY_ENTRIES_MESSAGE);
                    FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                    flow->mPopupID = fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_TooManyProfilesWarning, flow, PopupCallback);
                    EA::Memcard::MemcardManager::Get()->SetProcessingBootFlow(false);
                }
                else
                {
                    flow->LoadNextEntry();
                }
            }
            break;

#line 280
        case EA::Memcard::eMemcardCallback_On_Failed:
            // A header that fails to load is skipped; any other failure ends the flow.
            if (flow->GetFlowState() == FLOW_LOADING)
            {
                // The same code as eMemcardCallback_On_Load_Done (merged in the binary).
#line 289
                flow->mCurrentEntry++; flow->LoadNextEntry();
            }
            else
            {
                flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            }
            break;

#line 295
        case EA::Memcard::eMemcardCallback_On_Load_Done:
            // One header loaded (LoadNextEntry reports it at once): on to the next entry.
            if (flow->GetFlowState() == FLOW_LOADING)
            {
#line 302
                flow->mCurrentEntry++; flow->LoadNextEntry();
            }
            break;

#line 306
        case EA::Memcard::eMemcardCallback_On_Set_Active_Card_Done:
            // The player picked the device (changing the skater).
            flow->OnSetActiveDeviceDone();
            break;

        case EA::Memcard::eMemcardCallback_On_ShowMessage:
        case EA::Memcard::eMemcardCallback_On_ShowMessage_Response:
            // Messages are shown by the front end.
            break;

#line 319
        default:
            // No other callback is expected during this flow.
            XCORE_ASSERT(false);
            break;
    }
}

} // namespace Flow
} // namespace Sk8

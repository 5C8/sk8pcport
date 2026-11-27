// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardLoadFlow: loads the profile from the memory card (confirming a destructive load), then in media
/// mode the photo and replay files of the profile and their thumbnails.

#include "statememcardloadflow.hpp"

#include "be/be.h"
#include "be/be_profile.h"
#include "be/beMemoryCard/dev/include/sk8memcardinterface.hpp"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/main/bestate_mainmenu.h"
#include "fe/fe.h"
#include "main/flow/FlowFactory.h"
#include "rw/core/stdc/string.h"

#include <string.h>

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization (see StateMemcardDeleteFlow).
#line 19
static StateRegObject sRegStateMemcardLoadFlow(STATE_Memcard_LoadFlow, CreateHelper<StateMemcardLoadFlow>);

/** \brief Makes the load flow state: no file, no media load running, and no flow state. */
// 0x82C223C0
#line 24
StateMemcardLoadFlow::StateMemcardLoadFlow(Manager *manager) : State(manager)
{
    mLoadMedia = false; mLoadingMediaFile = false; mMemcardFile = NULL; mMemcardFileOpenInProgress = false; mRelistProfile = false; mThumbnailsFound = false; mLoadingMediaFiles = true;
    ResetFlowState();
}

/**
  \brief Starts the load: for a profile, checks the card first (MemcardCallback goes on in OnCardCheckDone).
  \param memcardFile  The file to load.
*/
// 0x82C7F080
#line 31
void StateMemcardLoadFlow::DoLoadFlow(EA::Memcard::IMemcardFile *memcardFile)
{
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);

    StartFlow();

    // After StartFlow, which clears the file (DefaultData).
    mMemcardFile = memcardFile;
    if (memcardFile->GetSaveType() == EA::Memcard::SAVETYPE_PROFILE)
    {
        SetFlowState(FLOW_CHECK_CARD);
        EA::Memcard::MemcardManager::Get()->CheckCard(RealmcIface::CARD_UNKNOWN);
    }

    // Other kinds of file are not loaded here.
#line 59
    TransitionTo(&StateMemcardLoadFlow::MemcardLoadFlow);
}

/**
  \brief Reloads the media thumbnails (after a device change): finds the entries of the file, then loads the
         media files of the profile (FindAllThumbnails, MemcardLoadMediaFlow).
  \param memcardFile  The file whose entries are found.
*/
// 0x82C79CA8
#line 64
void StateMemcardLoadFlow::DoThumbnailRefreshLoadFlow(EA::Memcard::IMemcardFile *memcardFile)
{
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);

    StartFlow();
    mMemcardFile = memcardFile;
    SetFlowState(FLOW_FILE_LOADING);
    TransitionTo(&StateMemcardLoadFlow::FindAllThumbnails);
}

/** \brief Starts loading the media files: clears the browser lists of every mode and starts at the first entry. */
// 0x82C36358
#line 76
void StateMemcardLoadFlow::DoMediaLoadFlow()
{
    Sk8::BE::ProfileBackEnd *profile = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    for (int mode = Sk8::BE::ProfileBackEnd::eBrowserMode_Photos; mode < Sk8::BE::ProfileBackEnd::eBrowserMode_Total; ++mode)
        profile->ClearBrowserFilesPerMode(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mode));

    mItr = EA::Memcard::MemcardManager::Get()->GetEntries()->begin();
}

/**
  \brief One step of the media load (called each update while no file is open): opens the entry at mItr when it
         is a photo, replay, online photo or online footage file of the current profile, else skips it. Past
         the last entry the flow goes on to FLOW_MEDIA_LOADED.
*/
// 0x82C73738
#line 87
void StateMemcardLoadFlow::DoMediaLoadLoop()
{
    if (mLoadingMediaFile)
        return;

    eastl::string profileName(static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->GetProfileName());

    // Media entry names start with the name of the profile they belong to, up to the first '_'.
    char filename[64];
    rw::core::stdc::StringnCopy(filename, (*mItr)->mFilename, sizeof(filename));

    int delimiterIndex = GetFirstDelimiterIndex('_', filename, sizeof(filename));

    bool isProfileEntry = false;
    if (delimiterIndex != -1)
    {
        eastl::string entryName((*mItr)->mFilename);
        entryName = entryName.substr(0, delimiterIndex);
        if (profileName == entryName)
        {
            isProfileEntry = true;
        }
    }

    // A media file of this profile: open it in the front end's file of its kind; the browser mode
    // (mMediaMode) says where MemcardMediaExtracted lists it.


#line 115
    if (((*mItr)->mSaveType == EA::Memcard::SAVETYPE_PHOTO || (*mItr)->mSaveType == EA::Memcard::SAVETYPE_REPLAY || (*mItr)->mSaveType == EA::Memcard::SAVETYPE_ONLINE_PHOTO || (*mItr)->mSaveType == EA::Memcard::SAVETYPE_ONLINE_FOOTAGE) && isProfileEntry)
    {
        mMemcardFileOpenInProgress = true;
        if ((*mItr)->mSaveType == EA::Memcard::SAVETYPE_PHOTO)
        {
            mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActivePhoto();
            mMediaMode = Sk8::BE::ProfileBackEnd::eBrowserMode_Photos;
        }
        else if ((*mItr)->mSaveType == EA::Memcard::SAVETYPE_REPLAY)
        {
            mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveReplay();
            mMediaMode = Sk8::BE::ProfileBackEnd::eBrowserMode_Replays;
        }
        else if ((*mItr)->mSaveType == EA::Memcard::SAVETYPE_ONLINE_PHOTO)
        {
#line 132
            mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveOnlinePhoto();
            mMediaMode = Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Photos;
        }
        else if ((*mItr)->mSaveType == EA::Memcard::SAVETYPE_ONLINE_FOOTAGE)
        {
#line 138
            mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveOnlineFootage();
            mMediaMode = Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Replays;
        }

        // The save type prefix and the entry name (fullName is built and not used).
        char prefix[6] = { 0 };
        rw::core::stdc::StringCopy(prefix, mMemcardFile->GetSaveTypePrefix());

        prefix[5] = '\0';
        eastl::string fullName;
        fullName += prefix;
        fullName += "_";
        fullName += (*mItr)->mFilename;
        mMemcardFile->InitFilename((*mItr)->mFilename);

        // Only the header is read; MemcardCallback hears when it is (FLOW_FILE_LOADING).
        EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);
        mMemcardFile->SetDontLoad(true);
        EA::Memcard::MemcardManager::Get()->Load(mMemcardFile);
    }
    // Not a media file of this profile: skip it.
    else
    {
        // Past the last entry, the media are loaded.
        mLoadingMediaFile = false;
        ++mItr;
        if (mItr == EA::Memcard::MemcardManager::Get()->GetEntries()->end())
        {
            SetFlowState(FLOW_MEDIA_LOADED);
            mLoadingMediaFiles = false;
            MemcardCallback(EA::Memcard::eMemcardCallback_On_Load_Done, this);
        }
    }

}

/**
  \brief The card check is done: after a card removal the profile list is reloaded (MemcardLoadFlow); else a
         profile is loaded, asking first when one is loaded already (the load replaces it).
*/
// 0x82C64DD0
#line 174
void StateMemcardLoadFlow::OnCardCheckDone()
{
    if (EA::Memcard::MemcardManager::Get()->WasCardRemoved())
    {
        EA::Memcard::MemcardManager::Get()->ClearCardRemoved();
        SetMemcardRelistProfile(true);
    }
    else if (mMemcardFile->GetSaveType() == EA::Memcard::SAVETYPE_PROFILE)
    {
        if (EA::Memcard::MemcardManager::Get()->IsProfileLoaded())
        {
            SetFlowState(FLOW_CONFIRM_DESTRUCTIVE_LOAD);
            // Its callback (MemcardMessageDestrcutiveLoadCallback) loads or fails the flow.
            FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_DestructiveLoad, this, MemcardMessageDestrcutiveLoadCallback);
        }
        else
        {
            SetFlowState(FLOW_LOADING);
            EA::Memcard::MemcardManager::Get()->Load(mMemcardFile);
        }
    }
}

/** \brief Accepts no message. */
// 0x82C22550
#line 200
bool StateMemcardLoadFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/** \brief Handles no message. */
// 0x82C22560
#line 207
FilterResult StateMemcardLoadFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return FR_NotFiltered;
}

/** \brief Enters the state with an accepted message (none is: AcceptImpl accepts nothing). */
// 0x82C7F180
#line 214
void StateMemcardLoadFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));
#line 220
    TransitionTo(&StateMemcardLoadFlow::MemcardLoadFlow);
#line 223
    FilterImpl(msg);
}

/** \brief State function of the load: switches to the media load once the profile is loaded, restarts the
    profile list after a card removal, and ends the flow once it is to exit. */
// 0x82C79D68
#line 229
void StateMemcardLoadFlow::MemcardLoadFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 235
            StatePrintHelper(this).Print("Entering memcard Load flow...\n");
            break;

        // Update: the profile is loaded (MemcardCallback set mLoadMedia), the card was removed
        // (mRelistProfile), or the flow is done.
#line 244
        case Event_Update:
#line 247
            if (mLoadMedia)
            {
                mLoadMedia = false;
                TransitionTo(&StateMemcardLoadFlow::MemcardLoadMediaFlow);
            }

            if (mRelistProfile)
            {
                mRelistProfile = false;

                // Start over with the headers of every profile (StateMemcardLoadAllHeadersFlow).
                Manager &flowMan = SK8App->GetFlowMan();
                StateMessage_Memcard_Start_Flow *message = new (kMemCategory_BE, "FlowMessage", EA::Allocator::MEM_PERM) StateMessage_Memcard_Start_Flow();
                message->mEntryState = EA::Memcard::MEMCARD_LOAD_ALL_HEADERS;
                message->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();
                flowMan.SendMessage(Net::Ptr<StateMessage>(message));

                TransitionToExit();
            }

            if (ShouldExitFlow())
            {
#line 272
                TransitionToExit();
                EndFlow();
            }
            break;

#line 279
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 291
}

/** \brief State function of the media load: runs DoMediaLoadLoop each update while no file is open, and ends
    the flow once it is to exit. */
// 0x82C73C80
#line 295
void StateMemcardLoadFlow::MemcardLoadMediaFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 301
            StatePrintHelper(this).Print("Entering memcard Load Media flow...\n");
            mLoadingMediaFiles = true;
            DoMediaLoadFlow();
#line 311
            break;

        // Update: one step of the media load at a time (MemcardCallback hears when a file is read).
#line 315
        case Event_Update:
            if (mLoadingMediaFiles && !mMemcardFileOpenInProgress)
            {
                DoMediaLoadLoop();
            }

            if (ShouldExitFlow())
            {
                TransitionToExit();
                EndFlow();
            }
#line 326
            break;

#line 329
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 341
}

/** \brief State function of the thumbnail refresh: finds the entries, then loads the media files when there
    are any (MemcardLoadMediaFlow), else ends the flow. */
// 0x82C73DB8
#line 345
void StateMemcardLoadFlow::FindAllThumbnails(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 351
            StatePrintHelper(this).Print("Entering find all thumbnails...\n");
            mThumbnailsFound = false;
            EA::Memcard::MemcardManager::Get()->FindAllEntries(mMemcardFile);
#line 355
            break;

#line 358
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;

        // Update: MemcardCallback sets mThumbnailsFound once the entries are known.
#line 364
        case Event_Update:
            if (mThumbnailsFound)
            {
                if (EA::Memcard::MemcardManager::Get()->GetNumEntries() > 0)
                {
                    TransitionTo(&StateMemcardLoadFlow::MemcardLoadMediaFlow);
                }
                else
                {
                    ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
                }
            }
            if (ShouldExitFlow())
            {
                TransitionToExit();
                EndFlow();
            }
#line 382
            break;

#line 391
        case Event_Exit:
            // Leaving the thumbnail refresh.
            StatePrintHelper(this).Print("Exiting find all thumbnails...\n");
            break;
    }
#line 397
}

/**
  \brief Memory card callback of the load: card checked, entries found, a file loaded or failed, autosave
         switched on, or the corrupt file message answered.
  \param type    What the memory card manager reports.
  \param object  The StateMemcardLoadFlow that registered the callback.
*/
// 0x82C6CC80
#line 401
void StateMemcardLoadFlow::MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object)
{
    XCORE_ASSERT(object);
    StateMemcardLoadFlow *flow = static_cast<StateMemcardLoadFlow *>(object);
    switch (type)
    {
        case EA::Memcard::eMemcardCallback_On_Find_Entries_Done:
            // The entries are known (FindAllThumbnails).
            flow->SetThumbnailsFound();
            break;

        case EA::Memcard::eMemcardCallback_On_Load_Done:
            // The profile is loaded: load the media files next (MemcardLoadFlow).
            if (flow->GetFlowState() == FLOW_LOADING)
            {
                flow->mLoadMedia = true;
                flow->SetFlowState(FLOW_FILE_LOADING);
            }
            // A media file's header is read: list it, then go on with the next entry; past the
            // last one, report FLOW_MEDIA_LOADED through this callback.
#line 431
            else if (flow->GetFlowState() == FLOW_FILE_LOADING)
            {
                flow->SetMemcardFileOpenInProgress(false);
                flow->MemcardMediaExtracted();

                flow->mLoadingMediaFile = false;
                ++flow->mItr;
                if (flow->mItr == EA::Memcard::MemcardManager::Get()->GetEntries()->end())
                {
                    flow->SetFlowState(FLOW_MEDIA_LOADED);
                    flow->mLoadingMediaFiles = false;
                    // (type is eMemcardCallback_On_Load_Done: the binary passes it on unchanged.)
                    MemcardCallback(type, object);
                }
            }
            // Everything is loaded: switch autosave on when needed, else done; close the loading message.
            else if (flow->GetFlowState() == FLOW_MEDIA_LOADED)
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

                if (EA::Memcard::MemcardManager::Get()->GetCloseLoadPopup())
                {
                    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                }
                EA::Memcard::MemcardManager::Get()->SetCloseLoadPopup(true);
            }
            break;

#line 467
        case EA::Memcard::eMemcardCallback_On_Failed:
            // The card was removed: close the loading message, tell the main menu the profile changed, fail.
            if (EA::Memcard::MemcardManager::Get()->WasCardRemoved())
            {
                if (EA::Memcard::MemcardManager::Get()->GetCloseLoadPopup())
                {
                    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                }
                EA::Memcard::MemcardManager::Get()->SetCloseLoadPopup(true);

                BackEndState_MainMenu *mainMenu = static_cast<BackEndState_MainMenu *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_MainMenu));
                mainMenu->ProfileChanged();

                EA::Memcard::MemcardManager::Get()->ClearCardRemoved();

                flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            }
            // A failure outside the media load: reload the profile list (MemcardLoadFlow).
#line 489
            else if (flow->GetFlowState() != FLOW_NONE && flow->GetFlowState() != FLOW_FILE_LOADING)
            {
                flow->SetMemcardRelistProfile(true);
            }
            // A media file failed (corrupt): skip it and ask whether to go on loading.
            else if (flow->GetFlowState() != FLOW_NONE)
            {
                if (EA::Memcard::MemcardManager::Get()->GetCloseLoadPopup())
                {
                    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                }
                EA::Memcard::MemcardManager::Get()->SetCloseLoadPopup(true);

                flow->FileFailedCleanup();

                flow->SetMemcardFileOpenInProgress(false);
                flow->mLoadingMediaFile = false;

                ++flow->mItr;
                if (flow->mItr == EA::Memcard::MemcardManager::Get()->GetEntries()->end())
                {
                    flow->SetFlowState(FLOW_MEDIA_LOADED);
                    flow->mLoadingMediaFiles = false;
                    MemcardCallback(EA::Memcard::eMemcardCallback_On_Load_Done, object);
                }
                else
                {
                    // The media load waits for the answer (eMemcardCallback_On_Continue_Loading_After_Corrupt_Popup_Done).
                    flow->mLoadingMediaFiles = false;
                    EA::Memcard::Sk8IFEMemcard::Get()->OpenContinueLoadingAfterCorruptPopup();
                }
            }
            // FLOW_NONE: never FLOW_FILE_LOADING at once, so nothing happens (kept as the binary has it).
            else if (flow->GetFlowState() == FLOW_FILE_LOADING)
            {
                flow->SetMemcardFileOpenInProgress(false);
                flow->mLoadingMediaFile = false;
                ++flow->mItr;
                if (flow->mItr == EA::Memcard::MemcardManager::Get()->GetEntries()->end())
                {
                    flow->SetFlowState(FLOW_MEDIA_LOADED);
                    flow->mLoadingMediaFiles = false;
                    // The binary repeats the callback with the same type here.
                    MemcardCallback(type, object);
                }
            }
            break;

#line 535
        case EA::Memcard::eMemcardCallback_On_Continue_Loading_After_Corrupt_Popup_Done:
            // The player goes on loading: DoMediaLoadLoop resumes.
            flow->mLoadingMediaFiles = true;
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
                    // Its callback (MemcardMessageAutoSaveDisableCallback) ends the flow.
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

        case EA::Memcard::eMemcardCallback_On_Card_Check_done:
            // (DoLoadFlow checked the card.)
            flow->OnCardCheckDone();
            break;

#line 572
        default:
            // No other callback is expected during this flow.
            XCORE_ASSERT(false);
            break;
    }
#line 577
}

/** \brief A media file's header is read: lists the file in the profile's browser of its mode (mMediaMode) and
    counts it for the names of new media files. */
// 0x82C64F18
#line 581
void StateMemcardLoadFlow::MemcardMediaExtracted()
{
    eastl::string filename(mMemcardFile->GetFilename());

    char name[128];
    rw::core::stdc::StringnCopy(name, filename.c_str(), filename.size());

    wchar_t fileDesc[64];
    name[filename.size()] = '\0';
    memcpy(fileDesc, mMemcardFile->GetwFilename(), sizeof(fileDesc));

    Sk8::BE::ProfileBackEnd *profile = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    profile->AddBrowserFile(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mMediaMode), name, fileDesc, profile->GetProfileName(), 0, 0, 0, 0, 0, 0);

    if (mMediaMode == Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Photos)
    {
        // An online photo's name ends in its number after the last 'O': new ones are numbered
        // after the highest.


        const char *lastO = rw::core::stdc::FindLastCharInString(name, 'O');
        int number = rw::core::stdc::ConvertAToI(lastO + 1);
        profile->SetMediaStringAppendsVal(Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Photos, number + 1);
    }
    else
    {
        profile->AddMediaStringAppendsVal(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mMediaMode));
    }
}

/**
  \brief Popup callback of the destructive load message: yes loads the profile, no tells the main menu the
         profile changed and fails the flow.
  \param popupId  The popup.
  \param index    The option picked (1: yes).
  \param pObject  The StateMemcardLoadFlow that opened the popup.
*/
// 0x82C56678
#line 611
void StateMemcardLoadFlow::MemcardMessageDestrcutiveLoadCallback(int popupId, int index, void *pObject)
{
    StateMemcardLoadFlow *flow = static_cast<StateMemcardLoadFlow *>(pObject);


    if (index == 1)
    {
        flow->SetFlowState(FLOW_LOADING);
        EA::Memcard::MemcardManager::Get()->Load(flow->mMemcardFile);
    }
    else
    {
        // The loaded profile stays.

        BackEndState_MainMenu *mainMenu = static_cast<BackEndState_MainMenu *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_MainMenu));
        mainMenu->ProfileChanged();

        flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
    }
}

/** \brief Popup callback of the autosave disable message (pObject: the flow): the load fails. */
// 0x82C22570
#line 633
void StateMemcardLoadFlow::MemcardMessageAutoSaveDisableCallback(int popupId, int index, void *pObject)
{
    // Whatever the choice, the flow ends with MEMCARD_RESULT_FAIL.
    static_cast<StateMemcardLoadFlow *>(pObject)->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
}

/**
  \brief Finds the first delimiter in a file name.
  \param delimiter       The character looked for.
  \param filename        The file name.
  \param filenameLength  The most characters looked at.
  \return                The index of the first delimiter before the end of the string, or -1.
*/
// 0x82C22590
#line 639
int StateMemcardLoadFlow::GetFirstDelimiterIndex(char delimiter, char filename[], int filenameLength)
{
    int index = -1;
    bool endOfString = false;
    for (int i = 0; i < filenameLength && !endOfString && index == -1; ++i)
    {
        char c = filename[i];

        if (c == '\0')
            endOfString = true;
        else if (c == delimiter)
            index = i;
    }

    return index;
}

} // namespace Flow
} // namespace Sk8

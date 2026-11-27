// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardLoadFlow: the memory card flow that loads the profile or media files (photos, replays).

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDLOADFLOW_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDLOADFLOW_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "statememcardbase.hpp"
#include "main/flow/FlowState.h"

namespace EA {
namespace Memcard {

class IMemcardFile;

} // namespace Memcard
} // namespace EA

namespace Sk8 {
namespace Flow {

class Manager;

/// Flow state that runs a memory card load: checks the card, confirms a destructive load, offers to
/// switch autosave, then loads the profile or, in media mode, the media files and their thumbnails.
class StateMemcardLoadFlow : public State, public StateMemcardBase
{
public:
    enum
    {
        STATE_TYPE = 28,
    };

    enum FlowState
    {
        FLOW_NONE = -1,
        FLOW_CHECK_CARD = 0,
        FLOW_CONFIRM_DESTRUCTIVE_LOAD = 1,
        FLOW_PROMPT_DISABLE_AUTOSAVE = 2,
        FLOW_ENABLE_AUTOSAVE_FOR_LOAD = 3,
        FLOW_LOADING = 4,
        FLOW_FILE_LOADING = 5,
        FLOW_MEDIA_LOADED = 6,
        FLOW_TOTAL = 7,
    };

    bool mLoadMedia;
    bool mLoadingMediaFiles;
    bool mLoadingMediaFile;
    EA::Memcard::MemcardEntry **mItr;
private:
    EA::Memcard::IMemcardFile *mMemcardFile;
    int mMediaMode;
    bool mMemcardFileOpenInProgress;
    bool mRelistProfile;
    bool mThumbnailsFound;

public:
    virtual StateType GetType() const
    {
        return STATE_Memcard_LoadFlow;
    }

    virtual const char *GetName() const
    {
        return "StateMemcardLoadFlow";
    }

    StateMemcardLoadFlow(Manager *manager);

    void DoLoadFlow(EA::Memcard::IMemcardFile *memcardFile);

    void DoThumbnailRefreshLoadFlow(EA::Memcard::IMemcardFile *memcardFile);

    void SetMemcardFileOpenInProgress(bool inProgress)
    {
        mMemcardFileOpenInProgress = inProgress;
    }

    void SetMemcardRelistProfile(bool relist)
    {
        mRelistProfile = relist;
    }

    void SetThumbnailsFound()
    {
        mThumbnailsFound = true;
    }

    void FileFailedCleanup()
    {
        mMemcardFile->OnBootflowLoadFailed();
    }

    void OnCardCheckDone();

private:
    virtual void OnEnterState()
    {
    }

    virtual void OnLeaveState()
    {
    }

    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    void MemcardLoadFlow(EventType event);

    void MemcardLoadMediaFlow(EventType event);

    void FindAllThumbnails(EventType event);

    void MemcardMediaExtracted();

    static void MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object);

    static void MemcardMessageDestrcutiveLoadCallback(int popupId, int index, void *pObject);

    static void MemcardMessageAutoSaveDisableCallback(int popupId, int index, void *pObject);

    virtual int DefaultState()
    {
        return -1;
    }

    virtual void DefaultData()
    {
        mMemcardFile = NULL;
    }

    virtual EA::Memcard::MemcardEntryState GetFlowType()
    {
        return EA::Memcard::MEMCARD_LOAD;
    }

    void DoMediaLoadFlow();

    void DoMediaLoadLoop();

    int GetFirstDelimiterIndex(char delimiter, char filename[], int filenameLength);
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDLOADFLOW_HPP

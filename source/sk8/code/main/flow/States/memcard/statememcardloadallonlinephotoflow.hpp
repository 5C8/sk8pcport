// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardLoadAllOnlinePhotoFlow: the memory card flow that loads the online photo entries.

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDLOADALLONLINEPHOTOFLOW_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDLOADALLONLINEPHOTOFLOW_HPP

#if defined _MSC_VER
    #pragma once
#endif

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

/// Memory card flow that finds the online photo entries and loads each one. Its flow type is MEMCARD_LOAD_ALL_MEDIA_THUMB_CONVERSION (as in the binary).
class StateMemcardLoadAllOnlinePhotoFlow : public State, public StateMemcardBase
{
public:
    enum
    {
        STATE_TYPE = 38,
    };

    enum FlowState
    {
        FLOW_NONE = -1,
        FLOW_FINDING = 0,
        FLOW_NO_ENTRIES_FOUND_MESSAGE = 1,
        FLOW_TOO_MANY_ENTRIES_MESSAGE = 2,
        FLOW_LOADING = 3,
        FLOW_TOTAL = 4,
    };

private:
    EA::Memcard::IMemcardFile *mMemcardFile;
    int mNumEntries;
    int mCurrentEntry;
    int mPopupID;
    bool mShowingPopup;

public:
    // 0x82C23AC0, 0x82C23AD0 (on one line of the original header)
#line 25
    virtual StateType GetType() const { return STATE_Memcard_LoadAllOnlinePhotoFlow; }
    virtual const char *GetName() const { return "StateMemcardLoadAllOnlinePhotoFlow"; }

    StateMemcardLoadAllOnlinePhotoFlow(Manager *manager);

    void DoLoadAllHeadersFlow(EA::Memcard::IMemcardFile *memcardFile);

private:
    // 0x82C23AE0, 0x82C23AE8
#line 43
    virtual void OnEnterState() {}
    virtual void OnLeaveState() {}

    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    void MemcardLoadAllHeadersFlow(EventType event);

    static void MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object);

    // 0x82C23AF0, 0x82C239B8, 0x82C23B00
#line 56
    virtual int DefaultState() { return FLOW_NONE; }
    virtual void DefaultData() { mNumEntries = 0; mCurrentEntry = 0; mPopupID = 0; mShowingPopup = false; }
    virtual EA::Memcard::MemcardEntryState GetFlowType() { return EA::Memcard::MEMCARD_LOAD_ALL_MEDIA_THUMB_CONVERSION; }

    void LoadNextEntry();

    void SaveHeader();
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDLOADALLONLINEPHOTOFLOW_HPP

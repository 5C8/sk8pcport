// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardLoadAllHeadersFlow: the memory card flow that loads the headers of every profile entry.

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDLOADALLHEADERSFLOW_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDLOADALLHEADERSFLOW_HPP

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

/// Memory card flow that finds the entries of a file and loads each one's header (also for changing the skater).
class StateMemcardLoadAllHeadersFlow : public State, public StateMemcardBase
{
public:
    enum
    {
        STATE_TYPE = 35,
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
    bool mChangingSkater;

public:
    // 0x82C23710, 0x82C23720 (on one line of the original header)
#line 25
    virtual StateType GetType() const { return STATE_Memcard_LoadAllHeaders; }
    virtual const char *GetName() const { return "StateMemcardLoadAllHeadersFlow"; }

    StateMemcardLoadAllHeadersFlow(Manager *manager);

    void DoLoadAllHeadersFlow(EA::Memcard::IMemcardFile *memcardFile);

    void DoChangeSkatersLoadAllHeadersFlow(EA::Memcard::IMemcardFile *memcardFile);

    void OnSetActiveDeviceDone();

private:
    virtual void OnEnterState();

    virtual void OnLeaveState();

    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    void MemcardLoadAllHeadersFlow(EventType event);

    static void MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object);

    // 0x82C23730, 0x82C20E68
#line 59
    virtual int DefaultState() { return FLOW_NONE; }
    virtual void DefaultData() { mNumEntries = 0; mCurrentEntry = 0; mPopupID = 0; mShowingPopup = false; }

    virtual EA::Memcard::MemcardEntryState GetFlowType();

    void LoadNextEntry();

    void SaveHeader();

    static void PopupCallback(int popupid, int index, void *pObject);
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDLOADALLHEADERSFLOW_HPP

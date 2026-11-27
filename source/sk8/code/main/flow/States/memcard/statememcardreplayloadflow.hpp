// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardReplayLoadFlow: the memory card flow that loads replays.

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDREPLAYLOADFLOW_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDREPLAYLOADFLOW_HPP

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

/// Memory card flow that loads a replay file (card check, destructive load prompt, autosave handling).
class StateMemcardReplayLoadFlow : public State, public StateMemcardBase
{
public:
    enum
    {
        STATE_TYPE = 29,
    };

    enum FlowState
    {
        FLOW_NONE = -1,
        FLOW_CHECK_CARD = 0,
        FLOW_CONFIRM_DESTRUCTIVE_LOAD = 1,
        FLOW_PROMPT_DISABLE_AUTOSAVE = 2,
        FLOW_ENABLE_AUTOSAVE_FOR_LOAD = 3,
        FLOW_LOADING = 4,
        FLOW_TOTAL = 5,
    };

private:
    EA::Memcard::IMemcardFile *mMemcardFile;
    bool mReloadThumbnails;

public:
    // 0x82C226E0, 0x82C226F0 (on one line of the original header)
#line 24
    virtual StateType GetType() const { return STATE_Memcard_ReplayLoadFlow; }
    virtual const char *GetName() const { return "StateMemcardReplayLoadFlow"; }

    StateMemcardReplayLoadFlow(Manager *manager);

    void DoLoadFlow(EA::Memcard::IMemcardFile *memcardFile);

    void OnCardCheckDone();

private:
    // 0x82C22700, 0x82C22708
#line 47
    virtual void OnEnterState() {}
    virtual void OnLeaveState() {}

    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    void MemcardLoadFlow(EventType event);

    void ThumbnailRefresh(EventType event);

    static void MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object);

    static void MemcardMessageDestrcutiveLoadCallback(int popupId, int index, void *pObject);

    static void MemcardMessageAutoSaveDisableCallback(int popupId, int index, void *pObject);

    // 0x82C22710, 0x82C22720, 0x82C22730
#line 63
    virtual int DefaultState() { return FLOW_NONE; }
    virtual void DefaultData() { mMemcardFile = NULL; }
    virtual EA::Memcard::MemcardEntryState GetFlowType() { return EA::Memcard::MEMCARD_REPLAY_LOAD; }
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDREPLAYLOADFLOW_HPP

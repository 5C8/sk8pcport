// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardAutoLoadFlow: the memory card flow that finds the autosave profile and loads it.

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDAUTOLOADFLOW_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDAUTOLOADFLOW_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "statememcardbase.hpp"
#include "main/flow/FlowState.h"

namespace Sk8 {
namespace Flow {

class Manager;

/// Memory card flow that finds the autosave entries, loads the profile and offers to switch autosave.
class StateMemcardAutoLoadFlow : public State, public StateMemcardBase
{
public:
    enum
    {
        STATE_TYPE = 33,
    };

    enum FlowState
    {
        FLOW_NONE = -1,
        FLOW_AUTOLOAD_FIND_ENTRIES = 0,
        FLOW_LOADING = 1,
        FLOW_PROMPT_DISABLE_AUTOSAVE = 2,
        FLOW_ENABLE_AUTOSAVE_FOR_LOAD = 3,
        FLOW_TOTAL = 4,
    };

    // 0x82C23288, 0x82C23298 (on one line of the original header)
#line 24
    virtual StateType GetType() const { return STATE_Memcard_AutoLoadFlow; }
    virtual const char *GetName() const { return "StateMemcardAutoLoadFlow"; }

    StateMemcardAutoLoadFlow(Manager *manager);

    void DoAutoLoadFlow();

private:
    // 0x82C232A8, 0x82C232B0
#line 42
    virtual void OnEnterState() {}
    virtual void OnLeaveState() {}

    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    void MemcardAutoLoadFlow(EventType event);

    static void MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object);

    static void MemcardMessageAutoSaveDisableCallback(int popupId, int index, void *pObject);

    // 0x82C232B8, 0x82C232C8, 0x82C232D0
#line 56
    virtual int DefaultState() { return FLOW_NONE; }
    virtual void DefaultData() {}
    virtual EA::Memcard::MemcardEntryState GetFlowType() { return EA::Memcard::MEMCARD_AUTO_LOAD; }
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDAUTOLOADFLOW_HPP

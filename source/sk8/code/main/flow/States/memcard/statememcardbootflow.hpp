// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardBootFlow: the memory card flow run at boot.

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDBOOTFLOW_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDBOOTFLOW_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "statememcardbase.hpp"
#include "main/flow/FlowState.h"

namespace Sk8 {
namespace Flow {

class Manager;

/// Memory card flow run at boot (MEMCARD_BOOTFLOW); its state machine starts in state 0, not FLOW_NONE.
class StateMemcardBootFlow : public State, public StateMemcardBase
{
public:
    enum
    {
        STATE_TYPE = 20,
    };

private:
    bool mBootFlowDone;

public:
    // 0x82C210F8, 0x82C21108 (on one line of the original header)
#line 25
    virtual StateType GetType() const { return STATE_Memcard_BootFlow; }
    virtual const char *GetName() const { return "StateMemcardBootFlow"; }

    StateMemcardBootFlow(Manager *manager);

    void DoBootFlow();

private:
    // 0x82C21118, 0x82C21120
#line 32
    virtual void OnEnterState() {}
    virtual void OnLeaveState() {}

    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    void MemcardBootFlow(EventType event);

    static void MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object);

    // 0x82C21128, 0x82C21138, 0x82C21148
#line 44
    virtual int DefaultState() { return 0; }
    virtual void DefaultData() { mBootFlowDone = false; }
    virtual EA::Memcard::MemcardEntryState GetFlowType() { return EA::Memcard::MEMCARD_BOOTFLOW; }
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDBOOTFLOW_HPP

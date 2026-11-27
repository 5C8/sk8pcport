// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcard: the flow state that starts a memory card flow (boot, save, load, delete, ...) as its sub state.

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARD_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARD_HPP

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

/// The memory card flow state: DoMemcardFlow starts the flow state of the requested memory card
/// operation (mEntryState) as its sub state and returns to the local flow when that one ends.
class StateMemcard : public State, public StateMemcardBase
{
public:
    enum
    {
        STATE_TYPE = 19,
    };

    enum FlowState
    {
        FLOW_NONE = -1,
        FLOW_PROMPT_FOR_XENON_SIGNIN = 0,
        FLOW_XENON_SIGNIN = 1,
        FLOW_RUNNING_SUBSTATE = 2,
        FLOW_TOTAL = 3,
    };

protected:
    EA::Memcard::MemcardEntryState mEntryState;
    EA::Memcard::IMemcardFile *mCurrentFile;

public:
    // 0x82C20FA0, 0x82C20FB0 (both on one line of the original header)
#line 23
    virtual StateType GetType() const { return STATE_Memcard; }
    virtual const char *GetName() const { return "StateMemcard"; }

    StateMemcard(Manager *manager);

    // 0x82C20930
#line 38
    virtual ~StateMemcard() {}

    virtual void DoMemcardFlow(EA::Memcard::MemcardEntryState memcardEntryState, EA::Memcard::IMemcardFile *file);

protected:
    virtual void OnEnterState();

    // Nothing to do when the state is left.
    // 0x82C20FC0
    virtual void OnLeaveState() {}

    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);
    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);
    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void MemcardBootFlow(EventType event);
    virtual void MemcardSaveFlow(EventType event);
    virtual void MemcardAutoSaveFlow(EventType event);
    virtual void MemcardLoadFlow(EventType event);
    virtual void MemcardLoadAllHeadersFlow(EventType event);
    virtual void MemcardAutoLoadFlow(EventType event);
    virtual void MemcardFindEntryFlow(EventType event);
    virtual void MemcardDeleteflow(EventType event);
    virtual void MemcardLocalFlow(EventType event);

    virtual void ThreadSleep();

    // No flow state until DoMemcardFlow sets one; the flow type is the operation being run.
    // 0x82C20968, 0x82C20978, 0x82C20988
    virtual int DefaultState() { return FLOW_NONE; }
    virtual void DefaultData() { mEntryState = EA::Memcard::MEMCARD_NONE; }
    virtual EA::Memcard::MemcardEntryState GetFlowType() { return mEntryState; }
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARD_HPP

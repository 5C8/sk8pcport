// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardFindEntryFlow: the memory card flow that looks for one entry or all entries of a file type.

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDFINDENTRYFLOW_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDFINDENTRYFLOW_HPP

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

/// Memory card flow that finds the entry of mMemcardFile (MEMCARD_FIND_ENTRY) or all its entries (MEMCARD_FIND_ALL_ENTRY).
class StateMemcardFindEntryFlow : public State, public StateMemcardBase
{
public:
    enum
    {
        STATE_TYPE = 34,
    };

    enum FlowState
    {
        FLOW_NONE = -1,
        FLOW_FINDING = 0,
        FLOW_TOTAL = 1,
    };

private:
    EA::Memcard::IMemcardFile *mMemcardFile;
    EA::Memcard::MemcardEntryState mEntryState;

public:
    // 0x82C23430, 0x82C23440 (on one line of the original header)
#line 25
    virtual StateType GetType() const { return STATE_Memcard_FindEntryFlow; }
    virtual const char *GetName() const { return "StateMemcardFindEntryFlow"; }

    StateMemcardFindEntryFlow(Manager *manager);

    void DoFindEntryFlow(EA::Memcard::IMemcardFile *memcardFile);

    void DoFindAllEntryFlow(EA::Memcard::IMemcardFile *memcardFile);

private:
    // 0x82C23450, 0x82C23458
#line 41
    virtual void OnEnterState() {}
    virtual void OnLeaveState() {}

    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    void MemcardFindEntryFlow(EventType event);

    static void MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object);

    // 0x82C23460, 0x82C23470, 0x82C23490
#line 54
    virtual int DefaultState() { return FLOW_NONE; }
    virtual void DefaultData() { mMemcardFile = NULL; mEntryState = EA::Memcard::MEMCARD_NONE; }
    virtual EA::Memcard::MemcardEntryState GetFlowType() { return mEntryState; }
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDFINDENTRYFLOW_HPP

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardOnlineFootageLoadFlow: the memory card flow that loads online footage.

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDONLINEFOOTAGELOADFLOW_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDONLINEFOOTAGELOADFLOW_HPP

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

/// Memory card flow that loads an online footage file (confirms a destructive load, offers to switch autosave).
class StateMemcardOnlineFootageLoadFlow : public State, public StateMemcardBase
{
public:
    enum
    {
        STATE_TYPE = 32,
    };

    enum FlowState
    {
        FLOW_NONE = -1,
        FLOW_CONFIRM_DESTRUCTIVE_LOAD = 0,
        FLOW_PROMPT_DISABLE_AUTOSAVE = 1,
        FLOW_ENABLE_AUTOSAVE_FOR_LOAD = 2,
        FLOW_LOADING = 3,
        FLOW_TOTAL = 4,
    };

private:
    EA::Memcard::IMemcardFile *mMemcardFile;

public:
    // 0x82C23058, 0x82C23068 (on one line of the original header)
#line 24
    virtual StateType GetType() const { return STATE_Memcard_OnlineFootageLoadFlow; }
    virtual const char *GetName() const { return "StateMemcardOnlineFootageLoadFlow"; }

    StateMemcardOnlineFootageLoadFlow(Manager *manager);

    void DoLoadFlow(EA::Memcard::IMemcardFile *memcardFile);

private:
    // 0x82C23078, 0x82C23080
#line 42
    virtual void OnEnterState() {}
    virtual void OnLeaveState() {}

    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    void MemcardLoadFlow(EventType event);

    static void MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object);

    static void MemcardMessageDestrcutiveLoadCallback(int popupId, int index, void *pObject);

    static void MemcardMessageAutoSaveDisableCallback(int popupId, int index, void *pObject);

    // 0x82C23088, 0x82C23098, 0x82C230A8
#line 57
    virtual int DefaultState() { return FLOW_NONE; }
    virtual void DefaultData() { mMemcardFile = NULL; }
    virtual EA::Memcard::MemcardEntryState GetFlowType() { return EA::Memcard::MEMCARD_ONLINEFOOTAGE_LOAD; }
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDONLINEFOOTAGELOADFLOW_HPP

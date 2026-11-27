// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardDeleteFlow: the memory card flow that deletes a file.

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDDELETEFLOW_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDDELETEFLOW_HPP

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

/// Memory card flow that deletes mFile. Its flow type is MEMCARD_SAVE (as in the binary).
class StateMemcardDeleteFlow : public State, public StateMemcardBase
{
public:
    enum
    {
        STATE_TYPE = 39,
    };

    enum FlowState
    {
        FLOW_NONE = -1,
        FLOW_DELETE = 0,
        FLOW_TOTAL = 1,
    };

private:
    EA::Memcard::IMemcardFile *mFile;

public:
    // 0x82C23DE0, 0x82C23DF0 (on one line of the original header)
#line 26
    virtual StateType GetType() const { return STATE_Memcard_Delete; }
    virtual const char *GetName() const { return "StateMemcardDeleteFlow"; }

    StateMemcardDeleteFlow(Manager *manager);

    void DoDeleteFlow(EA::Memcard::IMemcardFile *file);

private:
    // 0x82C23E00, 0x82C23E08
#line 45
    virtual void OnEnterState() {}
    virtual void OnLeaveState() {}

    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    void DeleteFlow(EventType event);

    static void MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object);

    // 0x82C23E10, 0x82C23E20, 0x82C23E30
#line 58
    virtual int DefaultState() { return FLOW_NONE; }
    virtual void DefaultData() { mFile = NULL; }
    virtual EA::Memcard::MemcardEntryState GetFlowType() { return EA::Memcard::MEMCARD_SAVE; }
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDDELETEFLOW_HPP

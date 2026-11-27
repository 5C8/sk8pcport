// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardDeleteProfileAndDataFlow: the memory card flow that deletes the profile and its data.

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDDELETEPROFILEANDDATAFLOW_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDDELETEPROFILEANDDATAFLOW_HPP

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

/// Memory card flow that deletes the profile and the data saved with it.
class StateMemcardDeleteProfileAndDataFlow : public State, public StateMemcardBase
{
public:
    enum
    {
        STATE_TYPE = 40,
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
    // 0x82C24098, 0x82C240A8 (on one line of the original header)
#line 26
    virtual StateType GetType() const { return STATE_Memcard_Delete_Profile_And_Data_Flow; }
    virtual const char *GetName() const { return "StateMemcardDeleteProfileAndDataFlow"; }

    StateMemcardDeleteProfileAndDataFlow(Manager *manager);

    void DoDeleteFlow(EA::Memcard::IMemcardFile *file);

private:
    // 0x82C240B8, 0x82C240C0
#line 45
    virtual void OnEnterState() {}
    virtual void OnLeaveState() {}

    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    void DeleteFlow(EventType event);

    static void MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object);

    // 0x82C240C8, 0x82C240D8, 0x82C240E8
#line 58
    virtual int DefaultState() { return FLOW_NONE; }
    virtual void DefaultData() { mFile = NULL; }
    virtual EA::Memcard::MemcardEntryState GetFlowType() { return EA::Memcard::MEMCARD_DELETE_PROFILE_AND_DATA; }
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDDELETEPROFILEANDDATAFLOW_HPP

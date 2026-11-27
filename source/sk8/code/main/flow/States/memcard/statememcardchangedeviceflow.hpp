// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardChangeDeviceFlow: the memory card flow that lets the player choose another storage device.

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDCHANGEDEVICEFLOW_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDCHANGEDEVICEFLOW_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "statememcardbase.hpp"
#include "main/flow/FlowState.h"

namespace Sk8 {
namespace Flow {

class Manager;

/// Memory card flow that lets the player choose the storage device; reports the operation it was started for (mMemcardState).
class StateMemcardChangeDeviceFlow : public State, public StateMemcardBase
{
public:
    enum
    {
        STATE_TYPE = 41,
    };

    enum FlowState
    {
        FLOW_NONE = -1,
        FLOW_TOTAL = 0,
    };

private:
    EA::Memcard::MemcardEntryState mMemcardState;
    bool mDeviceSelected;
    int mPopupId;

public:
    // 0x82C24C68, 0x82C24C78 (on one line of the original header)
#line 30
    virtual StateType GetType() const { return STATE_Memcard_ChangeDevice; }
    virtual const char *GetName() const { return "StateMemcardChangeDeviceFlow"; }

    StateMemcardChangeDeviceFlow(Manager *manager);

    void DoChangeDeviceFlow();

    void SetFlowType(EA::Memcard::MemcardEntryState);

    void OnSetActiveDeviceDone();

private:
    virtual void OnEnterState();

    virtual void OnLeaveState();

    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    void WaitingForDeviceSelector(EventType event);

    void ThumbnailRefresh(EventType event);

    static void MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object);

    // 0x82C24C88, 0x82C24C98
#line 60
    virtual int DefaultState() { return FLOW_NONE; }
    virtual void DefaultData() {}

    // 0x82C24CA0
#line 63
    virtual EA::Memcard::MemcardEntryState GetFlowType() { return mMemcardState; }
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDCHANGEDEVICEFLOW_HPP

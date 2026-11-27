// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateDebugMenu: the flow state of the debug front end (DebugFE module and its online tests).

#ifndef MAIN_FLOW_STATES_STATEDEBUGMENU_H
#define MAIN_FLOW_STATES_STATEDEBUGMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "main/flow/FlowState.h"

namespace Sk8 {
namespace Flow {

class Manager;

/// The debug front end state (STATE_DebugFE): entered with MESSAGE_EnterDebugFE, it loads the front end and the
/// DebugFE module; while the online debug front end is idle (mIsIdle) it runs the online flows the menus request.
class StateDebugMenu : public State
{
public:
    enum
    {
        STATE_TYPE = 15,
    };

private:
    Sk8::Net::Ptr<Sk8::Net::IPresenceHandle> mPresenceHandler;
    bool mIsIdle;

public:
    // 0x82C35230, 0x82C35240 (on one line of the original header)
#line 22
    virtual StateType GetType() const { return STATE_DebugFE; } virtual const char *GetName() const { return "StateDebugMenu"; }

    StateDebugMenu(Manager *manager);

protected:
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void OnEnterState();

    virtual void OnLeaveState();

private:
    void LoadFEState(EventType event);

    void LoadDebugFEState(EventType event);

    void DebugFEState(EventType event);

    void OnlineDebugFEState(EventType event);

    void OnlineTestState(EventType event);

    void MemcardFEState(EventType event);
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEDEBUGMENU_H

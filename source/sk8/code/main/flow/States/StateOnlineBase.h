// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateOnlineBase: base class of the online flow states, which listen to the network while active.

#ifndef MAIN_FLOW_STATES_STATEONLINEBASE_H
#define MAIN_FLOW_STATES_STATEONLINEBASE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netmessages.h"
#include "main/flow/FlowState.h"
#include "net/netinterfaces.h"

namespace Sk8 {
namespace Flow {

/// A flow state that is a Net::IEventListener of the Net::Network from OnEnterState to OnLeaveState.
class StateOnlineBase : public State, protected Sk8::Net::IEventListener
{
    bool mAttached;
public:
    StateOnlineBase(Manager *manager) : State(manager), mAttached(false) {}
    virtual ~StateOnlineBase() { XCORE_ASSERT(!mAttached); }

protected:
    virtual void OnEnterState();
    virtual void OnLeaveState();

    // Network events and messages, received while attached; the online states that need them
    // override these, the base ignores them.
    virtual void OnEvent(const Sk8::Net::OutputEvent &event) {}
    virtual void OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &message, __int64 srcId) {}

    void DEBUG_SetOnlineStatus(const char *status);

private:
    void AttachListener();

    void DetachListener();
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEONLINEBASE_H

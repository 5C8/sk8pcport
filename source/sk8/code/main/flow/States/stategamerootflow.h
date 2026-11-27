// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateGameRootFlow: the root flow state of the game (front end, single player, online and replay games).

#ifndef MAIN_FLOW_STATES_STATEGAMEROOTFLOW_H
#define MAIN_FLOW_STATES_STATEGAMEROOTFLOW_H

#if defined _MSC_VER
    #pragma once
#endif

#include "main/flow/flowmessages.h"
#include "main/flow/FlowState.h"

namespace Sk8 {
namespace Flow {

class Manager;

/// The root flow state (STATE_Begin): enters the main front end or a game with the smart phone as sub state and
/// the main menu or main game flow as branch state, and accepts pending game invites while nothing is busy.
class StateGameRootFlow : public State
{
public:
    enum
    {
        STATE_TYPE = 0,
    };

    // 0x82C20DC0, 0x82C20DD0 (on one line of the original header)
#line 15
    virtual StateType GetType() const { return STATE_Begin; } virtual const char *GetName() const { return "StateGameRootFlow"; }

    StateGameRootFlow(Manager *manager);

protected:
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    // 0x82C20DE0, 0x82C20DE8 (nothing to do on entering or leaving)
#line 23
    virtual void OnEnterState() {}
    virtual void OnLeaveState() {}

private:
    void MainGameState(EventType event);

    void EnterMainMenu(const Sk8::Net::Ptr<StateMessage> &msg);
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEGAMEROOTFLOW_H

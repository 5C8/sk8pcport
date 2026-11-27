// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateViewTOS: the online terms of service flow state.

#ifndef MAIN_FLOW_STATES_STATEVIEWTOS_H
#define MAIN_FLOW_STATES_STATEVIEWTOS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "StateOnlineBase.h"

namespace Sk8 {
namespace Flow {

class Manager;

} // namespace Flow

namespace Net {

class OutputEvent;

} // namespace Net

namespace Flow {

/// The terms of service state (STATE_ViewTOS): fetches the online terms of service, shows them and, when asked, runs
/// the online sign in as its sub state.
class StateViewTOS : public StateOnlineBase
{
public:
    enum
    {
        STATE_TYPE = 44,
    };

private:
    bool mTOSReceived;
    bool mTOSResponseReceived;
    bool mDoSignIn;
    eastl::basic_string<char,eastl::allocator> mTos;

public:
    // 0x82C45660, 0x82C45670 (on one line of the original header)
#line 25
    virtual StateType GetType() const { return STATE_ViewTOS; } virtual const char *GetName() const { return "StateViewTOS"; }

    StateViewTOS(Manager *manager);

    void DoViewTOS();

protected:
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void OnEvent(const Sk8::Net::OutputEvent &event);

private:
    void GetTOS(EventType event);

    void ViewTOS(EventType event);

    void SignInPopupOpen(EventType event);

    void SignInSubState(EventType event);

    void Reset();

    void ShowConnectPopup();
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEVIEWTOS_H

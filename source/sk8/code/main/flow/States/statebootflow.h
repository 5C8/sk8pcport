// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateBootFlow: the flow state of the boot flow (splash screens, press start, memory card boot flow).

#ifndef MAIN_FLOW_STATES_STATEBOOTFLOW_H
#define MAIN_FLOW_STATES_STATEBOOTFLOW_H

#if defined _MSC_VER
    #pragma once
#endif

#include "main/flow/FlowState.h"

namespace Sk8 {
namespace Flow {

class Manager;

/// The boot flow state (STATE_BootFlow): entered with MESSAGE_EnterBootFlow, it loads the boot flow module, plays
/// the legal and splash screens, waits for press start, runs the memory card boot flow and sends
/// MESSAGE_EnterMainFE.
class StateBootFlow : public State
{
public:
    enum
    {
        STATE_TYPE = 14,
    };

private:
    bool mMovieInitialized;
    bool mMemcardBootFlowDone;
    bool mMemcardContinueWithNoDevice;
    Sk8::Net::Ptr<Sk8::Net::IPresenceHandle> mPresenceHandler;
    bool mShowSplashScreens;
    bool mError;

public:
    // 0x82C35060, 0x82C35070 (on one line of the original header)
#line 25
    virtual StateType GetType() const { return STATE_BootFlow; } virtual const char *GetName() const { return "StateBootFlow"; }

    StateBootFlow(Manager *manager);

protected:
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void OnEnterState();

    virtual void OnLeaveState();

private:
    void LoadBootFlow(EventType event);

    void SetupState(EventType event);

    void SplashLegal(EventType event);

    void Splash1State(EventType event);

    void Splash2State(EventType event);

    void Splash3State(EventType event);

    void Splash4State(EventType event);

    void MemcardBootFlow(EventType event);

    void MainFEState(EventType event);

    void DebugFEState(EventType event);
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEBOOTFLOW_H

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateGameUnload: the flow state that unloads the game.

#ifndef MAIN_FLOW_STATES_STATEGAMEUNLOAD_H
#define MAIN_FLOW_STATES_STATEGAMEUNLOAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "main/flow/FlowState.h"

namespace Sk8 {
namespace Flow {

class Manager;

/// The game unload state (STATE_GameUnload, StateGameUnload.cpp): unloads the game module behind the quick loading
/// screen (the downloadable demo plays the sizzle video and the coming soon screen first).
class StateGameUnload : public State
{
public:
    enum
    {
        STATE_TYPE = 17,
    };

private:
    bool mMovieInitialized;

public:
    // 0x82C20AC8, 0x82C20AD8 (on one line of the original header)
#line 19
    virtual StateType GetType() const { return STATE_GameUnload; } virtual const char *GetName() const { return "StateGameUnload"; }

    StateGameUnload(Manager *manager);

    void DoUnloadGame();

protected:
    // 0x82C20AE8, 0x82C20AF8, 0x82C20B08: the state is entered through DoUnloadGame only.
#line 26
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg) { return false; }
    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg) { return FR_NotFiltered; }
    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg) {}

    virtual void OnEnterState();

    virtual void OnLeaveState();

private:
    void LoadingScreenState(EventType event);

    void SizzleVideoScreenState(EventType event);

    void ComingSoonScreenState(EventType event);

    void UnloadGameState(EventType event);
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEGAMEUNLOAD_H

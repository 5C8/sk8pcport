// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::Manager: the game flow state machine (front end, loading, game play, ... states).

#ifndef MAIN_FLOW_FLOWMAN_H
#define MAIN_FLOW_FLOWMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "flowmessages.h"
#include "EASTL/array.h"
#include "xcore/containers/xdeque.h"

namespace Sk8 {
namespace Flow {

/// The game flow state machine: owns one State per StateType, queues the StateMessages sent to it
/// (from any thread) and, in Update(), routes each to its target state, changing the active state.
class Manager
{
    friend class State; // State::GetState reads mStates

    typedef eastl::array<State *,STATE_Count> States;
    typedef xcore::xdeque<Sk8::Net::Ptr<StateMessage>,46,0> MessageQueue;
    EA::Thread::Mutex mMutex;
    State *mActive;
    States mStates;
    MessageQueue mMessages;
    bool mUpdate;

public:
    Manager();

    ~Manager();

    void Update();

    /**
      \brief Queues a message for the flow; Update() delivers it to its target state.
      \param msg  The message (the queue keeps a reference).
    */
    // 0x82A01D48
    void SendMessage(const Sk8::Net::Ptr<StateMessage> &msg)
    {
        mMutex.Lock();
        mMessages.push_back(msg);
        mMutex.Unlock();
    }

    bool IsActive(StateType stateType) const;

private:
    State *GetActiveState();

    // 0x82C32820
    State *GetState(StateType type)
    {
        return mStates[type];
    }

    // 0x82C32838
    const State *GetState(StateType type) const
    {
        return mStates[type];
    }

    // 0x82C1AE58
    bool IsUpdating() const
    {
        return mUpdate;
    }

    State *FindTargetState(const Sk8::Net::Ptr<StateMessage> &msg);

    void ChangeState(State *newState);

    void DEBUG_SanityCheck();
};

/// Sets a flag to true for the lifetime of a scope (false again on destruction).
struct ScopedBool
{
private:
    bool &mB;

public:
    ScopedBool(bool &b);

    ~ScopedBool();
};

void RecursiveSanityCheck(State *state, bool *activeStates);

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_FLOWMAN_H

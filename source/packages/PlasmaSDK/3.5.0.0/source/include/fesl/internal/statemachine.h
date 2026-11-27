// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::StateMachine: the state machine interface of the Plasma services and connections, its listener
/// and the error event passed with a change into an error state.

#ifndef FESL_INTERNAL_STATEMACHINE_H
#define FESL_INTERNAL_STATEMACHINE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class StateMachineListener;

/// Event info of a state change caused by an error (connection errors, failed name lookups): the error
/// code, read back by the listeners (ConnectionFSM::OnStateChange).
class ErrorEvent
{
    int mCode;

public:
    // 0x8326F558
    ErrorEvent(int code)
    : mCode(code)
    {
    }

    // 0x832A78D8
    int GetCode()
    {
        return mCode;
    }
};

/// A state machine (implemented by StateMachineImpl): the current state, and listeners told of each change.
class StateMachine
{
public:
    static StateMachine *Create();

    virtual ~StateMachine();

    virtual int GetState() = 0;

    virtual void ChangeState(int newState, void *eventInfo) = 0;

    virtual void AddListener(StateMachineListener *sml, void *listenerInfo) = 0;

    virtual void RemoveListener(StateMachineListener *sml) = 0;
};

/// Listener of a state machine: OnStateChange gets the new state, the info the listener was added with and
/// the event info of the change.
class StateMachineListener
{
public:
    // 0x8325E220
    virtual ~StateMachineListener()
    {
    }

    virtual void OnStateChange(int newState, void *listenerInfo, void *eventInfo) = 0;
};

} // namespace Fesl

#endif // FESL_INTERNAL_STATEMACHINE_H

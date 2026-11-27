// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::StateMachine::Create and Fesl::StateMachineImpl: the state machine of the Plasma services and
/// connections (the current state, and up to kMaxListeners listeners told of each change).

#include "fesl/debug.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/statemachine.h"

#include <stddef.h>

namespace Fesl {

/// Number of listeners a StateMachineImpl has room for.
enum { kMaxListeners = 8 };








/// Slot of one registered state listener: the listener and the info it was registered with (both NULL
/// while the slot is free).
struct ListenerData
{
    StateMachineListener *mListener;
    void *mListenerInfo;
    // 0x8326F778
    ListenerData()
    {
        mListener = NULL;
        mListenerInfo = NULL;
    }
};

/// State machine of a Plasma service or connection: holds the current state and up to kMaxListeners
/// listeners; ChangeState stores a new state and tells every listener (OnStateChange).
class StateMachineImpl : public StateMachine, public HeapStore
{
    int mState;
    ListenerData mListeners[kMaxListeners];

public:

    // 0x8326F708
    StateMachineImpl()
    {
        mState = 0;
    }

    // Inline, like every member here: the compiler emits each one only where it is used (the vtable that
    // Create's constructor call needs).

    // 0x8326FA98
    virtual ~StateMachineImpl()
    {
    }

    /// The current state.


    // 0x8326F7C0
    virtual int GetState()
    {
        return mState;
    }


    /// Moves to newState and tells every listener (with its listener info and eventInfo); nothing happens
    /// when the machine is already in that state.
    // 0x8326F7F0
    virtual void ChangeState(int newState, void *eventInfo)
    {
        if (newState == mState)
        {
            return;
        }
        mState = newState;
        for (ListenerData *ld = mListeners; ld < mListeners + kMaxListeners; ++ld)
        {
            if (ld->mListener != NULL)
            {
                ld->mListener->OnStateChange(newState, ld->mListenerInfo, eventInfo);
            }
        }
    }

    /// Adds a listener in the first free slot; a full list fails a verify.


    // 0x8326F8C0
    virtual void AddListener(StateMachineListener *sml, void *listenerInfo)
    {
        ListenerData *ld;
        for (ld = mListeners; ld < mListeners + kMaxListeners; ++ld)
        {
            if (ld->mListener == NULL)
            {
                ld->mListener = sml;
                ld->mListenerInfo = listenerInfo;
                return;
            }
        }
        FESL_VERIFY(false && "Out of space for listeners.");
    }



    /// Frees the slot of a listener (the first one that holds it).
    // 0x8326F9A8
    virtual void RemoveListener(StateMachineListener *sml)
    {
        for (ListenerData *ld = mListeners; ld < mListeners + kMaxListeners; ++ld)
        {
            if (ld->mListener == sml)
            {
                ld->mListener = NULL;
                ld->mListenerInfo = NULL;
                return;
            }
        }
    }
};


/**
  \brief Creates a state machine (a StateMachineImpl on the Fesl heap) in state 0 with no listeners.
  \return The new state machine, or NULL when the allocation failed.
*/
// 0x83239830
StateMachine *StateMachine::Create()
{
    return new StateMachineImpl();
}

// 0x83239898
StateMachine::~StateMachine()
{
}

} // namespace Fesl

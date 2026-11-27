// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::FSM: the finite state machine behind the Plasma connection and the game manager states (states
/// registered by id; NextState leaves the current state and enters the next one).

#include "eastl/hash_map.h"
#include "eastl/internal/hashtable.h"
#include "eastl/utility.h"
#include "fesl/debug.h"
#include "fesl/internal/fsm.h"

#include <stddef.h>

namespace Fesl {





/// A machine with no states, in no state, with no last state.
// 0x8322E088
FSM::FSM() : mCurrentState(NULL), mLastStateId(NULL_STATE_ID)
{
}

// 0x8322E108
FSM::~FSM()
{
}

/// Registers a state under stateId (which must be new) and gives the state that id.
// 0x8322E148
void FSM::AddState(int stateId, FSM::State *state)
{
    FESL_VERIFY(mStates.find(stateId) == mStates.end());

    mStates.insert(plasma_eastl::pair<int, FSM::State *>(stateId, state));
    state->mID = stateId;
}

/// Forgets every state and the last state id.
// 0x8322E250
void FSM::ClearStates()
{
    mStates.clear();
    mLastStateId = NULL_STATE_ID;
}
// 0x8322E288
FSM::State *FSM::GetState(int stateId)
{
    States::iterator it = mStates.find(stateId);
    return (it == mStates.end()) ? NULL : it->second;
}

// 0x8322E348
void FSM::RemoveState(int stateId)
{
    FSM::State *state = GetState(stateId);
    FESL_VERIFY(state != NULL);

    if (state != NULL)
    {
        state->mID = NULL_STATE_ID;
        mStates.erase(stateId);
    }
}

/// Leaves the current state (OnExit with the next state's id; its id becomes the last state id) and enters
/// the state registered under stateId (OnEntry with params), if there is one.
// 0x8322E408
void FSM::NextState(int stateId, const FSM::StateParameters *params)
{
    if (mCurrentState != NULL)
    {
        mLastStateId = mCurrentState->GetId();
        mCurrentState->OnExit(stateId);
        mCurrentState = NULL;
    }

    mCurrentState = GetState(stateId);

    if (mCurrentState != NULL)
    {
        mCurrentState->OnEntry(params);
    }
}

} // namespace Fesl

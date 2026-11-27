// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::FSM: the finite state machine behind the Plasma connection and the game manager states.

#ifndef FESL_INTERNAL_FSM_H
#define FESL_INTERNAL_FSM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "heapstore.h"
#include "eastl/functional.h"
#include "eastl/hash_map.h"

namespace Fesl {

/// Finite state machine: states are registered by id (AddState), and NextState leaves the current
/// state (OnExit, remembering its id as the last state id) and enters the state with the new id
/// (OnEntry with the caller's parameters).
class FSM : public HeapStore
{
public:
    /// Parameters passed to the state being entered: the id of the state they are for (derived classes
    /// add that state's data and check the id when they cast back).
    class StateParameters
    {
        int mID;

    public:
        // 0x832AA298
        StateParameters(int id)
        : mID(id)
        {
        }

        // 0x832AA3A8
        int GetID() const
        {
            return mID;
        }
    };

    /// One state of an FSM: OnEntry and OnExit are called when the machine enters and leaves it; its
    /// id is the one it was added under (NULL_STATE_ID while not added).
    class State : public HeapStore
    {
        // FSM::AddState and FSM::RemoveState set mID.
        friend class FSM;

        FSM *mFSM;
        int mID;

    public:
        // 0x832A7AF0
        State(FSM *fsm)
            : mFSM(fsm),
              mID(NULL_STATE_ID)
        {
        }

        // 0x832A7BA0
        virtual ~State()
        {
        }

        virtual void OnEntry(const FSM::StateParameters *params) = 0;

        virtual void OnExit(int nextStateId) = 0;

        // 0x83261E58
        int GetId() const
        {
            return mID;
        }

    protected:
        // 0x832A79F8
        FSM *GetFSM()
        {
            return mFSM;
        }
    };

    /// Id of no state (an unregistered state's id, and the last state id before any state change).
    enum
    {
        NULL_STATE_ID = -1,
    };

    typedef plasma_eastl::hash_map<int,FSM::State *,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,plasma_eastl::allocator,0> States;
private:
    plasma_eastl::hash_map<int,FSM::State *,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,plasma_eastl::allocator,0> mStates;
    FSM::State *mCurrentState;
    int mLastStateId;

public:
    FSM();

    virtual ~FSM();

    void AddState(int stateId, FSM::State *state);

    FSM::State *GetState(int stateId);

    void RemoveState(int stateId);

    void ClearStates();

    // 0x832AA088
    int GetLastStateId() const
    {
        return mLastStateId;
    }

    virtual void NextState(int stateId, const FSM::StateParameters *params);

    // 0x832A7770
    FSM::State *GetCurrentState() const
    {
        return mCurrentState;
    }

protected:
    // 0x832A7608
    plasma_eastl::hash_map<int,FSM::State *,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,plasma_eastl::allocator,0> *GetStatesContainer()
    {
        return &mStates;
    }
};

} // namespace Fesl

#endif // FESL_INTERNAL_FSM_H

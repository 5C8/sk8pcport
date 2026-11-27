// (c) Electronic Arts. All Rights Reserved.

/// \file
/// State graph hierarchical controller: updates a hierarchy of states and their transitions.

#ifndef STATE_STATEHIERARCHICALCONTROLLER_H
#define STATE_STATEHIERARCHICALCONTROLLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "StateCommon.h"
#include "statecontext.h"
#include "statetransition.h"
#include "EASTL/fixed_map.h"
#include "EASTL/fixed_string.h"
#include "EASTL/intrusive_ptr.h"
#include "EASTL/vector.h"

namespace Sk8 {

class SyncLog;

} // namespace Sk8

namespace StateGraph {

class Behaviour;
class Instance;
class State;

/// Runs a state graph loaded from a file: keeps the root, current and last State, evaluates the
/// transitions each Update, exits and enters the states in between, runs their Behaviours and
/// Instances, and records the time spent in each state.
class HierarchicalController : public MemBase
{
    typedef eastl::fixed_map<State const *,float,16,0,eastl::less<State const *>,eastl::allocator> TimeMap;
    eastl::fixed_string<char,64,1,eastl::allocator> mFilename;
    Context mContext;
    eastl::intrusive_ptr<State> mRootState;
    eastl::intrusive_ptr<State> mCurrentState;
    eastl::intrusive_ptr<State> mLastState;
    eastl::vector<eastl::intrusive_ptr<Behaviour>,eastl::allocator> mCurrentBehaviours;
    eastl::vector<eastl::intrusive_ptr<Instance>,eastl::allocator> mCurrentInstances;
    eastl::fixed_map<State const *,float,16,0,eastl::less<State const *>,eastl::allocator> mTimeInState;
    float mDeltaTime;

    // Not copyable: declared only (PDB: user-declared, private; no code in the binary).
    HierarchicalController(const HierarchicalController &);
    HierarchicalController &operator=(const HierarchicalController &);

public:
    HierarchicalController(Context &context, eDebugLevel debugLevel, eDebugFlushWhen debugFlushWhen);

    virtual ~HierarchicalController();

    void Load(const char *filename);

    void Reload(bool flushCache);

    void Update(float dt);

    const Context &GetRootContext() const;

    // 0x82964458
    Context &GetRootContext()
    {
        return mContext;
    }

    // 0x82974690
    State *GetRootState() const
    {
        return mRootState.get();
    }

    // 0x829746A0
    State *GetCurrentState() const
    {
        return mCurrentState.get();
    }

    void Execute(const char *path);

    // 0x82B74260
    float GetDeltaTime() const
    {
        return mDeltaTime;
    }

    float GetTimeInState(const State *state) const;

    // 0x82B866B0
    State *GetLastState() const
    {
        return mLastState.get();
    }

    void GetSyncLog(Sk8::SyncLog &log) const;

    void EndAllBehaviours();

private:
    Transition *UpdateLists(StateHierarchyList &exitStates, StateHierarchyList &updateStates, StateHierarchyList &enterStates);

    void UpdateTimeInState(float dT);

    void UpdateTransition(Transition *transition);

    void UpdateExitStates(StateHierarchyList &exitStates);

    void UpdateEnterStates(StateHierarchyList &enterStates);

    void UpdateBehaviours();

    Transition *GetNextState(State *&outNextState);

    Transition *SearchTransitions(Transition::ePriority priority, State *inState, State *&outNextState);

    Transition *SearchTransitions(State *inState, State *&outNextState);

    void EvaluateState(State *&outNextState);

    State *Evaluate(State *inState, CondMask condMask);

    State *EvaluateByPriority(State *inState, CondMask condMask);

    bool ValidTarget(State *current, State *target);
};

} // namespace StateGraph

#endif // STATE_STATEHIERARCHICALCONTROLLER_H

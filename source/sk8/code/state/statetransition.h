// (c) Electronic Arts. All Rights Reserved.

/// \file
/// State graph transitions: the edges that move a state machine from one state to another.

#ifndef STATE_STATETRANSITION_H
#define STATE_STATETRANSITION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "statenode.h"

class IAttributeMap;
namespace StateGraph {

class Base;
class TransitionHook;

/// A transition of the state graph (300 bytes): the name and the resolved pointer of the state it
/// leads to, its priority among the transitions that fire together, and the hooks run when it is
/// taken.
class Transition : public Node
{
public:
    /// How urgent the transition is when several are possible at once.
    enum ePriority
    {
        PRIORITY_LOW = 0,
        PRIORITY_MED = 1,
        PRIORITY_HIGH = 2,
        PRIORITY_URGENT = 3,
    };

    // The controller reads these members directly (no accessors in the binary; friendship leaves no
    // trace in the PDB).
    friend class HierarchicalController;

protected:
    eastl::fixed_string<char,64,1,eastl::allocator> mTargetName;
    State *mpTargetState;
    Transition::ePriority mPriority;
    eastl::vector<eastl::intrusive_ptr<TransitionHook>,eastl::allocator> mTransitionHookList;

public:
    Transition(State *parent, IAttributeMap &attr);

    virtual ~Transition();

    // 0x82FF1D80
    virtual Transition *CastToTransition()
    {
        return this;
    }

    // 0x82FF1D88
    virtual const Transition *CastToTransition() const
    {
        return this;
    }

    virtual void Process();

    // 0x82FE4D88
    State *GetTargetState()
    {
        return mpTargetState;
    }

    const State *GetTargetState() const;

    // 0x82FE4D98
    Transition::ePriority GetPriority() const
    {
        return mPriority;
    }

    void AddTransitionHook(TransitionHook *pTransitionHook);
};

/**
  \brief The transition base is, or NULL when it is not one (or is NULL).
*/
// 0x82FE4DA8
inline Transition *TransitionCast(Base *base)
{
    // Written as an early return: the binary returns the NULL base itself (no separate load of 0).
    if (base == NULL)
        return NULL;
    return base->CastToTransition();
}

} // namespace StateGraph

#endif // STATE_STATETRANSITION_H

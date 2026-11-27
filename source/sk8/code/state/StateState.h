// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::State: a state of a state graph, with its child states, behaviours and transitions.

#ifndef STATE_STATESTATE_H
#define STATE_STATESTATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "statebehaviour.h"
#include "statetransition.h"

namespace StateGraph {

class Base;
class Context;

/// A state of a state graph: a node with child states, the behaviours that run while it is active and its transitions.
class State : public Node
{
public:
    /// What may interrupt the state: nothing, the graph's root, or the state named mTargetName (mTargetState once found).
    struct Interruptable
    {
        enum InterruptableType
        {
            NOT_INTERRUPTABLE = 0,
            ROOT_INTERRUPTABLE = 1,
            STATE_INTERRUPTABLE = 2,
        };
        State::Interruptable::InterruptableType mInterruptableType;
        eastl::fixed_string<char,64,1,eastl::allocator> mTargetName;
        State *mTargetState;
        // 0x82FF2FF8
        Interruptable() : mInterruptableType(ROOT_INTERRUPTABLE), mTargetState(NULL) {}
    };

    State(State *parent, IAttributeMap &attr);
    virtual ~State();
    // 0x82FF1CB0
    virtual State *CastToState() { return this; }
    // 0x82FF1CB8
    virtual const State *CastToState() const { return this; }
    virtual void Process();
    bool GetActivationParent(const Context &context, CondMask mask);
    const State *Find(const char *str, bool parent) const;
    State *Find(const char *str, bool parent);
    bool ContainsDescendent(const State *other) const;
    bool HasDescendent(const State *other) const;
    // 0x82FF9E70
    void AddBehaviour(const eastl::intrusive_ptr<Behaviour> &behaviour) { mBehaviours.push_back(behaviour); }
    // 0x82FF9EF0
    void AddTransition(const eastl::intrusive_ptr<Transition> &transition) { mTransitions.push_back(transition); }
    // 0x82976480
    unsigned int GetChildCount() const { return mChildren.size(); }
    // 0x829898D0
    eastl::intrusive_ptr<State> GetChild(unsigned int index) { XCORE_ASSERT(index < mChildren.size()); return mChildren[index]; }

    // The controller reads these members directly (no accessors in the binary; friendship leaves no
    // trace in the PDB).
    friend class HierarchicalController;

protected:
    bool mActive;
    State::Interruptable mInterruptable;
    eastl::vector<eastl::intrusive_ptr<State>,eastl::allocator> mChildren;
    eastl::vector<eastl::intrusive_ptr<Behaviour>,eastl::allocator> mBehaviours;
    eastl::vector<eastl::intrusive_ptr<Transition>,eastl::allocator> mTransitions;
    int mDepth;
};

/**
  \brief The state a state graph object is, if it is one.
  \param base  The object (may be NULL).
  \return      base as a State, or NULL when base is NULL or not a state.
*/
// 0x82FE4EA0
inline State *StateCast(Base *base)
{
    if (base == NULL)
        return NULL;

    return base->CastToState();
}

} // namespace StateGraph

#endif // STATE_STATESTATE_H

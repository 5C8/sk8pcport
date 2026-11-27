// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Declarations the whole state graph shares: the attribute map interface graphs are built from,
/// the graph's memory base classes and allocator hooks, the state hierarchy list and the debug
/// output enums.

#ifndef STATE_STATECOMMON_H
#define STATE_STATECOMMON_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/algorithm.h"
#include "EASTL/fixed_vector.h"
#include "util/RefCounter.h"
#include "xcore/impl/assert.h"

/// Read-only access to the attributes of a graph definition node: what the state graph and
/// behaviour graph factories construct states, conditions and behaviours from (implemented over
/// XML by StateGraph::XMLAttributeMap and BehaviourGraph::XMLAttributeMap). The getters with a
/// defvalue return it when the attribute is missing.
class IAttributeMap
{
public:
    virtual bool HasAttribute(const char *name) const = 0;

    virtual const char *GetString(const char *name) const = 0;

    virtual const char *GetString(const char *name, const char *defvalue) const = 0;

    virtual bool GetBool(const char *name, bool defvalue) const = 0;

    virtual float GetFloat(const char *name) const = 0;

    virtual float GetFloat(const char *name, float defvalue) const = 0;

    virtual ~IAttributeMap()
    {
    }
};

namespace StateGraph {

class State;

/// The phases of a state a condition is tested in (bit mask).
enum CondMask
{
    PreCond = 1,
    SustainCond = 2,
    PostCond = 4,
    AlwaysCond = 3,
};

/**
  \brief Allocates state graph memory (the state graph's memory hooks, in StateCommon.cpp).
  \param size        Bytes to allocate.
  \param debug_name  Name of the allocation for memory tracking.
  \param alignment   Alignment in bytes.
  \return            The memory.
*/
void *StateGraphAlloc(unsigned int size, const char *debug_name, unsigned int alignment);

/**
  \brief Frees memory StateGraphAlloc returned.
  \param ptr  The memory.
*/
void StateGraphFree(void *ptr);

/// Base of the state graph's heap objects: new and delete go through StateGraphAlloc and
/// StateGraphFree, 16-byte aligned.
class MemBase
{
public:
    static void *operator new(unsigned int size, const char *debug_name)
    {
        return StateGraphAlloc(size, debug_name, 16);
    }

    static void *operator new(unsigned int size)
    {
        return StateGraphAlloc(size, "unknown", 16);
    }

    static void operator delete(void *, const char *);

    static void operator delete(void *ptr)
    {
        StateGraphFree(ptr);
    }
};

/// Reference-counted state graph object allocated through MemBase: the base of StateGraph::Base
/// (states, transitions, nodes) and StateGraph::Instance (per-context state data).
class RefMemBase : public MemBase, public Sk8::RefCounter
{
};

/// The chain of states from a state up to one of its ancestors (both included), at most
/// MAX_STATE deep; StateCommon.cpp fills it (PushStack) and finds the common ancestor of two
/// states (FillCommon).
class StateHierarchyList
{
    typedef eastl::fixed_vector<State *,16,0,eastl::allocator> StateStack;
    static const unsigned int MAX_STATE = 16;
    eastl::fixed_vector<State *,16,0,eastl::allocator> mStack;

public:
    /**
      \brief Builds the chain from descendantState up to ancestorState.
      \param descendantState  First state of the chain.
      \param ancestorState    Last state of the chain (an ancestor of descendantState).
    */
    StateHierarchyList(State *descendantState, State *ancestorState)
    {
        Fill(descendantState, ancestorState);
    }

    /**
      \brief Builds an empty chain.
    */
    StateHierarchyList()
    {
    }

    /**
      \brief Replaces the chain with the one from descendantState up to ancestorState.
      \param descendantState  First state of the chain.
      \param ancestorState    Last state of the chain (an ancestor of descendantState).
    */
    void Fill(State *descendantState, State *ancestorState)
    {
        mStack.clear();
        PushStack(descendantState, ancestorState);
    }

    State *FillCommon(State *A, State *B);

    /**
      \brief Number of states in the chain.
    */
    unsigned int GetCount() const
    {
        return mStack.size();
    }

    /**
      \brief The state at index (0 is the descendant state).
      \param index  Position in the chain, below GetCount().
    */
    State *GetState(unsigned int index) const
    {
        XCORE_ASSERT(index < mStack.size());
        return mStack[index];
    }

    /**
      \brief Whether state is in the chain.
    */
    bool Contains(State *state) const
    {
        return eastl::find(mStack.begin(), mStack.end(), state) != mStack.end();
    }

private:
    void PushStack(State *descendantState, State *ancestorState);
};

/// When the state graph debug output is flushed.
enum eDebugFlushWhen
{
    DEBUG_NO_BUFFER = 0,
    DEBUG_FLUSH_STATE_CHANGE = 1,
    DEBUG_FLUSH_ALWAYS = 2,
};

/// How much the state graph debug output reports.
enum eDebugLevel
{
    DEBUG_NONE = 0,
    DEBUG_NO_CONDITIONS = 1,
    DEBUG_ALL_CONDITIONS = 2,
};

} // namespace StateGraph

#endif // STATE_STATECOMMON_H

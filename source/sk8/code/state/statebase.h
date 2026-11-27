// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::Base: the common base of the state graph's states, transitions, nodes and expressions.

#ifndef STATE_STATEBASE_H
#define STATE_STATEBASE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "state/StateCommon.h"
#include "EASTL/fixed_string.h"

class IAttributeMap;
namespace StateGraph {

class ExpressionOperator;
class Node;
class Transition;

/// Named, reference-counted element of a state graph, built from its definition's attributes:
/// keeps its name, path and parent, and casts to the concrete kinds through virtual functions.
class Base : public RefMemBase
{
protected:
    eastl::fixed_string<char,64,1,eastl::allocator> mName;
    eastl::fixed_string<char,64,1,eastl::allocator> mPath;
    Base *mParent;
    bool mEnabled;

private:
    // Not copyable: declared only (PDB: user-declared, private; no code in the binary).
    Base(const Base &);
    Base &operator=(const Base &);

public:
    Base(Base *parent, IAttributeMap &attr);

    virtual ~Base();

    // Each overload pair in source order (PDB lines 30-37), non-const first: the compiler puts
    // the last-declared overload first in the vtable, which gives the binary's order (const
    // CastToNode in slot 1, non-const in slot 2, and so on).
    virtual Node *CastToNode()
    {
        return NULL;
    }

    virtual const Node *CastToNode() const
    {
        return NULL;
    }

    virtual State *CastToState()
    {
        return NULL;
    }

    virtual const State *CastToState() const
    {
        return NULL;
    }

    virtual Transition *CastToTransition()
    {
        return NULL;
    }

    virtual const Transition *CastToTransition() const
    {
        return NULL;
    }

    virtual ExpressionOperator *CastToExpressionOperator()
    {
        return NULL;
    }

    virtual const ExpressionOperator *CastToExpressionOperator() const
    {
        return NULL;
    }

    virtual void Process()
    {
    }

    virtual void AddParam(IAttributeMap &attr);

    const char *GetName() const
    {
        return mName.c_str();
    }

    const char *GetPath() const
    {
        return mPath.c_str();
    }

    bool IsEnabled() const
    {
        return mEnabled;
    }

    const State *GetParentState() const;

    const Base *GetParentAsBase() const
    {
        return mParent;
    }
};

} // namespace StateGraph

#endif // STATE_STATEBASE_H

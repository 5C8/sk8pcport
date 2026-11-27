// (c) Electronic Arts. All Rights Reserved.

/// \file
/// State graph nodes: the common base of states and transitions, owned by a parent state.

#ifndef STATE_STATENODE_H
#define STATE_STATENODE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "stateexpressionoperator.h"

namespace StateGraph {

class Context;

/// A node of the state graph (192 bytes): the parent state it belongs to and an optional activation
/// expression. Process runs the expression; GetActivation is true when there is no expression,
/// otherwise the expression decides for the given context and condition mask.
class Node : public Base
{
protected:
    State *mpParent;
    eastl::intrusive_ptr<ExpressionOperator> mExpression;

public:
    Node(State *parent, IAttributeMap &attr);

    virtual ~Node();

    // 0x82FF19F0
    virtual Node *CastToNode()
    {
        return this;
    }

    // 0x82FF19F8
    virtual const Node *CastToNode() const
    {
        return this;
    }

    virtual void Process();

    State *GetParent() const;

    // 0x82FE4D50
    State *GetParentState() const
    {
        return mpParent;
    }

    bool GetActivation(const Context &context, CondMask mask);

    // 0x82FEFDA0
    void SetExpression(eastl::intrusive_ptr<ExpressionOperator> expression)
    {
        // The by-value argument is released when it goes out of scope (an atomic decrement of
        // its reference count that deletes the operator at zero).
        mExpression = expression;
    }
};

/**
  \brief Casts a state graph object to a Node.
  \param base  The object, or NULL.
  \return      base->CastToNode() (NULL for objects that are not nodes), or NULL when base is NULL.
*/
// 0x82FE4D60
inline Node *NodeCast(Base *base)
{
    if (base == NULL)
        return NULL;

    return base->CastToNode();
}

} // namespace StateGraph

#endif // STATE_STATENODE_H

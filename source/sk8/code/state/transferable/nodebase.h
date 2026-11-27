// (c) Electronic Arts. All Rights Reserved.

/// \file
/// NodeBase, the reference-counted base of the transferable behaviour graph's nodes (behaviours and transfer
/// expressions).

#ifndef STATE_TRANSFERABLE_NODEBASE_H
#define STATE_TRANSFERABLE_NODEBASE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/intrusive_ptr.h"
#include "EASTL/vector.h"
#include "util/RefCounter.h"

namespace Sk8 {

class ILivingEntity;

} // namespace Sk8

namespace StateGraph {

class Context;

} // namespace StateGraph

namespace BehaviourGraph {

// Both derive from NodeBase (through TransferExpression): only declared here.
class TransferCondition;
class TransferExpressionOperator;

/// Node of a transferable behaviour graph (TransferableBehaviour, TransferExpression): its parent node, the
/// expression (operator tree) that decides its activation, and its conditions; GetActivation evaluates the
/// expression for an entity in a state graph context.
class NodeBase : public Sk8::RefCounter
{
protected:
    NodeBase *mpParent;
    eastl::intrusive_ptr<TransferExpressionOperator> mExpression;
    eastl::vector<eastl::intrusive_ptr<TransferCondition>,eastl::allocator> mConditions;

public:
    NodeBase(NodeBase *parent);

    virtual ~NodeBase();

    // 0x82BDF310
    virtual void AddCondition(eastl::intrusive_ptr<TransferCondition> pCondition)
    {
        mConditions.push_back(pCondition);
    }

    bool IsEnabled() const;

    // 0x82FE4D20
    NodeBase *GetParent() const
    {
        return mpParent;
    }

    NodeBase *GetParentState() const;

    // 0x82B8D468
    virtual TransferExpressionOperator *CastToExpressionOperator()
    {
        return NULL;
    }

    // 0x82B8D478
    virtual const TransferExpressionOperator *CastToExpressionOperator() const
    {
        return NULL;
    }

    virtual bool GetActivation(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity);

    virtual void SetExpression(eastl::intrusive_ptr<TransferExpressionOperator> expression);
};

} // namespace BehaviourGraph

// AddCondition releases its by-value TransferCondition pointer, so every file that sees NodeBase needs the complete
// type: transferexpression.h includes transfercondition.h once TransferExpression is defined.
#include "transferexpression.h"

#endif // STATE_TRANSFERABLE_NODEBASE_H

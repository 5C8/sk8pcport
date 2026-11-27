// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TransferExpression, the base of the behaviour graph's transfer expressions (conditions that decide whether a
/// transfer is active).

#ifndef STATE_TRANSFERABLE_TRANSFEREXPRESSION_H
#define STATE_TRANSFERABLE_TRANSFEREXPRESSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "nodebase.h"
#include "EASTL/intrusive_ptr.h"

namespace Sk8 {

class ILivingEntity;

} // namespace Sk8

namespace StateGraph {

class Context;

} // namespace StateGraph

namespace BehaviourGraph {

/// Reference-counted node of a transfer's expression tree: GetActivation evaluates it for an entity in a state
/// graph context; operator nodes (TransferExpressionOperator) combine child expressions added with AddChild.
class TransferExpression : public NodeBase
{
protected:
    TransferExpression();

public:
    // 0x82FF2EE0
    TransferExpression(NodeBase *parent)
    : NodeBase(parent)
    {
    }

    // 0x82FF2F58
    virtual ~TransferExpression()
    {
    }

    // 0x82FF2108
    virtual void Process()
    {
    }

    virtual bool GetActivation(const StateGraph::Context &, Sk8::ILivingEntity *, bool) const = 0;

    // 0x82B93D18
    // A plain expression takes no children: the reference is only released (operators override this).
    virtual void AddChild(eastl::intrusive_ptr<TransferExpression> exp)
    {
    }
};

} // namespace BehaviourGraph

// TransferCondition derives from TransferExpression; NodeBase::AddCondition needs it complete (see nodebase.h).
#include "transfercondition.h"

#endif // STATE_TRANSFERABLE_TRANSFEREXPRESSION_H

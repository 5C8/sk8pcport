// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TransferExpressionOperator, the AND / OR / NOT node of a transfer expression tree.

#ifndef STATE_TRANSFERABLE_TRANSFEREXPRESSIONOPERATOR_H
#define STATE_TRANSFERABLE_TRANSFEREXPRESSIONOPERATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "transferexpression.h"

namespace BehaviourGraph {

class NodeBase;

} // namespace BehaviourGraph

class IAttributeMap;
namespace Sk8 {

class ILivingEntity;

} // namespace Sk8

namespace StateGraph {

class Context;

} // namespace StateGraph

namespace BehaviourGraph {

/// Operator node of a transfer expression tree: combines the activations of its child expressions with AND, OR
/// or NOT (ParseOperator reads the operator from its name in the behaviour file).
class TransferExpressionOperator : public TransferExpression
{
public:
    enum eOperator
    {
        OPERATOR_NONE = 0,
        OPERATOR_AND = 1,
        OPERATOR_OR = 2,
        OPERATOR_NOT = 3,
    };

private:
    TransferExpressionOperator::eOperator mOperator;
    eastl::vector<eastl::intrusive_ptr<TransferExpression>,eastl::allocator> mChildren;

public:
    static TransferExpressionOperator::eOperator ParseOperator(const char *str);

private:
    TransferExpressionOperator();

public:
    TransferExpressionOperator(TransferExpressionOperator *parent, IAttributeMap &attr);

    TransferExpressionOperator(NodeBase *parent);

    virtual ~TransferExpressionOperator();

    // 0x82FF42D8
    virtual TransferExpressionOperator *CastToExpressionOperator()
    {
        return this;
    }

    // 0x82FF42E0
    virtual const TransferExpressionOperator *CastToExpressionOperator() const
    {
        return this;
    }

    // 0x82FF4410
    virtual void Process()
    {
        const int childCount = mChildren.size();
        for (int i = 0; i < childCount; ++i)
            mChildren[i]->Process();
    }

    virtual bool GetActivation(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity, bool defaultVal) const;

    // 0x83074C28
    virtual void AddChild(eastl::intrusive_ptr<TransferExpression> exp)
    {
        mChildren.push_back(exp);
    }
};

} // namespace BehaviourGraph

#endif // STATE_TRANSFERABLE_TRANSFEREXPRESSIONOPERATOR_H

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// State graph expression operators: AND, OR and NOT over child expressions.

#ifndef STATE_STATEEXPRESSIONOPERATOR_H
#define STATE_STATEEXPRESSIONOPERATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "statebase.h"
#include "stateexpression.h"
#include "EASTL/intrusive_ptr.h"
#include "EASTL/vector.h"
#include "xcore/impl/memory.h"

namespace StateGraph {

class Context;
class Node;

/// A state graph condition expression that combines its child expressions with a logical
/// operator (AND, OR, NOT), parsed from the graph's attribute data.
class ExpressionOperator : public Expression
{
public:
    /// The logical operator.
    enum eOperator
    {
        OPERATOR_NONE = 0,
        OPERATOR_AND = 1,
        OPERATOR_OR = 2,
        OPERATOR_NOT = 3,
    };

private:
    ExpressionOperator::eOperator mOperator;
    eastl::vector<eastl::intrusive_ptr<Expression>,eastl::allocator> mChildren;

public:
    static ExpressionOperator::eOperator ParseOperator(const char *str);

    ExpressionOperator(ExpressionOperator *parent, IAttributeMap &attr);

    ExpressionOperator(Node *parent, IAttributeMap &attr);

    // 0x82FF8CF0 (the members' destructors only)
    virtual ~ExpressionOperator()
    {
    }

    // 0x82FF8BB0
    virtual ExpressionOperator *CastToExpressionOperator()
    {
        return this;
    }

    // 0x82FF8BB8
    virtual const ExpressionOperator *CastToExpressionOperator() const
    {
        return this;
    }

    /**
      \brief Processes the child expressions in order.
    */
    // 0x82FF8C40
    virtual void Process()
    {
        // The count is read once: a child's Process could not change it in the original either.
        const int childCount = (int)mChildren.size();
        for (int childIndex = 0; childIndex < childCount; ++childIndex)
            mChildren[childIndex]->Process();
    }

    virtual bool WillEvaluate(CondMask mask) const;

    virtual bool GetActivation(const Context &context, CondMask mask, bool defaultVal) const;

    /**
      \brief Adds an operand expression (the vector takes its own reference).
      \param exp  The child expression.
    */
    // 0x82FF9D60
    void AddChild(eastl::intrusive_ptr<Expression> exp)
    {
        mChildren.push_back(exp);
    }
};

} // namespace StateGraph

#endif // STATE_STATEEXPRESSIONOPERATOR_H

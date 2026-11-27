// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::ExpressionOperator: combines the condition expressions below it with and, or or not.

#include "stateexpressionoperator.h"

#include "statecontext.h"
#include "statenode.h"

#include <string.h>

namespace StateGraph {

/**
  \brief The operator named by an "op" attribute: and, or, not; none without one (anything else asserts).
  \param str  The attribute value, or NULL.
  \return     The operator.
*/
#line 7
// 0x82FE4EC8
ExpressionOperator::eOperator ExpressionOperator::ParseOperator(const char *str)
{
    if (str != NULL)
    {
        if (strcmp(str, "and") == 0)
            return OPERATOR_AND;
        if (strcmp(str, "or") == 0)
            return OPERATOR_OR;
        if (strcmp(str, "not") == 0)
            return OPERATOR_NOT;
        XCORE_ASSERT(0);
    }
    return OPERATOR_NONE;
}

/**
  \brief The root expression of a node: sets itself as the node's expression and reads "op".
  \param parent  The node (asserted).
  \param attr    The definition's attributes.
*/
// 0x82FF8AB0
ExpressionOperator::ExpressionOperator(Node *parent, IAttributeMap &attr)
    : Expression(parent, attr)
{
#line 25
    XCORE_ASSERT(parent);
    parent->SetExpression(this);

    mOperator = ParseOperator(attr.GetString("op", NULL));
}

/**
  \brief A nested expression: adds itself to its parent operator and reads "op".
  \param parent  The enclosing operator (asserted).
  \param attr    The definition's attributes.
*/
// 0x82FFA260
ExpressionOperator::ExpressionOperator(ExpressionOperator *parent, IAttributeMap &attr)
    : Expression(parent, attr)
{
#line 35
    XCORE_ASSERT(parent);
    parent->AddChild(this);

    mOperator = ParseOperator(attr.GetString("op", NULL));
}

/**
  \brief Whether the expression takes part in the masks: enabled and with an operand that does (for not,
         its first operand only).
  \param mask  The condition masks being evaluated.
*/
// 0x82FE81F0
bool ExpressionOperator::WillEvaluate(CondMask mask) const
{
    if (!mEnabled)
        return false;

    const int numChildren = (int)mChildren.size();
    for (int childIndex = 0; childIndex < numChildren; ++childIndex)
    {
        if (mChildren[childIndex]->WillEvaluate(mask))
            return true;
        if (mOperator == OPERATOR_NOT)
            return false;
    }
    return false;
}

/**
  \brief Combines the operands' activations: and (also without an operator) stops at the first false
         operand, or at the first true one, not negates its only operand (evaluated with default false).
  \param context     The context the expression is evaluated in.
  \param mask        The condition masks being evaluated.
  \param defaultVal  Unused: an expression that does not take part in the masks is true.
  \return            The combined activation.
*/
// 0x82FE82F0
bool ExpressionOperator::GetActivation(const Context &context, CondMask mask, bool defaultVal) const
{
    bool result = false;
    if (WillEvaluate(mask))
    {
        const int numChildren = (int)mChildren.size();
        switch (mOperator)
        {
            case OPERATOR_NOT:
#line 73
                XCORE_ASSERT(numChildren == 1);
                result = !mChildren[0]->GetActivation(context, mask, false);
                break;

            case OPERATOR_NONE:
            case OPERATOR_AND:
                result = true;
                for (int childIndex = 0; childIndex < numChildren && result; ++childIndex)
                    result = mChildren[childIndex]->GetActivation(context, mask, true);
                break;

            case OPERATOR_OR:
                result = false;
                for (int childIndex = 0; childIndex < numChildren && !result; ++childIndex)
                    result = mChildren[childIndex]->GetActivation(context, mask, false);
                break;
        }
    }
    else
    {
        // An expression outside the masks does not hold the transition back.
        result = true;
    }
    return result;
}

} // namespace StateGraph

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BehaviourGraph::TransferExpressionOperator: AND, OR and NOT nodes of a transfer expression tree.

#include "transferexpressionoperator.h"

#include "livingworld/entity/ilivingentity.h"
#include "rw/core/stdc/string.h"
#include "state/StateCommon.h"
#include "state/statecontext.h"

namespace BehaviourGraph {

/**
  \brief An operator without a parent or an operator (OPERATOR_NONE is not set).
*/
// 0x82FF4248
TransferExpressionOperator::TransferExpressionOperator()
{
}

/**
  \brief Releases the children.
*/
// 0x82FF4878
TransferExpressionOperator::~TransferExpressionOperator()
{
}

/**
  \brief The operator a behaviour file names: "and", "or" or "not"; any other name asserts.
  \param str  The name (NULL: none).
  \return     The operator, OPERATOR_NONE for NULL or an unknown name.
*/
// 0x82FE59F8
TransferExpressionOperator::eOperator TransferExpressionOperator::ParseOperator(const char *str)
{
    if (str != NULL)
    {
        if (rw::core::stdc::StringCompare(str, "and") == 0)
        {
            return OPERATOR_AND;
        }
        if (rw::core::stdc::StringCompare(str, "or") == 0)
        {
            return OPERATOR_OR;
        }
        if (rw::core::stdc::StringCompare(str, "not") == 0)
        {
            return OPERATOR_NOT;
        }
#line 39
        XCORE_ASSERT(0);
    }
    return OPERATOR_NONE;
}

/**
  \brief The root operator of a node's expression: becomes the node's expression; the operator is
         OPERATOR_NONE (all children must hold).
  \param parent  The node.
*/
// 0x82FF4910
#line 44
TransferExpressionOperator::TransferExpressionOperator(NodeBase *parent)
    : TransferExpression(parent)
{
    XCORE_ASSERT(parent);
    parent->SetExpression(this);
    mOperator = OPERATOR_NONE;
}

/**
  \brief An operator nested in another: added to the parent's children, the operator read from the
         "op" attribute (ParseOperator).
  \param parent  The enclosing operator.
  \param attr    The operator's attributes.
*/
// 0x82FF4A30
#line 53
TransferExpressionOperator::TransferExpressionOperator(TransferExpressionOperator *parent, IAttributeMap &attr)
    : TransferExpression(parent)
{
    XCORE_ASSERT(parent);
    parent->AddChild(this);

    mOperator = ParseOperator(attr.GetString("op", NULL));
}

/**
  \brief Combines the activations of the children: NOT inverts its only child; AND (and
         OPERATOR_NONE) needs every child to hold, OR one of them; both stop at the first child
         that decides the result. AND passes true as the children's default value, OR and NOT false.
  \param context     The state graph context.
  \param pEntity     The entity.
  \param defaultVal  Unused.
  \return            The combined activation (false for an invalid operator).
*/
// 0x82FE9538
#line 84
bool TransferExpressionOperator::GetActivation(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity, bool defaultVal) const
{
    const int numChildren = mChildren.size();

    // Each loop stops at the first child that decides the result. An operator value outside the
    // enumeration gives false.
    bool result = false;
    switch (mOperator)
    {
        case OPERATOR_NOT:
            XCORE_ASSERT(numChildren == 1);
            result = !mChildren[0]->GetActivation(context, pEntity, false);
            break;

        case OPERATOR_NONE:
        case OPERATOR_AND:
            result = true;
            for (int i = 0; i < numChildren && result; ++i)
                result = mChildren[i]->GetActivation(context, pEntity, true);
            break;

        case OPERATOR_OR:
            result = false;
            for (int i = 0; i < numChildren && !result; ++i)
                result = mChildren[i]->GetActivation(context, pEntity, false);
            break;

        default:
            break;
    }
    return result;
}

} // namespace BehaviourGraph

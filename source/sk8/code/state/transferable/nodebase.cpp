// (c) Electronic Arts. All Rights Reserved.

/// \file
/// NodeBase: construction, destruction, the activation expression and its evaluation.

#include "nodebase.h"

#include "transferexpressionoperator.h"
#include "livingworld/entity/ilivingentity.h"
#include "state/statecontext.h"

namespace BehaviourGraph {

/**
  \brief Creates a node with no expression and no conditions.
  \param parent  The node this one belongs to (NULL for a root).
*/
// 0x82FF1F30
NodeBase::NodeBase(NodeBase *parent)
: mpParent(parent)
{
}

/**
  \brief Destroys the node: its conditions and its expression are released.
*/
// 0x82FF1FA8
NodeBase::~NodeBase()
{
}

/**
  \brief Sets the expression (operator tree) that decides the node's activation.
  \param expression  The new expression; the previous one is released.
*/
// 0x82FF0310
void NodeBase::SetExpression(eastl::intrusive_ptr<TransferExpressionOperator> expression)
{
    mExpression = expression;
}

/**
  \brief Evaluates the node's expression for an entity.
  \param context  The state graph context the node is evaluated in.
  \param pEntity  The entity.
  \return         The expression's result; false when the node has no expression.
*/
// 0x82FEDD30
bool NodeBase::GetActivation(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity)
{
    if (mExpression)
        return mExpression->GetActivation(context, pEntity, true);

    return false;
}

} // namespace BehaviourGraph

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::Node: a state graph element under a state, with an optional condition expression.

#include "statenode.h"

#include "statecontext.h"
#include "stateexpressionoperator.h"
#include "StateState.h"

namespace StateGraph {

/**
  \brief A node of a state, without an expression yet.
  \param parent  The state the node belongs to.
  \param attr    The definition's attributes.
*/
// 0x82FF6238
Node::Node(State *parent, IAttributeMap &attr)
    : Base(parent, attr), mpParent(parent)
{
}

/**
  \brief Releases the expression.
*/
// 0x82FF1940
Node::~Node()
{
}

/**
  \brief Processes the expression, if any.
*/
// 0x82FE8C20
void Node::Process()
{
    if (mExpression.get() != NULL)
        mExpression->Process();
}

/**
  \brief Whether the node's expression holds in the condition masks (true without an expression).
  \param context  The context the expression is evaluated in.
  \param mask     The condition masks being evaluated.
*/
// 0x82FE8C48
bool Node::GetActivation(const Context &context, CondMask mask)
{
    if (mExpression)
        return mExpression->GetActivation(context, mask, true);
    return true;
}

} // namespace StateGraph

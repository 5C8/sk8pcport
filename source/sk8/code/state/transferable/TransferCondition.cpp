// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BehaviourGraph::TransferCondition: the base of the transfer expression tree's leaf conditions.

#include "transfercondition.h"

#include "transferexpression.h"
#include "livingworld/entity/ilivingentity.h"
#include "state/StateCommon.h"
#include "state/statecontext.h"

namespace BehaviourGraph {

/**
  \brief Creates the condition and adds it to its parent expression.
  \param parent  The expression (operator) the condition belongs to.
  \param attr    The condition's attributes (read by the derived conditions).
*/
// 0x82FF40C8
#line 8
TransferCondition::TransferCondition(TransferExpression *parent, IAttributeMap &attr)
    : TransferExpression(parent)
{
    XCORE_ASSERT(parent);

    parent->AddChild(this);
}

/**
  \brief Destroys the condition.
*/
// 0x82FF41C8
TransferCondition::~TransferCondition()
{
}

/**
  \brief Conditions process nothing.
*/
// 0x82FE59D8
void TransferCondition::Process()
{
}

/**
  \brief The derived condition's ActivationFunc for the entity (defaultVal goes unused).
  \param context     The state graph context.
  \param pEntity     The entity.
  \param defaultVal  Unused.
  \return            Whether the condition holds.
*/
// 0x82FE59E0
bool TransferCondition::GetActivation(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity, bool defaultVal)
{
    return ActivationFunc(context, pEntity);
}

} // namespace BehaviourGraph

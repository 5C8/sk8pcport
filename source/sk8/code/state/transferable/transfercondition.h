// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TransferCondition, the base of the behaviour graph's leaf conditions.

#ifndef STATE_TRANSFERABLE_TRANSFERCONDITION_H
#define STATE_TRANSFERABLE_TRANSFERCONDITION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "transferexpression.h"

class IAttributeMap;
namespace Sk8 {

class ILivingEntity;

} // namespace Sk8

namespace StateGraph {

class Context;

} // namespace StateGraph

namespace BehaviourGraph {

/// Leaf of a transfer's expression tree, created by the condition factory from an XML element: it adds itself
/// to its parent expression, and both GetActivation forms return the derived condition's ActivationFunc (the
/// default value goes unused).
class TransferCondition : public TransferExpression
{
public:
    TransferCondition(TransferExpression *parent, IAttributeMap &attr);

    virtual ~TransferCondition();

    virtual void Process();

    virtual bool GetActivation(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity, bool defaultVal);

    // 0x82B8D488
    virtual bool GetActivation(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity, bool /*defaultVal*/) const
    {
        return ActivationFunc(context, pEntity);
    }

private:
    virtual bool ActivationFunc(const StateGraph::Context &, Sk8::ILivingEntity *) const = 0;

    void ParseAttributes();
};

} // namespace BehaviourGraph

#endif // STATE_TRANSFERABLE_TRANSFERCONDITION_H

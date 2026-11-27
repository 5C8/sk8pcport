// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::Condition, the base of the state graph conditions.

#ifndef STATE_STATECONDITION_H
#define STATE_STATECONDITION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "StateCommon.h"
#include "stateexpression.h"

namespace StateGraph {

class Context;
class ExpressionOperator;

/// A state graph condition: an expression that takes part in the evaluation of the condition masks in
/// mMask and whose activation the subclass computes (ActivationFunc).
class Condition : public Expression
{
protected:
    CondMask mMask;

public:
    Condition(ExpressionOperator *parent, IAttributeMap &attr);

    virtual ~Condition();

    virtual void Process();

    // 0x82967540
    virtual bool WillEvaluate(CondMask mask) const
    {
        return mEnabled && (mMask & mask) != 0;
    }

    virtual bool GetActivation(const Context &context, CondMask mask, bool defaultVal) const;

    // 0x82967578
    virtual bool GetActivation(const Context &context) const
    {
        return ActivationFunc(context);
    }

    CondMask GetMask() const;

private:
    virtual bool ActivationFunc(const Context &) const = 0;
};

} // namespace StateGraph

#endif // STATE_STATECONDITION_H

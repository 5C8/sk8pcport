// (c) Electronic Arts. All Rights Reserved.

/// \file
/// State graph expressions: the abstract base of the conditions and operators that decide activation.

#ifndef STATE_STATEEXPRESSION_H
#define STATE_STATEEXPRESSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "statebase.h"
#include "StateCommon.h"

namespace StateGraph {

class Context;

/// An expression of the state graph (184 bytes, no members of its own): the abstract base of the
/// conditions and expression operators. WillEvaluate says whether it takes part for a condition mask,
/// GetActivation evaluates it for a context (defaultVal is the answer where nothing is evaluated).
class Expression : public Base
{
public:
    // 0x82FF8A40
    Expression(Base *parent, IAttributeMap &attr)
        : Base(parent, attr)
    {
    }

    // 0x82FF2F70
    virtual ~Expression()
    {
    }

    // 0x82FF2F88
    virtual void Process()
    {
    }

    virtual bool WillEvaluate(CondMask mask) const = 0;

    virtual bool GetActivation(const Context &context, CondMask mask, bool defaultVal) const = 0;
};

} // namespace StateGraph

#endif // STATE_STATEEXPRESSION_H

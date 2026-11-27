// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::Condition: a leaf of a condition expression, evaluated in the condition masks it belongs to.

#include "statecondition.h"

#include "statecontext.h"
#include "stateexpressionoperator.h"

#include <string.h>

namespace StateGraph {

/**
  \brief The condition mask named by a "mask" attribute: precond (also the default), always, postcond or
         sustain; anything else asserts.
  \param str  The attribute value, or NULL.
  \return     The mask.
*/
#line 7
// 0x82FE52B0
static CondMask ParseMask(const char *str)
{
    if (str != NULL)
    {
        if (strcmp(str, "precond") == 0)
            return PreCond;
        if (strcmp(str, "always") == 0)
            return AlwaysCond;
        if (strcmp(str, "postcond") == 0)
            return PostCond;
        if (strcmp(str, "sustain") == 0)
            return SustainCond;
        XCORE_ASSERT(0);
    }
    return PreCond;
}

/**
  \brief Adds the condition to its parent expression and reads its "mask".
  \param parent  The expression the condition is an operand of (asserted).
  \param attr    The definition's attributes.
*/
// 0x82FFA360
Condition::Condition(ExpressionOperator *parent, IAttributeMap &attr)
    : Expression(parent, attr)
{
#line 28
    XCORE_ASSERT(parent);
    parent->AddChild(this);

    mMask = ParseMask(attr.GetString("mask", NULL));
}

// 0x82FF3078
Condition::~Condition()
{
}

// 0x82FE5458
void Condition::Process()
{
}

/**
  \brief The condition's activation when it is enabled and takes part in one of the masks.
  \param context     The context the condition is evaluated in.
  \param mask        The condition masks being evaluated.
  \param defaultVal  The result when the condition is not evaluated.
  \return            ActivationFunc, or defaultVal.
*/
// 0x82FE5460
bool Condition::GetActivation(const Context &context, CondMask mask, bool defaultVal) const
{
    bool result = defaultVal;
    if (mEnabled && (mMask & mask) != 0)
        result = ActivationFunc(context);
    return result;
}

} // namespace StateGraph

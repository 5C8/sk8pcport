// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::ComparisonCondition and CompareCondition: conditions that compare a value with a reference.

#include "statecomparisoncondition.h"

#include "statecontext.h"
#include "stateexpressionoperator.h"
#include "rw/core/stdc/string.h"

#include <math.h>

namespace StateGraph {

/**
  \brief Reads the reference "value", the operator "comparison" (Equals, NotEqual, GreaterThan, LessThan,
         GreaterEqual, LessEqual; anything else asserts) and "abs".
  \param parent  The expression the condition belongs to.
  \param attr    The definition's attributes.
*/
// 0x83079888
ComparisonCondition::ComparisonCondition(ExpressionOperator *parent, IAttributeMap &attr)
    : Condition(parent, attr), mOp(EQUALS), mReferenceValue(0.0f), mAbs(false)
{
    mReferenceValue = attr.GetFloat("value");

    const char *comparison = attr.GetString("comparison");
    if (rw::core::stdc::StringCompare(comparison, "Equals") == 0)
    {
        mOp = EQUALS;
    }
    else if (rw::core::stdc::StringCompare(comparison, "NotEqual") == 0)
    {
        mOp = NOT_EQUAL;
    }
    else if (rw::core::stdc::StringCompare(comparison, "GreaterThan") == 0)
    {
        mOp = GREATER_THAN;
    }
    else if (rw::core::stdc::StringCompare(comparison, "LessThan") == 0)
    {
        mOp = LESS_THAN;
    }
    else if (rw::core::stdc::StringCompare(comparison, "GreaterEqual") == 0)
    {
        mOp = GREATER_EQUAL;
    }
    else if (rw::core::stdc::StringCompare(comparison, "LessEqual") == 0)
    {
        mOp = LESS_EQUAL;
    }
    else
    {
#line 48
        XCORE_ASSERT_MSG(false, "Error in condition: comparison operator %s not recognized", comparison);
    }

    mAbs = attr.GetBool("abs", false);
}

// 0x82FF6208
ComparisonCondition::~ComparisonCondition()
{
}

/**
  \brief Compares GetValue of the context (its absolute value with abs) with the reference value.
  \param context  The context the condition is evaluated in.
  \return         The result of the comparison.
*/
// 0x82FE8518
bool ComparisonCondition::ActivationFunc(const Context &context) const
{
    const float value = mAbs ? fabsf(GetValue(context)) : GetValue(context);
    switch (mOp)
    {
        case EQUALS:
            return value == mReferenceValue;
        case NOT_EQUAL:
            return value != mReferenceValue;
        case GREATER_THAN:
            return value > mReferenceValue;
        case LESS_THAN:
            return value < mReferenceValue;
        case GREATER_EQUAL:
            return value >= mReferenceValue;
        case LESS_EQUAL:
            return value <= mReferenceValue;
        default:
#line 84
            XCORE_ASSERT_MSG(false, "Error in condition: comparison operator %d not recognized", mOp);
            return false;
    }
}

/**
  \brief Reads the operator and reference value (ParseAttributes).
  \param parent  The expression the condition belongs to.
  \param attr    The definition's attributes.
*/
// 0x83079AE8
CompareCondition::CompareCondition(ExpressionOperator *parent, IAttributeMap &attr)
    : Condition(parent, attr), mOp(NOP), mReferenceValue(0.0f), mAbs(false)
{
    ParseAttributes(attr);
}

// 0x82FF6220
CompareCondition::~CompareCondition()
{
}

/**
  \brief Applies the operator to a value (its absolute value with abs) and the reference value.
  \param value  The value to compare.
  \return       The result; false without an operator.
*/
// 0x82FE8740
bool CompareCondition::EvalCompare(float value) const
{
    const float compareValue = mAbs ? fabsf(value) : value;
    if (mOp == EQUAL)
        return compareValue == mReferenceValue;
    else if (mOp == NOT_EQUAL)
        return compareValue != mReferenceValue;
    else if (mOp == GREATER)
        return compareValue > mReferenceValue;
    else if (mOp == LESS)
        return compareValue < mReferenceValue;
    else if (mOp == GREATER_EQUAL)
        return compareValue >= mReferenceValue;
    else if (mOp == LESS_EQUAL)
        return compareValue <= mReferenceValue;
    return false;
}

/**
  \brief Reads the first of the attributes equal, notEqual, greater, less, greaterEqual and lessEqual as
         the operator and its value as the reference (no operator without any of them), and "abs".
  \param attr  The definition's attributes.
*/
// 0x82FE5030
void CompareCondition::ParseAttributes(IAttributeMap &attr)
{
    if (attr.HasAttribute("equal"))
    {
        mOp = EQUAL;
        mReferenceValue = attr.GetFloat("equal");
    }
    else if (attr.HasAttribute("notEqual"))
    {
        mOp = NOT_EQUAL;
        mReferenceValue = attr.GetFloat("notEqual");
    }
    else if (attr.HasAttribute("greater"))
    {
        mOp = GREATER;
        mReferenceValue = attr.GetFloat("greater");
    }
    else if (attr.HasAttribute("less"))
    {
        mOp = LESS;
        mReferenceValue = attr.GetFloat("less");
    }
    else if (attr.HasAttribute("greaterEqual"))
    {
        mOp = GREATER_EQUAL;
        mReferenceValue = attr.GetFloat("greaterEqual");
    }
    else if (attr.HasAttribute("lessEqual"))
    {
        mOp = LESS_EQUAL;
        mReferenceValue = attr.GetFloat("lessEqual");
    }
    else
    {
        mOp = NOP;
    }

    mAbs = attr.GetBool("abs", false);
}

} // namespace StateGraph

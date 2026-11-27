// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::CompareCondition and ComparisonCondition: state graph conditions that compare a value with a reference.

#ifndef STATE_STATECOMPARISONCONDITION_H
#define STATE_STATECOMPARISONCONDITION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "statecondition.h"

class IAttributeMap;
namespace StateGraph {

class Context;
class ExpressionOperator;

/// Condition that compares a value with the reference value from its attributes: the operator is one of the
/// attributes equal, notEqual, greater, less, greaterEqual and lessEqual (ParseAttributes), EvalCompare applies it
/// (on the absolute value with abs).
class CompareCondition : public Condition
{
public:
    enum ComparisonOp
    {
        NOP = 0,
        EQUAL = 1,
        NOT_EQUAL = 2,
        GREATER = 3,
        LESS = 4,
        GREATER_EQUAL = 5,
        LESS_EQUAL = 6,
    };

protected:
    CompareCondition::ComparisonOp mOp;
    float mReferenceValue;
    bool mAbs;

public:
    CompareCondition(ExpressionOperator *parent, IAttributeMap &attr);

    virtual ~CompareCondition();

protected:
    bool EvalCompare(float value) const;

private:
    void ParseAttributes(IAttributeMap &attr);
};

/// Abstract condition whose attributes give the reference value ("value"), the operator ("comparison": Equals,
/// NotEqual, GreaterThan, LessThan, GreaterEqual or LessEqual) and abs; ActivationFunc compares GetValue of the
/// context, supplied by the subclass, with the reference.
class ComparisonCondition : public Condition
{
public:
    enum ComparisonOp
    {
        EQUALS = 0,
        NOT_EQUAL = 1,
        GREATER_THAN = 2,
        LESS_THAN = 3,
        GREATER_EQUAL = 4,
        LESS_EQUAL = 5,
    };

private:
    ComparisonCondition::ComparisonOp mOp;
    float mReferenceValue;
    bool mAbs;

public:
    ComparisonCondition(ExpressionOperator *parent, IAttributeMap &attr);

    virtual ~ComparisonCondition();

private:
    virtual bool ActivationFunc(const Context &context) const;

    virtual float GetValue(const Context &) const = 0;
};

} // namespace StateGraph

#endif // STATE_STATECOMPARISONCONDITION_H

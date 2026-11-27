// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Score::TrickMetric: one typed measurement of a trick (distance, height, step up, ...).

#ifndef SCORE_TRICKMETRIC_H
#define SCORE_TRICKMETRIC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "trickpattern.h"

namespace Sk8 {
namespace Score {

/// A trick metric: its ETrickMetricType and its value (a TrickMetricValue, float or int), 8 bytes; set
/// once the type is a real metric type.
class TrickMetric
{
    TrickMetricValue mValue;
    ETrickMetricType mType;

public:
    TrickMetric();

    ~TrickMetric();

    void Reset();

    char GetSuffix() const;

    // 0x82F7F668
    bool IsSet() const
    {
        return mType > eTrickMetricTypeNone && mType < eTrickMetricTypeMax;
    }

    // 0x82F7F698
    ETrickMetricType GetType() const
    {
        return mType;
    }

    // 0x82F7F6A8
    float GetFloatValue() const
    {
        return mValue.floatValue;
    }

    int GetIntValue() const;

    // 0x82F7F6B8
    void Set(ETrickMetricType type, float val)
    {
        mValue.floatValue = val;
        mType = type;
    }
};

} // namespace Score
} // namespace Sk8

#endif // SCORE_TRICKMETRIC_H

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Score::TrickMetric: one typed measurement of a trick (distance, height, rotation, time).

#include "trickmetric.h"

namespace Sk8 {
namespace Score {





/// An unset metric.
// 0x82F839F0
TrickMetric::TrickMetric()
{
    mValue.floatValue = 0.0f;
    mType = eTrickMetricTypeNone;
}

// 0x82F81388
TrickMetric::~TrickMetric()
{
}

/// Unsets the metric.
// 0x82F81390
void TrickMetric::Reset()
{
    mValue.floatValue = 0.0f;
    mType = eTrickMetricTypeNone;
}

/// The unit suffix of the metric's value: 'd' (degrees) for a rotation, 's' (seconds) for a time,
/// 'm' (metres) for a distance or height.
// 0x82F813B0
char TrickMetric::GetSuffix() const
{
    if (mType == eTrickMetricTypeBoardRoll || mType == eTrickMetricTypePlayerYaw || mType == eTrickMetricTypePlayerPitch)
    {
        // An angle.
        return 'd';
    }
    else if (mType == eTrickMetricTypeTime)
    {
        // A duration.
        return 's';
    }
    else
    {
        // The distance and height metrics.
        return 'm';
    }
}

} // namespace Score
} // namespace Sk8

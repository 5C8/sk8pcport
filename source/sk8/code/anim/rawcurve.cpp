// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RawCurve: evaluating a curve by binary search over its key/value pairs.

#include "rawcurve.h"

#include "anim/shared/animformats.h"

namespace Anim {

/**
  \brief The curve's value at x: the end values outside the keys, else linear interpolation between the two
         pairs around x.
  \param x  Where to evaluate the curve.
  \return   The value.
*/
// 0x8283EDE0
float RawCurve::Get(float x) const
{
    CurveEntry left(mRawData, 0);
    CurveEntry right(mRawData, GetSize() - 1);

    if (x <= left.mKey)
        return left.mVal;
    if (x >= right.mKey)
        return right.mVal;

    // Binary search; it ends with right just below x and left just above it.
    while (left.mKey <= right.mKey)
    {
        int mid = (left.mI + right.mI) / 2;
        CurveEntry middle(mRawData, mid);
        if (x > middle.mKey)
            left.Set(mRawData, mid + 1);
        else if (x < middle.mKey)
            right.Set(mRawData, mid - 1);
        else
            return middle.mVal;
    }

#line 37
    XCORE_ASSERT(right.mKey < x && left.mKey > x);
    float keyRange = left.mKey - right.mKey;
    XCORE_ASSERT_MSG(keyRange != 0.0f, "RawCurve::Get - Division by 0");
    float slope = (left.mVal - right.mVal) / keyRange;
    return slope * (x - right.mKey) + right.mVal;
}

} // namespace Anim

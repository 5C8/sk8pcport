// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Curve: the inverse lookup GetFromY.

#include "curve.h"

namespace Anim {

/**
  \brief Finds the x at which the curve reaches a y value.

  Walks the points from the first one: when the curve starts at or below y, up to the first point at
  or above y, otherwise down to the first point at or below y, and interpolates linearly between that
  point and the previous one. When no point reaches y, the x of the lowest (respectively highest)
  point is returned.
  \param y  The y value.
  \return   The x of y.
*/
// 0x8283E9C0 (#line: the assert reports line 5, as in the binary)
float Curve::GetFromY(float y) const
{
#line 5
    XCORE_ASSERT_MSG(mNbCoords > 1, "Anim::Curve: trying to use an incomplete curve");

    const int nbCoords = mNbCoords;
    int lowest = 0;
    int highest = 0;
    int i = 1;

    if (mY[0] <= y)
    {
        for (; i < nbCoords; ++i)
        {
            if (mY[i] >= y)
                break;
            if (mY[i] < mY[lowest])
                lowest = i;
        }

        if (i == nbCoords)
            return mX[lowest];
    }
    else
    {
        for (; i < nbCoords; ++i)
        {
            if (mY[i] <= y)
                break;
            if (mY[i] > mY[highest])
                highest = i;
        }

        if (i == nbCoords)
            return mX[highest];
    }

    return (y - mY[i - 1]) / (mY[i] - mY[i - 1]) * (mX[i] - mX[i - 1]) + mX[i - 1];
}

} // namespace Anim

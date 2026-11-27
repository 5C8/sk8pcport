// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RawCurve, a piecewise linear curve read straight from its CurveHeader data.

#ifndef ANIM_RAWCURVE_H
#define ANIM_RAWCURVE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "anim/shared/animformats.h"

namespace Anim {

struct CurveHeader;

/// Piecewise linear curve over the (key, value) pairs of a CurveHeader, keys ascending: Get interpolates
/// between the pairs around x and holds the end values outside them.
class RawCurve
{
public:
    /// Pair mI of the curve data: its key (x) and value.
    struct CurveEntry
    {
        int mI;
        float mKey;
        float mVal;

        // 0x8283C3B8
        CurveEntry(const CurveHeader *rawData, int i)
        : mI(i)
        , mKey(rawData->mValues[2 * i])
        , mVal(rawData->mValues[2 * i + 1])
        {
        }

        // 0x8283C3E0
        void Set(const CurveHeader *rawData, int i)
        {
            mI = i;
            mKey = rawData->mValues[2 * i];
            mVal = rawData->mValues[2 * i + 1];
        }
    };

private:
    const CurveHeader *mRawData;

public:
    RawCurve(const CurveHeader *);

    RawCurve();

    void Init(const CurveHeader *);

    float Get(float x) const;

    float GetMinX() const;

    float GetMaxX() const;

    // 0x8283C408
    int GetSize() const
    {
        return mRawData->mNbPairs;
    }
};

} // namespace Anim

#endif // ANIM_RAWCURVE_H

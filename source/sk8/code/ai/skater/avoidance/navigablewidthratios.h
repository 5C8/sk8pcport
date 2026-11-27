// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AI::NavigableWidthRatios: the stretches of an AI path's width that obstacles leave free.

#ifndef AI_SKATER_AVOIDANCE_NAVIGABLEWIDTHRATIOS_H
#define AI_SKATER_AVOIDANCE_NAVIGABLEWIDTHRATIOS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"

namespace Sk8 {
namespace AI {

/// One free stretch [mMin, mMax] across the path width, as width ratios from -1 (one edge) to
/// 1 (the other); an obstacle's own [min, max] can block it, clip it or split it in two.
class WidthTuple
{
    float mMin;
    float mMax;

public:
    WidthTuple(float min, float max);

    WidthTuple();

    ~WidthTuple();

    void Reset();

    void Set(float min, float max);

    bool IsFullyObstructedByObstacle(float min, float max) const;

    bool IsSplitByObstacle(float min, float max) const;

    void ClipWithObstacle(float min, float max);

    WidthTuple SplitWithObstacle(float min, float max);

    bool OccursBefore(const WidthTuple &widthTuple) const;

    float CalcMinAbsDistance(float inVal) const;

    // 0x827ED4E8
    float GetMin() const
    {
        return mMin;
    }

    // 0x827ED4F8
    float GetMax() const
    {
        return mMax;
    }

    // 0x827ED508
    float GetMiddle() const
    {
        return (mMax + mMin) * 0.5f;
    }
};

/// The free stretches of the path width, in order: InitWithNoObstacles starts with the whole
/// width [-1, 1], and each obstacle added clips, splits or removes stretches (at most
/// MAX_WIDTH_TUPLES).
class NavigableWidthRatios
{
    static const unsigned int MAX_WIDTH_TUPLES = 8;
    WidthTuple mWidthTuples[8];
    unsigned int mNumActiveTuples;

public:
    NavigableWidthRatios();

    ~NavigableWidthRatios();

    void InitWithNoObstacles();

    void AddWidthTuple(const WidthTuple &widthTuple);

    void AddObstacle(float min, float max);

    // 0x827ED530
    unsigned int GetNumActiveTuples() const
    {
        return mNumActiveTuples;
    }

    // 0x827ED540
    // (#line: the original header has this body on line 101, its assert on line 102, the line the
    // binary reports.)
    const WidthTuple &GetWidthTuple(unsigned int index) const
#line 101
    {
        XCORE_ASSERT(index < mNumActiveTuples);
        return mWidthTuples[index];
    }
};

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_AVOIDANCE_NAVIGABLEWIDTHRATIOS_H

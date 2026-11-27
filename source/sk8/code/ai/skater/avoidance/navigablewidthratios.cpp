// (c) Electronic Arts. All Rights Reserved.

/// \file
/// NavigableWidthRatios: the stretches of an AI path's width that obstacles leave free.

#include "navigablewidthratios.h"

#include "ai/aipaths/aipathdebug.h"
#include "xcore/impl/print.h"

#include <string.h>

namespace Sk8 {
namespace AI {

// 0x82806738
#line 16
WidthTuple::WidthTuple()
: mMin(0.0f)
, mMax(0.0f)
{
}

// 0x827F8AF8
#line 22
WidthTuple::WidthTuple(float min, float max)
: mMin(min)
, mMax(max)
{
}

// 0x827F8B08
#line 29
WidthTuple::~WidthTuple()
{
}

// 0x827F8B10
#line 34
void WidthTuple::Reset()
{
    mMin = 0.0f;
    mMax = 0.0f;
}

/**
  \brief Sets the stretch.
  \param min  Its lower width ratio.
  \param max  Its upper width ratio (at least min).
*/
// 0x827F8B30
#line 41
void WidthTuple::Set(float min, float max)
{
    XCORE_ASSERT(max >= min);
    mMin = min;
    mMax = max;
}

/**
  \brief Whether an obstacle covers the whole stretch.
  \param min  The obstacle's lower width ratio.
  \param max  Its upper width ratio.
  \return     Whether the stretch is fully blocked.
*/
// 0x827F8BB8
#line 50
bool WidthTuple::IsFullyObstructedByObstacle(float min, float max) const
{
    XCORE_ASSERT(max >= min);

    if (min <= mMin && max >= mMax)
    {
        return true;
    }

    return false;
}

/**
  \brief Whether an obstacle lies strictly inside the stretch (it splits it in two).
  \param min  The obstacle's lower width ratio.
  \param max  Its upper width ratio.
  \return     Whether the stretch is split.
*/
// 0x827F8C58
#line 63
bool WidthTuple::IsSplitByObstacle(float min, float max) const
{
    XCORE_ASSERT(max >= min);

    if (min > mMin && max < mMax)
    {
        return true;
    }

    return false;
}

/**
  \brief Removes the part of the stretch an obstacle covering one of its ends overlaps.
  \param min  The obstacle's lower width ratio.
  \param max  Its upper width ratio.
*/
// 0x827F8CF8
#line 76
void WidthTuple::ClipWithObstacle(float min, float max)
{
    XCORE_ASSERT(max >= min);

    // The obstacle covers the lower end: the stretch starts after it.
    if (min <= mMin && max >= mMin)
    {
        mMin = max;
    }

    // The obstacle covers the upper end: the stretch ends before it.
    if (min <= mMax && max >= mMax)
    {
        mMax = min;
    }

#line 90
    XCORE_ASSERT(mMax >= mMin);
}

/**
  \brief Splits the stretch around an obstacle inside it: this keeps the part below the obstacle.
  \param min  The obstacle's lower width ratio.
  \param max  Its upper width ratio.
  \return     The part above the obstacle.
*/
// 0x827F8DE8
#line 94
WidthTuple WidthTuple::SplitWithObstacle(float min, float max)
{
    XCORE_ASSERT(max >= min);
    XCORE_ASSERT((min > mMin) && (max < mMax));

    WidthTuple upperTuple(max, mMax);
    mMax = min;
    return upperTuple;
}

/**
  \param widthTuple  Another stretch.
  \return            Whether this stretch starts before it.
*/
// 0x827F8EA8
#line 107
bool WidthTuple::OccursBefore(const WidthTuple &widthTuple) const
{
    if (mMin < widthTuple.mMin)
    {
        return true;
    }

    return false;
}

/**
  \brief The distance from a width ratio to the stretch.
  \param inVal  The width ratio.
  \return       0 inside the stretch, else the distance to its nearer end.
*/
// 0x827F8ED0
#line 118
float WidthTuple::CalcMinAbsDistance(float inVal) const
{
    if (inVal < mMin)
    {
        return mMin - inVal;
    }

    if (inVal > mMax)
    {
        return inVal - mMax;
    }

    return 0.0f;
}

// 0x82806758
NavigableWidthRatios::NavigableWidthRatios()
: mNumActiveTuples(0)
#line 140
{
}

// 0x827F8F18
#line 144
NavigableWidthRatios::~NavigableWidthRatios()
{
}

/**
  \brief Starts with the whole path width [-1, 1] free.
*/
// 0x827F8F20
#line 149
void NavigableWidthRatios::InitWithNoObstacles()
{
    mWidthTuples[0] = WidthTuple(-1.0f, 1.0f);
    mNumActiveTuples = 1;
}

/**
  \brief Appends a free stretch (warns and drops it when MAX_WIDTH_TUPLES are in use).
  \param widthTuple  The stretch.
*/
// 0x827F8F50
#line 156
void NavigableWidthRatios::AddWidthTuple(const WidthTuple &widthTuple)
{
    const unsigned int numActiveTuples = mNumActiveTuples;
#line 158
    AIPATH_WARNING((numActiveTuples < MAX_WIDTH_TUPLES), "Maximum NavigableWidth tuple limit reached\n");

    if (mNumActiveTuples < MAX_WIDTH_TUPLES)
    {
        mWidthTuples[mNumActiveTuples] = widthTuple;
        ++mNumActiveTuples;
    }
}

/**
  \brief Applies an obstacle to the free stretches: those it covers are removed, those it overlaps at one end are
         clipped, and the one it lies inside is split in two (at most one per obstacle); the order is kept.
  \param min  The obstacle's lower width ratio.
  \param max  Its upper width ratio.
*/
// 0x828067C8
#line 168
void NavigableWidthRatios::AddObstacle(float min, float max)
{
    bool isObstructed[MAX_WIDTH_TUPLES];
    for (unsigned int i = 0; i < MAX_WIDTH_TUPLES; ++i)
    {
        isObstructed[i] = false;
    }

    unsigned int newTupleCount = 0;
    WidthTuple newTuple;

    for (unsigned int i = 0; i < mNumActiveTuples; ++i)
    {
        if (mWidthTuples[i].IsFullyObstructedByObstacle(min, max))
        {
            isObstructed[i] = true;
        }
        else if (mWidthTuples[i].IsSplitByObstacle(min, max))
        {
            // An obstacle can only lie inside one stretch.
#line 189
            XCORE_ASSERT(newTupleCount == 0);
            newTuple = mWidthTuples[i].SplitWithObstacle(min, max);
            newTupleCount = 1;
        }
        else
        {
            mWidthTuples[i].ClipWithObstacle(min, max);
        }
    }

    // Rebuild the list without the removed stretches, the split-off part in order.
    NavigableWidthRatios updatedNavigableWidthRatios;

    for (unsigned int i = 0; i < mNumActiveTuples; ++i)
    {
        if (!isObstructed[i])
        {
            if (newTupleCount != 0 && newTuple.OccursBefore(mWidthTuples[i]))
            {
                updatedNavigableWidthRatios.AddWidthTuple(newTuple);
                newTupleCount = 0;
            }

            updatedNavigableWidthRatios.AddWidthTuple(mWidthTuples[i]);
        }
    }

    if (newTupleCount != 0)
    {
        updatedNavigableWidthRatios.AddWidthTuple(newTuple);
    }

    *this = updatedNavigableWidthRatios;
}

} // namespace AI
} // namespace Sk8

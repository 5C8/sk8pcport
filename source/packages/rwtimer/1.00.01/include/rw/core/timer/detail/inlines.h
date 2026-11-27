// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The inline members of rw::core::timer::Stopwatch: starting and resetting, and reading the
/// stopwatch and CPU cycle counters (QueryPerformanceCounter; CPU cycles are its ticks times
/// mTimeBaseCoefficient).

#ifndef RW_CORE_TIMER_DETAIL_INLINES_H
#define RW_CORE_TIMER_DETAIL_INLINES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/timer/stopwatch.h"

#include <xtl.h>

namespace rw {
namespace core {
namespace timer {

/// CPU cycles per QueryPerformanceCounter tick (64; defined in stopwatch.cpp).
extern int mTimeBaseCoefficient;

/// Starts timing from now, in the stopwatch's cycles (CPU cycles for UnitsCPUCycles).
// 0x8288A298
inline void Stopwatch::Start()
{
    if (mUnits == UnitsCPUCycles)
    {
        mStartTime = GetCPUCycle();
    }
    else
    {
        mStartTime = GetStopwatchCycle();
    }
}

/// Stops the stopwatch and clears the elapsed time.
// 0x82AC80B0
inline void Stopwatch::Reset()
{
    mStartTime = 0;
    mTotalElapsedTime = 0;
}

/// Clears the elapsed time and starts timing from now.
// 0x8288A310
inline void Stopwatch::Restart()
{
    mTotalElapsedTime = 0;
    Start();
}

/// The CPU cycle counter: the performance counter in CPU cycles.
// 0x82880900
inline unsigned __int64 Stopwatch::GetCPUCycle()
{
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    return mTimeBaseCoefficient * counter.QuadPart;
}

/// The stopwatch cycle counter: the performance counter.
// 0x82880948
inline unsigned __int64 Stopwatch::GetStopwatchCycle()
{
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    return counter.QuadPart;
}

} // namespace timer
} // namespace core
} // namespace rw

#endif // RW_CORE_TIMER_DETAIL_INLINES_H

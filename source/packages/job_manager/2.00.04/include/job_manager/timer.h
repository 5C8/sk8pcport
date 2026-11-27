// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The job manager's clock: GetTicks reads the performance counter.

#ifndef JOB_MANAGER_TIMER_H
#define JOB_MANAGER_TIMER_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>    // QueryPerformanceCounter, LARGE_INTEGER

namespace EA {
namespace Jobs {

/**
  \brief Reads the current time.
  \return The performance counter (QueryPerformanceCounter), in its ticks.
*/
// 0x82A8A230
inline unsigned __int64 GetTicks()
{
    LARGE_INTEGER ticks;

    QueryPerformanceCounter(&ticks);
    return ticks.QuadPart;
}

/**
  \brief Converts a tick count of GetTicks to seconds.
  \param ticks  Ticks of the performance counter (a difference of two GetTicks values).
  \return       The time in seconds.
*/
// 0x8311E878
inline float TicksToSeconds(unsigned __int64 ticks)
{
    // The Xenon time base (the performance counter) runs at 49.875 MHz.
    // Not const: the binary converts it at run time (__u64tod), a constant would be folded.
    unsigned __int64 ticksPerSecond = 49875000;
    static double oneOverFreq = 0.0;

    if (oneOverFreq == 0.0)
        oneOverFreq = 1.0 / ticksPerSecond;
    return (float)(ticks * oneOverFreq);
}

} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_TIMER_H

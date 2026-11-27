// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Profile::Counter for PC: the channel names and the per-thread setup (the PC twin of
/// Xenon/Counter.cpp; there are no performance-monitor counters to program).

#include "counter.h"

#include "scaffold/profiling/impl/profileimpl.h"

#include <xtl.h>

namespace Profile {

unsigned int Counter::msFrequency;

/**
  \brief The display name of a profiling channel.
  \param ch  The channel.
  \return    Its name ("Unknown" for no channel).
*/
const char *GetChannelName(Channel ch)
{
    const char *name;
    switch (ch)
    {
        case Channel_Ticks:
            name = "Ticks";
            break;
        case Channel_Instructions:
            name = "Instructions";
            break;
        case Channel_L2Misses:
            name = "L2 Misses";
            break;
        case Channel_User:
            name = "Load-Hit-Stores";
            break;
        case Channel_Allocations:
            name = "Allocations";
            break;
        case Channel_BytesAllocated:
            name = "Bytes Allocated";
            break;
        default:
            name = "Unknown";
            break;
    }
    return name;
}

/**
  \brief Sets up the calling thread's sampling: reads the time base frequency once (the
         performance counter's, 10 MHz on current Windows; kept in 32 bits like on the console);
         the other channels need no setup on PC.
*/
void Counter::InitThread()
{
    if (Counter::msFrequency == 0)
    {
        LARGE_INTEGER frequency;
        QueryPerformanceFrequency(&frequency);
        Counter::msFrequency = frequency.QuadPart > 0xFFFFFFFFll ? 0xFFFFFFFFu : (unsigned int)frequency.QuadPart;
    }
}

} // namespace Profile

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Profile::Counter for PC: the PC twin of Xenon/counter.h.  The channels are the console's; the
/// time base is the host's performance counter, the hardware performance-monitor channels
/// (instructions, L2 misses, the user counter) have no portable source and read 0, the
/// allocation channels are the thread's counts as on the console.

#ifndef SCAFFOLD_PROFILING_IMPL_PC_COUNTER_H
#define SCAFFOLD_PROFILING_IMPL_PC_COUNTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>

// The calling thread's allocation count and allocated bytes (defined in xcore's xallocator.cpp,
// also declared in xcore/impl/xallocator.h).
unsigned int &GetThreadAllocsRef();

unsigned int &GetThreadBytesAllocatedRef();

namespace Profile {

/// The quantities a profile sample records (the slots of Counter and Info).
enum Channel
{
    Channel_Ticks = 0,
    Channel_Instructions = 1,
    Channel_L2Misses = 2,
    Channel_User = 3,
    Channel_Allocations = 4,
    Channel_BytesAllocated = 5,
    Channel_Count = 6,
};

/// One sample of every channel, taken when it is made.
class Counter
{
    unsigned int mChannels[6];
    static unsigned int msFrequency;

public:
    /**
      \brief Samples the channels.
      \param core   Unused on PC (GetCore).
      \param index  Unused on PC (GetCounterIndex).
    */
    Counter(int /*core*/, int /*index*/)
    {
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        mChannels[Channel_Ticks] = (unsigned int)now.QuadPart;
        mChannels[Channel_Instructions] = 0;
        mChannels[Channel_User] = 0;
        mChannels[Channel_L2Misses] = 0;
        mChannels[Channel_Allocations] = GetThreadAllocsRef();
        mChannels[Channel_BytesAllocated] = GetThreadBytesAllocatedRef();
    }

    unsigned int GetChannel(Channel channel) const { return mChannels[channel]; }

    unsigned int GetChannelCount() const;

    static void InitThread();

    static unsigned int GetFrequency() { return msFrequency; }

    /// No per-core counter registers on PC.
    static unsigned int GetCore() { return 0; }

    /// No per-thread counter registers on PC.
    static unsigned int GetCounterIndex() { return 0; }
};

} // namespace Profile

namespace Profile {

const char *GetChannelName(Channel ch);

} // namespace Profile

#endif // SCAFFOLD_PROFILING_IMPL_PC_COUNTER_H

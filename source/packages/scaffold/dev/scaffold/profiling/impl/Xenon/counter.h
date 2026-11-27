// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Profile::Counter for Xenon: a sample of the profiling channels (time base, the hardware thread's
/// performance counters, the thread's allocation counts) and the channels themselves.

#ifndef SCAFFOLD_PROFILING_IMPL_XENON_COUNTER_H
#define SCAFFOLD_PROFILING_IMPL_XENON_COUNTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>

// The calling thread's allocation count and allocated bytes (defined in xcore's xallocator.cpp,
// also declared in xcore/impl/xallocator.h). Declared here rather than by including that header:
// it would bring the allocator headers' constant data into every file that includes this one.
unsigned int &GetThreadAllocsRef();

unsigned int &GetThreadBytesAllocatedRef();

/**
  \brief Reads a performance counter register directly (PMCGetCounter without its range check).
  \param regOffset  Byte offset of the 64-bit counter register (counter number * 8).
  \return           The counter's value (the register's high word).
*/
// 0x827F1388
inline unsigned int PMCGetCounter2(unsigned long regOffset)
{
    return (unsigned int)(*(volatile unsigned __int64 *)(0x8FFF1200 + regOffset) >> 32);
}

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

/// One sample of every channel, taken when it is made: the time base, the instruction and user
/// performance counters of the calling hardware thread, the L2 miss counter of its core, and the
/// thread's allocation count and allocated bytes. InitThread sets up the performance counters.
class Counter
{
    unsigned int mChannels[6];
    static unsigned int msFrequency;

public:
    /**
      \brief Samples the channels.
      \param core   Byte offset of the core's counter register pair (GetCore).
      \param index  Byte offset of the hardware thread's counter register pair (GetCounterIndex).
    */
    // 0x827F13A8
    Counter(int core, int index)
    {
        mChannels[Channel_Ticks] = (unsigned int)__mftb();
        mChannels[Channel_Instructions] = PMCGetCounter2(index) * 2;
        // The second register of each pair.
        mChannels[Channel_User] = PMCGetCounter2(index + 8);
        mChannels[Channel_L2Misses] = PMCGetCounter2(core + 8);
        mChannels[Channel_Allocations] = GetThreadAllocsRef();
        mChannels[Channel_BytesAllocated] = GetThreadBytesAllocatedRef();
    }

    unsigned int GetChannel(Channel channel) const { return mChannels[channel]; }  // 0x82BE9810

    unsigned int GetChannelCount() const;

    static void InitThread();

    static unsigned int GetFrequency() { return msFrequency; }  // 0x82A8A8D0

    /// The calling hardware thread's core as a counter register byte offset: core * 8.
    // 0x827F1620
    static unsigned int GetCore()
    {
        return (GetCurrentProcessorNumber() / 2) * 8;
    }

    /// The byte offset of the calling hardware thread's counter register pair: threads 0/1 (core 0)
    /// use counters 12/14, threads 2/3 counters 8/10, threads 4/5 counters 4/6.
    // 0x827F1650
    static unsigned int GetCounterIndex()
    {
        const unsigned int processor = GetCurrentProcessorNumber();
        return ((3 - (processor >> 1)) * 2 + (processor & 1)) * 16;
    }
};

} // namespace Profile

namespace {

int GetUserCounter(int hwThread);

}

namespace Profile {

const char *GetChannelName(Channel ch);

} // namespace Profile

#endif // SCAFFOLD_PROFILING_IMPL_XENON_COUNTER_H

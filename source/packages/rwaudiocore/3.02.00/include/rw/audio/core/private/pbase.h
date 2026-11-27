// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rwaudiocore private base: the constants PI and CPU_CLOCK_MULTIPLIER, AlignDown, and the CPU cycle
/// counting helpers (GetCpuCycle, CpuCycleCounter, CpuCycleAverager), as in the 2.11.00 reference's
/// private/pbase.h. The library emitted these inline members first, in this order (0x83127630..).

#ifndef RW_AUDIO_CORE_PRIVATE_PBASE_H
#define RW_AUDIO_CORE_PRIVATE_PBASE_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

const float PI = 3.14159274f;
const float CPU_CLOCK_MULTIPLIER = 64.0f;

namespace rw {
namespace audio {
namespace core {

/**
  \brief Rounds a value up to a multiple of an alignment.
  \param value      The value (an integer or a pointer).
  \param alignment  The alignment (a power of 2).
  \return           The smallest multiple of alignment not below value.
*/
// 0x83163738: AlignUp<unsigned int>
// 0x831638F0: AlignUp<int>
// 0x83164598: AlignUp<EALayer3Core *>
template <class TValue>
inline TValue AlignUp(TValue value, unsigned int alignment)
{
    uintptr_t mask = (uintptr_t)alignment - 1;
    return (TValue)(((uintptr_t)value + mask) & ~mask);
}

/**
  \brief Rounds a value down to a multiple of an alignment.
  \param value      The value.
  \param alignment  The alignment (not 0).
  \return           The largest multiple of alignment not above value; 0 when alignment is above value.
*/
// 0x83127630
inline uintptr_t AlignDown(uintptr_t value, uintptr_t alignment)
{
    if (alignment > value)
        return 0;
    value -= alignment - 1;
    return ((value + (alignment - 1)) / alignment) * alignment;
}

/// Reads the CPU time base (mftb r3). Out of line in the binary (0x83127650): the inline cycle counters below call
/// it. The 2.11.00 reference has it inline here.
unsigned int GetCpuCycle();

/// Counts the CPU cycles between Start and Stop.
class CpuCycleCounter
{
    unsigned int mCpuCycles;
    unsigned int mCpuCycleStart;
    bool mStarted;

public:
    // 0x83127658
    void Reset()
    {
        mCpuCycles = 0;
    }

    // 0x83127668
    void Start()
    {
        mCpuCycleStart = GetCpuCycle();
    }

    // 0x83127698
    void Stop()
    {
        mCpuCycles += GetCpuCycle() - mCpuCycleStart;
    }

    // 0x831276D8
    unsigned int GetCycles()
    {
        return mCpuCycles;
    }
};

/// Smoothed CPU cycle measurement: mAverage is the mean of the newest sample and the two before it (mHistory, written
/// alternately through mSlotSwitcher). Values are kept divided by CPU_CLOCK_MULTIPLIER; GetAverage scales back.
class CpuCycleAverager
{
    float mAverage;
    float mHistory[2];
    int mSlotSwitcher;

public:
    // 0x831276E0
    CpuCycleAverager()
    {
        mSlotSwitcher = 0;
    }

    /**
      \brief Replaces the average and its history with one value.
      \param cycles  CPU cycles.
    */
    // 0x831276F0
    void OverRide(float cycles)
    {
        cycles *= 1.0f / CPU_CLOCK_MULTIPLIER;
        mAverage = cycles;
        mHistory[0] = cycles;
        mHistory[1] = cycles;
    }

    /**
      \brief Adds a sample: the average becomes the mean of it and the two previous samples, and it replaces the
             older of those.
      \param newCycles  The new sample (already divided by CPU_CLOCK_MULTIPLIER).
    */
    // 0x83127710
    void Average(float newCycles)
    {
        mAverage = (mHistory[0] + mHistory[1] + newCycles) * (1.0f / 3.0f);
        mHistory[mSlotSwitcher] = newCycles;
        mSlotSwitcher = !mSlotSwitcher;
    }

    // 0x83127758
    float GetAverage()
    {
        return mAverage * CPU_CLOCK_MULTIPLIER;
    }
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_PBASE_H

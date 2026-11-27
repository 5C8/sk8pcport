// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Profiler: the mixer's CPU load measured over each second of system time.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name is a reconstruction (the 2.11.00 reference has profiler.h; the functions sit where profiler.cpp
/// falls in the library's alphabetical unity order, between pluginregistry*.cpp and r*.cpp); the names of locals
/// are reconstructions.

#include <new>

#include "rw/audio/core/system.h"
#if !defined(EA_PLATFORM_XENON) && (defined(EA_PROCESSOR_X86) || defined(EA_PROCESSOR_X86_64))
#include <intrin.h>
#endif

namespace rw {
namespace audio {
namespace core {

/// Memory of the one Profiler (CreateInstance constructs it here).
unsigned __int64 gProfilerMem[sizeof(Profiler) / sizeof(unsigned __int64)];

#if !defined(EA_PLATFORM_XENON)
/// The cycle counter the profiler and the mixer time with (pbase.h). The console's definition is not in the
/// reconstruction; on PC it is the time-stamp counter (x86) or the virtual counter (ARM), low 32 bits.
unsigned int GetCpuCycle()
{
#if defined(EA_PROCESSOR_X86) || defined(EA_PROCESSOR_X86_64)
    return static_cast<unsigned int>(__rdtsc());
#elif defined(__aarch64__)
    unsigned long long v;
    __asm__ volatile("mrs %0, cntvct_el0" : "=r"(v));
    return static_cast<unsigned int>(v);
#else
    return 0;
#endif
}
#endif

// 0x831468D0
Profiler::~Profiler()
{
}

/// Destroys the profiler (its memory is gProfilerMem, which is not freed).
// 0x831468E0
void Profiler::Release()
{
    this->~Profiler();
}

/// Marks the start of a measured block (a mixer frame).
// 0x831468F8
void Profiler::Start()
{
    mStartCycle = GetCpuCycle();
}

/**
  \brief Marks the end of a measured block: adds its cycles to the second's total and, once a second of system
         time has passed, turns the total into the CPU load of that second.
*/
// 0x83146928
void Profiler::End()
{
    const unsigned int cycle = GetCpuCycle();
    const double systemTime = mpSystem->GetTime();

    // The 32-bit time base wrapped since the last block.
    if (cycle < mLastCycle)
        mWrapCount++;

    // Cycles are counted in units of 2^WRAP_BITS, so that a second's worth fits in 32 bits with the wrap count.
    const unsigned int blockCycles = (cycle - mStartCycle) >> WRAP_BITS;
    mLastCycle = cycle;
    mCyclesPerSecond += blockCycles;
    if (blockCycles > mPeakCycles)
        mPeakCycles = blockCycles;

    // The system time went back (a restarted system): measure from now on.
    if (mNextTick - systemTime > 10.0)
        mNextTick = systemTime;

    if (systemTime >= mNextTick)
    {
        const unsigned int secondEnd = (mWrapCount << (INT_BITS - WRAP_BITS)) + (cycle >> WRAP_BITS);
        const float cpu = static_cast<float>(mCyclesPerSecond) /
                          ((static_cast<float>(secondEnd) - static_cast<float>(mStartCycleSecond)) * 0.01f);

        // The first second has no valid start; a negative load comes from a bad wrap count.
        if (cpu >= 0.0f && mFirstVal)
            mCurrentCpu = cpu;

        mStartCycleSecond = cycle >> WRAP_BITS;
        mFirstVal = 1;
        mNextTick += 1.0;
        mCyclesPerSecond = 0;
        mWrapCount = 0;
    }
}

/**
  \brief The CPU load measured over the last full second.
  \return  Percent of the CPU.
*/
// 0x83146A70
float Profiler::GetCpuLastSecond()
{
    return mCurrentCpu;
}

/**
  \brief Constructs the profiler in gProfilerMem with everything cleared.
  \param pSystem  The system whose time paces the measurement.
  \return         The profiler.
*/
// 0x8316D9C0
Profiler *Profiler::CreateInstance(System *pSystem)
{
    Profiler *pProfiler = new (gProfilerMem) Profiler;

    pProfiler->mpSystem = pSystem;
    pProfiler->mNextTick = 0.0;
    pProfiler->mCurrentCpu = 0.0f;
    pProfiler->mCyclesPerSecond = 0;
    pProfiler->mStartCycleSecond = 0;
    pProfiler->mStartCycle = 0;
    pProfiler->mLastCycle = 0;
    pProfiler->mPeakCycles = 0;
    pProfiler->mFirstVal = 0;
    pProfiler->mWrapCount = 0;
    return pProfiler;
}

} // namespace core
} // namespace audio
} // namespace rw

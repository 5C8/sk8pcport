// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Profiler, the mixer CPU load meter.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from rwaudiocore 2.11.00's header of the same name (Burnout Headers), the type itself is the Skate 1 PDB's (moved here from plugins/packetplayer.h).

#ifndef RW_AUDIO_CORE_PROFILER_H
#define RW_AUDIO_CORE_PROFILER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

class System;

/// Measures the mixer's CPU load over each second.
class Profiler
{
    // In-class as the 2.11.00 reference's profiler.h (.rdata 0x82002C8C = 6, 0x82002C90 = 32): Profiler::End
    // uses them as immediates.
    static const int WRAP_BITS = 6;
    static const int INT_BITS = (sizeof(int) * 8);
    double mNextTick;
    float mCurrentCpu;
    unsigned int mCyclesPerSecond;
    unsigned int mStartCycleSecond;
    unsigned int mStartCycle;
    unsigned int mLastCycle;
    unsigned int mPeakCycles;
    int mFirstVal;
    int mWrapCount;
    System *mpSystem;

public:
    float GetCpuLastSecond();

    void Start();

    void End();

private:
    friend class System;

    static Profiler *CreateInstance(System *pSystem);

    virtual void Release();

    virtual ~Profiler();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PROFILER_H

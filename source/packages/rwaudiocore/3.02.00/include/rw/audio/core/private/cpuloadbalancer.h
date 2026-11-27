// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::CpuLoadBalancer, which keeps the audio core under its CPU load limit by expelling voices.

#ifndef RW_AUDIO_CORE_PRIVATE_CPULOADBALANCER_H
#define RW_AUDIO_CORE_PRIVATE_CPULOADBALANCER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

class System;
class Voice;

/// Keeps the audio core under its CPU load limit (System::SetCpuLoadLimit): counts the mixer's own overhead
/// cycles between ResumeOverheadCounting and PauseOverheadCounting and, in Balance, when the limit is below 100%,
/// expels the lowest-priority voices until the cycles required (the averaged overhead plus each active voice's
/// averaged cost) fit the budget.
class CpuLoadBalancer
{
    System *mpSystem;
    CpuCycleCounter mOverheadCounter;
    CpuCycleAverager mOverheadAverager;

public:
    void Init(System *pSystem);

    void Reset();

    void Balance();

    // 0x831283A8
    void ResumeOverheadCounting()
    {
        mOverheadCounter.Start();
    }

    // 0x831283D8
    void PauseOverheadCounting()
    {
        mOverheadCounter.Stop();
    }

private:
    // 0x83128418
    System *GetSystem()
    {
        return mpSystem;
    }

    void CullVoices(float numCycles);

    float GetCyclesRequired();

    Voice *FindLowestPriorityVoice();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_CPULOADBALANCER_H

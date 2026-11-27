// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::CpuLoadBalancer: measures the mixer's CPU load and expels voices when it exceeds the limit.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so its contents and their order come from the code addresses and the names of locals are reconstructions.

#include "rw/audio/core/private/cpuloadbalancer.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"

#include <float.h>

namespace rw {
namespace audio {
namespace core {

/// Clock of the Xenon CPU in cycles per second, the cycle budget's base.
static const float XENON_CPU_FREQUENCY = 3200000000.0f;

/// Voices of this priority or above are never expelled to save CPU.
static const float UNCULLABLE_PRIORITY = 100.0f;

/**
  \brief Binds the balancer to its system, clears the measurements and sets the system's CPU frequency.
  \param pSystem  The audio core system.
*/
// 0x8316B820
void CpuLoadBalancer::Init(System *pSystem)
{
    mpSystem = pSystem;
    Reset();
    mpSystem->SetCpuFrequency(XENON_CPU_FREQUENCY);
}

/**
  \brief Clears the overhead cycle count and its average.
*/
// 0x83140EB8
void CpuLoadBalancer::Reset()
{
    mOverheadCounter.Reset();
    mOverheadAverager.OverRide(0.0f);
}

/**
  \brief Called once per mixer frame: adds the overhead counted this frame to its average and, when the system's
         CPU load limit is below 100%, expels voices until the cycles required fit the budget. The balancing itself
         is counted as overhead too (the counter runs again from the restart to the end).
*/
// 0x83192540
void CpuLoadBalancer::Balance()
{
    PauseOverheadCounting();
    // The time base counts in units of CPU_CLOCK_MULTIPLIER cycles, the scale CpuCycleAverager keeps.
    mOverheadAverager.Average(static_cast<float>(mOverheadCounter.GetCycles()));
    mOverheadCounter.Reset();
    ResumeOverheadCounting();

    System *pSystem = GetSystem();
    float cpuLoadLimit = pSystem->mCpuLoadLimit;
    if (cpuLoadLimit < 100.0f)
    {
        // Cycles of one mixer frame (MIXER_FRAME_SIZE samples), times the limit in percent.
        float excessCycles = GetCyclesRequired() -
                             pSystem->GetCpuFrequency() /
                                 (pSystem->GetSampleRate() * (100.0f / MIXER_FRAME_SIZE)) * cpuLoadLimit;
        if (excessCycles > 0.0f)
            CullVoices(excessCycles);
    }

    PauseOverheadCounting();
}

/**
  \brief Adds up the CPU cycles one mixer frame needs: the averaged overhead plus every active voice's average.
  \return The cycles required.
*/
// 0x83140ED8
float CpuLoadBalancer::GetCyclesRequired()
{
    System *pSystem = mpSystem;
    float cyclesRequired = mOverheadAverager.GetAverage();
    int numActiveVoices = pSystem->GetNumActiveVoices();
    for (int i = 0; i < numActiveVoices; i++)
        cyclesRequired += pSystem->GetVoiceListNodes()[i].pVoice->mCpuCycleAverager.GetAverage();
    return cyclesRequired;
}

/**
  \brief Finds the active voice to expel first: the lowest priority, and of equal priorities the oldest creation
         time stamp. A voice created by the latest command batch counts as the oldest (it has not been heard yet).
  \return The voice, or NULL when there is none below UNCULLABLE_PRIORITY.
*/
// 0x83140F90
Voice *CpuLoadBalancer::FindLowestPriorityVoice()
{
    System *pSystem = mpSystem;
    unsigned int lowestTimeStamp = 0xFFFFFFFF;
    Voice *pLowestPriorityVoice = NULL;
    float lowestPriority = FLT_MAX;
    int numActiveVoices = pSystem->GetNumActiveVoices();
    unsigned int latestTimeStamp = pSystem->GetCommandTimeStamp() - 1;

    for (int voiceIndex = 0; voiceIndex < numActiveVoices; voiceIndex++)
    {
        Voice *pVoice = pSystem->GetVoiceListNodes()[voiceIndex].pVoice;
        if (pVoice->mState != Voice::STATE_EXPELLED)
        {
            unsigned int timeStamp = pVoice->mCreationTimeStamp;
            if (timeStamp == latestTimeStamp)
                timeStamp = 0;

            float priority = pVoice->mPriority;
            if (priority < lowestPriority)
            {
                lowestPriority = priority;
                pLowestPriorityVoice = pVoice;
                lowestTimeStamp = timeStamp;
            }
            else if (priority == lowestPriority && timeStamp < lowestTimeStamp)
            {
                lowestTimeStamp = timeStamp;
                pLowestPriorityVoice = pVoice;
            }
        }
    }

    if (lowestPriority >= UNCULLABLE_PRIORITY)
        return NULL;
    return pLowestPriorityVoice;
}

/**
  \brief Expels voices, lowest priority first, until their averaged cycles cover the excess.
  \param numCycles  CPU cycles to free.
*/
// 0x8318A1D8
void CpuLoadBalancer::CullVoices(float numCycles)
{
    while (numCycles > 0.0f)
    {
        Voice *pVoice = FindLowestPriorityVoice();
        if (pVoice == NULL)
            break;
        numCycles -= pVoice->mCpuCycleAverager.GetAverage();
        pVoice->ExpelImmediate();
    }
}

} // namespace core
} // namespace audio
} // namespace rw

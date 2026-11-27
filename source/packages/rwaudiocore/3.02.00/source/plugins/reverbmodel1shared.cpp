// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ReverbModel1: the comb filter layout shared by the configuration code (comb distances from the
/// space size, comb delays from the distances, comb feedback gains).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// following EAAudioCore's reverbmodel1shared.cpp (reverbmodel1shared.cpp:22-57 in the Skate 2 PDB); its constants are
/// defined in reverbmodel1.cpp here (see there). CalculateG2Values (reverbmodel1process.cpp:505 in 4.04.00) is here:
/// the binary emits it between CalculateCombDelays and GetPlugInDescToolSide, which the bulk unit's ALPHA order
/// only allows for this file (UNPROVEN).

#include "rw/audio/core/plugins/reverbmodel1.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Spreads the comb lengths, as distances, from the space size: the shortest is the space size / 1.25, the
  longest 1.5 times that (at most 100 m, the end of the G1 tables), the others evenly between.
  \param spaceSize      The space size in meters; clamped to 2..83.3 (and lowered so the longest distance is 100 m).
  \param combDistances  Receives the NUMBER_OF_COMBS distances in meters.
  \return               1.
*/
// 0x83161008
int ReverbModel1::CalculateCombDistances(float *spaceSize, float *combDistances)
{
    // 83.3 results in a longest distance of 100.
    if (*spaceSize > 83.3f)
        *spaceSize = 83.3f;
    else if (*spaceSize < 2.0f)
        *spaceSize = 2.0f;

    float shortestDistance = *spaceSize / 1.25f;
    float longestDistance = shortestDistance * 1.5f;

    // Ensure the longest distance is not too long (the G1 tables stop there).
    if (longestDistance > 100.0f)
    {
        longestDistance = 100.0f;
        shortestDistance = 100 / 1.5f;
        *spaceSize = shortestDistance * 1.25f;
    }

    float distanceIncrement = (longestDistance - shortestDistance) / (NUMBER_OF_COMBS - 1);

    combDistances[0] = shortestDistance;
    combDistances[1] = combDistances[0] + distanceIncrement;
    combDistances[2] = combDistances[1] + distanceIncrement;
    combDistances[3] = combDistances[2] + distanceIncrement;
    combDistances[4] = combDistances[3] + distanceIncrement;
    combDistances[5] = longestDistance;

    return 1;
}

/**
  \brief Turns the comb distances into delays in samples: each delay is the first prime above the distance's travel
  time, past the previous comb's prime (so the delays are mutually prime). Above 48 kHz the primes for 48 kHz are
  scaled up to the sample rate.
  \param combDistances  The NUMBER_OF_COMBS distances in meters.
  \param combDelays     Receives the delays in samples.
  \param sampleRate     The mixer sample rate.
  \return               1.
*/
// 0x831610B8
int ReverbModel1::CalculateCombDelays(const float *combDistances, int *combDelays, float sampleRate)
{
    // The last comb delay stays 0 if the primes run out.
    combDelays[NUMBER_OF_COMBS - 1] = 0;

    int index = 0;

    for (int i = 0; i < NUMBER_OF_COMBS; i++)
    {
        float combDelaySeconds = combDistances[i] / SPEED_OF_SOUND;

        // The prime table only covers sample rates up to 48 kHz.
        float workingSampleRate;
        float rateToWorkingRateRatio;
        if (sampleRate > 48000.0f)
        {
            workingSampleRate = 48000.0f;
            rateToWorkingRateRatio = sampleRate / 48000.0f;
        }
        else
        {
            workingSampleRate = sampleRate;
            rateToWorkingRateRatio = 1.0f;
        }

        float combDelayTemp = combDelaySeconds * workingSampleRate;

        // Each delay is greater than the previous one, so the index is not reset.
        for (; index < NUM_PRIMES_TO_14000; index++)
        {
            if (mPrimesTo14000[index] > combDelayTemp)
            {
                combDelays[i] = static_cast<int>(mPrimesTo14000[index]);
                index++;    // so no two delays are the same
                break;
            }
        }

        // Scale the delay up to the actual sample rate.
        if (rateToWorkingRateRatio > 1.0f)
            combDelays[i] = static_cast<int>(rateToWorkingRateRatio * static_cast<float>(combDelays[i]));
    }

    return 1;
}

/**
  \brief Determines the comb feedback gains (G2) from the reverb time and the comb poles. The reverb time attribute
  is raised to at least 0.366 s (below that the gain would be negative).
  \param combG2Values  Receives the NUMBER_OF_COMBS gains.
  \return              1.
*/
// 0x831611B0
int ReverbModel1::CalculateG2Values(float *combG2Values)
{
    if (mAttribute[ATTRIBUTE_SETREVERBTIME].f32 < 0.366f)
        mAttribute[ATTRIBUTE_SETREVERBTIME].f32 = 0.366f;

    float g = 1.0f - 0.366f / mAttribute[ATTRIBUTE_SETREVERBTIME].f32;

    for (int i = 0; i < NUMBER_OF_COMBS; i++)
        combG2Values[i] = g * (1.0f - mCombG1Values[i]);

    return 1;
}

} // namespace core
} // namespace audio
} // namespace rw

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::GainVectorSine: the sine fade gain envelope (see gainvector.h).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the names of the locals are reconstructions (Skate 2's version of this function is vectorized).

#include "gainvector.h"
#include "rw/audio/core/private/pbase.h"

#include <math.h>

namespace rw {
namespace audio {
namespace core {

/**
  \brief Fills the gains of one stretch of a fade from startGain to endGain over fadeSamplesTotal samples, along a quarter sine wave.
         Samples before the fade (currentFadeSample < 0) get startGain, samples after it endGain. A falling fade
         is computed from its end, so that it reaches endGain exactly.
  \param pFadeGainVector    Receives numSamples gains.
  \param numSamples         Samples to fill.
  \param startGain          Gain at the start of the fade.
  \param endGain            Gain at its end.
  \param currentFadeSample  Position of the first sample in the fade.
  \param fadeSamplesTotal   Length of the fade in samples.
  \return                   1.
*/
// 0x83145388
int GainVectorSine(float *pFadeGainVector, int numSamples, float startGain, float endGain, int currentFadeSample, int fadeSamplesTotal)
{
    float *pFadeGainVectorLocal = pFadeGainVector;
    int lastSample = currentFadeSample + numSamples - 1;
    float gainChange = endGain - startGain;
    int lastFadeSample = lastSample > fadeSamplesTotal - 1 ? fadeSamplesTotal - 1 : lastSample;

    // Before the fade.
    for (; currentFadeSample < 0; currentFadeSample++)
        *pFadeGainVectorLocal++ = startGain;

    float floatFadeSamples = static_cast<float>(fadeSamplesTotal);
    // A quarter period over the fade.
    float phaseStep = PI / (floatFadeSamples * 2.0f);

    if (gainChange >= 0.0f)
    {
        for (; currentFadeSample <= lastFadeSample; currentFadeSample++)
            *pFadeGainVectorLocal++ = static_cast<float>(sin(static_cast<float>(currentFadeSample + 1) * phaseStep)) * gainChange + startGain;
    }
    else
    {
        for (; currentFadeSample <= lastFadeSample; currentFadeSample++)
            *pFadeGainVectorLocal++ = endGain - static_cast<float>(sin((floatFadeSamples - static_cast<float>(currentFadeSample + 1)) * phaseStep)) * gainChange;
    }

    // After the fade.
    for (; currentFadeSample <= lastSample; currentFadeSample++)
        *pFadeGainVectorLocal++ = endGain;

    return 1;
}

} // namespace core
} // namespace audio
} // namespace rw

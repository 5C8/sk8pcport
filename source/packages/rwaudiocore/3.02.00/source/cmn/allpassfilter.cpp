// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::AllPassFilter: the all-pass filter stage of the audio core's reverbs and its sample loop.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of Skate 2 / Skate It, and the names of the
/// locals are reconstructions.

#include <string.h>

#include "rw/audio/core/private/allpassfilter.h"
#include "ibase.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief The all-pass filter loop: w[n] = x[n] - g * w[n - D], y[n] = (g * w[n] + w[n - D]) * scale. The delayed
         and the new delay-line samples are flushed to zero when denormal (PreventDenormalFloat).
  \param numSamples    Samples to process.
  \param g             The filter gain (feedback and feed-forward coefficient).
  \param scaleFactor   Scale of the output.
  \param pInput        The input samples x[n].
  \param pDelayFull    The delayed samples w[n - D] (flushed in place).
  \param pDelayZero    Receives w[n], the samples written into the delay line.
  \param pOutput       Receives (or, with ADD, adds to it) the output samples.
  \param mode          Whether the output is overwritten or added to.
*/
// 0x8313D778
inline void AllPassFilterFunc(int numSamples, float g, float scaleFactor, float *pInput, float *pDelayFull, float *pDelayZero,
                              float *pOutput, IFilter::FilterOutputMode mode)
{
    if (mode == IFilter::OVERWRITE)
    {
        for (int i = 0; i < numSamples; i++)
        {
            PreventDenormalFloat(pDelayFull[i]);
            pDelayZero[i] = pInput[i] - g * pDelayFull[i];
            pOutput[i] = (PreventDenormalFloat(pDelayZero[i]) * g + pDelayFull[i]) * scaleFactor;
        }
    }
    else
    {
        for (int i = 0; i < numSamples; i++)
        {
            PreventDenormalFloat(pDelayFull[i]);
            pDelayZero[i] = pInput[i] - g * pDelayFull[i];
            pOutput[i] += (PreventDenormalFloat(pDelayZero[i]) * g + pDelayFull[i]) * scaleFactor;
        }
    }
}

/**
  \brief The filter's apply function: runs AllPassFilterFunc over the location, or writes silence while the delay
         length cross-fades (the all-pass stage has no cross-fade path).
  \param pObj        The AllPassFilter.
  \param numSamples  Samples to process.
  \param mode        Whether the output is overwritten or added to.
  The channel parameter is unused.
  \param pParams     The input, delay and output pointers.
*/
// 0x8313DB10
void AllPassFilter::AllPassFilterApplyFunc(IFilter *pObj, int numSamples, IFilter::FilterOutputMode mode, int /*channel*/,
                                           IFilter::LocationParams *pParams)
{
    AllPassFilter *pThis = static_cast<AllPassFilter *>(pObj);
    if (pParams->pDelayCross == 0)
    {
        AllPassFilterFunc(numSamples, pThis->mG, pThis->mScaleFactor, pParams->pInput, pParams->pDelayFull,
                          pParams->pDelayZero, pParams->pOutput, mode);
    }
    else
    {
        memset(pParams->pOutput, 0, numSamples * sizeof(float));
    }
}

/**
  \brief The filter's reset function: the all-pass stage keeps no state of its own.
*/
// 0x8313DB58
void AllPassFilter::AllPassFilterResetFunc(IFilter *)
{
}

/**
  \brief Builds a mono filter with a read length of one sample and zero gains (InitFuncs installs the functions).
*/
// 0x8316B478
AllPassFilter::AllPassFilter() : mG(0.0f), mScaleFactor(0.0f)
{
    SetChannels(1);
    SetReadLength(1);
}

/**
  \brief Sets the filter gain and the output scale.
  \param g            The filter gain.
  \param scaleFactor  Scale of the output.
*/
// 0x8313DB60
void AllPassFilter::SetGains(float g, float scaleFactor)
{
    mG = g;
    mScaleFactor = scaleFactor;
}

} // namespace core
} // namespace audio
} // namespace rw

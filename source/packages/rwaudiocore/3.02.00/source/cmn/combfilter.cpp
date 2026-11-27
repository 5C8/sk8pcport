// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::CombFilter: the comb filter stage of the audio core's reverbs and its sample loop.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj)
/// along EAAudioCore's combfilter.cpp (a later version of the same code), whose names, comments and definition order it
/// follows. This version has no unoptimized/vector split and no anti-denormal term.

#include <string.h>

#include "rw/audio/core/private/combfilter.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief The comb filter loop: w[n] = x[n] - a_1 * w[n - 1] - a_M * w[n - M], y[n] = (w[n - M] + b_MPlus1 *
         w[n - M - 1]) * scale.
  \param numSamples     Number of samples to process this call.
  \param a_1            Feedback coefficient of the previous sample.
  \param a_M            Feedback coefficient of the delayed sample.
  \param b_MPlus1       Feed-forward coefficient of the sample one before the delayed one.
  \param scaleFactor    Scale of the output.
  \param previousValue  w[n - 1] of the first sample (the last value of the previous call).
  \param pInput         Location to read input values.
  \param pDelayFull     Location to read full delay values with feedback (pDelayFull[i + 1] is w[n - M]).
  \param pDelayZero     Location to write new delay line values with feedback.
  \param pOutput        Location to write (or, with ADD, add to) the output values.
  \param mode           Whether the output is overwritten or added to.
  \return               The last value written to the delay line (previousValue when numSamples is 0).
*/
// 0x8313DCF8
inline float CombFilterFunc(int numSamples, float a_1, float a_M, float b_MPlus1, float scaleFactor, float previousValue,
                            float *pInput, float *pDelayFull, float *pDelayZero, float *pOutput, IFilter::FilterOutputMode mode)
{
    float prev = previousValue;
    if (mode == IFilter::OVERWRITE)
    {
        for (int i = 0; i < numSamples; i++)
        {
            // 1. w[n] = x[n] - (a_1 * w[n - 1]) - (a_M * w[n - M])
            pDelayZero[i] = pInput[i] - (a_1 * prev) - (a_M * pDelayFull[i + 1]);

            // 2. y[n] = w[n - M] + (b_MPlus1 * w[n - M - 1])
            pOutput[i] = (pDelayFull[i + 1] + (b_MPlus1 * pDelayFull[i])) * scaleFactor;

            prev = pDelayZero[i];
        }
    }
    else
    {
        for (int i = 0; i < numSamples; i++)
        {
            // 1. w[n] = x[n] - (a_1 * w[n - 1]) - (a_M * w[n - M])
            pDelayZero[i] = pInput[i] - (a_1 * prev) - (a_M * pDelayFull[i + 1]);

            // 2. y[n] = w[n - M] + (b_MPlus1 * w[n - M - 1])
            pOutput[i] += (pDelayFull[i + 1] + (b_MPlus1 * pDelayFull[i])) * scaleFactor;

            prev = pDelayZero[i];
        }
    }
    return prev;
}

/**
  \brief The filter's apply function: runs CombFilterFunc over the location and keeps its last delay-line value, or
         writes silence while the delay length cross-fades (the comb stage has no cross-fade path).
  \param pObj        Object pointer for this.
  \param numSamples  Number of samples to process.
  \param mode        Filter mode to use.
  \param pParams     Location parameters of the channel.
  The channel parameter is unused.
*/
// 0x8313E058
void CombFilter::CombFilterApplyFunc(IFilter *pObj, int numSamples, IFilter::FilterOutputMode mode, int /*channel*/,
                                     IFilter::LocationParams *pParams)
{
    CombFilter *pThis = static_cast<CombFilter *>(pObj);
    if (pParams->pDelayCross == 0)
    {
        pThis->mPrev = CombFilterFunc(numSamples, pThis->ma_1, pThis->ma_M, pThis->mb_MPlus1, pThis->mScaleFactor,
                                      pThis->mPrev, pParams->pInput, pParams->pDelayFull, pParams->pDelayZero,
                                      pParams->pOutput, mode);
    }
    else
    {
        memset(pParams->pOutput, 0, numSamples * sizeof(float));
    }
}

/**
  \brief The filter's reset function: clears the carried w[n - 1].
  \param obj  The CombFilter.
*/
// 0x8313E0F0
void CombFilter::CombFilterResetFunc(IFilter *obj)
{
    CombFilter *pThis = static_cast<CombFilter *>(obj);
    pThis->mPrev = 0;
}

/**
  \brief Builds a mono filter that reads two samples (w[n - M] and w[n - M - 1]) with zero coefficients.
*/
// 0x8316B7E0
CombFilter::CombFilter()
{
    SetChannels(1);
    SetReadLength(2);
    SetGains(0.0f, 0.0f, 0.0f, 0.0f);
    mPrev = 0.0f;
}

/**
  \brief Sets the filter coefficients and the output scale.
  \param a_1          Feedback coefficient of the previous sample.
  \param a_M          Feedback coefficient of the delayed sample.
  \param b_MPlus1     Feed-forward coefficient of the sample one before the delayed one.
  \param scaleFactor  Scale of the output.
*/
// 0x8313E100
void CombFilter::SetGains(float a_1, float a_M, float b_MPlus1, float scaleFactor)
{
    ma_1 = a_1;
    ma_M = a_M;
    mb_MPlus1 = b_MPlus1;
    mScaleFactor = scaleFactor;
}

} // namespace core
} // namespace audio
} // namespace rw

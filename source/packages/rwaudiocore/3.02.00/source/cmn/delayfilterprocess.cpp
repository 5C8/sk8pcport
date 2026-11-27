// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::DelayFilter processing: the feedback delay loops (plain and while the delay length cross-fades),
/// the filter's apply and reset functions and SetFeedback.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj)
/// along EAAudioCore's delayfilterprocess.cpp (a later version of the same code), whose names, comments and definition
/// order it follows (Skate 2 PDB lines 37 to 439). This version has no vector paths, no short-delay test and no
/// anti-denormal term, and sums the cross-fade terms in another order.

#include <math.h>

#include "rw/audio/core/private/delayfilter.h"

namespace rw {
namespace audio {
namespace core {

// Largest feedback magnitude that keeps the filter stable (pole < 1).
const float DelayFilter::MAX_FEEDBACK_MAGNITUDE = 0.99f;

/**
  \brief The feedback delay loop: w[n] = x[n] + feedback * w[n - M], y[n] = w[n - M].
  \param numSamples  Number of samples to process this call.
  \param feedback    Current feedback value.
  \param pInput      Location to read input values.
  \param pDelayFull  Location to read full delay values with feedback.
  \param pDelayZero  Location to write new delay line values with feedback.
  \param pOutput     Location to write the output values.
*/
// 0x831419A0
inline void DelayFilterFunc(int numSamples, float feedback, float *pInput, float *pDelayFull, float *pDelayZero, float *pOutput)
{
    for (int i = 0; i < numSamples; i++)
    {
        // 1. w[n] = x[n] + (-a_M) * w[n - M]
        pDelayZero[i] = pInput[i] + feedback * pDelayFull[i];

        // 2. y[n] = w[n - M]
        //  need to do this in same loop with 1, as the distance between pDelayFull
        //  and pDelayZero may be less than numSamples
        pOutput[i] = pDelayFull[i];
    }
}

/**
  \brief The feedback delay loop while the delay length cross-fades from the previous delay (pDelayCross, old
         feedback) to the new one (pDelayFull, current feedback).
  \param numSamples       Number of samples to process this call.
  \param curFeedback      Current feedback value.
  \param oldFeedback      Previous feedback value.
  \param pInput           Location to read input values.
  \param pDelayFull       Location to read full delay values with feedback.
  \param pDelayCross      Location to read previous full delay values with feedback.
  \param pCrossFadeCoeff  Location to read crossfade coefficients (weight of the previous delay).
  \param pDelayZero       Location to write new delay line values with feedback.
  \param pOutput          Location to write the output values.
*/
// 0x83141AC0
inline void DelayFilterCrossFadeFunc(int numSamples, float curFeedback, float oldFeedback, float *pInput, float *pDelayFull,
                                     float *pDelayCross, float *pCrossFadeCoeff, float *pDelayZero, float *pOutput)
{
    for (int i = 0; i < numSamples; i++)
    {
        // 1. w[n] = x[n] + (-a_M) * w[n - M]
        pDelayZero[i] = (1.0f - pCrossFadeCoeff[i]) * pDelayFull[i] * curFeedback
            + pCrossFadeCoeff[i] * pDelayCross[i] * oldFeedback + pInput[i];

        // 2. y[n] = w[n - M]
        pOutput[i] = (1.0f - pCrossFadeCoeff[i]) * pDelayFull[i] + pCrossFadeCoeff[i] * pDelayCross[i];
    }
}

/**
  \brief The filter's apply function: runs the plain or the cross-fade loop over the location.
  \param pObj        Object pointer for this.
  \param numSamples  Number of samples to process.
  \param mode        Filter mode to use (only overwriting is implemented; unused).
  \param pParams     Location parameters of the channel.
  The channel parameter is unused.
*/
// 0x83141D00
void DelayFilter::DelayFilterApplyFunc(IFilter *pObj, int numSamples, IFilter::FilterOutputMode mode, int /*channel*/,
                                       IFilter::LocationParams *pParams)
{
    (void)mode;
    DelayFilter *pThis = static_cast<DelayFilter *>(pObj);

    if (pParams->pDelayCross == 0)
    {
        DelayFilterFunc(numSamples, pThis->mCurFeedback, pParams->pInput, pParams->pDelayFull, pParams->pDelayZero,
                        pParams->pOutput);
    }
    else
    {
        DelayFilterCrossFadeFunc(numSamples, pThis->mCurFeedback, pThis->mOldFeedback, pParams->pInput, pParams->pDelayFull,
                                 pParams->pDelayCross, pParams->pCrossFadeCoeff, pParams->pDelayZero, pParams->pOutput);
    }
}

/**
  \brief The filter's reset function: clears both feedback values.
  \param pObj  The DelayFilter.
*/
// 0x83141D80
void DelayFilter::DelayFilterResetFunc(IFilter *pObj)
{
    DelayFilter *pThis = static_cast<DelayFilter *>(pObj);
    pThis->mCurFeedback = 0.0f;
    pThis->mOldFeedback = 0.0f;
}

/**
  \brief Sets the feedback, clamped to +-MAX_FEEDBACK_MAGNITUDE; the previous value is kept for the cross-fade.
  \param feedback  The feedback.
*/
// 0x83141D98
void DelayFilter::SetFeedback(float feedback)
{
    // check to make sure filter will be stable (pole < 1)
    if (fabs(feedback) > MAX_FEEDBACK_MAGNITUDE)
    {
        if (feedback > 0)
            feedback = MAX_FEEDBACK_MAGNITUDE;
        else
            feedback = -MAX_FEEDBACK_MAGNITUDE;
    }
    mOldFeedback = mCurFeedback;
    mCurFeedback = feedback;
}

} // namespace core
} // namespace audio
} // namespace rw

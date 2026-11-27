// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::DelayFilter, the feedback delay stage (IFilter) of the audio core's delay effects.

#ifndef RW_AUDIO_CORE_PRIVATE_DELAYFILTER_H
#define RW_AUDIO_CORE_PRIVATE_DELAYFILTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilter.h"

namespace rw {
namespace audio {
namespace core {

/// Feedback delay stage: Apply runs DelayFilterFunc with the feedback mCurFeedback over the input and the full and
/// zero delay taps, or DelayFilterCrossFadeFunc (old and new feedback, cross-fade coefficients) while the delay
/// length cross-fades. SetFeedback clamps the feedback to +-MAX_FEEDBACK_MAGNITUDE (0.99) and keeps the previous
/// value in mOldFeedback; Reset clears both.
class DelayFilter : public IFilter
{
public:
    static const float MAX_FEEDBACK_MAGNITUDE;
private:
    float mCurFeedback;
    float mOldFeedback;

public:
    DelayFilter();

    // 0x83164D78
    void InitFuncs()
    {
        SetApplyFunc(DelayFilterApplyFunc);
        SetResetFunc(DelayFilterResetFunc);
    }

    void SetFeedback(float feedback);

    // 0x831285C0
    float GetFeedback()
    {
        return mCurFeedback;
    }

private:
    static void DelayFilterApplyFunc(IFilter *pObj, int numSamples, IFilter::FilterOutputMode mode, int channel, IFilter::LocationParams *pParams);

    static void DelayFilterResetFunc(IFilter *pObj);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_DELAYFILTER_H

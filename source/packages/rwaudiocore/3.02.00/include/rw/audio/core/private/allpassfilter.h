// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::AllPassFilter, the all-pass filter stage (IFilter) of the audio core's reverbs.

#ifndef RW_AUDIO_CORE_PRIVATE_ALLPASSFILTER_H
#define RW_AUDIO_CORE_PRIVATE_ALLPASSFILTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilter.h"

namespace rw {
namespace audio {
namespace core {

/// All-pass filter stage: Apply runs AllPassFilterFunc with the gain mG and the output scale mScaleFactor over the
/// input and the full and zero delay taps; while the delay length cross-fades (pDelayCross set) it writes silence.
/// The filter keeps no state of its own (Reset does nothing).
class AllPassFilter : public IFilter
{
public:
    static const float MAX_FEEDBACK_MAGNITUDE;
private:
    float mG;
    float mScaleFactor;

public:
    AllPassFilter();

    // 0x83164DB8
    void InitFuncs()
    {
        SetApplyFunc(AllPassFilterApplyFunc);
        SetResetFunc(AllPassFilterResetFunc);
    }

    void SetGains(float g, float scaleFactor);

private:
    static void AllPassFilterApplyFunc(IFilter *pObj, int numSamples, IFilter::FilterOutputMode mode, int channel, IFilter::LocationParams *pParams);

    static void AllPassFilterResetFunc(IFilter *pObj);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_ALLPASSFILTER_H

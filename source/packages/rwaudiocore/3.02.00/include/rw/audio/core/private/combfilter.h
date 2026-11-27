// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::CombFilter, the comb filter stage (IFilter) of the audio core's reverbs.

#ifndef RW_AUDIO_CORE_PRIVATE_COMBFILTER_H
#define RW_AUDIO_CORE_PRIVATE_COMBFILTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilter.h"

namespace rw {
namespace audio {
namespace core {

/// Comb filter stage: Apply runs CombFilterFunc with the coefficients ma_1, ma_M, mb_MPlus1 and the output scale
/// mScaleFactor over the input and the full and zero delay taps; mPrev is the filter state carried from one call to
/// the next (cleared by Reset). While the delay length cross-fades (pDelayCross set) it writes silence.
class CombFilter : public IFilter
{
public:
    static const float MAX_FEEDBACK_MAGNITUDE;
private:
    float ma_1;
    float ma_M;
    float mb_MPlus1;
    float mScaleFactor;
    float mPrev;

public:
    CombFilter();

    // 0x83164D98
    void InitFuncs()
    {
        SetApplyFunc(CombFilterApplyFunc);
        SetResetFunc(CombFilterResetFunc);
    }

    void SetGains(float a_1, float a_M, float b_MPlus1, float scaleFactor);

    static void CombFilterResetFunc(IFilter *pObj);

private:
    static void CombFilterApplyFunc(IFilter *pObj, int numSamples, IFilter::FilterOutputMode mode, int channel, IFilter::LocationParams *pParams);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_COMBFILTER_H

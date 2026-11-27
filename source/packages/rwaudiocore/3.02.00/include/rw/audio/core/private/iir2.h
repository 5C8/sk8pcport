// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Iir2: second order IIR (biquad) filter with input and output history.

#ifndef RW_AUDIO_CORE_PRIVATE_IIR2_H
#define RW_AUDIO_CORE_PRIVATE_IIR2_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/private/pbase.h"

namespace rw {
namespace audio {
namespace core {

/// Second order IIR (biquad) filter: Filter runs a block of 256 samples through the filter with the given
/// coefficients, keeping the two delays of the input and of the output between calls (ClearBuffer resets
/// them); NormalizedFrequency gives the angular frequency per sample, frequency / sampleRate * 2 pi.
class Iir2
{
public:
    /// Coefficients of the difference equation: feedback a1, a2 and feed-forward b0, b1, b2.
    struct FilterCoefficients
    {
        float a1;
        float a2;
        float b0;
        float b1;
        float b2;
    };

    /// The last two values of a signal.
    struct History
    {
        float delay1;
        float delay2;
    };

private:
    Iir2::History mInHistory;
    Iir2::History mOutHistory;
    static const unsigned char HISTORY_LENGTH = 2;

public:
    // 0x83164D58
    Iir2()
    {
        ClearBuffer();
    }

    // Processes one mixer frame (256 samples). All three pointers are __restrict (PIA in the mangled name).
    void Filter(float *__restrict pDst, float *__restrict pSrc, Iir2::FilterCoefficients *__restrict pFilterCoefficients);

    void ClearBuffer();

    // 0x83128350
    static float NormalizedFrequency(float frequency, float sampleRate)
    {
        return frequency / sampleRate * (2.0f * PI);
    }
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_IIR2_H

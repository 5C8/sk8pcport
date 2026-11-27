// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Fir64, the 64th order FIR filter of the FIR plug-ins.

#ifndef RW_AUDIO_CORE_PRIVATE_FIR64_H
#define RW_AUDIO_CORE_PRIVATE_FIR64_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/private/pbase.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;
class System;

/// 64th order FIR filter that lives behind its plug-in (CreateInstance places it, GetSize gives the bytes): mChannels
/// channels of input history at mInHistoryOffset, mHistoryBytesPerChannel each; Filter runs the mixer's current buffer
/// through the symmetric coefficients (MultiplyAccumulate), HammingWindow windows a coefficient set.
class Fir64
{
    unsigned short mInHistoryOffset;
    unsigned short mHistoryBytesPerChannel;
    unsigned short mFilterOrder;
    unsigned char mChannels;

public:
    static unsigned int GetSize(int channels, unsigned int filterOrder);

    static Fir64 *CreateInstance(System *pSystem, int channels, unsigned int filterOrder, unsigned int pMemBlock);

    void Filter(Mixer *pMixer, float *filterCoefficients);

    void HammingWindow(float *coefficients, int filterOrder);

    void ClearBuffer();

    // 0x83128338
    float NormalizedFrequency(float frequencyInHertz, float sampleRate)
    {
        // divides first (the binary does), unlike the 2.11.00 reference's 2 pi f / sampleRate
        return frequencyInHertz / sampleRate * (2.0f * PI);
    }

private:
    void MultiplyAccumulate(float *pDst, float *pSrc, float *filterCoefficients, unsigned int numSamples);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_FIR64_H

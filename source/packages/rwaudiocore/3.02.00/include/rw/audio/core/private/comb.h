// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Comb, a comb filter with its own delay buffer (declared only; not in the binary).

#ifndef RW_AUDIO_CORE_PRIVATE_COMB_H
#define RW_AUDIO_CORE_PRIVATE_COMB_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

/// Comb filter (delay mM, coefficients mA_1, mA_M, mB_MPlus1) with its own buffer of mBufferSamples. The PDB has the type and
/// its member list, but none of its functions is in the binary (the reverb uses CombFilter).
class Comb
{
    int mM;
    float mA_1;
    float mA_M;
    float mB_MPlus1;
    float *mpBuffer;
    int mBufferSamples;
    int mBufferIndex0;
    int mOutChannels;

public:
    Comb();

    ~Comb();

    int Configure(int delay, float a_1, float a_M, float b_MPlus1, int bufferSamples);

    int Reset();

    int Filter(int numSamples, float *pSrc, float *pDst, int firstComb);

    int SetOutputChannels(int outputChannels);

private:
    int DirectFormII(int samplesThisTime, int bufferIndex1, int bufferIndexM, int bufferIndexMPlus1, float *pSrcTemp, float *pDstTemp, int firstComb);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_COMB_H

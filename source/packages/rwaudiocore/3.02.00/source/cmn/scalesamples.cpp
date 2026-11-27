// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ScaleSamples: multiplies a run of float samples by a gain, with a VMX path for 128-byte
/// aligned runs of a multiple of 64 samples.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name and function order come from Skate It's copy (scalesamples.cpp lines 165, 187, 249; Skate 2 :248).
/// The two implementations are flagged inline (f i) by the map, and ScaleSamples inlines both while the binary keeps
/// their out-of-line copies: __forceinline. SpeakerFoldDown6x2, which stripped.tsv once placed here, belongs to
/// cmn\speakerfolddown.cpp (Skate 2 file list; ALPHA order).

#include <xtl.h>
#include "scalesamples.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Scales samples eight vectors (32 samples) at a time with VMX, touching the next cache line ahead.
  \param pData       The samples (16-byte aligned).
  \param gain        The gain.
  \param numSamples  Number of samples (a multiple of 32, at least 32).
*/
// 0x831479D0
__forceinline void ScaleSamplesOptimizedImplementation(float *pData, float gain, int numSamples)
{
    __dcbt(0, pData);

    XMVECTOR gainVec;
    gainVec.x = gain;
    gainVec.y = gain;
    gainVec.z = gain;
    gainVec.w = gain;

    XMVECTOR *pVector = reinterpret_cast<XMVECTOR *>(pData);
    XMVECTOR *pEnd = pVector + (numSamples >> 2);

    do
    {
        XMVECTOR v0 = __vmulfp(gainVec, pVector[0]);
        XMVECTOR v1 = __vmulfp(gainVec, pVector[1]);
        XMVECTOR v2 = __vmulfp(gainVec, pVector[2]);
        XMVECTOR v3 = __vmulfp(gainVec, pVector[3]);
        XMVECTOR v4 = __vmulfp(gainVec, pVector[4]);
        XMVECTOR v5 = __vmulfp(gainVec, pVector[5]);
        XMVECTOR v6 = __vmulfp(gainVec, pVector[6]);
        XMVECTOR v7 = __vmulfp(gainVec, pVector[7]);
        pVector[0] = v0;
        pVector[1] = v1;
        pVector[2] = v2;
        pVector[3] = v3;
        pVector[4] = v4;
        pVector[5] = v5;
        pVector[6] = v6;
        pVector[7] = v7;
        pVector += 8;

        // Touch the next cache line ahead.
        if (pVector != pEnd)
        {
            __dcbt(0, pVector);
        }
    } while (pVector != pEnd);
}

/**
  \brief Scales samples one by one.
  \param pData       The samples.
  \param gain        The gain.
  \param numSamples  Number of samples.
*/
// 0x83147A98
__forceinline void ScaleSamplesImplementation(float *pData, float gain, int numSamples)
{
    float *pEnd = pData + numSamples;

    // The compiler unrolls this four times.
    while (pData < pEnd)
    {
        *pData++ *= gain;
    }
}

/**
  \brief Multiplies samples by a gain in place.
  \param pData       The samples.
  \param gain        The gain.
  \param numSamples  Number of samples (nothing happens for 0 or less).
*/
// 0x83147B28
void ScaleSamples(float *pData, float gain, int numSamples)
{
    if (numSamples > 0)
    {
        // The VMX path needs whole cache lines: 128-byte aligned and a multiple of 64 samples.
        if (((unsigned int)pData & 0x7F) == 0 && (numSamples & 0x3F) == 0)
        {
            ScaleSamplesOptimizedImplementation(pData, gain, numSamples);
        }
        else
        {
            ScaleSamplesImplementation(pData, gain, numSamples);
        }
    }
}

} // namespace core
} // namespace audio
} // namespace rw

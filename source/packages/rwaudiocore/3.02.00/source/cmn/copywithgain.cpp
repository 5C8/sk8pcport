// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::CopyWithGain: copies float samples scaled by a gain, with a VMX path for 128-byte aligned runs of a
/// multiple of 64 samples.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj)
/// along EAAudioCore's copywithgain.cpp (a later version of the same code), whose names and definition order it
/// follows. The two implementations are flagged inline (f i) by the map, and CopyWithGain inlines both while the binary
/// keeps their out-of-line copies: __forceinline, as in the reference.

#include <xtl.h>
#include "copywithgain.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Copies samples eight vectors (32 samples) at a time with VMX: touches the next source cache line ahead and
         zeroes each destination cache line (dcbz128) instead of reading it.
  \param pDst        The destination (128-byte aligned).
  \param pSrc        The source (128-byte aligned).
  \param gain        The gain.
  \param numSamples  Number of samples (a multiple of 32, at least 32).
*/
// 0x83140890
__forceinline void CopyWithGainOptimizedImplementation(float *__restrict pDst, float *__restrict pSrc, float gain,
                                                       int numSamples)
{
    __dcbt(0, pSrc);

    XMVECTOR gainVec;
    gainVec.x = gain;
    gainVec.y = gain;
    gainVec.z = gain;
    gainVec.w = gain;

    XMVECTOR *__restrict pSrcVec = reinterpret_cast<XMVECTOR *>(pSrc);
    XMVECTOR *__restrict pDstVec = reinterpret_cast<XMVECTOR *>(pDst);
    XMVECTOR *pEndVec = pSrcVec + (numSamples >> 2);

    do
    {
        XMVECTOR v0 = pSrcVec[0];
        XMVECTOR v1 = pSrcVec[1];
        XMVECTOR v2 = pSrcVec[2];
        XMVECTOR v3 = pSrcVec[3];
        XMVECTOR v4 = pSrcVec[4];
        XMVECTOR v5 = pSrcVec[5];
        XMVECTOR v6 = pSrcVec[6];
        XMVECTOR v7 = pSrcVec[7];
        pSrcVec += 8;

        // Touch the next cache line ahead.
        if (pSrcVec != pEndVec)
        {
            __dcbt(0, pSrcVec);
        }

        v0 = __vmulfp(gainVec, v0);
        v1 = __vmulfp(gainVec, v1);
        v2 = __vmulfp(gainVec, v2);
        v3 = __vmulfp(gainVec, v3);
        v4 = __vmulfp(gainVec, v4);
        v5 = __vmulfp(gainVec, v5);
        v6 = __vmulfp(gainVec, v6);
        v7 = __vmulfp(gainVec, v7);

        // The whole destination line is written: zero it rather than load it.
        __dcbz128(0, pDstVec);
        pDstVec[0] = v0;
        pDstVec[1] = v1;
        pDstVec[2] = v2;
        pDstVec[3] = v3;
        pDstVec[4] = v4;
        pDstVec[5] = v5;
        pDstVec[6] = v6;
        pDstVec[7] = v7;
        pDstVec += 8;
    } while (pSrcVec != pEndVec);
}

/**
  \brief Copies samples one by one.
  \param pDst        The destination.
  \param pSrc        The source.
  \param gain        The gain.
  \param numSamples  Number of samples.
*/
// 0x83140978
__forceinline void CopyWithGainImplementation(float *__restrict pDst, float *__restrict pSrc, float gain,
                                              unsigned int numSamples)
{
    float *pEndDst = pDst + numSamples;

    // The compiler unrolls this four times.
    while (pDst < pEndDst)
    {
        *pDst = *pSrc * gain;
        ++pSrc;
        ++pDst;
    }
}

/**
  \brief Copies samples scaled by a gain.
  \param pDst        The destination (must not overlap the source).
  \param pSrc        The source.
  \param gain        The gain.
  \param numSamples  Number of samples.
*/
// 0x83140A08
void CopyWithGain(float *__restrict pDst, float *__restrict pSrc, float gain, unsigned int numSamples)
{
    // The VMX path needs whole cache lines: 128-byte aligned buffers and a multiple of 64 samples.
    if ((((reinterpret_cast<unsigned int>(pDst) | reinterpret_cast<unsigned int>(pSrc)) & 0x7F) == 0) &&
        ((numSamples & 0x3F) == 0))
    {
        CopyWithGainOptimizedImplementation(pDst, pSrc, gain, static_cast<int>(numSamples));
    }
    else
    {
        CopyWithGainImplementation(pDst, pSrc, gain, numSamples);
    }
}

} // namespace core
} // namespace audio
} // namespace rw

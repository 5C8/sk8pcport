// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::VectorProduct and VectorProductInPlace: multiply two runs of float samples element by element
/// with VMX.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list and Skate It's line info (vectorproduct.h:131) name source\cmn\vectorproduct.h; the
/// functions follow EAAudioCore's (its rw::math::vpl branch: four vectors per pass). The map flags both inline and
/// the binary keeps out-of-line copies (0x8313E118, 0x8313E1B0, in the combfilter.cpp..compressorlimiter1process.cpp
/// run where their first includer sits): __forceinline, as in the reference.

#ifndef RW_AUDIO_CORE_VECTORPRODUCT_H
#define RW_AUDIO_CORE_VECTORPRODUCT_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>

namespace rw {
namespace audio {
namespace core {

/**
  \brief Multiplies a run of samples by another, in place.
  \param pSrc1Dst    The first factors and the products (16-byte aligned).
  \param pSrc2       The second factors (16-byte aligned).
  \param numSamples  Number of samples (a multiple of 16).
*/
// 0x8313E118
__forceinline void VectorProductInPlace(float *__restrict pSrc1Dst, float *__restrict pSrc2, int numSamples)
{
    XMVECTOR *__restrict pSrc2Vec = reinterpret_cast<XMVECTOR *>(pSrc2);
    XMVECTOR *__restrict pSrc1DstVec = reinterpret_cast<XMVECTOR *>(pSrc1Dst);

    // 4 samples per vector, unrolled to 4 vectors
    for (int j = 0; j < numSamples; j += 16)
    {
        pSrc1DstVec[0] = __vmulfp(pSrc2Vec[0], pSrc1DstVec[0]);
        pSrc1DstVec[1] = __vmulfp(pSrc2Vec[1], pSrc1DstVec[1]);
        pSrc1DstVec[2] = __vmulfp(pSrc2Vec[2], pSrc1DstVec[2]);
        pSrc1DstVec[3] = __vmulfp(pSrc2Vec[3], pSrc1DstVec[3]);

        pSrc1DstVec += 4;
        pSrc2Vec += 4;
    }
}

/**
  \brief Multiplies two runs of samples into a third.
  \param pDst        The products (16-byte aligned).
  \param pSrc1       The first factors (16-byte aligned).
  \param pSrc2       The second factors (16-byte aligned).
  \param numSamples  Number of samples (a multiple of 16).
*/
// 0x8313E1B0
__forceinline void VectorProduct(float *__restrict pDst, float *__restrict pSrc1, float *__restrict pSrc2,
                                 int numSamples)
{
    XMVECTOR *__restrict pSrc1Vec = reinterpret_cast<XMVECTOR *>(pSrc1);
    XMVECTOR *__restrict pSrc2Vec = reinterpret_cast<XMVECTOR *>(pSrc2);
    XMVECTOR *__restrict pDstVec = reinterpret_cast<XMVECTOR *>(pDst);

    // 4 samples per vector, unrolled to 4 vectors
    for (int j = 0; j < numSamples; j += 16)
    {
        pDstVec[0] = __vmulfp(pSrc1Vec[0], pSrc2Vec[0]);
        pDstVec[1] = __vmulfp(pSrc1Vec[1], pSrc2Vec[1]);
        pDstVec[2] = __vmulfp(pSrc1Vec[2], pSrc2Vec[2]);
        pDstVec[3] = __vmulfp(pSrc1Vec[3], pSrc2Vec[3]);

        pDstVec += 4;
        pSrc2Vec += 4;
        pSrc1Vec += 4;
    }
}

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_VECTORPRODUCT_H

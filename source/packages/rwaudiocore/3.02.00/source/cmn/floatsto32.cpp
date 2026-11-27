// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::FloatsTo32: conversion of float samples to 32-bit PCM (scaled to the int range, rounded to
/// nearest, no clipping).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names source\cmn\floatsto32.cpp and floatsto32.h, and the ALPHA emission order of the
/// bulk unit (floatsto16.cpp < floatsto32.cpp < folddownmapper.cpp) fits. Structured as floatsto16.cpp (EAAudioCore):
/// the map flags both implementations inline and the binary keeps their out-of-line copies (__forceinline). Unlike
/// FloatsTo16, the cache-line aligned path converts four samples per pass.

#include "floatsto32.h"

namespace rw {
namespace audio {
namespace core {

// The largest float below 2^31 (0x4EFFFFFF): full scale of a 32-bit sample.
#define FLOATSTO32_SCALE 2147483520.0f

/**
  \brief Converts four float samples per pass to 32-bit PCM.
  \param pDst        Receives numSamples 32-bit samples.
  \param pSrc        The float samples.
  \param numSamples  Number of samples (a multiple of 4).
*/
// 0x831444F8
__forceinline void FloatsTo32OptimizedImplementation(int *pDst, float *pSrc, int numSamples)
{
    float *pEnd = pSrc + numSamples;

    while (pSrc < pEnd)
    {
        float sample0 = pSrc[0] * FLOATSTO32_SCALE;
        int value0 = sample0 >= 0.0f ? static_cast<int>(sample0 + 0.5f) : static_cast<int>(sample0 - 0.5f);
        pDst[0] = value0;
        float sample1 = pSrc[1] * FLOATSTO32_SCALE;
        int value1 = sample1 >= 0.0f ? static_cast<int>(sample1 + 0.5f) : static_cast<int>(sample1 - 0.5f);
        pDst[1] = value1;
        float sample2 = pSrc[2] * FLOATSTO32_SCALE;
        int value2 = sample2 >= 0.0f ? static_cast<int>(sample2 + 0.5f) : static_cast<int>(sample2 - 0.5f);
        pDst[2] = value2;
        float sample3 = pSrc[3] * FLOATSTO32_SCALE;
        int value3 = sample3 >= 0.0f ? static_cast<int>(sample3 + 0.5f) : static_cast<int>(sample3 - 0.5f);
        pDst[3] = value3;

        pSrc += 4;
        pDst += 4;
    }
}

/**
  \brief Converts float samples to 32-bit PCM, one at a time.
  \param pDst        Receives numSamples 32-bit samples.
  \param pSrc        The float samples.
  \param numSamples  Number of samples.
*/
// 0x83144920
__forceinline void FloatsTo32Implementation(int *pDst, float *pSrc, int numSamples)
{
    float *pEnd = pSrc + numSamples;

    while (pSrc < pEnd)
    {
        // Rounded to nearest (halves away from zero) through an int local: the binary converts into a stack
        // temporary and stores that.
        float sample = pSrc[0] * FLOATSTO32_SCALE;
        int value = sample >= 0.0f ? static_cast<int>(sample + 0.5f) : static_cast<int>(sample - 0.5f);
        pDst[0] = value;

        ++pSrc;
        ++pDst;
    }
}

/**
  \brief Converts float samples to 32-bit PCM.
  \param pDst        Receives numSamples 32-bit samples.
  \param pSrc        The float samples.
  \param numSamples  Number of samples.
*/
// 0x83144A78
void FloatsTo32(int *pDst, float *pSrc, int numSamples)
{
    // Cache-line aligned whole lines take the four-samples-per-pass path.
    if ((((reinterpret_cast<unsigned int>(pSrc) | reinterpret_cast<unsigned int>(pDst)) & 0x7f) == 0) &&
        ((numSamples & 0x3f) == 0))
    {
        FloatsTo32OptimizedImplementation(pDst, pSrc, numSamples);
    }
    else
    {
        FloatsTo32Implementation(pDst, pSrc, numSamples);
    }
}

} // namespace core
} // namespace audio
} // namespace rw

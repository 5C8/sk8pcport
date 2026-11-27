// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::FloatsTo16: conversion of float samples to 16-bit PCM (scaled by 32767, truncated, no clipping).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 PDB file list and Skate It (floatsto16.cpp: FloatsTo16Implementation line
/// 125, FloatsTo16 147); EAAudioCore's later floatsto16.cpp gives the structure and comments. This version has no
/// FloatsTo16OptimizedImplementation (the binary has none, unlike floatsto32.cpp) and no int overload.

#include "floatsto16.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Converts float samples to 16-bit PCM, one at a time.
  \param pDst        Receives numSamples 16-bit samples.
  \param pSrc        The float samples.
  \param numSamples  Number of samples.
*/
// 0x83144260
__forceinline void FloatsTo16Implementation(short *pDst, float *pSrc, int numSamples)
{
    float *pEnd = pSrc + numSamples;

    while (pSrc < pEnd)
    {
        //  21Oct2005: attempts to unrol resulted in even more cycle counts
        pDst[0] = static_cast<short>(pSrc[0] * 32767.0f);

        ++pSrc;
        ++pDst;
    }
}

/**
  \brief Converts float samples to 16-bit PCM.
  \param pDst        Receives numSamples 16-bit samples.
  \param pSrc        The float samples.
  \param numSamples  Number of samples.
*/
// 0x83144330
void FloatsTo16(short *pDst, float *pSrc, int numSamples)
{
    // Cache-line aligned whole lines would take an optimized path; both paths are the plain loop in this version.
    if ((((reinterpret_cast<unsigned int>(pSrc) | reinterpret_cast<unsigned int>(pDst)) & 0x7f) == 0) &&
        ((numSamples & 0x3f) == 0))
    {
        FloatsTo16Implementation(pDst, pSrc, numSamples);
    }
    else
    {
        FloatsTo16Implementation(pDst, pSrc, numSamples);
    }
}

} // namespace core
} // namespace audio
} // namespace rw

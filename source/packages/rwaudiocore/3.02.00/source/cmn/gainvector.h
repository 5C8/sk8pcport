// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The fade gain envelopes (linear amplitude, linear power, sine amplitude): each fills a vector of per-sample gains
/// for one stretch of a fade from startGain to endGain over fadeSamplesTotal samples.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names source\cmn\gainvector.h and the three gainvector*.cpp files; the parameter names
/// are Skate 2's.

#ifndef RW_AUDIO_CORE_GAINVECTOR_H
#define RW_AUDIO_CORE_GAINVECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

int GainVectorLinearAmplitude(float *pFadeGainVector, int numSamples, float startGain, float endGain, int currentFadeSample, int fadeSamplesTotal);

int GainVectorLinearPower(float *pFadeGainVector, int numSamples, float startGain, float endGain, int currentFadeSample, int fadeSamplesTotal);

int GainVectorSine(float *pFadeGainVector, int numSamples, float startGain, float endGain, int currentFadeSample, int fadeSamplesTotal);

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_GAINVECTOR_H

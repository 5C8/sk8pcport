// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ReOrderRwAudioCoreToWave: interleaves the mixer's channels into the wave (WAVEFORMATEXTENSIBLE)
/// channel order the Xbox 360 output expects.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names source\cmn\reorderwave.h and reorderwave.cpp; the parameter names are Skate 2's.

#ifndef RW_AUDIO_CORE_REORDERWAVE_H
#define RW_AUDIO_CORE_REORDERWAVE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

class SampleBuffer;

void ReOrderRwAudioCoreToWave(float *pDst, SampleBuffer *pSrcSampleBuffer, unsigned int numChannels, unsigned int numSamples);

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_REORDERWAVE_H

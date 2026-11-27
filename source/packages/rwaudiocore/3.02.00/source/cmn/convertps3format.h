// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ConvertRwAudioCoreToPs3Format: interleaves six mixer channels into the PS3 eight channel layout.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names source\cmn\convertps3format.h and convertps3format.cpp.

#ifndef RW_AUDIO_CORE_CONVERTPS3FORMAT_H
#define RW_AUDIO_CORE_CONVERTPS3FORMAT_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

class SampleBuffer;

void ConvertRwAudioCoreToPs3Format(float *pDst, SampleBuffer *pSampleBuffer, unsigned int numSamples);

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_CONVERTPS3FORMAT_H

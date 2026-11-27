// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::DeClick: fades out per-channel DC offsets over the first 16 samples of a sample buffer.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names source\cmn\declick.h; the declaration follows EAAudioCore's declick.h.

#ifndef RW_AUDIO_CORE_DECLICK_H
#define RW_AUDIO_CORE_DECLICK_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

class SampleBuffer;

void DeClick(SampleBuffer *pDestSampleBuffer, float *pDcOffsets, unsigned int numChannels,
    unsigned int destBufferSamples);

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_DECLICK_H

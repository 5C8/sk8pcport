// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ClipFloats: clamps a buffer of float samples to a range.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names source\cmn\clipfloats.h and clipfloats.cpp; the parameter names are Skate 2's.

#ifndef RW_AUDIO_CORE_CLIPFLOATS_H
#define RW_AUDIO_CORE_CLIPFLOATS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

void ClipFloats(float *pBuffer, float min, float max, int numFloats);

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_CLIPFLOATS_H

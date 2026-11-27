// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SpeakerFoldDown6x2: folds one mixer frame of 5.1 audio down to stereo.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names source\cmn\speakerfolddown.h (EAAudioCore's later version has a generic
/// SpeakerFoldDown through FoldDownMapper in its place).

#ifndef RW_AUDIO_CORE_SPEAKERFOLDDOWN_H
#define RW_AUDIO_CORE_SPEAKERFOLDDOWN_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

void SpeakerFoldDown6x2(float *pDstPointers[], float *pSrcPointers[]);

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_SPEAKERFOLDDOWN_H

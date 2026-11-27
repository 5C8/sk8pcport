// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::CopyWithGain and CopyWithGainRamp: copy a run of float samples, scaled by a constant or ramped gain.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names source\cmn\copywithgain.h; the declarations follow EAAudioCore's copywithgain.h
/// (parameter names from the Skate 2 PDB); this version has no short overloads.

#ifndef RW_AUDIO_CORE_COPYWITHGAIN_H
#define RW_AUDIO_CORE_COPYWITHGAIN_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

void CopyWithGain(float *__restrict pDst, float *__restrict pSrc, float gain, unsigned int numSamples);
void CopyWithGainRamp(float *__restrict pDst, float *__restrict pSrc, float gain, float gainIncrement,
    unsigned int numSamples);

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_COPYWITHGAIN_H

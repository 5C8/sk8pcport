// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::MixWithGain and MixWithGainRamp: add a run of float samples, scaled by a constant or ramped gain,
/// into a destination.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names source\cmn\mixwithgain.h; the declarations follow EAAudioCore's mixwithgain.h
/// (mangled names ?MixWithGain@core@audio@rw@@YAXPIAM0MI@Z, ?MixWithGainRamp@core@audio@rw@@YAXPIAM0MMI@Z).

#ifndef RW_AUDIO_CORE_MIXWITHGAIN_H
#define RW_AUDIO_CORE_MIXWITHGAIN_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

void MixWithGain(float *__restrict pDst, float *__restrict pSrc, float gain, unsigned int numSamples);
void MixWithGainRamp(float *__restrict pDst, float *__restrict pSrc, float gain, float gainIncrement,
    unsigned int numSamples);

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_MIXWITHGAIN_H

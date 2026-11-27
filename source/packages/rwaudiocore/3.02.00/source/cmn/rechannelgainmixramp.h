// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ReChannelGainMixRamp: folds a submix to another channel count with a gain ramp, adding into the
/// destination.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names source\cmn\rechannelgainmixramp.h; the declaration follows EAAudioCore's
/// (mangled name ?ReChannelGainMixRamp@core@audio@rw@@YAXQAPAM0MMIII@Z).

#ifndef RW_AUDIO_CORE_RECHANNELGAINMIXRAMP_H
#define RW_AUDIO_CORE_RECHANNELGAINMIXRAMP_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

// This function will fold-down or fold-up the source sample data to the requested sample configuration,
// ramp the gain from fromGain towards toGain over the declick frame and mix into the destination buffer.
void ReChannelGainMixRamp(float *pDst[], float *pSrc[], float toGain, float fromGain,
    unsigned int dstChannels, unsigned int srcChannels, unsigned int numSamples);

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_RECHANNELGAINMIXRAMP_H

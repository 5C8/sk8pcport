// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ReChannelGainWrite: folds a submix to another channel count with a gain, overwriting the
/// destination.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names source\cmn\rechannelgainwrite.h; the declaration follows EAAudioCore's
/// (mangled name ?ReChannelGainWrite@core@audio@rw@@YAXQAPAM0MIII@Z).

#ifndef RW_AUDIO_CORE_RECHANNELGAINWRITE_H
#define RW_AUDIO_CORE_RECHANNELGAINWRITE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

// This function will fold-down or fold-up the source sample data to the requested sample configuration,
// apply a gain to each destination channel, and write over the destination buffer.
void ReChannelGainWrite(float *pDstPointers[], float *pSrcPointers[], float gain, unsigned int dstChannels,
    unsigned int srcChannels, unsigned int numSamples);

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_RECHANNELGAINWRITE_H

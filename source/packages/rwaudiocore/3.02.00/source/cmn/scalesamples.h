// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ScaleSamples: multiplies a run of float samples by a gain (scalesamples.cpp).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from
/// the Skate 2 PDB module file lists (rwaudiocore 4.04.00, source\cmn\scalesamples.h), the declaration from the
/// mangled name ?ScaleSamples@core@audio@rw@@YAXPAMMH@Z (0x83147B28). Its users in this tree are the MPEG layer 3
/// decoders' Dequantize (decoders\ealayer30\helper_mpegl3base.cpp).

#ifndef RW_AUDIO_CORE_SCALESAMPLES_H
#define RW_AUDIO_CORE_SCALESAMPLES_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

void ScaleSamples(float *pSamples, float scale, int numSamples);

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_SCALESAMPLES_H

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Conversion of float samples to 16-bit PCM (floatsto16.cpp).
/// rwaudiocore.lib shipped without debug info: this header was rebuilt from the binary; the file name comes from the
/// Skate 2 PDB file list (rwaudiocore 4.04.00 source\cmn\floatsto16.h), the declaration from EAAudioCore's later copy.

#ifndef RW_AUDIO_CORE_FLOATSTO16_H
#define RW_AUDIO_CORE_FLOATSTO16_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

/// Converts numSamples float samples (-1 .. 1) to 16-bit PCM.
void FloatsTo16(short *pDst, float *pSrc, int numSamples);

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_FLOATSTO16_H

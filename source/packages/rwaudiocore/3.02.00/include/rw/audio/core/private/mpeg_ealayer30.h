// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Globals and functions shared across the HELPER_ CODA decoder files (decoders\ealayer30): the synthesis path flag and
/// the reordering stages of layer 3 decoding; the HELPER_ counterpart of private/mpeg.h.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from the
/// Skate 2 PDB module file list (include\rw\audio\core\private\mpeg_ealayer30.h, next to coda_ealayer30.h); its
/// contents follow rwaudiocore 2.11.00's mpeg.h (MPEGuse_MMX and the reorder functions, beside mpegcommon.h's classes),
/// which is UNPROVEN for this HELPER_ copy.

#ifndef RW_AUDIO_CORE_PRIVATE_MPEG_EALAYER30_H
#define RW_AUDIO_CORE_PRIVATE_MPEG_EALAYER30_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/private/coda_ealayer30.h"

namespace rw {
namespace audio {
namespace core {

/// Nonzero selects the 16-bit (MMX) synthesis path; the HELPER_CMpegBase_DecodeMethod initializer clears it.
extern int HELPER_MPEGuse_MMX;

// Data reordering between the layer 3 stages (helper_mpegl3base.cpp): 32 subbands x 18 lines into blocks of 4
// subbands for the hybrid filter bank, frequency inversion of the odd subbands, and back into 18 time slots x 32
// subbands.
void HELPER_ReorderForVectoring(float source[], float dest[][18][4]);

void HELPER_FrequencyInversionX4(float samples[][18][4]);

void HELPER_ReorderForFPolySynth(float source[][18][4], float dest[][32]);

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_MPEG_EALAYER30_H

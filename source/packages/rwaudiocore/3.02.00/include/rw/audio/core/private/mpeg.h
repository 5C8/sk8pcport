// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Functions of the MPEG decoder core shared across the decoders\mpegcommon files: the reordering stages of layer 3
/// decoding (3.02 has none of 2.11.00's MMX flag, gMpegMuls or 16-bit reorder).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from the
/// Skate 1 and Skate 2 PDB module file lists, the contents from rwaudiocore 2.11.00's header of the same name
/// (Burnout Headers); the types themselves are the Skate 1 PDB's.

#ifndef RW_AUDIO_CORE_PRIVATE_MPEG_H
#define RW_AUDIO_CORE_PRIVATE_MPEG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/private/mpegcommon.h"

namespace rw {
namespace audio {
namespace core {

// Data reordering between the layer 3 stages (mpegl3baseprocess.cpp): 32 subbands x 18 lines into blocks of 4
// subbands for the hybrid filter bank, frequency inversion of the odd subbands, and back into 18 time slots x 32
// subbands.
void FrequencyInversionX4(float samples[][18][4]);

void ReorderForVectoring(float source[], float dest[][18][4]);

void ReorderForFPolySynth(float source[][18][4], float dest[][32]);

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_MPEG_H

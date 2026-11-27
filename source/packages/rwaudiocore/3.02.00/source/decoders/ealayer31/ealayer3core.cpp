// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EALayer3Core construction: the EA Layer 3 granule decoder of the EA Layer 3 (3.1) decoder, with its synthesis
/// and hybrid filter histories.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB module file list (rwaudiocore 4.04.00), the function order from Skate
/// It's copy (ealayer3core.cpp lines 21, 37). EALayer3Core::sEALayer3SharedMemory (.bss 0x845A1F80, map:
/// BB_runtime.rwaudiocore.obj) has no user in this binary; its size and alignment are UNPROVEN (the gap to the next
/// .bss symbol, 0x845A4510, and its 128-byte aligned address), and that it is defined in this file too.

#include "rw/audio/core/private/mpegcommon.h"

namespace rw {
namespace audio {
namespace core {

/// Work memory of the decoder on platforms that decode on a coprocessor (unused here).
__declspec(align(128)) char EALayer3Core::sEALayer3SharedMemory[9616];

/**
  \brief Constructs the decoder and allocates its histories (the allocation results are not checked).
  \param numChannels  Channels the decoder decodes (1 or 2).
*/
// 0x83180ED8
EALayer3Core::EALayer3Core(int numChannels)
{
    AllocateSynth(numChannels);
    AllocateHybrid(numChannels);
}

/**
  \brief Destroys the decoder (CMpegLayer3Base and CMpegBase free the histories).
*/
// 0x83180F38
EALayer3Core::~EALayer3Core()
{
}

} // namespace core
} // namespace audio
} // namespace rw

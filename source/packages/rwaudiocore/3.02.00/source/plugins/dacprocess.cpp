// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Dac: the output plug-in's processing (the tool-side description is in dactoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name and Process's place come from the Skate 2 PDB (rwaudiocore 4.04.00, dacprocess.cpp:39).

#include "rw/audio/core/plugins/dac.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Hands the mixer's frame to the output: on Xenon it is reordered to the wave channel order, ramped in after
  a start and clipped into the down-mix buffer the XAudio thread submits (XenonDownMix).
  \param pPlugIn  The Dac plug-in.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x8315C8D0
BufferStatus Dac::Process(PlugIn *pPlugIn, Mixer *, bool)
{
    static_cast<Dac *>(pPlugIn)->XenonDownMix();
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw

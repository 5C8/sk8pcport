// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::VuMeter: the code the VU meter's run-time and processing files share (clearing a channel's
/// collected data).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name and ResetCollectedData's place come from the Skate It DWARF (rwaudiocore 4.04.00,
/// vumetershared.cpp:16) and the Skate 2 file list.

#include "rw/audio/core/plugins/vumeter.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Clears the RMS and peak data collected for a channel's current block.
  \param channel  The channel.
*/
// 0x83163698
void VuMeter::ResetCollectedData(int channel)
{
    mRMSCollected[channel] = 0.0f;
    mPeakCollected[channel] = 0.0f;
}

} // namespace core
} // namespace audio
} // namespace rw

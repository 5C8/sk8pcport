// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::CompressorLimiter1 construction: the compressor/limiter kernel starts with clear channel
/// histories.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names plugins\compressorlimiter1.cpp (the EAAudioCore reference has the constructor in
/// cmn\compressorlimiter1.cpp); the constructor is out of line (map) and sits after the compressor1*.cpp functions
/// and before dac.cpp's in the code, as this file sits in the bulk unit's alphabetical order.

#include "rw/audio/core/private/compressorlimiter1.h"
#include "../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Clears the level follower and gain exponent of every channel.
*/
// 0x8315C5B8
CompressorLimiter1::CompressorLimiter1()
{
    MemSet(mChannelHistory, 0, sizeof(mChannelHistory));
}

} // namespace core
} // namespace audio
} // namespace rw

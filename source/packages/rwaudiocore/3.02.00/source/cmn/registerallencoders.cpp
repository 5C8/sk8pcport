// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::EncoderRegistry::RegisterAllEncoders: registers every encoder type of the library.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names registerallencoders.cpp (rwaudiocore 4.04.00), and the function sits between
/// pluginregistry.cpp's and registerallplugins.cpp's code, which fits its ALPHA slot. The body follows EAAudioCore's.

#include "rw/audio/core/encoderregistry.h"
#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Registers every encoder type: XAS and big-endian 16-bit PCM.
*/
// 0x8316DA60
void EncoderRegistry::RegisterAllEncoders()
{
    RegisterEncoder(Xas1Enc::GetEncoderDesc());
    RegisterEncoder(Pcm16BigEnc::GetEncoderDesc());
}

} // namespace core
} // namespace audio
} // namespace rw

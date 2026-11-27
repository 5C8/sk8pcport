// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::DecoderRegistry::RegisterStandardRunTimeDecoders: registers the decoder types a game needs at
/// run time.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list (rwaudiocore 4.04.00) and EAAudioCore name registerstandardruntimedecoders.cpp; the
/// function follows RegisterAllDecoders (registeralldecoders.cpp) in the same emission run and precedes
/// seektable.cpp's code, which fits this file's ALPHA slot (UNPROVEN against registeralldecoders.cpp).

#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/decoders/decxas1.h"
#include "rw/audio/core/decoders/decxas.h"
#include "rw/audio/core/decoders/deceaxma.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Registers the standard run-time decoder types: XAS (both versions) and, after allocating its hardware
         resources, XMA.
*/
// 0x8318A748
void DecoderRegistry::RegisterStandardRunTimeDecoders()
{
    RegisterDecoder(Xas1Dec::GetDecoderDesc());
    RegisterDecoder(XasDec::GetDecoderDesc());

    EaXmaDec::AllocateResources();
    RegisterDecoder(EaXmaDec::GetDecoderDesc());
}

} // namespace core
} // namespace audio
} // namespace rw

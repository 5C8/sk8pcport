// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::DecoderRegistry::RegisterAllDecoders: registers every decoder type of the library.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// Skate 2 and Skate It put RegisterAllDecoders in registeralldecoders.cpp (rwaudiocore 4.04.00). The body follows
/// EAAudioCore's with 3.02's decoder set (the bulk unit inlines each GetDecoderDesc).

#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/decoders/decealayer31.h"
#include "rw/audio/core/decoders/decealayer3.h"
#include "rw/audio/core/decoders/declayer3.h"
#include "rw/audio/core/decoders/decxas1.h"
#include "rw/audio/core/decoders/decxas.h"
#include "rw/audio/core/decoders/decpcm16big.h"
#include "rw/audio/core/decoders/decpcm16little.h"
#include "rw/audio/core/decoders/deceaxma.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Registers every decoder type: EA Layer 3 (3.1 and 3.0), MPEG Layer 3, XAS (both versions), 16-bit PCM
         (both byte orders) and, after allocating its hardware resources, XMA.
*/
// 0x8318A6A0
void DecoderRegistry::RegisterAllDecoders()
{
    RegisterDecoder(EaLayer31Dec::GetDecoderDesc());
    RegisterDecoder(EaLayer3Dec::GetDecoderDesc());
    RegisterDecoder(Layer3Dec::GetDecoderDesc());
    RegisterDecoder(Xas1Dec::GetDecoderDesc());
    RegisterDecoder(XasDec::GetDecoderDesc());
    RegisterDecoder(Pcm16BigDec::GetDecoderDesc());
    RegisterDecoder(Pcm16LittleDec::GetDecoderDesc());

    EaXmaDec::AllocateResources();
    RegisterDecoder(EaXmaDec::GetDecoderDesc());
}

} // namespace core
} // namespace audio
} // namespace rw

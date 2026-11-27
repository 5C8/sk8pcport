// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::System::GetDecoderRegistry: the decoder registry, created on first use.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so its contents and their order come from the code addresses and the names of locals are reconstructions.

#include "rw/audio/core/system.h"
#include "rw/audio/core/decoderregistry.h"

namespace rw {
namespace audio {
namespace core {

/// The decoder registry, created on first use.
// 0x8316E4F0
DecoderRegistry *System::GetDecoderRegistry()
{
    if (!mpDecoderRegistry)
        mpDecoderRegistry = DecoderRegistry::CreateInstance(spInstance);
    return mpDecoderRegistry;
}

} // namespace core
} // namespace audio
} // namespace rw

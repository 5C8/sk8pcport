// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::System::RegisterStandardRunTime: registers the standard plug-ins and decoders.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so its contents and their order come from the code addresses and the names of locals are reconstructions.

#include "rw/audio/core/system.h"
#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Registers the standard run-time plug-ins and the XAS, XAS1 and XMA decoders (allocating the XMA decoder's
         hardware resources first).
*/
// 0x8318AFB0
void System::RegisterStandardRunTime()
{
    GetPlugInRegistry()->RegisterStandardRunTimePlugIns();

    DecoderRegistry *pDecoderRegistry = GetDecoderRegistry();
    pDecoderRegistry->RegisterDecoder(Xas1Dec::GetDecoderDesc());
    pDecoderRegistry->RegisterDecoder(XasDec::GetDecoderDesc());
    EaXmaDec::AllocateResources();
    pDecoderRegistry->RegisterDecoder(EaXmaDec::GetDecoderDesc());
}

} // namespace core
} // namespace audio
} // namespace rw

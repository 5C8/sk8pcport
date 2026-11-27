// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::System mastering submix: the plug-in every voice mixes into last.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so its contents and their order come from the code addresses and the names of locals are reconstructions.

#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

// 0x831485B0
void System::SetMasteringSubMix(PlugIn *pSubMix)
{
    mpMasteringSubMix = pSubMix;
}

// 0x831485B8
PlugIn *System::GetMasteringSubMix()
{
    return mpMasteringSubMix;
}

} // namespace core
} // namespace audio
} // namespace rw

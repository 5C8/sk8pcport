// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::PlugInRegistryEntry, the per plug-in entry of the plug-in registry.

#ifndef RW_AUDIO_CORE_PRIVATE_PLUGINREGISTRYENTRY_H
#define RW_AUDIO_CORE_PRIVATE_PLUGINREGISTRYENTRY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;
class PlugIn;

/// What the registry keeps per plug-in type for the mixer: its PreProcess and Process functions (and the SPU ELF
/// fields of the PS3 build, unused on Xbox 360).
struct PlugInRegistryEntry
{
    void *pSpuElfInPpuMem;
    int (*pPreProcess)(PlugIn *, Mixer *, bool, int);
    BufferStatus (*pProcess)(PlugIn *, Mixer *, bool);
    unsigned int spuElfInSpuMemAddr;
    unsigned int spuElfSize;
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_PLUGINREGISTRYENTRY_H

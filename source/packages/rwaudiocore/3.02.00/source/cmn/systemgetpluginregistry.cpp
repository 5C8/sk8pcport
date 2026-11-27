// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::System::GetPlugInRegistry and GetProfiler: the plug-in registry and the CPU profiler, created on
/// first use. (GetProfiler's placement in this file is not proven; see Rewrite\stripped.tsv.)
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so its contents and their order come from the code addresses and the names of locals are reconstructions.

#include "rw/audio/core/system.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// The plug-in registry, created on first use.
// 0x8316E538
PlugInRegistry *System::GetPlugInRegistry()
{
    if (!mpPlugInRegistry)
        mpPlugInRegistry = PlugInRegistry::CreateInstance(spInstance);
    return mpPlugInRegistry;
}

/// The CPU profiler, created on first use.
// 0x8316E580
Profiler *System::GetProfiler()
{
    if (!mpProfiler)
        mpProfiler = Profiler::CreateInstance(this);
    return mpProfiler;
}

} // namespace core
} // namespace audio
} // namespace rw

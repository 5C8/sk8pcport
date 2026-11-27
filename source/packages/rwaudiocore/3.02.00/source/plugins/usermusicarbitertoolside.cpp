// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::UserMusicArbiter: the user music arbiter plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side description (.data 0x8447C604) is the last
/// of its data, as this file is the last of the plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/usermusicarbiter.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side description of the plug-in type (the typos are the binary's).
PlugInDescToolSide UserMusicArbiter::sPlugInDescToolSide =
{
    "The UserMusicArbiter plug-in allows gamers take control of the playback,  turning off the title music track "
    "to play their own. The tile will regain control of the playback immediately after users stop playing the "
    "custom music track. \n\n To use, simply drop an instance of this into any plug-in chain that you would like "
    "disabled once user music starts.  There is no attribute to set, nor is there any event to trigger in this "
    "plug-in. "
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it into the run-time description first (no
  parameters or events).
  \return  The description.
*/
// 0x83163348
const PlugInDescToolSide *UserMusicArbiter::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, NULL, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

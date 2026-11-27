// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Hilbert: the Hilbert transform plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side description (.data 0x8447A64C) the last
/// of its data, as this file is the last of the plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/hilbert.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side description of the plug-in type.
PlugInDescToolSide Hilbert::sPlugInDescToolSide =
{
    "The Hilbert plug-in performs a hilbert transform. TBD: ADD MORE DOCS HERE!"
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it into the run-time description first.
  \return  The description.
*/
// 0x8315D408
const PlugInDescToolSide *Hilbert::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

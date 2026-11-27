// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Rechannel: the rechannel plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions (.data from 0x8447B8E0, after
/// the run-time descriptions, in the binary's order) are the last of its data, as this file is the last of the
/// plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/rechannel.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side description of the plug-in type.
PlugInDescToolSide Rechannel::sPlugInDescToolSide =
{
    "The Rechannel plug-in provides a mechanism for the folding up of input channels to a fixed number of output "
    "channels so that downstream plug-ins can receive an input with a constant number of channels independent of "
    "the number of channels associated with the source data.  This plug-in could be used for fold down as well, "
    "though this would be a wasteful approach and is not recommended or part of the design.  If users attempt to "
    "play content with more than 6 channels, those extra channels should use a route plug-in to route the extra "
    "channels to separate voices, otherwise they will be dropped."
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it into the
  run-time description first.
  \return  The description.
*/
// 0x83160950
const PlugInDescToolSide *Rechannel::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

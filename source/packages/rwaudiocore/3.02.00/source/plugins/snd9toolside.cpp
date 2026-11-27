// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Snd9Service: the SND9 service plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names snd9toolside.cpp (rwaudiocore 4.04.00); GetPlugInDescToolSide is the last of the
/// plug-in's code in its emission run (after snd9process.cpp's Process) and the tool-side description the last of
/// its data (.data 0x8447C1B4), as this file is the last of the plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/snd9.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side description of the plug-in type.
PlugInDescToolSide Snd9Service::sPlugInDescToolSide =
{
    "The Snd9Service PlugIn executes the SND9 legacy system internals and bridges the output of the SND9 mixer into "
    "an RWAudioCore Voice."
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it into the run-time description first.
  \return  The description.
*/
// 0x83161F50
const PlugInDescToolSide *Snd9Service::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

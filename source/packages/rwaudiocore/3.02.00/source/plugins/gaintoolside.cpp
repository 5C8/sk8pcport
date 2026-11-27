// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Gain: the gain plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions are the last of its data,
/// as this file is the last of the plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/gain.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side description of the plug-in type.
PlugInDescToolSide Gain::sPlugInDescToolSide =
{
    "The gain plug-in allows for attenuation or amplification of the signal. It is also possible to invert the "
    "phase of a signal by applying a negative gain."
};

/// Tool-side description of the gain attribute.
ParameterDescToolSide Gain::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_SETGAIN",
        "Gain",
        "Gain is specified in linear units. A gain of 1.0 will pass the signal through without modification, a "
        "value of 0.0 will silence the signal, and a value of 2.0 would double the amplitude of the signal. A value "
        "of -0.5 would reduce volume to half and invert the phase of the signal.",
        "linear",
        1.0, 0.0, 1.0,
        NULL
    }
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the attributes' tool-side
  descriptions into the run-time description first.
  \return  The description.
*/
// 0x8315CDA8
const PlugInDescToolSide *Gain::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

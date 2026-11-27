// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ComplexRingMod: the complex ring modulator plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names complexringmodtoolside.cpp, and GetPlugInDescToolSide follows Process
/// (complexringmodprocess.cpp) in the code, as this file follows it in the bulk unit's alphabetical order. The
/// descriptions are the binary's data (.data 0x844799E0-0x84479A13).

#include "rw/audio/core/plugins/complexringmod.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side description of the frequency attribute.
ParameterDescToolSide ComplexRingMod::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_SETFREQUENCY",
        "Frequency",
        "This attribute specifies the ring modulator frequency in Hertz. ",
        "hz",
        0.0, -24000.0, 24000.0,
        NULL
    }
};

/// Tool-side description of the plug-in type.
PlugInDescToolSide ComplexRingMod::sPlugInDescToolSide =
{
    "TBD: The ComplexRingMod plug-in needs documentation."
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the attribute's tool-side
  description into the run-time description first.
  \return  The description.
*/
// 0x8315C328
const PlugInDescToolSide *ComplexRingMod::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

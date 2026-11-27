// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SubMix: the submix plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions (.data from 0x8447C33C, after
/// the run-time descriptions, in the binary's order) are the last of its data, as this file is the last of the
/// plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/submix.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side description of the plug-in type.
PlugInDescToolSide SubMix::sPlugInDescToolSide =
{
    "The SubMix PlugIn behaves like a mix bin. Any number of voices may connect their output via a Send or Route "
    "PlugIn to a SubMix. The SubMix will mix the output of these and pass the result down the voice it is plugged "
    "into.\n\nThe SubMix is a \"source\" PlugIn, and it must be inserted alone at position 0 on the voice. The "
    "SubMix's input channels must be set to 0, and the output channels must set to either 1, 2, 4, or 6 "
    "channels.\n\nIf a SubMix is destroyed, any PlugIns connected to it will be automatically disconnected in a "
    "safe manner.\n\nSee the \"Send\" and \"Route\" PlugIns for more details on interaction with the SubMix."
};

/// Tool-side descriptions of the parameters (attributes, then event parameters).
ParameterDescToolSide SubMix::sParameterDescToolSide[] =
{
    {
        "pName",
        "Name",
        "This parameter should point to a C style string that will uniquely identify the SubMix instance by "
        "string name.\n\nIf a Send type of PlugIn wishes to connect to a SubMix by name, then the SubMix name "
        "must be set.\n\nThe name does not have to be set if the SubMix will only be connected to by pointer. If "
        "the constructor parameters are not provided, the SubMix will default to having no name (it will only be "
        "connectable by pointer).\n\nThe same name cannot be used more than once across all the active SubMix "
        "instances. This condition will be asserted on if using the debug version of RWAudioCore, but other "
        "versions will not assert and unexpected behaviour may occur.\n\n",
        "N/A",
        0.0, 0.0, 0.0,
        NULL
    }
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the other tool-side descriptions into the
  run-time description first.
  \return  The description.
*/
// 0x83162718
const PlugInDescToolSide *SubMix::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

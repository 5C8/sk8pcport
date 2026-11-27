// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Route: the route plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions (.data from 0x8447BC24, after
/// the run-time descriptions, in the binary's order) are the last of its data, as this file is the last of the
/// plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/route.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side description of the plug-in type.
PlugInDescToolSide Route::sPlugInDescToolSide =
{
    "The route plug-in allows sending specific channels of a source voiceto same or different channels in a "
    "submix."
};

/// Tool-side descriptions of the parameters (attributes, then event parameters).
ParameterDescToolSide Route::sParameterDescToolSide[] =
{
    {
        "pSubMix",
        "Pointer to SubMix",
        "Should point to a valid SubMix plug-in instance, or NULL if you wish to disconnect from a connected "
        "sub-mix. If a sub-mix is already connected when another request to connect is made again, the first "
        "SubMix will automatically be disconnected. If NULL is specified when there is no active connection, "
        "nothing will happen. As this parameter is a pointer, it is not Sound Artist friendly, as pointers can "
        "only be determined at run-time. Note that the pointer can be used by Sound Artists to disconnect from "
        "SubMixes by always specifying a pointer value of 0.",
        "N/A",
        0.0, 0.0, 0.0,
        NULL
    },
    {
        "sourceChannel",
        "Source channel",
        "Defines the channel in the source from which the routing should begin. Note that channel indexes begin "
        "at 0.",
        "N/A",
        0.0, 0.0, 63.0,
        NULL
    },
    {
        "targetChannel",
        "Target channel",
        "Defines the channel in the destination submix to which the routing happen. Note that channel indexes "
        "start at 0.",
        "N/A",
        0.0, 0.0, 5.0,
        NULL
    },
    {
        "numChannels",
        "Number of channels",
        "Defines the number of channels to route from source to destination.Notice the sum of targetChannel and "
        "numChannels should be equal or less than the number of channels in the destination submix.",
        "N/A",
        0.0, 0.0, 6.0,
        NULL
    }
};

/// Tool-side descriptions of the events.
EventDescToolSide Route::sEventDescToolSide[] =
{
    {
        "EVENT_CONNECTBYPOINTER",
        "ConnectByPointerParams",
        "Connect by pointer",
        "A route may be connected to a sub-mix by specifying the pointer to the SubMix plug-in instance."
    }
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the other tool-side descriptions into the
  run-time description first.
  \return  The description.
*/
// 0x83161360
const PlugInDescToolSide *Route::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, sEventDescToolSide);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

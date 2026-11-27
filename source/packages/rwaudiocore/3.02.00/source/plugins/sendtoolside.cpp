// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Send: the send plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions (.data 0x8447BFBC-0x8447C06F,
/// after the run-time descriptions, in the binary's order) are the last of its data, as this file is the last of the
/// plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side description of the plug-in type.
PlugInDescToolSide Send::sPlugInDescToolSide =
{
    "The Send plugin allows the signal to be bussed out to the specified submix input of another voice. A gain "
    "may be applied to control the mix level going into the submix. The number of output channels from the Send "
    "does not have to match the number of inputs to the SubMix, if they do not match, a fold-down or fold-up will "
    "occur. Sends and SubMixes will disconnect from each other safely and automatically if either disappear due "
    "to their voices being destroyed/etc."
};

/// Tool-side descriptions of the gain attribute and the events' parameters.
ParameterDescToolSide Send::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_SETGAIN",
        "Gain",
        "Gain is specified in linear units. A gain of 1.0 will pass the signal through without modification, a "
        "value of 0.0 will silence the signal, and a value of 2.0 would double the amplitude of the signal. A "
        "value of -0.5 would reduce volume to half and invert the phase of the signal.",
        "linear",
        1.0, 0.0, 1.0,
        NULL
    },
    {
        "pSubMix",
        "Pointer to SubMix",
        "Should point to a valid SubMix plugin instance, or NULL if you wish to disconnect from a connected "
        "submix. If a submix is already connected when another request to connect is made again, the first SubMix "
        "will automatically be disconnected. If NULL is specified when there is no active connection, nothing "
        "will happen. As this parameter is a pointer, it is not Sound Artist friendly, as pointers can only be "
        "determined at run-time. Note that the pointer can be used by Sound Artists to disconnect from SubMixes "
        "by always specifying a pointer value of 0.",
        "N/A",
        0.0, 0.0, 0.0,
        NULL
    },
    {
        "pName",
        "Name",
        "The parameter should point to a C style string which matches the name of a SubMix that is currently "
        "instantiated. This is a sound artist friendly method for connecting to named submixes as names can be "
        "embedded in the sound assets at creation time. For example, a submix can be named \"Reverb\". If the "
        "send will always connect to the reverb engine, it can connect via the \"Reverb\" name. The most common "
        "use will be to connect to the \"Master\" SubMix.",
        "N/A",
        0.0, 0.0, 0.0,
        NULL
    }
};

/// Tool-side descriptions of the events.
EventDescToolSide Send::sEventDescToolSide[] =
{
    {
        "EVENT_CONNECTBYPOINTER",
        "ConnectByPointerParams",
        "Connect by pointer",
        "A send may be connected to a submix by specifying the pointer to the SubMix plugin instance."
    },
    {
        "EVENT_CONNECTBYNAME",
        "ConnectByNameParams",
        "Connect by name",
        "A send may be connected to a submix by specifying the name of the SubMix plugin instance it wishes to "
        "connect to. Note the mastering voice's submix name is \"Master\". To disconnect a send connected by "
        "name, specify a NULL pointer to ConnectByPointer."
    }
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the other tool-side descriptions into the
  run-time description first.
  \return  The description.
*/
// 0x83161B70
const PlugInDescToolSide *Send::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, sEventDescToolSide);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

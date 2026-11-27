// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::VuMeter: the VU meter plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00, vumetertoolside.cpp);
/// GetPlugInDescToolSide is the last of the plug-in's code in its emission run, and the tool-side descriptions
/// (.data 0x8447C880-0x8447CBF3, after the run-time descriptions, in the binary's order) are the last of its data, as
/// this file is the last of the plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/vumeter.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side descriptions of the attributes (RMS, peak and largest peak of each speaker).
ParameterDescToolSide VuMeter::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_GETRMS_FRONTLEFT",
        "rms - Front Left",
        "Running RMS value of the Front Left Channel. Applicable to 1X2, 1X4 and 1X6 panners.",
        "linear",
        1.0, 0.0, 4.0,
        NULL
    },
    {
        "ATTRIBUTE_GETRMS_CENTER",
        "rms - Center",
        "Running RMS value of the Center Channel. Applicable to 1X1 and 1X6 panners.",
        "linear",
        1.0, 0.0, 4.0,
        NULL
    },
    {
        "ATTRIBUTE_GETRMS_FRONTRIGHT",
        "rms - Front Right",
        "Running RMS value of the Front Right Channel. Applicable to 1X2, 1X4 and 1X6 panners.",
        "linear",
        1.0, 0.0, 4.0,
        NULL
    },
    {
        "ATTRIBUTE_GETRMS_REARLEFT",
        "rms - Rear Left",
        "Running RMS value of the Rear Left Channel. Applicable to 1X4 and 1X6 panners.",
        "linear",
        1.0, 0.0, 4.0,
        NULL
    },
    {
        "ATTRIBUTE_GETRMS_REARRIGHT",
        "rms - Rear Right",
        "Running RMS value of the Rear Right Channel. Applicable to 1X4 and 1X6 panners.",
        "linear",
        1.0, 0.0, 4.0,
        NULL
    },
    {
        "ATTRIBUTE_GETRMS_LFE",
        "rms - LFE",
        "Running RMS value of the LFE Channel. Applicable to 1X6 panner only.",
        "linear",
        1.0, 0.0, 4.0,
        NULL
    },
    {
        "ATTRIBUTE_GETPEAK_FRONTLEFT",
        "peak - Front Left",
        "Running peak value of the Front Left Channel. Applicable to 1X2, 1X4 and 1X6 panners.",
        "linear",
        1.0, 0.0, 4.0,
        NULL
    },
    {
        "ATTRIBUTE_GETPEAK_CENTER",
        "peak - Center",
        "Running peak value of the Center Channel. Applicable to 1X1 and 1X6 panners.",
        "linear",
        1.0, 0.0, 4.0,
        NULL
    },
    {
        "ATTRIBUTE_GETPEAK_FRONTRIGHT",
        "peak - Front Right",
        "Running peak value of the Front Right Channel. Applicable to 1X2, 1X4 and 1X6 panners.",
        "linear",
        1.0, 0.0, 4.0,
        NULL
    },
    {
        "ATTRIBUTE_GETPEAK_REARLEFT",
        "peak - Rear Left",
        "Running peak value of the Rear Left Channel. Applicable to 1X4 and 1X6 panners.",
        "linear",
        1.0, 0.0, 4.0,
        NULL
    },
    {
        "ATTRIBUTE_GETPEAK_REARRIGHT",
        "peak - Rear Right",
        "Running peak value of the Rear Right Channel. Applicable to 1X4 and 1X6 panners.",
        "linear",
        1.0, 0.0, 4.0,
        NULL
    },
    {
        "ATTRIBUTE_GETPEAK_LFE",
        "peak - LFE",
        "Running peak value of the LFE Channel. Applicable to 1X6 panner only.",
        "linear",
        1.0, 0.0, 4.0,
        NULL
    },
    {
        "ATTRIBUTE_GETLARGESTPEAK_FRONTLEFT",
        "largest peak - Front Left",
        "Largest peak value of the Front Left Channel. Applicable to 1X2, 1X4 and 1X6 panners.",
        "linear",
        1.0, 0.0, 4.0,
        NULL
    },
    {
        "ATTRIBUTE_GETLARGESTPEAK_CENTER",
        "largest peak - Center",
        "Largest peak value of the Center Channel. Applicable to 1X1 and 1X6 panners.",
        "linear",
        1.0, 0.0, 4.0,
        NULL
    },
    {
        "ATTRIBUTE_GETLARGESTPEAK_FRONTRIGHT",
        "largest peak - Front Right",
        "Largest peak value of the Front Right Channel. Applicable to 1X2, 1X4 and 1X6 panners.",
        "linear",
        1.0, 0.0, 4.0,
        NULL
    },
    {
        "ATTRIBUTE_GETLARGESTPEAK_REARLEFT",
        "largest peak - Rear Left",
        "Largest peak value of the Rear Left Channel. Applicable to 1X4 and 1X6 panners.",
        "linear",
        1.0, 0.0, 4.0,
        NULL
    },
    {
        "ATTRIBUTE_GETLARGESTPEAK_REARRIGHT",
        "largest peak - Rear Right",
        "Largest peak value of the Rear Right Channel. Applicable to 1X4 and 1X6 panners.",
        "linear",
        1.0, 0.0, 4.0,
        NULL
    },
    {
        "ATTRIBUTE_GETLARGESTPEAK_LFE",
        "largest peak - LFE",
        "Largest peak value of the LFE Channel. Applicable to 1X6 panner only.",
        "linear",
        1.0, 0.0, 4.0,
        NULL
    }
};

/// Tool-side description of the event.
EventDescToolSide VuMeter::sEventDescToolSide[] =
{
    {
        "EVENT_RESET",
        NULL,
        "Reset",
        "This event clears all present attributes."
    }
};

/// Tool-side description of the plug-in type.
PlugInDescToolSide VuMeter::sPlugInDescToolSide =
{
    "The vumeter plug-in provides information on the signal strength for all speakers, including running RMS and "
    "peak values, and largest peaks ever recorded. These are maintained until the RESET event is issued."
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the other tool-side descriptions into the
  run-time description first.
  \return  The description.
*/
// 0x831636C0
const PlugInDescToolSide *VuMeter::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, sEventDescToolSide);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

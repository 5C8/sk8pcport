// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SampleCapture: the sample capture plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions (.data 0x8447BE00-0x8447BF13,
/// after the run-time descriptions, in the binary's order) are the last of its data, as this file is the last of the
/// plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/samplecapture.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side descriptions of the EVENT_START parameters. The binary has five entries against six run-time
/// parameters (none for ATTRIBUTE_ISRECORDING, so RegisterParameterDescToolSide links them off by one and the last
/// parameter past the array); kept as in the binary.
/// The empty help and unit strings are the binary's.
ParameterDescToolSide SampleCapture::sParameterDescToolSide[] =
{
    {
        "samplingRate",
        "Sampling rate",
        "This parameter specifies the rate at which sampling will occur during recording.",
        "N/A",
        48000.0, 22050.0, 192000.0,
        NULL
    },
    {
        "numChannels",
        "Number of channels",
        "",
        "",
        2.0, 1.0, 6.0,
        NULL
    },
    {
        "samplingFormat",
        "Format of samples",
        "",
        "",
        2.0, 1.0, 6.0,
        NULL
    },
    {
        "callback",
        "Callback to which to return recorded samples",
        "",
        "",
        0.0, 0.0, 0.0,
        NULL
    },
    {
        "userData",
        "Client-use data returned in callback",
        "",
        "",
        0.0, 0.0, 0.0,
        NULL
    }
};

/// Tool-side descriptions of the events.
EventDescToolSide SampleCapture::sEventDescToolSide[] =
{
    {
        "EVENT_START",
        "StartParams",
        "Start",
        "The start event tells the SampleCapture plug-in to begin recording samples and returning them to the "
        "client."
    },
    {
        "EVENT_STOP",
        NULL,
        "Stop",
        "This event will stop the SampleCapture plug-in from recording samples and returning them to the client "
        "through the callback."
    }
};

/// Tool-side description of the plug-in type.
PlugInDescToolSide SampleCapture::sPlugInDescToolSide =
{
    "The SampleCapture plug-in will record the audio samples and return them to the client through a callback. It "
    "can be inserted into any voice although it's primarily useful for recording complete mixes through "
    "installation in the master voice.\n\nAs the SampleCapture plug-in is of PLUGINTYPE_STANDARD, it cannot be "
    "inserted before such plug-ins as the SndPlayer, Rechannel, Resample, or TimeStretch.\n\nWhen the START event "
    "is called, sample recording commences. Callbacks will start occurring every time the SampleCapture plug-in "
    "has processed a frame of samples. When STOP is called, sample recording terminates and a final callback will "
    "be made with any remaining data. "
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the other tool-side descriptions into the
  run-time description first.
  \return  The description.
*/
// 0x83161908
const PlugInDescToolSide *SampleCapture::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, sEventDescToolSide);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

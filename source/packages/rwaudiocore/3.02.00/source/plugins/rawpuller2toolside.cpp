// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::RawPuller2: the raw data puller plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions (.data from 0x8447B7C4, after
/// the run-time descriptions, in the binary's order) are the last of its data, as this file is the last of the
/// plug-in's files in the bulk unit's alphabetical order.
/// No later version has RawPuller2: the file name is a reconstruction (UNPROVEN, see rawpuller2.cpp).

#include "rw/audio/core/plugins/rawpuller2.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side description of the plug-in type.
PlugInDescToolSide RawPuller2::sPlugInDescToolSide =
{
    "The RawPuller plug-in allows playing back raw data provided by the user, in the order they are submitted, "
    "via a user-defined callback function. \n\nWhen active, the RawPuller will issue the callback to ask users "
    "for an amount of data to process.  It is also allowed to call the START or STOP events in the callback.  "
    "Please ensure, like in other callback functions, to not spend more than a few milliseconds in this callback, "
    "or else the RWAudioCore mixer would be starved."
};

/// Tool-side descriptions of the parameters (attributes, then event parameters).
ParameterDescToolSide RawPuller2::sParameterDescToolSide[] =
{
    {
        "numChannels",
        "Number of channels",
        "Defines the number of channels in the raw data. Rechanneling is done if this numChannels does not match "
        "the number of channels in subsequent components in the chain. ",
        "N/A",
        0.0, 0.0, 100000.0,
        NULL
    },
    {
        "sampleRate",
        "Sample rate",
        "Specifies the sample rate of the data. If this sample rate differs from the one in subsequent components "
        "in the chain, internal resampling will be done.",
        "hz",
        44100.0, 22050.0, 48000.0,
        NULL
    },
    {
        "pContext",
        "Context pointer",
        "Pointer to the context returned to the user when the callback function is triggered.",
        "N/A",
        0.0, 0.0, 0.0,
        NULL
    },
    {
        "pPullCallback",
        "Pull Callback",
        "Pointer to the user-defined callback function used to feed data into the RawPuller plug-in. Users can "
        "call START or STOP events in this  callback, provided the RWAudioCore mutex is locked.  Upon triggering, "
        "users must provide all the sample data the plug-in asked for, and the return value should be true; if no "
        "sample data is given, then it should return false. Users must ensure to spend no more than a few "
        "milliseconds in the callback, or the RWAudioCore mixer will starve and possibly crash.  Ideally the "
        "callback should be used only to provide data, and all data decoding and manipulation are done offline. "
        "\n\nWhen issued, the callback will tell users how many frames are needed (numSamples), and the current "
        "pitch in the mixer (pitch).  Users are responsible to obtain the actual number of samples needed by "
        "taking into account the pitch, and provide the requested numSamples number of frames via the pDest "
        "parameter. \n\n The sample data provided to pDest must be floats, in block format as described in \\ref "
        "p_ChannelSupport \"Channel Support\". The nominal values for the sample data should be in the range of "
        "-1.0f..1.0f, which is the standard range used by all RWAudioCore PlugIns. Values outside this range will "
        "be clamped in the final mix stage if they are still out of range at that point, and values that are "
        "exceedingly large (for example +-100000) may trigger assertions as it is expected these values are not "
        "correct.",
        "N/A",
        0.0, 0.0, 0.0,
        NULL
    }
};

/// Tool-side descriptions of the events.
EventDescToolSide RawPuller2::sEventDescToolSide[] =
{
    {
        "EVENT_PLAY",
        "PlayParams",
        "Play",
        "The play event starts the RawPuller plugin, allowing samples to be played via the user callback.  The "
        "user is responsible for providing the data requested, guarantee playback kickoff accuracy (insert "
        "silence at the start if necessary), playback declicking, and track playback progress themselves. \n\n "
        "The PlayParams parameter must be used to inform the RawPuller what data to expect.  The data sample rate "
        "and number of channels must be those of the input data, and the vector to the callback function to feed "
        "input data must be provided. The optional pContext pointer can also be used, and will have the same "
        "value as the one found in the callback function.\n\nThe Play event is asynchronous, meaning any output "
        "attributes the RawPuller supports will not be immediately updated to reflect the new state of the "
        "SndPlayer. "
    },
    {
        "EVENT_STOP",
        NULL,
        "Stop",
        "This event will stop the current playback. Just like the Stop event, the Stop event is also "
        "asynchronous, so the attributes will not be updated until it is processed, which will typically happen "
        "within 20 milliseconds. "
    }
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the other tool-side descriptions into the
  run-time description first.
  \return  The description.
*/
// 0x831607C8
const PlugInDescToolSide *RawPuller2::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, sEventDescToolSide);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SinePlayer: the sine player plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions (.data 0x8447C0F8-0x8447C17B,
/// after the run-time descriptions, in the binary's order) are the last of its data, as this file is the last of the
/// plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/sineplayer.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side descriptions of the frequency attribute and the EVENT_PLAY parameter.
ParameterDescToolSide SinePlayer::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_SETFREQUENCY",
        "frequency",
        "The frequency determines at what pitch the sine wave is generated at.\n\nIt is specified in hertz, for "
        "example 440.0f is Middle A.\n\nIf the pitch will be modulated, it may be preferable to modulate this "
        "frequency attribute instead of the Resampler PlugIn pitch as the sine wave generation will be pure. The "
        "resampler will introduce resampling noise.",
        "hz",
        440.0, 0.0, 24000.0,
        NULL
    },
    {
        "startTime",
        "Start time",
        "The start time can be used to determine when the sine wave will begin generating output. The resolution "
        "of the start time is sample accurate.\n\nTo trigger starting of a sample in the future, first obtain the "
        "current system time from rw::audio::core::System::GetTime(), and then add how many seconds in the future "
        "you want the sine wave to begin generation at to the system time.\n\nIf startTime values less than the "
        "current system time are encountered, the sine wave will begin generating without any delay. A value of "
        "0.0 will always play the sample as soon as possible.",
        "seconds",
        0.0, 0.0, 1000000000.0,
        NULL
    }
};

/// Tool-side descriptions of the events.
EventDescToolSide SinePlayer::sEventDescToolSide[] =
{
    {
        "EVENT_PLAY",
        "PlayParams",
        "Play",
        "The Play event will begin generation of the sine wave at the specified start time with the currently set "
        "playback frequency."
    },
    {
        "EVENT_STOP",
        NULL,
        "Stop",
        "The Stop event will cease generation of the sine wave."
    }
};

/// Tool-side description of the plug-in type.
PlugInDescToolSide SinePlayer::sPlugInDescToolSide =
{
    "The SinePlayer plug-in allows a sine wave to be generated.\n\nThe sine wave will be generated with 0 dB (+/- "
    "1.0f sample data output) as the peak value."
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the other tool-side descriptions into the
  run-time description first.
  \return  The description.
*/
// 0x83161E00
const PlugInDescToolSide *SinePlayer::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, sEventDescToolSide);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

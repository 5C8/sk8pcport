// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::AiffWriter: the AIFF writer plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions are the last of its data,
/// as this file is the last of the plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/aiffwriter.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side description of the event parameters.
ParameterDescToolSide AiffWriter::sParameterDescToolSide[] =
{
    {
        "pFileName",
        "File name",
        "This parameter specifies which file to write the AIFF to. If the file already exists, it will be "
        "overwritten.\n\nNote the file path must be appropriately specified for use with the ANSI fwrite() API on the "
        "platform being used. PS3 for example should specify the /app_home/ device or similar. Xbox 360 should "
        "specify a valid path on the D: drive or similar.",
        "N/A",
        0.0, 0.0, 0.0,
        NULL
    }
};

/// Tool-side description of the events.
EventDescToolSide AiffWriter::sEventDescToolSide[] =
{
    {
        "EVENT_START",
        "StartParams",
        "Start",
        "The start event tells the AiffWriter to begin writing samples to the specified AIFF file."
    },
    {
        "EVENT_STOP",
        NULL,
        "Stop",
        "This event will stop the AiffWriter from writing to the AIFF file and finalize the AIFF file in order to "
        "make it a valid AIFF."
    }
};

/// Tool-side description of the plug-in type.
PlugInDescToolSide AiffWriter::sPlugInDescToolSide =
{
    "The AiffWriter will write the audio signal to an AIFF file at the point the AiffWriter plugin is inserted "
    "at.\n\nThis plugin is primarily useful as a debugging aid. The audio signal can be captured at various points "
    "along the RWAC mixer signal paths (e.g. on the mastering voice before the Dac, or after the Resample plugin on a "
    "voice using a SndPlayer). If crackling is being introduced somewhere in the signal path the AiffWriter can be "
    "moved around until the plugin that causes the crackling is found. As the AiffWriter is of PLUGINTYPE_STANDARD, "
    "it cannot be inserted before such plugins as a SndPlayer, Rechannel, Resample, or TimeStretch.\n\nAs this plugin "
    "is primarily meant for debugging, it is not recommended to use it in shipping games at this time, as it is not "
    "implemented in an efficient manner. The synchronous nature of the ANSI file writing calls used here makes it "
    "quite possible the RWAC audio thread will be stalled and a buffer underrun will occur (crackling audio). The "
    "chance of this happening is likely going to depend on what device is being written to.\n\nBefore the sample "
    "data is written, it is hard clipped. If a loud signal was coming in, you will most likely see hard "
    "clipping.\n\nWhen the START event is called, the AIFF file header is written out. The AIFF file is then "
    "appended to each time the plugin processes the sample data. When STOP is called, the AIFF file header is updated "
    "with the correct number of samples. If the AiffWriter plugin is not stopped or released gracefully, then the "
    "header will not be updated, and the AIFF file will likely appear corrupt."
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the parameters' and events' tool-side
  descriptions into the run-time description first.
  \return  The description.
*/
// 0x8315BE98
const PlugInDescToolSide *AiffWriter::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, sEventDescToolSide);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

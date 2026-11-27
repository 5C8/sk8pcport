// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::MatrixPanner: the matrix panner plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions (.data from 0x8447AAB0, after
/// the run-time descriptions, in the binary's order) are the last of its data, as this file is the last of the
/// plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/matrixpanner.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side descriptions of the parameters (attributes, then event parameters).
ParameterDescToolSide MatrixPanner::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_SETGAIN_FRONTLEFT",
        "Gain - Front Left",
        "Controls the Front Left Gain of the matrix panner. Applicable to all 1X2, 1X4 and 1X6 panners.",
        "linear",
        1.0, 0.0, 1.0,
        NULL
    },
    {
        "ATTRIBUTE_SETGAIN_CENTER",
        "Gain - Center",
        "Controls the Center Gain of the matrix panner. Applicable to 1X6 panner only.",
        "linear",
        1.0, 0.0, 1.0,
        NULL
    },
    {
        "ATTRIBUTE_SETGAIN_FRONTRIGHT",
        "Gain - Front Right",
        "Controls the Front Right Gain of the matrix panner. Applicable to all 1X2, 1X4 and 1X6 panners.",
        "linear",
        1.0, 0.0, 1.0,
        NULL
    },
    {
        "ATTRIBUTE_SETGAIN_REARLEFT",
        "Gain - Rear Left",
        "Controls the Rear Left Gain of the matrix panner. Applicable to 1X4 and 1X6 panners.",
        "linear",
        1.0, 0.0, 1.0,
        NULL
    },
    {
        "ATTRIBUTE_SETGAIN_REARRIGHT",
        "Gain - Rear Right",
        "Controls the Rear Right Gain of the matrix panner. Applicable to 1X4 and 1X6 panners.",
        "linear",
        1.0, 0.0, 1.0,
        NULL
    },
    {
        "ATTRIBUTE_SETGAIN_LFE",
        "Gain - LFE",
        "Controls the LFE Gain of the matrix panner. Applicable to 1X6 panner only.",
        "linear",
        1.0, 0.0, 1.0,
        NULL
    }
};

/// Tool-side description of the plug-in type.
PlugInDescToolSide MatrixPanner::sPlugInDescToolSide =
{
    "The matrixpanner plug-in is used to place a mono sound source on multiple speakers, where each speaker has a "
    "separate gain controller.  The objective is to create a sense of placement relative to the game player when "
    "playing sounds. The gain levels should be specified from 0.0 to 1.0.  Negative values are allowed to invert "
    "the signal.  At present, the only configurations supported are 1X2, 1X4 and 1X6. "
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the other tool-side descriptions into the
  run-time description first.
  \return  The description.
*/
// 0x8315DB68
const PlugInDescToolSide *MatrixPanner::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

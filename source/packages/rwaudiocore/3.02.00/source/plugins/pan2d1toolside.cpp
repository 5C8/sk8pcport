// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Pan2D1: the 2D multi-channel panner plug-in's tool-side description. rwaudiocore.lib shipped
/// without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj). The Skate 2 PDB file list
/// names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide is the last of the plug-in's
/// code in its emission run, and the tool-side descriptions (.data from 0x8447B19C, the file-static enumeration first,
/// after the run-time descriptions, in the binary's order) are the last of its data, as this file is the last of the
/// plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/pan2d1.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Members of the NormalizationMode enumeration (Pan2D1::NormalizationMode; file static, no symbol).
static EnumMemberDesc sNormalizationModeEnumMemberDesc[] =
{
    {
        "NORMALIZATIONMODE_UNIT",
        "None",
        "This value indicates that normalization only occurs per channel. Contributions of individual channels "
        "are added.",
        Pan2D1::NORMALIZATIONMODE_UNIT
    },
    {
        "NORMALIZATIONMODE_NUM_INPUT_CHANNELS",
        "Num Input Channels",
        "This value indicates that the input channels contain correlated wave-forms, and that the sum of "
        "contributions from individual input channels is scaled by 1/N, where N is the number of channels.",
        Pan2D1::NORMALIZATIONMODE_NUM_INPUT_CHANNELS
    },
    {
        "NORMALIZATIONMODE_SQRT_NUM_INPUT_CHANNELS",
        "Square Root Num Input Channels",
        "This value indicates that the input channels contain uncorrelated wave-forms, and that the sum of "
        "contributions from individual input channels is scaled by 1/sqrt(N), where N is the number of channels.",
        Pan2D1::NORMALIZATIONMODE_SQRT_NUM_INPUT_CHANNELS
    }
};

/// The NormalizationMode enumeration (file static, no symbol).
static EnumDesc sNormalizationModeEnumDesc =
{
    "NormalizationMode",
    "NormalizationMode specifies how the output channel gains are scaled in the case of multiple input channels.",
    Pan2D1::NORMALIZATIONMODE_MAX,
    sNormalizationModeEnumMemberDesc
};

/// Tool-side description of the plug-in type.
PlugInDescToolSide Pan2D1::sPlugInDescToolSide =
{
    "The pan2d plug-in allows for panning of a signal, with speakers pre-positioned at fixed locations on the "
    "edge of the circle according to the number of output channels. The power will be distributed between the "
    "speakers based on an panangle, pandistance, pansize, and pantwist relative to the listeners position at the "
    "center of the circle.\n\nFor quad and 5.1 configurations, it is possible to over-ride the front and rear "
    "speaker geometry. By default the front speakers are set 45 degrees from front center, and the rear speakers "
    "are 135 degrees from front center (the front and rear speakers are equidistant in this configuration. The "
    "equidistant relationship provides some nice benefits when rotating multi-channel content around in circle, "
    "as it means a stereo image with 90 degree separation can be rotated to emanate from any two speakers without "
    "bleeding of the image.\n\nOn the other hand, it is suggested that most home theater configurations are set "
    "up with a geometry of 30/110 (front/rear). This would be another common geometry configuration to over-ride "
    "the panner to. The geometry of the panner can be over-ridden once in game code by calling "
    "rw::audio::core::Pan2D1::SetDefaultFrontSpeakerAngle() and "
    "rw::audio::core::Pan2D1::SetDefaultRearSpeakerAngle(). The geometry can also be over-ridden on a per panner "
    "instance basis by setting angles as parameters in the constructor to the panner.\n\nFor stereo "
    "configurations, the speakers will always be placed 90 degrees from front center. This is not "
    "adjustable.\n\nFor 5.1 configurations, the center speaker level can also be controlled."
};

/// Tool-side descriptions of the parameters (attributes, then event parameters).
ParameterDescToolSide Pan2D1::sParameterDescToolSide[] =
{
    {
        "frontAngle",
        "Front angle",
        "Defines the location, in angles, of the front left and right speakers, with respect to the direct center "
        "(0 degrees). Must be the same for both front left and front right. This will always override the "
        "default. ",
        "degrees",
        45.0, 1.0, 89.0,
        NULL
    },
    {
        "rearAngle",
        "Rear angle",
        "Defines the location, in angles, of the rear left and right speakers, with respect to the direct center "
        "(0 degrees). Must be the same for both rear left and rear right. This will always override the default. ",
        "degrees",
        135.0, 91.0, 179.0,
        NULL
    },
    {
        "normalizationMode",
        "Normalization mode",
        "Enumeration indicating the normalization technique to use when normalizing between input channels. "
        "'UNIT' implies that normalization only occurs per channel, and that the contributions of individual "
        "input channels are added. 'NUM_INPUT_CHANNELS' implies that the input channels contain correlated "
        "wave-forms, and that the sum of contributions from individual input channels is scaled by 1/N, where N "
        "is the number of channels. 'SQRT_NUM_INPUT_CHANNELS' implies that the input channels contain "
        "uncorrelated wave-forms, and that the sum of contributions from individual input channels is scaled by "
        "1/sqrt(N), where N is the number of channels.",
        "N/A",
        2.0, 0.0, 2.0,
        &sNormalizationModeEnumDesc
    },
    {
        "ATTRIBUTE_SETPANANGLE",
        "Pan angle",
        "Controls the direction that the sound is coming from. The direction increases clockwise from zero "
        "(straight ahead) to 360 degrees.",
        "degrees",
        0.0, 0.0, 360.0,
        NULL
    },
    {
        "ATTRIBUTE_SETPANDISTANCE",
        "Pan distance",
        "Controls the distance of the sound source from the listener (in the direction of 'Pan Angle'). When the "
        "distance is zero, the sound is evenly distributed around the listener.",
        "N/A",
        1.0, -1000.0, 1000.0,
        NULL
    },
    {
        "ATTRIBUTE_SETPANSIZE",
        "Pan size",
        "For multi-channel inputs, controls the distance of the input channels from the sound location (the "
        "position described by 'Pan Angle' and 'Pan Distance'). Input channels use the same angular orientation "
        "as the speakers (controlled by 'Front Angle' and 'Rear Angle'), with the distance from the sound "
        "location controlled by 'Pan Size'.",
        "N/A",
        1.0, 0.0, 1000.0,
        NULL
    },
    {
        "ATTRIBUTE_SETPANTWIST",
        "Pan twist",
        "For multi-channel inputs, controls the rotation of the input channels about the sound location (sound "
        "location is described by 'Pan Angle' and 'Pan Distance').  Pantwist increases clockwise from zero "
        "(straight ahead) to 360 degrees.",
        "degrees",
        0.0, 0.0, 360.0,
        NULL
    },
    {
        "ATTRIBUTE_SETCENTERLEVEL",
        "Center level",
        "For 5.1 sound, controls the level of the center speaker. As the value is decreased from one, the left "
        "and right speakers will gradually take over from the center, until it becomes completely silent at level "
        "zero.",
        "linear",
        1.0, 0.0, 1.0,
        NULL
    },
    {
        "ATTRIBUTE_SETMAINLEVEL",
        "Main level",
        "Controls the level of the main signal going into all speakers, excluding LFE. ",
        "linear",
        1.0, 0.0, 1.0,
        NULL
    },
    {
        "ATTRIBUTE_SETLFELEVEL",
        "LFE level",
        "For 5.1 sound, controls the level of the LFE speaker. This is the companion of Main Level control. ",
        "linear",
        0.0, 0.0, 1.0,
        NULL
    }
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the other tool-side descriptions into the
  run-time description first.
  \return  The description.
*/
// 0x8315F608
const PlugInDescToolSide *Pan2D1::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Pan2D: the 2D surround panner plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions (.data from 0x8447B3C0, after
/// the run-time descriptions, in the binary's order) are the last of its data, as this file is the last of the
/// plug-in's files in the bulk unit's alphabetical order.
/// No later version has Pan2D: the file name is a reconstruction (UNPROVEN, see pan2d.cpp).

#include "rw/audio/core/plugins/pan2d.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side descriptions of the parameters (attributes, then event parameters).
ParameterDescToolSide Pan2D::sParameterDescToolSide[] =
{
    {
        "frontAngle",
        "Front angle",
        "Defines the location, in angles, of the front left and right speakers, with respect to the direct center "
        "(0 degrees).  Must be the same for both front left and front right. This will always override the "
        "default. ",
        "N/A",
        45.0, 1.0, 90.0,
        NULL
    },
    {
        "rearAngle",
        "Rear angle",
        "Defines the location, in angles, of the rear left and right speakers, with respect to the direct center "
        "(0 degrees). Must be the same for both rear left and rear right. This will always override the default. ",
        "N/A",
        135.0, 91.0, 179.0,
        NULL
    },
    {
        "ATTRIBUTE_SETAZIMUTH",
        "Azimuth",
        "Controls the direction that the sound is coming from. The direction increases clockwise from zero "
        "(straight ahead) to 360 degrees.",
        "degrees",
        0.0, 0.0, 360.0,
        NULL
    },
    {
        "ATTRIBUTE_SETRADIUS",
        "Radius",
        "Controls the position of the sound within the unit circle. A radius of one positions the sound on the "
        "circle and provides the sharpest results. As the radius is decreased, the sound becomes progressively "
        "more diffuse until it reaches zero, at which point it will be evenly distributed around the listener.",
        "N/A",
        1.0, 0.0, 1.0,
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

/// Tool-side description of the plug-in type.
PlugInDescToolSide Pan2D::sPlugInDescToolSide =
{
    "The pan2d plug-in allows for panning of a signal within a unit circle, with speakers pre-positioned at fixed "
    "locations on the edge or the circle according to the number of output channels. The power will be "
    "distributed between the speakers based on an azimuth and radius relative to the listeners position at the "
    "center of the circle.\n\nFor quad and 5.1 configurations, it is possible to over-ride the front and rear "
    "speaker geometry. By default the front speakers are set 45 degrees from front center, and the rear speakers "
    "are 135 degrees from front center (the front and rear speakers are equidistant in this configuration. The "
    "equidistant relationship provides some nice benefits when rotating multi-channel content around in circle, "
    "as it means a stereo image with 90 degree separation can be rotated to emanate from any two speakers without "
    "bleeding of the image.\n\nOn the other hand, it is suggested that most home theater configurations are set "
    "up with a geometry of 30/110 (front/rear). This would be another common geometry configuration to over-ride "
    "the panner to. The geometry of the panner can be over-ridden once in game code by calling "
    "rw::audio::core::Pan2D::SetDefaultFrontSpeakerAngle() and "
    "rw::audio::core::Pan2D::SetDefaultRearSpeakerAngle(). The geometry can also be over-ridden on a per panner "
    "instance basis by setting angles as parameters in the constructor to the panner.\n\nFor stereo "
    "configurations, the speakers will always be placed 90 degrees from front center. This is not "
    "adjustable.\n\nFor 5.1 configurations, the center speaker level can also be controlled."
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the other tool-side descriptions into the
  run-time description first.
  \return  The description.
*/
// 0x8315FFD8
const PlugInDescToolSide *Pan2D::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ReverbModel1: the algorithmic reverb plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions (.data from 0x8447BAD0, after
/// the run-time descriptions, in the binary's order) are the last of its data, as this file is the last of the
/// plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/reverbmodel1.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side descriptions of the parameters (attributes, then event parameters).
ParameterDescToolSide ReverbModel1::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_SETREVERBTIME",
        "Reverb time",
        "This attribute specifies the reverberation time in seconds. It is a measure of the time it takes the "
        "reverberation of a given sound to decay. Longer times would, for example, tend to be associated with "
        "highly reflective walls or surfaces. A value of 0 results in turning the reverb off, and stopping audio "
        "output from the associated voice. The minimum non-zero reverb time is 0.366 seconds, and values between "
        "this and 0 are clamped to it (0.366). ",
        "seconds",
        0.0, 0.366, 5.0,
        NULL
    },
    {
        "ATTRIBUTE_SETSPACESIZE",
        "Space size",
        "This attribute specifies the size of the reverberant space via the setting of the average linear "
        "dimension of that space (in meters). The simplest example is that of a square room, in which case the "
        "space size would be specified as the distance between opposite walls. More complex geometries should be "
        "estimated by determining the average distance between pairs of opposing reflecting surfaces. ",
        "meters",
        15.0, 2.0, 80.0,
        NULL
    },
    {
        "ATTRIBUTE_SETBRIGHTNESS",
        "Brightness",
        "This attribute allows for the adjustment of the perceived brightness of the reverb. By increasing the "
        "brightness, the reverberated signal will retain proportionally higher frequency components. This is "
        "achieved by increasing the cutoff frequency of each lowpass filter in the comb filter feedback loop. By "
        "selecting a brightness of 1 (the default), the frequency content of the reverb will be matched with that "
        "defined by the model. It is recommended that this default normally be used. However, tweaking of this "
        "parameter may be useful to emulate effects such as the humidity of the environment (i.e., higher "
        "humidity corresponds to a less bright sound, since the moisture absorbs higher frequencies). ",
        "N/A",
        1.0, 0.0, 100.0,
        NULL
    }
};

/// Tool-side description of the plug-in type.
PlugInDescToolSide ReverbModel1::sPlugInDescToolSide =
{
    "The ReverbModel1 plug-in is a parameterized model-based reverberator that allows some user control of the "
    "size and characteristics of a reverberant space.  Each instance takes in a single (mono) source, and fans "
    "out a reverberated spatialized signal to the selected number of output channels (except the LFE in 6 channel "
    "case). The reverberator is comprised of 6 parallel comb filters followed by a series allpass filter. A "
    "degree of spatialization is achieved by using slightly different parameters for the allpass on one output "
    "channel versus another. Control over the reverb is achieved via 3 parameters: the reverb space size, "
    "reverberation time, and brightness. Each of these is associated with an attribute, and described "
    "there.\n\nSince the ReverbModel1 PlugIn will tend to be used as a global effect, it is configured so that it "
    "will return nothing when turned off (ATTRIBUTE_SETREVERBTIME = 0). In other words, the voice that the "
    "ReverbModel1 PlugIn resides in will not produce audio output to the voice(s) it feeds in this case. "
    "Normally, a separate parallel path would exist that persists even when the reverb is off, providing the dry, "
    "non-reverberated audio signal. "
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the other tool-side descriptions into the
  run-time description first.
  \return  The description.
*/
// 0x83161248
const PlugInDescToolSide *ReverbModel1::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

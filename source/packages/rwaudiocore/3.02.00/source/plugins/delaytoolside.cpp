// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Delay: the delay plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions are the last of its data,
/// as this file is the last of the plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/delay.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side description of the plug-in type.
PlugInDescToolSide Delay::sPlugInDescToolSide =
{
    "The Delay plug-in allows for the application of delay to the audio signal. This delay can be applied with a "
    "variable amount of feedback, ranging from no feedback (0) to near full feedback (0.99). The delay amount is "
    "specified in seconds, and a delay of 0 turns the plug-in off. The plug-in allows for dynamically changing the "
    "delay time and feedback amount by smoothly cross fading from one set of parameters to another. This cross fade "
    "currently occurs over a 128 sample period. In the case where a larger buffer is required due to an increased "
    "delay time, the plug-in will allocate a larger buffer and seamlessly transfer the existing buffered data to it. "
    "It will not start the cross fade until this new larger buffer has filled up the new sample locations, which is "
    "the time difference between the new delay time and that supported by the previous buffer size. The buffer will "
    "not be resized when a smaller delay time is requested, though this does not effect the delay itself, only how "
    "much buffer it is using. Use of the delay with a moderate amount of feedback and appropriate delay will produce "
    "an echo effect. Use of the delay without feedback might be useful to adjust the relative timing between "
    "different voices in the mix, or to produce a single echo relative to the dry signal path."
};

/// Tool-side descriptions of the constructor parameter and the attributes.
ParameterDescToolSide Delay::sParameterDescToolSide[] =
{
    {
        "maxDelaySeconds",
        "Max Delay Time",
        "This attribute specifies the anticipated maximum delay amount in seconds. The value can be set by the user "
        "to force the plugin to allocate sufficient memory during initialisation. It should be set to the highest "
        "value that ATTRIBUTE_SETDELAYTIME will be set to during the lifetime of the plugin.\n\nIf the user does not "
        "specify this amount, or if ATTRIBUTE_SETDELAYTIME exceeds this amount at any time, then the plugin will "
        "re-allocate its buffers when it needs to, which users may wish to avoid for efficiency.",
        "seconds",
        0.0, 0.0, 5.0,
        NULL
    },
    {
        "ATTRIBUTE_SETDELAYTIME",
        "Delay Time",
        "This attribute specifies the delay amount in seconds. The delay is in the feedforward path of the plug-in, "
        "and as such all audio passing through the plug-in will be delayed by this amount.",
        "seconds",
        0.0, 0.0, 5.0,
        NULL
    },
    {
        "ATTRIBUTE_SETFEEDBACK",
        "Feedback",
        "This attribute specifies the feedback coefficient of the plug-in. It can range from -0.99 through to 0.99. "
        "While there is some difference in effect between a positive and negative gain of the same magnitude "
        "(positive has a pole at DC, and therefore a larger DC gain), in practice it is unlikely that there will be "
        "much of a discernable difference.",
        "N/A",
        0.0, -0.99, 0.99,
        NULL
    }
};

/**
  \brief Links the tool-side descriptions of the plug-in type and its parameters into the run-time ones.
  \return  The tool-side description of the plug-in type.
*/
// 0x8315C958
const PlugInDescToolSide *Delay::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

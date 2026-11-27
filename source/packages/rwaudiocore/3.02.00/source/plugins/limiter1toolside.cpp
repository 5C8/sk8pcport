// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Limiter1: the limiter plug-in's tool-side description (the channel mode enumeration, attributes
/// and help).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions (.data 0x8447A6E8-0x8447A7AB,
/// after limiter1.cpp's run-time descriptions) are the last of its data, as this file is the last of the plug-in's
/// files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/limiter1.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Members of the ChannelMode enumeration (Limiter1::ChannelMode).
EnumMemberDesc Limiter1::sChannelModeEnumMemberDesc[] =
{
    {
        "CHANNELMODE_INDEPENDENT",
        "Independent",
        "This value indicates that the limiter should treat each channel separately when performing compression. ",
        CHANNELMODE_INDEPENDENT
    },
    {
        "CHANNELMODE_GROUPED",
        "Grouped",
        "This value indicates that the limiter should treat the channels as a group, and apply the gain that is "
        "smallest across all channels at any given time. ",
        CHANNELMODE_GROUPED
    }
};

/// The ChannelMode enumeration.
EnumDesc Limiter1::sChannelModeEnumDesc[] =
{
    {
        "ChannelMode",
        "ChannelMode specifies how the limiter channel gain should be applied in the multi-channel case.",
        CHANNELMODE_MAX,
        Limiter1::sChannelModeEnumMemberDesc
    }
};

/// Tool-side descriptions of the attributes (threshold, release time, channel mode).
ParameterDescToolSide Limiter1::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_SETTHRESHOLD",
        "Threshold",
        "This attribute specifies the value in dB that the signal mean magnitude must reach before the limiter "
        "turns on. An off threshold that is slightly less than this, to achieve some hysteresis, is set "
        "automatically to trigger turning the limiter off. Since this limiter threshold must be exceeded by the "
        "signal mean magnitude, in order to ensure that signal peaks that exceed the mean are also compressed, a "
        "threshold that is much lower than those peaks should be selected. A value greater than or equal to 20.0 "
        "dB will turn the limiter off completely, though any value greater than the expected local mean magnitude "
        "signal level will also result in no limiting (e.g., if the mean signal level never exceeds -2.0 dB "
        "(~0.8), a threshold of 0 or -1 dB will result in the limiter always being off).",
        "dB",
        20.0, -120.0, 12.0,
        NULL
    },
    {
        "ATTRIBUTE_SETRELEASETIME",
        "Release time",
        "This attribute allows for the specification of the time in seconds over which the limiter turns off, "
        "given that the mean magnitude of the input has dropped below the (off) threshold. The sustain of certain "
        "limiters can be achieved by a longer release time. ",
        "seconds",
        0.1, 0.0, 10.0,
        NULL
    },
    {
        "ATTRIBUTE_SETCHANNELMODE",
        "Channel mode",
        "This attribute allows for specification of how the limiter will behave in a multi-channel case (the "
        "norm). If grouped operation is specified, the channel with the lowest current gain will have its gain "
        "applied to all channels. This will normally be the channel with the highest signal level, but given "
        "attack and release times, and the time constant of the lowpass filter doing the averaging, it could "
        "occasionally be a different channel. Use of this mode allows for the preservation of the multi-channel "
        "image, since whenever gain is applied, the gain value applied will be the same across all channels. This "
        "mode is the default. If independent mode is selected, each channel will use a gain based solely on that "
        "channels mean magnitude. This mode might be useful if the user simply wants to compress when it is "
        "warrented, on a channel-by-channel basis. ",
        "N/A",
        1.0, 0.0, 1.0,
        Limiter1::sChannelModeEnumDesc
    }
};

/// Tool-side description of the plug-in type.
PlugInDescToolSide Limiter1::sPlugInDescToolSide =
{
    "The Limiter1 plug-in provides a means for limiting the signal level.  When the mean magnitude of the signal "
    "exceeds some settable threshold, a gain term is applied to the signal to reduce the overall amplitude. This "
    "gain will cut in quickly, over a fixed attack time of 50 milliseconds (TBD if we need to change this). The "
    "gain will be fully released when the mean magnitude is below the threshold (including hysteresis) for a user "
    "specified release time. The gain amount is based on a fixed ratio of 10:1, whereby a 10 dB change in input "
    "signal level will result in a 1 dB change in output signal level. The gain is derived on a per channel "
    "basis, or can be based on the maximum mean magnitude channel across all channels. It should be noted that "
    "since the limiter threshold must be exceeded by the signal mean magnitude (via a lowpass filter with very "
    "low cutoff), in order to ensure that signal peaks that far exceed the mean are also compressed, a threshold "
    "that is much lower than those peaks must be selected. This might require a certain amount of "
    "experimentation. "
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the attributes' tool-side descriptions
  into the run-time description first.
  \return  The description.
*/
// 0x8315D5C8
const PlugInDescToolSide *Limiter1::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

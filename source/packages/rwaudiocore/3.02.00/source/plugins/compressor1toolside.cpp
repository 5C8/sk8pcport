// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Compressor1: the compressor plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names compressor1toolside.cpp, and GetPlugInDescToolSide follows Configure
/// (compressor1process.cpp) in the code, as this file follows it in the bulk unit's alphabetical order. The
/// descriptions are the binary's data (.data 0x84479AEC-0x84479C0F), in the reference's definition order (which is
/// also the order of their literals in .rdata, 0x8227FB3C-0x82280B27).

#include "rw/audio/core/plugins/compressor1.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Values of the channel mode attribute.
EnumMemberDesc Compressor1::sChannelModeEnumMemberDesc[] =
{
    {
        "CHANNELMODE_INDEPENDENT",
        "Independent",
        "This value indicates that the compressor should treat each channel separately when performing compression. ",
        CHANNELMODE_INDEPENDENT
    },
    {
        "CHANNELMODE_GROUPED",
        "Grouped",
        "This value indicates that the compressor should treat the channels as a group, and apply the gain that is "
        "smallest across all channels at any given time. ",
        CHANNELMODE_GROUPED
    }
};

/// The channel mode enumeration.
EnumDesc Compressor1::sChannelModeEnumDesc[] =
{
    {
        "ChannelMode",
        "ChannelMode specifies how the compressor channel gain should be applied in the multi-channel case.",
        CHANNELMODE_MAX,
        Compressor1::sChannelModeEnumMemberDesc
    }
};

/// Tool-side descriptions of the attributes.
ParameterDescToolSide Compressor1::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_SETTHRESHOLD",
        "Threshold",
        "This attribute specifies the value in dB that the signal mean magnitude must reach before the compressor "
        "turns on. An off threshold that is slightly less than this, to achieve some hysteresis, is set automatically "
        "to trigger turning the compressor off. Since this compressor threshold must be exceeded by the signal mean "
        "magnitude, in order to ensure that signal peaks that exceed the mean are also compressed, a threshold that is "
        "much lower than those peaks should be selected. A value greater than or equal to 20.0 dB will turn the "
        "compressor off completely, though any value greater than the expected local mean magnitude signal level will "
        "also result in no compression (e.g., if the mean signal level never exceeds -2.0 dB (~0.8), a threshold of 0 "
        "or -1 dB will result in the compressor always being off).",
        "dB",
        20.0, -120.0, 12.0,
        NULL
    },
    {
        "ATTRIBUTE_SETRATIO",
        "Ratio",
        "This attribute specifies the dB ratio between output and input signal levels when the compressor is in the "
        "on state. For example, a ratio of 5 means that, a 5 dB increase in the input signal level will result in a 1 "
        "dB increase in the output signal level. ",
        "N/A",
        1.0, 1.0, 20.0,
        NULL
    },
    {
        "ATTRIBUTE_SETATTACKTIME",
        "Attack time",
        "This attribute allows for the specification of the time in seconds over which the compressor reaches full "
        "compression, given that the mean magnitude of the input has exceeded the threshold. The punchiness "
        "characteristic of some compressors can be achieved by setting a relatively longer attack time ( > 1 second).",
        "seconds",
        0.1, 0.0, 10.0,
        NULL
    },
    {
        "ATTRIBUTE_SETRELEASETIME",
        "Release time",
        "This attribute allows for the specification of the time in seconds over which the compressor turns off, given "
        "that the mean magnitude of the input has dropped below the (off) threshold. The sustain of certain "
        "compressors can be achieved by a longer release time. ",
        "seconds",
        0.5, 0.0, 30.0,
        NULL
    },
    {
        "ATTRIBUTE_SETCHANNELMODE",
        "Channel mode",
        "This attribute allows for specification of how the compressor will behave in a multi-channel case (the "
        "norm). If grouped operation is specified, the channel with the lowest current gain will have its gain applied "
        "to all channels. This will normally be the channel with the highest signal level, but given attack and "
        "release times, and the time constant of the lowpass filter doing the averaging, it could occasionally be a "
        "different channel. Use of this mode allows for the preservation of the multi-channel image, since whenever "
        "gain is applied, the gain value applied will be the same across all channels. This mode is the default. If "
        "independent mode is selected, each channel will use a gain based solely on that channels mean magnitude. "
        "This mode might be useful if the user simply wants to compress when it is warrented, on a channel-by-channel "
        "basis. ",
        "N/A",
        CHANNELMODE_GROUPED, 0.0, CHANNELMODE_MAX - 1,
        Compressor1::sChannelModeEnumDesc
    }
};

/// Tool-side description of the plug-in type.
PlugInDescToolSide Compressor1::sPlugInDescToolSide =
{
    "The Compressor1 plug-in provides a means for dynamic range reduction of the signal. When the mean magnitude of "
    "the signal exceeds some settable threshold, a gain term is applied to the signal to reduce the overall "
    "amplitude. This gain will only cut in fully after a specified attack time, and conversely, will only be fully "
    "released when the mean magnitude is below the threshold (including hysteresis) for a specified release time. "
    "The gain amount is based on a settable ratio, and can be derived on a per channel basis, or can be based on the "
    "maximum mean magnitude channel across all channels. The punchiness characteristic of some compressors can be "
    "achieved by setting a relatively longer attack time ( > 1 second), while the sustain of certain compressors can "
    "be achieved by a longer release time. It should be noted that since the compressor threshold must be exceeded "
    "by the signal mean magnitude (via a lowpass filter with very low cutoff), in order to ensure that signal peaks "
    "that far exceed the mean are also compressed, a threshold that is much lower than those peaks must be selected. "
    "This might require a certain amount of experimentation. "
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the attributes' tool-side
  descriptions into the run-time description first.
  \return  The description.
*/
// 0x8315C568
const PlugInDescToolSide *Compressor1::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

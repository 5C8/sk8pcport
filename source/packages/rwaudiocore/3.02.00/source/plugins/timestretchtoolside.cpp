// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::TimeStretch: the time stretch plug-in's tool-side description. rwaudiocore.lib shipped without
/// debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj). The Skate 2 PDB file list names a
/// toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide is the last of the plug-in's code in
/// its emission run, and the tool-side descriptions (.data from 0x8447C428, the file-static enumeration first, after
/// the run-time descriptions, in the binary's order) are the last of its data, as this file is the last of the
/// plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/timestretch.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Members of the MultiChannelMode enumeration (TimeStretch::MultiChannelMode; file static, no symbol).
static EnumMemberDesc sMultiChannelModeEnumMemberDesc[] =
{
    {
        "MULTICHANNELMODE_INDEPENDENT_CHANNELS",
        "Independent Channels",
        "This value indicates that multiple channels should be processed independently for the purpose of finding "
        "the peak correlation points needed for looping and cutting the signal. ",
        TimeStretch::MULTICHANNELMODE_INDEPENDENT_CHANNELS
    },
    {
        "MULTICHANNELMODE_COMBINED_CHANNELS",
        "Combine Channels",
        "This value indicates that multiple channels should be combined for the purpose of finding the peak "
        "correlation points needed for looping and cutting the signal. ",
        TimeStretch::MULTICHANNELMODE_COMBINED_CHANNELS
    }
};

/// The MultiChannelMode enumeration (file static, no symbol).
static EnumDesc sMultiChannelModeEnumDesc =
{
    "MultiChannelMode",
    "MultiChannelMode is used to indicate how multiple channels should be treated with respect to correlation "
    "peak detection for the purpose of cut/loop point identification.",
    2,
    sMultiChannelModeEnumMemberDesc
};

/// Members of the Efficiency enumeration (TimeStretch::Efficiency; file static, no symbol).
static EnumMemberDesc sEfficiencyEnumMemberDesc[] =
{
    {
        "EFFICIENCY_1",
        "Efficiency 1",
        "This value sets the correlation peak detection algorithm coarse correlation step size or granularity to "
        "1 sample. This means that a coarse correlation is done for every sample offset. It is the least "
        "efficient setting, but guarantees that the optimal cut/loop point will always be found. ",
        TimeStretch::EFFICIENCY_1
    },
    {
        "EFFICIENCY_2",
        "Efficiency 2",
        "This value sets the correlation peak detection algorithm coarse correlation step size or granularity to "
        "2 samples. This means that a coarse correlation is done for every 2nd sample offset. ",
        TimeStretch::EFFICIENCY_2
    },
    {
        "EFFICIENCY_3",
        "Efficiency 3",
        "This value sets the correlation peak detection algorithm coarse correlation step size or granularity to "
        "4 samples. This means that a coarse correlation is done for every 4th sample offset. ",
        TimeStretch::EFFICIENCY_3
    },
    {
        "EFFICIENCY_4",
        "Efficiency 4",
        "This value sets the correlation peak detection algorithm coarse correlation step size or granularity to "
        "8 samples. This means that a coarse correlation is done for every 8th sample offset. ",
        TimeStretch::EFFICIENCY_4
    },
    {
        "EFFICIENCY_5",
        "Efficiency 5",
        "This value sets the correlation peak detection algorithm coarse correlation step size or granularity to "
        "12 samples. This means that a coarse correlation is done for every 12th sample offset. ",
        TimeStretch::EFFICIENCY_5
    },
    {
        "EFFICIENCY_6",
        "Efficiency 6",
        "This value sets the correlation peak detection algorithm coarse correlation step size or granularity to "
        "16 samples. This means that a coarse correlation is done for every 16th sample offset. This is the "
        "default value used, and is highly recommended, unless user testing against particular audio content has "
        "indicated a different value is required or preferable, or, if a very low output sample rate is being "
        "used (less than 44,100 Hz).",
        TimeStretch::EFFICIENCY_6
    },
    {
        "EFFICIENCY_7",
        "Efficiency 7",
        "This value sets the correlation peak detection algorithm coarse correlation step size or granularity to "
        "20 samples. This means that a coarse correlation is done for every 20th sample offset. ",
        TimeStretch::EFFICIENCY_7
    },
    {
        "EFFICIENCY_8",
        "Efficiency 8",
        "This value sets the correlation peak detection algorithm coarse correlation step size or granularity to "
        "24 samples. This means that a coarse correlation is done for every 24th sample offset. ",
        TimeStretch::EFFICIENCY_8
    },
    {
        "EFFICIENCY_9",
        "Efficiency 9",
        "This value sets the correlation peak detection algorithm coarse correlation step size or granularity to "
        "28 samples. This means that a coarse correlation is done for every 28th sample offset. ",
        TimeStretch::EFFICIENCY_9
    },
    {
        "EFFICIENCY_10",
        "Efficiency 10",
        "This value sets the correlation peak detection algorithm coarse correlation step size or granularity to "
        "32 samples. This means that a coarse correlation is done for every 32nd sample offset. ",
        TimeStretch::EFFICIENCY_10
    }
};

/// The Efficiency enumeration (file static, no symbol).
static EnumDesc sEfficiencyEnumDesc =
{
    "Efficiency",
    "This allows specification of the step size or granularity to be used in the correlation peak detection "
    "algorithm for the purpose of cut/loop point identification.",
    10,
    sEfficiencyEnumMemberDesc
};

/// Tool-side descriptions of the parameters (attributes, then event parameters).
ParameterDescToolSide TimeStretch::sParameterDescToolSide[] =
{
    {
        "windowSize",
        "Window Size",
        "Defines the size in milliseconds of the time stretch algorithm window. The window is the fundamental "
        "grouping of samples used by the time stretch algorithm to determine correlation peak locations for the "
        "purposes of looping and cutting signal segments. The window must be at least large enough to contain one "
        "cycle of the lowest expected frequency component in the signal so that a legitimate peak correlation "
        "point can be found. The default window size of 9 milliseconds, for example, corresponds to a period of "
        "111 Hz, so that any signals with a fundamental frequency greater or equal to this can be successfully "
        "stretched or contracted by the algorithm. ",
        "milliseconds",
        9.0, 5.0, 10.0,
        NULL
    },
    {
        "multiChannelMode",
        "MultiChannel Mode",
        "Defines whether or not channels are grouped together for the purpose of finding correlation peak "
        "locations within the signal. Grouping results in an overall cycle usage comparable to that used in "
        "processing a single channel signal, but might result in some audio degradation when applied to signals "
        "with uncorrelated channel content. ",
        "N/A",
        0.0, 0.0, 1.0,
        &sMultiChannelModeEnumDesc
    },
    {
        "efficiency",
        "Efficiency",
        "Defines the step size or granularity to be used in the correlation peak detection algorithm for the "
        "purpose of cut/loop point identification. ",
        "N/A",
        16.0, 1.0, 32.0,
        &sEfficiencyEnumDesc
    },
    {
        "ATTRIBUTE_STRETCHRATIO",
        "Stretch Ratio",
        "This attribute sets the ratio by which the signal is stretched. A value of less than 1 results in "
        "contraction of the signal, while a value of greater than 1 results in elongation. Ratios in the range of "
        "0.5 to 2.0 may be specified. The minimum guaranteed range of stretch ratios is 0.75 to 1.5. In the case "
        "of MULTICHANNELMODE_INDEPENDENT_CHANNELS mode, requested ratios outside of this 0.75 to 1.5 range will "
        "be internally clamped. In MULTICHANNELMODE_COMBINED_CHANNELS mode, the algorithm will attempt to achieve "
        "the requested ratio (between 0.5 and 2.0), but will on average over time not be able to achieve anything "
        "beyond the range of 0.625 to 1.75.",
        "linear",
        1.0, 0.625, 1.75,
        NULL
    }
};

/// Tool-side description of the plug-in type.
PlugInDescToolSide TimeStretch::sPlugInDescToolSide =
{
    "The TimeStretch plugin provides the capability for users to stretch or shorten a sound while preserving its "
    "pitch and spectral characteristics. This is in contrast to time stretching by means of resampling, which "
    "changes the pitch of the sound in order to change its length. On the other hand, the TimeStretch plugin can "
    "also be used in conjunction with a Resample plugin to achieve a time-invariant pitch shift. For example, a "
    "sound could be pitched up a third octave (~= 26%) with the length preserved by stretching it by a factor of "
    "1.26 using the time stretcher combined with pitching it up with the Resample plugin by the same factor of "
    "1.26.\n\nThis plugin is of type PLUGINTYPE_INPUT_PROCESS. It can only reside in a source voice, which is a "
    "special voice that contains an input source at the top (PLUGINTYPE_INPUT_SOURCE), and possibly various other "
    "source voice plugins such as a resample or rechannel. The reason it can only reside in a source voice is "
    "because it relies on being able to produce a different number of output samples from the number of input "
    "samples it receives. Non-source voice plugins must produce the same number of samples as they "
    "receive.\n\nThe TimeStretch plugin uses a time domain based approach to altering the length of a sound. This "
    "is in contrast to frequency domain based approaches that must first convert the signal to the frequency "
    "domain (typically via the FFT). Both approaches have advantages and disadvantages associated with them, and "
    "there is no single ideal time stretching method that works well on all types of audio content in all "
    "processing situations. This particular time stretcher is designed to work well in the stretching and "
    "contraction of speech content, typically with stretch ratios in the range of 0.75 to 1.5. In contrast to a "
    "frequency domain based approach, it achieves this with less or no chorusing and phasing artifacts, no "
    "transient smearing, and a much lighter processing load.\n\nThe basic mechanism used in achieving a stretch "
    "or contraction involves analyzing the sound waveform and determining successive locations at which a high "
    "degree of correlation exists. With the knowledge of these high correlation points, entire sections between "
    "these points can be looped to achieve a stretch, or cut to achieve a contraction. The correlation analysis "
    "operation is by far the most processor-intensive part of the stretching algorithm, and has been optimized to "
    "use as few cycles as possible. The user has some control over how this algorithm is used via several "
    "construction parameters, so that cycle usage or efficiency can be traded off against functionality and "
    "quality. These are discussed next.\n\nThe TimeStretch plugin supports single and multi-channel operation, "
    "even though it is expected that most speech sources being stretched will be single channel. In the case of "
    "multi-channel operation, the user can select between MULTICHANNELMODE_INDEPENDENT_CHANNELS and "
    "MULTICHANNELMODE_COMBINED_CHANNELS modes at voice contruction. These modes differ only in how the "
    "correlation points are found for each of the channels. Since this analysis operation is expensive, it is "
    "possible to use a kind of mean best correlation point across all channels and thereby save doing the "
    "analysis on each channel. This corresponds to the MULTICHANNELMODE_COMBINED_CHANNELS mode, and results in "
    "only a slightly higher processing load than what would be experienced in processing a single channel. This "
    "mode works well if the different channels all still have a relatively high degree of correlation with each "
    "other, such as would be the case if they were all derived from the same speech source, but perhaps have had "
    "different effects applied to them, such as different types or amounts of reverberation, filtering, or "
    "background noise. In these cases, this mode might also be preferred over the independent channel mode "
    "(described below) due to it keeping the stretching and contracting of all channels synchronized. This "
    "synchronization occurs because the cut/loop points are identical for all channels, and so all channels will "
    "loop or cut at the same times.\n\nIf, however, there is little or no correlation between some or all of the "
    "channels of a given multi-channel source, use of the MULTICHANNELMODE_COMBINED_CHANNELS mode can result in a "
    "poor quality stretched or contracted signal. In that case, the MULTICHANNELMODE_INDEPENDENT_CHANNELS mode "
    "should be used, so that each channel is analyzed and processed separately. This mode will produce a "
    "processing load that is proportional to the number of channels present, so that for example, stretching a "
    "stereo source will utilize about the same number of cycles as stretching two separate mono sources. If not "
    "explicitly specified, the time stretcher defaults to this mode of operation.\n\nThe other contruction "
    "parameter that has a great bearing on the amount of processor used is the Efficiency setting. This setting "
    "also relates to how the algorithm that finds the peak correlation points operates. Specifically, the "
    "algorithm first looks at a coarse granularity for the peak correlation point (within the correlation "
    "window), and then refines this peak location and value by moving at single sample granularity towards the "
    "true peak by moving in the direction of positive slope. The Efficiency setting, which ranges from a minimum "
    "of 1 (EFFICIENCY_1) to a maximum of 10 (EFFICIENCY_10), sets the granularity of the coarse search. The "
    "default setting of EFFICIENCY_6 corresponds to a coarse granularity of 16 samples, which seems to provide a "
    "good balance between efficiency and audio quality for most signals.\n\nThe only parameter under the user's "
    "control during operation of the plugin is the stretch ratio (ATTRIBUTE_STRETCHRATIO). This sets the factor "
    "or ratio by which the signal is stretched. A value of less than 1 results in contraction of the signal, "
    "while a value of greater than 1 results in elongation. The theoretical maximum stretch ratio that can be "
    "achieved with this algorithm is 2.0, and the minimum ratio (contraction) is 0.5. As such, this is the range "
    "of allowed values that may be specified by the user. However, in practice, the mean maximum range that will "
    "be achievable over time for a typical audio signal will be 0.625 to 1.75. Furthermore, in "
    "MULTICHANNELMODE_INDEPENDENT_CHANNELS mode, in order to avoid potentially large disparities in the amount of "
    "buffer required by one channel versus another, the stretch ratio is internally limited to the minimum range "
    "possible for any signal at any time. This corresponds to a range of 0.75 to 1.5.\n\nNote also that when the "
    "ATTRIBUTE_STRETCHRATIO is set exactly to 1, the plugin switches to a mode where it simply passes through the "
    "input data without any time stretch processing. This eliminates the CPU load normally associated with the "
    "time stretcher, and allows the game code to save cycles when they are not needed.\n\n"
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the other tool-side descriptions into the
  run-time description first.
  \return  The description.
*/
// 0x83163028
const PlugInDescToolSide *TimeStretch::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

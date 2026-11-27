// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::GainFader: the gain fader plug-in's tool-side description (the fade type enumeration,
/// parameters, event and help).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run (after GainFader::Process), and the tool-side descriptions
/// (.data 0x8447A258-0x8447A39B, after gainfader.cpp's run-time descriptions and before Gain's tool side) are the
/// last of its data, as this file is the last of the plug-in's files in the bulk unit's alphabetical order. The fade
/// type enumeration is file static (no symbol).

#include "rw/audio/core/plugins/gainfader.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Members of the fade curve enumeration (GainFader::FadeType).
static EnumMemberDesc sFadeTypeEnumMemberDesc[] =
{
    {
        "FADETYPE_LINEARAMPLITUDE",
        "Linear amplitude",
        "This value specifies that the amplitude will change linearly over the duration of the fade. ",
        GainFader::FADETYPE_LINEARAMPLITUDE
    },
    {
        "FADETYPE_LINEARPOWER",
        "Linear power",
        "This value specifies that the power will change linearly over the duration of the fade. ",
        GainFader::FADETYPE_LINEARPOWER
    },
    {
        "FADETYPE_SINAMPLITUDE",
        "Sine amplitude",
        "This value specifies that the amplitude will change according to a sine wave characteristic. ",
        GainFader::FADETYPE_SINAMPLITUDE
    }
};

/// The fade curve enumeration.
static EnumDesc sFadeTypeEnumDesc =
{
    "FadeType",
    "The FadeType indicates the profile of the fade that has been requested. ",
    GainFader::FADETYPE_MAX,
    sFadeTypeEnumMemberDesc
};

/// Tool-side descriptions of the current gain attribute, then of StartFadeParams (startTime, fadeTime, endGain,
/// fadeType).
ParameterDescToolSide GainFader::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_GETCURRENTGAIN",
        "Current gain",
        "This attribute indicates the current value of the gain. \n\nOver the course of a given fade, users may "
        "want to determine what the current or most recent gain value is within the larger fade envelope. "
        "ATTRIBUTE_GETCURRENTGAIN provides users with this information. Note that the attribute accurately "
        "reflects the gain being applied by the gain fader plugin whether a gain fade is in progress or not.\n\n",
        "linear",
        1.0, 0.0, 1.0,
        NULL
    },
    {
        "startTime",
        "Gain fade start time",
        "This parameter specifies the start time of the fade in seconds, and is with reference to system time. The "
        "only exception is a start time of 0.0, which  will always cause the fade to start immediately.",
        "seconds",
        0.0, 0.0, 2251799813685248.0,
        NULL
    },
    {
        "fadeTime",
        "Gain fade duration",
        "This parameter specifies the gain fade duration. ",
        "seconds",
        1.0, 0.0, 20.0,
        NULL
    },
    {
        "endGain",
        "End gain value for the fade",
        "This parameter specifies the end gain value for the fade. ",
        "linear",
        0.0, 0.0, 1.0,
        NULL
    },
    {
        "fadeType",
        "Fade type",
        "This parameter specifies the amplitude profile of the gain change or fade. ",
        "N/A",
        0.0, 0.0, 2.0,
        &sFadeTypeEnumDesc
    }
};

/// Tool-side description of EVENT_STARTFADE.
EventDescToolSide GainFader::sEventDescToolSide[] =
{
    {
        "EVENT_STARTFADE",
        "StartFadeParams",
        "Start Gain Fade",
        "This event results in the scheduling of a gain fade."
    }
};

/// Tool-side description of the plug-in type.
PlugInDescToolSide GainFader::sPlugInDescToolSide =
{
    "The GainFader plug-in provides a mechanism for changing the audio signal gain at a specified start time, over "
    "some time period, and according to some amplitude change characteristic. A start time for the change is "
    "specified in seconds. This requires the plug-in to determine the current system time (via the GetTime() "
    "system call), and specify the start time based on that. For example, if the desired start time is 1 second "
    "from the current time, 1 would be added to the current time and specified as the start time. A start time of "
    "0.0 will always cause the fade to start immediately. A fade time is also specified in seconds, and denotes "
    "the duration of the amplitude change. This change (or fade) will then occur over the fade time duration to "
    "smoothly arrive at the specified final gain value, given by the endGain parameter. If a fade is already in "
    "progress when a new fade request is made, the new fade request will be applied starting at the most recent "
    "gain value of the fade that was in progress. Even if this new fade request has a start time in the future, "
    "any fade that is currently in progress will be stopped at the most recent gain value. If the specified start "
    "time of a fade is already in the past, but the projected end time of the fade has not yet passed, the fade is "
    "started immediately. If the projected end time is also in the past, the fade is cancelled. Currently three "
    "fade characteristics are supported; linear amplitude, linear power, and sine amplitude.\n\nNote also that it "
    "is possible to explicitly set a start gain prior to a given fade. This can be achieved by specifying a fade "
    "of duration 0 with a start time of 0 and an end gain equal to the gain value desired. This will only take if "
    "both these parameters (fadeTime and startTime) are set to 0. One example of when this feature might be useful "
    "is if the user wants to ramp up a signal from 0 but the current gain of the fader is not 0, such as at "
    "plug-in startup (when the gain is set to 1). In this case, the user would specify two fades in succession, "
    "one to set the current gain to 0, and a second one to initiate the ramping up of the signal. Since the user "
    "may require that the initial gain setting (to 0 in this case) not delay the subsequent signal ramp up, both "
    "these gain fade events may be applied within the same lock (rw::audio::core::Lock()/Unlock()). As such, it is "
    "a special case, since otherwise the Gain Fader does not support queuing of gain fade events. It should also "
    "be noted that this feature should be used with extreme caution, since changing the gain value over a fade "
    "duration of 0 will introduce a click if the plug-in is passing a signal at the time the gain is changed. It "
    "should only be used if there is no signal being passed or it is known that the current signal amplitude is 0."
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the parameters' and event's tool-side
  descriptions into the run-time description first.
  \return  The description.
*/
// 0x8315CC90
const PlugInDescToolSide *GainFader::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, sEventDescToolSide);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Pause: the pause plug-in's tool-side description. rwaudiocore.lib shipped without debug info: this
/// file was rebuilt from the binary (BB_runtime.rwaudiocore.obj). The Skate 2 PDB file list names a toolside file for
/// every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide is the last of the plug-in's code in its emission run,
/// and the tool-side descriptions (.data from 0x8447B56C, the file-static enumeration first, after the run-time
/// descriptions, in the binary's order) are the last of its data, as this file is the last of the plug-in's files in
/// the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/pause.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Members of the PauseControl enumeration (Pause::PauseControl; file static, no symbol).
static EnumMemberDesc sPauseControlEnumMemberDesc[] =
{
    {
        "PAUSECONTROL_UNPAUSED",
        "Unpaused",
        "This value indicates that the Pause PlugIn should allow audio to play.",
        Pause::PAUSECONTROL_UNPAUSED
    },
    {
        "PAUSECONTROL_PAUSED",
        "Paused",
        "This value indicates that the Pause PlugIn should pause the audio playback.",
        Pause::PAUSECONTROL_PAUSED
    }
};

/// The PauseControl enumeration (file static, no symbol).
static EnumDesc sPauseControlEnumDesc =
{
    "PauseControl",
    "PauseControl specifies whether the audio output should be paused or not.",
    2,
    sPauseControlEnumMemberDesc
};

/// Tool-side description of the plug-in type.
PlugInDescToolSide Pause::sPlugInDescToolSide =
{
    "The Pause plugin provides a means for audio processing of source plugins to be paused.\n\nWhen the control "
    "is set to \"paused\" the Pause plugin ramps the gain to zero and then stops asking for more data from the "
    "input plugin (e.g. SndPlayer). When the pause is released the gain is ramped back up and playback continues."
};

/// Tool-side descriptions of the parameters (attributes, then event parameters).
ParameterDescToolSide Pause::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_SETPAUSECONTROL",
        "Pause control",
        "Sets the pause control to be paused or unpaused.",
        "N/A",
        0.0, 0.0, 1.0,
        &sPauseControlEnumDesc
    }
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the other tool-side descriptions into the
  run-time description first.
  \return  The description.
*/
// 0x83160450
const PlugInDescToolSide *Pause::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw

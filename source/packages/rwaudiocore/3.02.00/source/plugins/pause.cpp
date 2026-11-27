// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Pause: the pause plug-in's run-time description and creation (the processing is in
/// pauseprocess.cpp, the tool-side description in pausetoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name comes from the Skate 2 PDB (rwaudiocore 4.04.00, pause.cpp:94 for CreateInstance). The newer
/// EAAudioCore Pause is a different (timer driven) design. The descriptions are the binary's data
/// (.data 0x8447B514-0x8447B59B).

#include <stddef.h>
#include "rw/audio/core/plugins/pause.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Channel configurations: any input, the same number of output channels.
ChannelMapPair Pause::sChannelMaps[] =
{
    { CHANNELMAPVALUE_ANY, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the pause control attribute (PauseControl).
ParameterDescRunTime Pause::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_ENUM, 0.0, PAUSECONTROL_MAX - 1, NULL }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime Pause::sPlugInDescRunTime =
{
    "Pause",
    Pause::GetSize,
    Pause::CreateInstance,
    Pause::PreProcess,
    Pause::Process,
    Pause::sChannelMaps,
    Pause::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    Pause::GUID,
    PLUGINTYPE_INPUT_PROCESS,
    0,                      // constructor parameters
    ATTRIBUTE_MAX,
    0,                      // events
    0,
    0,
    0
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x83160028
PlugInDescRunTime *Pause::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a pause plug-in: unpaused, at full gain.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x83182588
bool Pause::CreateInstance(PlugIn *pPlugIn, void *)
{
    Pause *pThis = static_cast<Pause *>(pPlugIn);
    Initialize(pThis, offsetof(Pause, mAttribute));

    pThis->mAttribute[ATTRIBUTE_SETPAUSECONTROL].f32 = PAUSECONTROL_UNPAUSED;
    pThis->mPauseState = STATE_UNPAUSED;
    pThis->mGain = 1.0f;
    pThis->mDiscontinuity = false;
    return true;
}

} // namespace core
} // namespace audio
} // namespace rw

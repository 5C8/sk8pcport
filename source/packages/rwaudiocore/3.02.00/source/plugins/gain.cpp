// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Gain: the gain plug-in's run-time description and creation (the processing is in gainprocess.cpp,
/// the tool-side description in gaintoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB. The descriptions are
/// the binary's data (BB_runtime.rwaudiocore.obj .data, 0x8447A120-0x8447A177); the tool-side ones
/// (0x8447A39C-0x8447A3CF) follow GainFader's data there, as gaintoolside.cpp follows the gainfader files.

#include <stddef.h>
#include "rw/audio/core/plugins/gain.h"

namespace rw {
namespace audio {
namespace core {

/// Channel configurations: any standard input, the same number of output channels.
ChannelMapPair Gain::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime Gain::sPlugInDescRunTime =
{
    "Gain",
    Gain::GetSize,
    Gain::CreateInstance,
    NULL,                   // no pre-process
    Gain::Process,
    Gain::sChannelMaps,
    Gain::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    Gain::GUID,
    PLUGINTYPE_STANDARD,
    0,                      // constructor parameters
    ATTRIBUTE_MAX,
    0,                      // events
    0,
    0,
    0
};

/// Run-time description of the gain attribute (linear).
ParameterDescRunTime Gain::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, -100000.0, 100000.0, NULL }
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x8315C9A8
PlugInDescRunTime *Gain::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a gain plug-in at unity gain.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x83181D38
bool Gain::CreateInstance(PlugIn *pPlugIn, void *)
{
    Gain *pThis = static_cast<Gain *>(pPlugIn);
    Initialize(pThis, offsetof(Gain, mAttribute));

    // Unity gain, and no ramp on the first Process.
    pThis->mPreviousGain = 1.0f;
    pThis->mAttribute[ATTRIBUTE_SETGAIN].f32 = 1.0f;
    return true;
}

} // namespace core
} // namespace audio
} // namespace rw

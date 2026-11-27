// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ComplexRingMod: the complex ring modulator plug-in's run-time description and creation (the
/// processing and the tool-side description are in complexringmodprocess.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the code addresses and the Skate It file (complexringmod.cpp: GetPlugInDescRunTime,
/// then CreateInstance). The descriptions are the binary's data (.data 0x84479924-0x844799DF).

#include <stddef.h>
#include "rw/audio/core/plugins/complexringmod.h"

namespace rw {
namespace audio {
namespace core {

/// Run-time description of the plug-in type.
PlugInDescRunTime ComplexRingMod::sPlugInDescRunTime =
{
    "ComplexRingMod",
    ComplexRingMod::GetSize,
    ComplexRingMod::CreateInstance,
    NULL,                   // no pre-process
    ComplexRingMod::Process,
    ComplexRingMod::sChannelMaps,
    ComplexRingMod::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    ComplexRingMod::GUID,
    PLUGINTYPE_STANDARD,
    0,                      // constructor parameters
    ATTRIBUTE_MAX,
    0,                      // events
    0,
    0,
    0
};

/// Channel configurations: mono in, mono out; a complex (two channel) signal in, one or two channels out.
ChannelMapPair ComplexRingMod::sChannelMaps[] =
{
    { 1, 1 },
    { 2, 1 },
    { 2, 2 },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the frequency attribute (Hz).
ParameterDescRunTime ComplexRingMod::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, -96000.0, 96000.0, NULL }
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x8315C170
PlugInDescRunTime *ComplexRingMod::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a complex ring modulator with the oscillator stopped at phase 0.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x831819E0
bool ComplexRingMod::CreateInstance(PlugIn *pPlugIn, void *)
{
    ComplexRingMod *pThis = static_cast<ComplexRingMod *>(pPlugIn);
    Initialize(pThis, offsetof(ComplexRingMod, mAttribute));

    pThis->mTheta = 0.0f;
    pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 = RINGMOD_INIT_FREQUENCY;
    return true;
}

} // namespace core
} // namespace audio
} // namespace rw

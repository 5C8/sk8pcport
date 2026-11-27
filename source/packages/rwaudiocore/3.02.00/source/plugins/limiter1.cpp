// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Limiter1: the limiter plug-in's run-time description and creation (the processing is in
/// limiter1process.cpp, the tool-side description in limiter1toolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name comes from the Skate 2 PDB (rwaudiocore 4.04.00, limiter1.cpp:122 for CreateInstance), the code
/// follows EAAudioCore's limiter1.cpp. The descriptions are the binary's data (.data 0x8447A650-0x8447A6E7).

#include <stddef.h>
#include "rw/audio/core/plugins/limiter1.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

// Precedes the "Limiter1" literal in .rdata (0x8228852C; the binary's CreateInstance reads the identical
// Compressor1::INIT_ATTACKTIME, the two constants being folded by the linker).
const float Limiter1::INIT_RELEASETIME = 0.1f;

/// Channel configurations: any standard input, the same number of output channels.
ChannelMapPair Limiter1::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime Limiter1::sPlugInDescRunTime =
{
    "Limiter1",
    Limiter1::GetSize,
    Limiter1::CreateInstance,
    NULL,                   // no pre-process
    Limiter1::Process,
    Limiter1::sChannelMaps,
    Limiter1::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    Limiter1::GUID,
    PLUGINTYPE_STANDARD,
    0,                      // constructor parameters
    ATTRIBUTE_MAX,
    0,                      // events
    0,
    0,
    0
};

/// Run-time descriptions of the attributes: threshold (dB; MAX_THRESHOLD and up turns the limiter off), release time
/// (seconds) and channel mode.
ParameterDescRunTime Limiter1::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, -500.0, MAX_THRESHOLD, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 10.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_ENUM, 0.0, CHANNELMODE_MAX - 1, NULL }
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x8315D420
PlugInDescRunTime *Limiter1::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a limiter plug-in: off (threshold INIT_THRESHOLD dB), release time INIT_RELEASETIME, grouped
  channels.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x83181ED8
bool Limiter1::CreateInstance(PlugIn *pPlugIn, void *)
{
    Limiter1 *pThis = static_cast<Limiter1 *>(pPlugIn);
    Initialize(pThis, offsetof(Limiter1, mAttribute));

    pThis->mAttribute[ATTRIBUTE_SETTHRESHOLD].f32 = INIT_THRESHOLD;
    pThis->mAttribute[ATTRIBUTE_SETRELEASETIME].f32 = INIT_RELEASETIME;
    pThis->mAttribute[ATTRIBUTE_SETCHANNELMODE].f32 = CHANNELMODE_GROUPED;

    pThis->mLastThreshold = pThis->mAttribute[ATTRIBUTE_SETTHRESHOLD].f32;
    pThis->mLastReleaseTime = pThis->mAttribute[ATTRIBUTE_SETRELEASETIME].f32;
    pThis->mLastChannelMode = pThis->mAttribute[ATTRIBUTE_SETCHANNELMODE].f32;
    pThis->mLastSampleRate = 0.0f;

    pThis->mState = STATE_OFF;
    return true;
}

} // namespace core
} // namespace audio
} // namespace rw

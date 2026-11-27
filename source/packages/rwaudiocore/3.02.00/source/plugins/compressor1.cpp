// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Compressor1: the compressor plug-in's default times, run-time description and creation (the
/// processing is in compressor1process.cpp, the tool-side description in compressor1toolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the code addresses and the file layout of the EAAudioCore reference. The default
/// times precede the plug-in name in .rdata (0x8227FB20); the descriptions are the binary's data (.data
/// 0x84479A14-0x84479AEB).

#include <stddef.h>
#include "rw/audio/core/plugins/compressor1.h"

namespace rw {
namespace audio {
namespace core {

const float Compressor1::INIT_ATTACKTIME = 0.1f;
const float Compressor1::INIT_RELEASETIME = 0.5f;

/// Channel configurations: any standard input, the same number of output channels.
ChannelMapPair Compressor1::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time descriptions of the attributes: threshold (dB), ratio, attack and release times (seconds), channel mode.
ParameterDescRunTime Compressor1::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, MIN_THRESHOLD, MAX_THRESHOLD, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 1.0, 100.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 10.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 30.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_ENUM, 0.0, CHANNELMODE_MAX - 1, NULL }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime Compressor1::sPlugInDescRunTime =
{
    "Compressor1",
    Compressor1::GetSize,
    Compressor1::CreateInstance,
    NULL,                   // no pre-process
    Compressor1::Process,
    Compressor1::sChannelMaps,
    Compressor1::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    Compressor1::GUID,
    PLUGINTYPE_STANDARD,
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
// 0x8315C378
PlugInDescRunTime *Compressor1::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a compressor, off, with the default attributes (threshold 120 dB, ratio 1, grouped channels).
  The last values equal the attributes, so the first Process configures the kernel only for the sample rate.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x83181A18
bool Compressor1::CreateInstance(PlugIn *pPlugIn, void *)
{
    Compressor1 *pThis = static_cast<Compressor1 *>(pPlugIn);
    Initialize(pThis, offsetof(Compressor1, mAttribute));

    pThis->mAttribute[ATTRIBUTE_SETTHRESHOLD].f32 = INIT_THRESHOLD;
    pThis->mAttribute[ATTRIBUTE_SETRATIO].f32 = INIT_RATIO;
    pThis->mAttribute[ATTRIBUTE_SETATTACKTIME].f32 = INIT_ATTACKTIME;
    pThis->mAttribute[ATTRIBUTE_SETRELEASETIME].f32 = INIT_RELEASETIME;
    pThis->mAttribute[ATTRIBUTE_SETCHANNELMODE].f32 = CHANNELMODE_GROUPED;

    pThis->mLastThreshold = pThis->mAttribute[ATTRIBUTE_SETTHRESHOLD].f32;
    pThis->mLastRatio = pThis->mAttribute[ATTRIBUTE_SETRATIO].f32;
    pThis->mLastAttackTime = pThis->mAttribute[ATTRIBUTE_SETATTACKTIME].f32;
    pThis->mLastReleaseTime = pThis->mAttribute[ATTRIBUTE_SETRELEASETIME].f32;
    pThis->mLastChannelMode = pThis->mAttribute[ATTRIBUTE_SETCHANNELMODE].f32;
    pThis->mLastSampleRate = 0.0f;

    pThis->mState = STATE_OFF;
    return true;
}

} // namespace core
} // namespace audio
} // namespace rw

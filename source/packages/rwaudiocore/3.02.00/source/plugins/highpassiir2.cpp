// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::HighPassIir2: the second order IIR high pass plug-in's descriptions, creation and filter
/// coefficients (the processing is in highpassiir2process.cpp, the tool-side description in
/// highpassiir2toolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB and the Skate It DWARF,
/// and the names of the locals are reconstructions. The descriptions are the binary's data
/// (BB_runtime.rwaudiocore.obj .data, 0x8447A45C-0x8447A4E7, with highpassiir2toolside.cpp's after them).

#include <math.h>
#include <stddef.h>
#include "rw/audio/core/plugins/highpassiir2.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/voice.h"

namespace rw {
namespace audio {
namespace core {

/// Samples the filter keeps ringing after its input stops (PlugIn::SetDecay).
#define HIGHPASSIIR2_DECAY_SAMPLES 450.0f

/// Channel configurations: any standard input, the same number of output channels.
ChannelMapPair HighPassIir2::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the cutoff frequency attribute (Hz).
ParameterDescRunTime HighPassIir2::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 96000.0, NULL }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime HighPassIir2::sPlugInDescRunTime =
{
    "HighPassIir2",
    HighPassIir2::GetSize,
    HighPassIir2::CreateInstance,
    NULL,                   // no pre-process
    HighPassIir2::Process,
    HighPassIir2::sChannelMaps,
    HighPassIir2::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    HighPassIir2::GUID,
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
// 0x8315CF20
PlugInDescRunTime *HighPassIir2::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a high pass plug-in with its cutoff at 0 Hz (bypassed) and sets its decay.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x8318B828
bool HighPassIir2::CreateInstance(PlugIn *pPlugIn, void *)
{
    HighPassIir2 *pThis = static_cast<HighPassIir2 *>(pPlugIn);
    Initialize(pThis, offsetof(HighPassIir2, mAttribute));

    pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 = HIGHPASS_INIT_FREQUENCY;
    pThis->mLastNormalizedFrequency = HIGHPASS_INIT_FREQUENCY;
    pThis->SetDecay(HIGHPASSIIR2_DECAY_SAMPLES);
    return true;
}

/**
  \brief Computes the biquad high pass coefficients (Q of 1) for a normalized cutoff frequency.
  \param w  The cutoff as an angular frequency (radians per sample).
*/
// 0x8315CF30
void HighPassIir2::CalculateFilterCoefficients(float w)
{
    float sinW = static_cast<float>(sin(w));
    float cosW = static_cast<float>(cos(w));
    float alpha = sinW * 0.5f;
    float a0 = alpha + 1.0f;
    float invA0 = 1.0f / a0;

    mCoefficients.a1 = invA0 * (cosW * -2.0f);
    mCoefficients.a2 = (1.0f - alpha) * invA0;
    mCoefficients.b0 = (cosW + 1.0f) / (a0 * 2.0f);
    mCoefficients.b1 = -((cosW + 1.0f) * invA0);
    mCoefficients.b2 = (cosW + 1.0f) / (a0 * 2.0f);
}

} // namespace core
} // namespace audio
} // namespace rw

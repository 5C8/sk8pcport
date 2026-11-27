// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::HighShelfIir2: the second order IIR high shelf plug-in's descriptions, creation and coefficient
/// calculation (the processing is in highshelfiir2process.cpp, the tool-side description in
/// highshelfiir2toolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB, and the names of the
/// locals are reconstructions. The descriptions are the binary's data (.data 0x8447A4E8-0x8447A55F, in this order).

#include <math.h>
#include <stddef.h>
#include "rw/audio/core/plugins/highshelfiir2.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/voice.h"

namespace rw {
namespace audio {
namespace core {

/// Samples the filter keeps ringing after its input stops (PlugIn::SetDecay).
#define HIGHSHELFIIR2_DECAY_SAMPLES 700.0f

/// sin(w) times this is the shelf's alpha for a slope of 1 (sqrt(2) / 2, the binary's constant).
#define HIGHSHELFIIR2_ALPHA_SCALE 0.70710653f

/// Channel configurations: any standard input, the same number of output channels.
ChannelMapPair HighShelfIir2::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime HighShelfIir2::sPlugInDescRunTime =
{
    "HighShelfIir2",
    HighShelfIir2::GetSize,
    HighShelfIir2::CreateInstance,
    NULL,                   // no pre-process
    HighShelfIir2::Process,
    HighShelfIir2::sChannelMaps,
    HighShelfIir2::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    HighShelfIir2::GUID,
    PLUGINTYPE_STANDARD,
    0,                      // constructor parameters
    ATTRIBUTE_MAX,
    0,                      // events
    0,
    0,
    0
};

/// Run-time descriptions of the attributes: the shelf frequency (Hz) and its linear gain.
ParameterDescRunTime HighShelfIir2::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 96000.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.05, 20.0, NULL }
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x8315D038
PlugInDescRunTime *HighShelfIir2::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a high shelf plug-in: the shelf at 96 kHz with unity gain (no effect), the filter off.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x8318B890
bool HighShelfIir2::CreateInstance(PlugIn *pPlugIn, void *)
{
    HighShelfIir2 *pThis = static_cast<HighShelfIir2 *>(pPlugIn);
    Initialize(pThis, offsetof(HighShelfIir2, mAttribute));

    pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 = HIGHSHELF_INIT_FREQUENCY;
    pThis->mFilterState = FILTERSTATE_OFF;
    pThis->mLastNormalizedFrequency = HIGHSHELF_INIT_FREQUENCY;
    pThis->mAttribute[ATTRIBUTE_SETGAIN].f32 = HIGHSHELF_INIT_GAIN;
    pThis->mLastGain = HIGHSHELF_INIT_GAIN;
    pThis->SetDecay(HIGHSHELFIIR2_DECAY_SAMPLES);
    return true;
}

/**
  \brief Calculates the coefficients of a high shelf with a slope of 1 (the audio EQ cookbook form), normalized by
  a0.
  \param w           Shelf frequency in radians per sample.
  \param gainLinear  Gain of the shelf (linear amplitude).
*/
// 0x8315D048
void HighShelfIir2::CalculateFilterCoefficients(float w, float gainLinear)
{
    float sinW = static_cast<float>(sin(w));
    float cosW = static_cast<float>(cos(w));
    float alpha = sinW * HIGHSHELFIIR2_ALPHA_SCALE;
    float A = sqrtf(gainLinear);

    float a0Inverse = 1.0f / ((A + 1.0f) - (A - 1.0f) * cosW + sqrtf(A) * alpha * 2.0f);

    mCoefficients.a1 = ((A - 1.0f) - (A + 1.0f) * cosW) * a0Inverse * 2.0f;
    mCoefficients.a2 = ((A + 1.0f) - (A - 1.0f) * cosW - sqrtf(A) * alpha * 2.0f) * a0Inverse;
    mCoefficients.b0 = ((A - 1.0f) * cosW + sqrtf(A) * alpha * 2.0f + (A + 1.0f)) * a0Inverse * A;
    mCoefficients.b1 = ((A + 1.0f) * cosW + (A - 1.0f)) * a0Inverse * A * -2.0f;
    mCoefficients.b2 = ((A - 1.0f) * cosW + (A + 1.0f) - sqrtf(A) * alpha * 2.0f) * a0Inverse * A;
}

} // namespace core
} // namespace audio
} // namespace rw

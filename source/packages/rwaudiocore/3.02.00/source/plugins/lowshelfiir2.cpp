// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::LowShelfIir2: the second order IIR low shelf plug-in's descriptions, creation and coefficient
/// calculation (the processing is in lowshelfiir2process.cpp, the tool-side description in
/// lowshelfiir2toolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name comes from the Skate 2 PDB (rwaudiocore 4.04.00), CalculateFilterCoefficients sits between
/// GetPlugInDescRunTime and GetPlugInDescToolSide in the emission run (as highshelfiir2.cpp's). The descriptions are
/// the binary's data (.data 0x8447A8C4-0x8447A93B, in this order: maps, parameters, plug-in).

#include <math.h>
#include <stddef.h>
#include "rw/audio/core/plugins/lowshelfiir2.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/voice.h"

namespace rw {
namespace audio {
namespace core {

/// Samples the filter keeps ringing after its input stops (PlugIn::SetDecay).
#define LOWSHELFIIR2_DECAY_SAMPLES 700.0f

/// sin(w) times this is the shelf's alpha for a slope of 1 (sqrt(2) / 2, the binary's constant).
#define LOWSHELFIIR2_ALPHA_SCALE 0.70710653f

/// Channel configurations: any standard input, the same number of output channels.
ChannelMapPair LowShelfIir2::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time descriptions of the attributes: the shelf frequency (Hz) and its linear gain.
ParameterDescRunTime LowShelfIir2::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 96000.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.05, 20.0, NULL }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime LowShelfIir2::sPlugInDescRunTime =
{
    "LowShelfIir2",
    LowShelfIir2::GetSize,
    LowShelfIir2::CreateInstance,
    NULL,                   // no pre-process
    LowShelfIir2::Process,
    LowShelfIir2::sChannelMaps,
    LowShelfIir2::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    LowShelfIir2::GUID,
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
// 0x8315D840
PlugInDescRunTime *LowShelfIir2::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a low shelf plug-in: the shelf at 0 Hz with unity gain (no effect), the filter off.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x8318BA08
bool LowShelfIir2::CreateInstance(PlugIn *pPlugIn, void *)
{
    LowShelfIir2 *pThis = static_cast<LowShelfIir2 *>(pPlugIn);
    Initialize(pThis, offsetof(LowShelfIir2, mAttribute));

    pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 = LOWSHELF_INIT_FREQUENCY;
    pThis->mFilterState = FILTERSTATE_OFF;
    pThis->mLastNormalizedFrequency = LOWSHELF_INIT_FREQUENCY;
    pThis->mAttribute[ATTRIBUTE_SETGAIN].f32 = LOWSHELF_INIT_GAIN;
    pThis->mLastGain = LOWSHELF_INIT_GAIN;
    pThis->SetDecay(LOWSHELFIIR2_DECAY_SAMPLES);
    return true;
}

/**
  \brief Calculates the coefficients of a low shelf with a slope of 1 (the audio EQ cookbook form), normalized by
  a0.
  \param w           Shelf frequency in radians per sample.
  \param gainLinear  Gain of the shelf (linear amplitude).
*/
// 0x8315D850
void LowShelfIir2::CalculateFilterCoefficients(float w, float gainLinear)
{
    float sinW = static_cast<float>(sin(w));
    float cosW = static_cast<float>(cos(w));
    float alpha = sinW * LOWSHELFIIR2_ALPHA_SCALE;
    float A = sqrtf(gainLinear);

    float a0Inverse = 1.0f / ((A + 1.0f) + (A - 1.0f) * cosW + sqrtf(A) * alpha * 2.0f);

    mCoefficients.a1 = ((A + 1.0f) * cosW + (A - 1.0f)) * a0Inverse * -2.0f;
    mCoefficients.a2 = ((A + 1.0f) + (A - 1.0f) * cosW - sqrtf(A) * alpha * 2.0f) * a0Inverse;
    mCoefficients.b0 = ((A + 1.0f) - (A - 1.0f) * cosW + sqrtf(A) * alpha * 2.0f) * a0Inverse * A;
    mCoefficients.b1 = ((A - 1.0f) - (A + 1.0f) * cosW) * a0Inverse * A * 2.0f;
    mCoefficients.b2 = ((A + 1.0f) - (A - 1.0f) * cosW - sqrtf(A) * alpha * 2.0f) * a0Inverse * A;
}

} // namespace core
} // namespace audio
} // namespace rw

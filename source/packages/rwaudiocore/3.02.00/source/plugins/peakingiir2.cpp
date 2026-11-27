// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::PeakingIir2: the second order IIR peaking (parametric EQ band) plug-in's descriptions, creation
/// and coefficient calculation (the processing is in peakingiir2process.cpp, the tool-side description in
/// peakingiir2toolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name comes from the Skate 2 PDB (rwaudiocore 4.04.00, peakingiir2.cpp:120 for CreateInstance; it puts
/// CalculateFilterCoefficients in peakingiir2process.cpp, but in 3.02 the function sits between GetPlugInDescRunTime
/// and GetPlugInDescToolSide, as the other Iir2 plug-ins'). The descriptions are the binary's data
/// (.data 0x8447B5D0-0x8447B667, in this order: maps, plug-in, parameters).

#include <math.h>
#include <stddef.h>
#include "rw/audio/core/plugins/peakingiir2.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/voice.h"

namespace rw {
namespace audio {
namespace core {

/// Samples the filter keeps ringing after its input stops (PlugIn::SetDecay).
#define PEAKINGIIR2_DECAY_SAMPLES 1500.0f

/// Channel configurations: any standard input, the same number of output channels.
ChannelMapPair PeakingIir2::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime PeakingIir2::sPlugInDescRunTime =
{
    "PeakingIir2",
    PeakingIir2::GetSize,
    PeakingIir2::CreateInstance,
    NULL,                   // no pre-process
    PeakingIir2::Process,
    PeakingIir2::sChannelMaps,
    PeakingIir2::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    PeakingIir2::GUID,
    PLUGINTYPE_STANDARD,
    0,                      // constructor parameters
    ATTRIBUTE_MAX,
    0,                      // events
    0,
    0,
    0
};

/// Run-time descriptions of the attributes: the center frequency (Hz), its linear gain and the Q.
ParameterDescRunTime PeakingIir2::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 96000.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.05, 20.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.2, 20.0, NULL }
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x831604A0
PlugInDescRunTime *PeakingIir2::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a peaking plug-in: centered at 96 kHz with unity gain (no effect) and a Q of 3, the filter off.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x8318BC78
bool PeakingIir2::CreateInstance(PlugIn *pPlugIn, void *)
{
    PeakingIir2 *pThis = static_cast<PeakingIir2 *>(pPlugIn);
    Initialize(pThis, offsetof(PeakingIir2, mAttribute));

    pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 = PEAKING_INIT_FREQUENCY;
    pThis->mFilterState = FILTERSTATE_OFF;
    pThis->mLastNormalizedFrequency = PEAKING_INIT_FREQUENCY;
    pThis->mAttribute[ATTRIBUTE_SETGAIN].f32 = PEAKING_INIT_GAIN;
    pThis->mLastGain = PEAKING_INIT_GAIN;
    pThis->mAttribute[ATTRIBUTE_SETQ].f32 = PEAKING_INIT_Q;
    pThis->mLastQ = PEAKING_INIT_Q;
    pThis->SetDecay(PEAKINGIIR2_DECAY_SAMPLES);
    return true;
}

/**
  \brief Calculates the coefficients of a peaking EQ band (the audio EQ cookbook form), normalized by a0.
  \param w           Center frequency in radians per sample.
  \param gainLinear  Gain at the center frequency (linear amplitude).
  \param Q           Quality factor (center frequency over bandwidth).
*/
// 0x831604B0
void PeakingIir2::CalculateFilterCoefficients(float w, float gainLinear, float Q)
{
    float sinW = static_cast<float>(sin(w));
    float cosW = static_cast<float>(cos(w));
    float A = sqrtf(gainLinear);
    float alpha = sinW / (Q * 2.0f);

    float a0Inverse = 1.0f / (alpha / A + 1.0f);

    mCoefficients.a1 = a0Inverse * (cosW * -2.0f);
    mCoefficients.a2 = (1.0f - alpha / A) * a0Inverse;
    mCoefficients.b0 = (A * alpha + 1.0f) * a0Inverse;
    mCoefficients.b1 = a0Inverse * (cosW * -2.0f);
    mCoefficients.b2 = (1.0f - A * alpha) * a0Inverse;
}

} // namespace core
} // namespace audio
} // namespace rw

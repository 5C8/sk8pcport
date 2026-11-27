// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::BandPassIir2: the second order IIR band pass plug-in's descriptions, creation and filter
/// coefficients (the processing is in bandpassiir2process.cpp, the tool-side description in
/// bandpassiir2toolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the code addresses and the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB,
/// and the names of the locals are reconstructions (the coefficient formulas are those of the EAAudioCore
/// reference's Iir2::CalculateBandPassFilterCoefficients). The descriptions are the binary's data; their literals
/// sit together in .rdata (0x8227F3AC-0x8227FA64: the name, then bandpassiir2toolside.cpp's tool-side parameters
/// and help).

#include <math.h>
#include <stddef.h>
#include "rw/audio/core/plugins/bandpassiir2.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/voice.h"

namespace rw {
namespace audio {
namespace core {

/// Samples the filter keeps ringing after its input stops (PlugIn::SetDecay).
#define BANDPASSIIR2_DECAY_SAMPLES 1000.0f

/// Highest filter Q (center frequency / bandwidth); narrower bands are widened to keep the filter stable.
#define BANDPASSIIR2_MAX_Q 20.0f

/// Channel configurations: any standard input, the same number of output channels.
ChannelMapPair BandPassIir2::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the attributes (center frequency and bandwidth in Hz).
ParameterDescRunTime BandPassIir2::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 96000.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 192000.0, NULL }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime BandPassIir2::sPlugInDescRunTime =
{
    "BandPassIir2",
    BandPassIir2::GetSize,
    BandPassIir2::CreateInstance,
    NULL,                   // no pre-process
    BandPassIir2::Process,
    BandPassIir2::sChannelMaps,
    BandPassIir2::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    BandPassIir2::GUID,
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
// 0x8315C040
PlugInDescRunTime *BandPassIir2::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a band pass plug-in with both attributes at their initial value and sets its decay.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x8318B7B8
bool BandPassIir2::CreateInstance(PlugIn *pPlugIn, void *)
{
    BandPassIir2 *pThis = static_cast<BandPassIir2 *>(pPlugIn);
    Initialize(pThis, offsetof(BandPassIir2, mAttribute));

    // The last values differ from the normalized ones, so Process calculates the coefficients on the first frame.
    pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 = BANDPASS_INIT_FREQUENCY;
    pThis->mLastNormalizedFrequency = BANDPASS_INIT_FREQUENCY;
    pThis->mAttribute[ATTRIBUTE_SETBANDWIDTH].f32 = BANDPASS_INIT_BANDWIDTH;
    pThis->mLastNormalizedBandwidth = BANDPASS_INIT_BANDWIDTH;
    pThis->SetDecay(BANDPASSIIR2_DECAY_SAMPLES);
    return true;
}

/**
  \brief Computes the biquad band pass coefficients (constant 0 dB peak gain) for a normalized center frequency and
  bandwidth.
  \param w   The center frequency as an angular frequency (radians per sample).
  \param bw  The bandwidth, likewise.
*/
// 0x8315C050
void BandPassIir2::CalculateFilterCoefficients(float w, float bw)
{
    float q = w / bw;
    if (q > BANDPASSIIR2_MAX_Q)
        q = BANDPASSIIR2_MAX_Q;

    float sinW = static_cast<float>(sin(w));
    float alpha = sinW / (q * 2.0f);

    // Normalized to a0 (the filter's implicit 1).
    float invA0 = 1.0f / (alpha + 1.0f);

    float cosW = static_cast<float>(cos(w));

    mCoefficients.a1 = invA0 * (cosW * -2.0f);
    mCoefficients.a2 = (1.0f - alpha) * invA0;
    mCoefficients.b0 = invA0 * alpha;
    mCoefficients.b1 = 0.0f;
    mCoefficients.b2 = -(invA0 * alpha);
}

} // namespace core
} // namespace audio
} // namespace rw

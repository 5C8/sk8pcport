// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::BandPassFir64: the FIR band pass plug-in's descriptions, size, creation and coefficient
/// calculation (the processing is in bandpassfir64process.cpp, the tool-side description in
/// bandpassfir64toolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the definition order follows the code addresses and the EAAudioCore reference (bandpassfir64.cpp), the names of
/// the locals are reconstructions. The descriptions are the binary's data; their literals sit together in .rdata
/// (0x8227EE30-0x8227F3AB: the name, then bandpassfir64toolside.cpp's tool-side parameters and help). GetSize (not
/// in stripped.tsv) is emitted right before Process, so it is the last of this file's functions in that emission
/// run; 4.04.00 has it here too (bandpassfir64.cpp:113, between GetPlugInDescRunTime and CreateInstance).

#include <math.h>
#include <stddef.h>
#include "rw/audio/core/plugins/bandpassfir64.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/private/fir64.h"
#include "../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/// Channel configurations: any standard input, the same number of output channels.
ChannelMapPair BandPassFir64::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the attributes (center frequency and bandwidth in Hz).
ParameterDescRunTime BandPassFir64::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 96000.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 192000.0, NULL }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime BandPassFir64::sPlugInDescRunTime =
{
    "BandPassFir64",
    BandPassFir64::GetSize,
    BandPassFir64::CreateInstance,
    NULL,                   // no pre-process
    BandPassFir64::Process,
    BandPassFir64::sChannelMaps,
    BandPassFir64::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    BandPassFir64::GUID,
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
// 0x8315BEE8
PlugInDescRunTime *BandPassFir64::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Gives the memory a band pass plug-in needs: the plug-in and, 8-byte aligned behind it, its Fir64.
  \param pPlugInConfig  The plug-in's configuration (output channel count).
  \return               Bytes.
*/
// 0x83172778
unsigned int BandPassFir64::GetSize(PlugInConfig *pPlugInConfig)
{
    unsigned int size = sizeof(BandPassFir64);
    LinearAllocAddSize(size, Fir64::GetSize(pPlugInConfig->outputChannels, FILTER_ORDER), 8);
    return size;
}

/**
  \brief Constructs a band pass plug-in: both attributes at their initial value, the latency and decay of the
  64th order FIR, and the Fir64 behind the plug-in.
  \param pPlugIn  The plug-in's memory (GetSize bytes).
  \return         True.
*/
// 0x83181918
bool BandPassFir64::CreateInstance(PlugIn *pPlugIn, void *)
{
    BandPassFir64 *pThis = static_cast<BandPassFir64 *>(pPlugIn);
    Initialize(pThis, offsetof(BandPassFir64, mAttribute));

    // The last values differ from the normalized ones, so Process calculates the coefficients on the first frame.
    pThis->mLastNormalizedFrequency = BANDPASS_INIT_FREQUENCY;
    pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 = BANDPASS_INIT_FREQUENCY;
    pThis->mAttribute[ATTRIBUTE_SETBANDWIDTH].f32 = BANDPASS_INIT_BANDWIDTH;
    pThis->mLastNormalizedBandwidth = BANDPASS_INIT_BANDWIDTH;

    // A linear phase FIR delays by half its order and rings for its whole order.
    pThis->SetLatency(FILTER_ORDER / 2);
    pThis->SetDecay(FILTER_ORDER);

    // The Fir64 lives right behind the plug-in.
    unsigned int pMemBlock = reinterpret_cast<unsigned int>(pThis) + sizeof(*pThis);
    unsigned int pFir64Mem;
    LinearAlloc(pFir64Mem, pMemBlock, Fir64::GetSize(pThis->GetOutputChannels(), FILTER_ORDER), 8);
    Fir64::CreateInstance(pThis->GetSystem(), pThis->GetOutputChannels(), FILTER_ORDER, pFir64Mem);

    // An offset, not a pointer, as in the reference (pointers are not valid on the PS3's SPUs).
    pThis->mFir64Offset = static_cast<unsigned short>(pFir64Mem - reinterpret_cast<unsigned int>(pThis));
    return true;
}

/**
  \brief Calculates the FIR coefficients of an ideal band pass (the difference of two sinc low passes) and applies
  the Hamming window. The response is symmetric, so only the first half and the center coefficient are kept.
  \param w   Center frequency in radians per sample.
  \param bw  Bandwidth in radians per sample.
*/
// 0x8315BEF8
void BandPassFir64::CalculateFilterCoefficients(float w, float bw)
{
    Fir64 *pFir64 = reinterpret_cast<Fir64 *>(reinterpret_cast<unsigned int>(this) + mFir64Offset);

    // Band edges, limited to 0..pi.
    float lowW = w - bw * 0.5f;
    if (lowW < 0.0f)
        lowW = 0.0f;

    float highW = bw * 0.5f + w;
    if (highW > PI)
        highW = PI;

    // Taps n = -32 .. -1 of the impulse response.
    for (int i = 0; i < FILTER_ORDER / 2; ++i)
    {
        float n = static_cast<float>(i - FILTER_ORDER / 2);
        mCoefficients[i] = (sin(n * highW) - sin(n * lowW)) / (n * PI);
    }

    // The center tap is the limit of the expression above at n = 0.
    mCoefficients[FILTER_ORDER / 2] = (highW - lowW) * (1.0f / PI);

    pFir64->HammingWindow(mCoefficients, FILTER_ORDER);
}

} // namespace core
} // namespace audio
} // namespace rw

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::LowPassFir64: the FIR low pass plug-in's descriptions, size, creation and coefficient
/// calculation (the processing is in lowpassfir64process.cpp, the tool-side description in
/// lowpassfir64toolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// in the same layout as highpassfir64.cpp; the order of the definitions follows the Skate 2 PDB (lowpassfir64.cpp:96
/// GetSize, :109 CreateInstance). The names of the locals are reconstructions. The descriptions are the binary's data
/// (.data 0x8447A7AC-0x8447A803, in this order: maps, parameters, plug-in).

#include <math.h>
#include <stddef.h>
#include "rw/audio/core/plugins/lowpassfir64.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/private/fir64.h"
#include "../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/// Channel configurations: any standard input, the same number of output channels.
ChannelMapPair LowPassFir64::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the attribute (cutoff frequency in Hz).
ParameterDescRunTime LowPassFir64::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 96000.0, NULL }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime LowPassFir64::sPlugInDescRunTime =
{
    "LowPassFir64",
    LowPassFir64::GetSize,
    LowPassFir64::CreateInstance,
    NULL,                   // no pre-process
    LowPassFir64::Process,
    LowPassFir64::sChannelMaps,
    LowPassFir64::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    LowPassFir64::GUID,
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
// 0x8315D618
PlugInDescRunTime *LowPassFir64::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Gives the memory a low pass plug-in needs: the plug-in and, 8-byte aligned behind it, its Fir64.
  \param pPlugInConfig  The plug-in's configuration (output channel count).
  \return               Bytes.
*/
// 0x831736F0
unsigned int LowPassFir64::GetSize(PlugInConfig *pPlugInConfig)
{
    unsigned int size = sizeof(LowPassFir64);
    LinearAllocAddSize(size, Fir64::GetSize(pPlugInConfig->outputChannels, FILTER_ORDER), 8);
    return size;
}

/**
  \brief Constructs a low pass plug-in: the cutoff at its initial value (1000000 Hz, above any Nyquist frequency: no
  filtering), the latency and decay
  of the 64th order FIR, and the Fir64 behind the plug-in.
  \param pPlugIn  The plug-in's memory (GetSize bytes).
  \return         True.
*/
// 0x83181F78
bool LowPassFir64::CreateInstance(PlugIn *pPlugIn, void *)
{
    LowPassFir64 *pThis = static_cast<LowPassFir64 *>(pPlugIn);
    Initialize(pThis, offsetof(LowPassFir64, mAttribute));

    pThis->mLastNormalizedFrequency = LOWPASS_INIT_FREQUENCY;
    pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 = LOWPASS_INIT_FREQUENCY;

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
  \brief Calculates the FIR coefficients of an ideal low pass (a sinc) and applies the Hamming window. The response
  is symmetric, so only the first half and the center coefficient are kept.
  \param w  Cutoff frequency in radians per sample.
*/
// 0x8315D628
void LowPassFir64::CalculateFilterCoefficients(float w)
{
    Fir64 *pFir64 = reinterpret_cast<Fir64 *>(reinterpret_cast<unsigned int>(this) + mFir64Offset);

    // Taps n = -32 .. -1 of the impulse response.
    for (int i = 0; i < FILTER_ORDER / 2; ++i)
    {
        float n = static_cast<float>(i - FILTER_ORDER / 2);
        mCoefficients[i] = sin(n * w) / (n * PI);
    }

    // The center tap is the limit of the expression above at n = 0.
    mCoefficients[FILTER_ORDER / 2] = w * (1.0f / PI);

    pFir64->HammingWindow(mCoefficients, FILTER_ORDER);
}

} // namespace core
} // namespace audio
} // namespace rw

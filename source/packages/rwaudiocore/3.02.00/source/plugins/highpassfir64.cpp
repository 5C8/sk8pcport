// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::HighPassFir64: the FIR high pass plug-in's descriptions, size, creation and coefficient
/// calculation (the processing is in highpassfir64process.cpp, the tool-side description in
/// highpassfir64toolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// in the same layout as bandpassfir64.cpp (the Skate 2 PDB file list names highpassfir64.cpp; its GetSize and
/// CreateInstance are /OPT:ICF folds with LowPassFir64's there, at lowpassfir64.cpp:96 and :109, but separate
/// functions in Skate 1). The names of the locals are reconstructions. The descriptions are the binary's data
/// (.data 0x8447A3D0-0x8447A427, in this order). GetSize is emitted right before Process, so it is the last of this
/// file's functions in that emission run.

#include <math.h>
#include <stddef.h>
#include "rw/audio/core/plugins/highpassfir64.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/private/fir64.h"
#include "../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/// Channel configurations: any standard input, the same number of output channels.
ChannelMapPair HighPassFir64::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime HighPassFir64::sPlugInDescRunTime =
{
    "HighPassFir64",
    HighPassFir64::GetSize,
    HighPassFir64::CreateInstance,
    NULL,                   // no pre-process
    HighPassFir64::Process,
    HighPassFir64::sChannelMaps,
    HighPassFir64::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    HighPassFir64::GUID,
    PLUGINTYPE_STANDARD,
    0,                      // constructor parameters
    ATTRIBUTE_MAX,
    0,                      // events
    0,
    0,
    0
};

/// Run-time description of the attribute (cutoff frequency in Hz).
ParameterDescRunTime HighPassFir64::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 96000.0, NULL }
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x8315CDF8
PlugInDescRunTime *HighPassFir64::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Gives the memory a high pass plug-in needs: the plug-in and, 8-byte aligned behind it, its Fir64.
  \param pPlugInConfig  The plug-in's configuration (output channel count).
  \return               Bytes.
*/
// 0x831731C0
unsigned int HighPassFir64::GetSize(PlugInConfig *pPlugInConfig)
{
    unsigned int size = sizeof(HighPassFir64);
    LinearAllocAddSize(size, Fir64::GetSize(pPlugInConfig->outputChannels, FILTER_ORDER), 8);
    return size;
}

/**
  \brief Constructs a high pass plug-in: the cutoff at its initial value (0, no filtering), the latency and decay
  of the 64th order FIR, and the Fir64 behind the plug-in.
  \param pPlugIn  The plug-in's memory (GetSize bytes).
  \return         True.
*/
// 0x83181E18
bool HighPassFir64::CreateInstance(PlugIn *pPlugIn, void *)
{
    HighPassFir64 *pThis = static_cast<HighPassFir64 *>(pPlugIn);
    Initialize(pThis, offsetof(HighPassFir64, mAttribute));

    pThis->mLastNormalizedFrequency = HIGHPASS_INIT_FREQUENCY;
    pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 = HIGHPASS_INIT_FREQUENCY;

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
  \brief Calculates the FIR coefficients of an ideal high pass (an all pass minus a sinc low pass) and applies the
  Hamming window. The response is symmetric, so only the first half and the center coefficient are kept.
  \param w  Cutoff frequency in radians per sample.
*/
// 0x8315CE08
void HighPassFir64::CalculateFilterCoefficients(float w)
{
    Fir64 *pFir64 = reinterpret_cast<Fir64 *>(reinterpret_cast<unsigned int>(this) + mFir64Offset);

    // Taps n = -32 .. -1 of the impulse response.
    for (int i = 0; i < FILTER_ORDER / 2; ++i)
    {
        float n = static_cast<float>(i - FILTER_ORDER / 2);
        mCoefficients[i] = (sin(n * PI) - sin(n * w)) / (n * PI);
    }

    // The center tap is the limit of the expression above at n = 0.
    mCoefficients[FILTER_ORDER / 2] = 1.0f - w * (1.0f / PI);

    pFir64->HammingWindow(mCoefficients, FILTER_ORDER);
}

} // namespace core
} // namespace audio
} // namespace rw

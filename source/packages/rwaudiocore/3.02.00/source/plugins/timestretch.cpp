// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::TimeStretch: the time stretch plug-in's constants and run-time description, creation and release
/// (the processing is in timestretchprocess.cpp, the tool-side description in timestretchtoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// following EAAudioCore's timestretch.cpp (names, order; timestretch.cpp:130-292 in the Skate 2 PDB). 3.02.00 has no
/// mLastAttributeStretchRatio (PreProcess compares the attribute with mStretchRatio) and allocates its buffers through
/// System::Alloc.

#include <stddef.h>
#include "rw/audio/core/plugins/timestretch.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"
#include "../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

const float TimeStretch::WINDOWSIZEDEFAULT = 9.0f;      // 9 msec (= 111 Hz minimum frequency)
const float TimeStretch::STRETCHRATIODEFAULT = 1.0f;

/// Channel configurations: any channel count, output the same as the input.
ChannelMapPair TimeStretch::sChannelMaps[] =
{
    { CHANNELMAPVALUE_ANY, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime TimeStretch::sPlugInDescRunTime =
{
    "TimeStretch",
    TimeStretch::GetSize,
    TimeStretch::CreateInstance,
    TimeStretch::PreProcess,
    TimeStretch::Process,
    TimeStretch::sChannelMaps,
    TimeStretch::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    TimeStretch::GUID,
    PLUGINTYPE_INPUT_PROCESS,
    3,                      // constructor parameters
    ATTRIBUTE_MAX,
    0,                      // events
    0,
    0,
    0
};

/// Run-time descriptions of the constructor parameters (window size in ms, MultiChannelMode, Efficiency) and of the
/// stretch ratio attribute. The tool-side pointers are filled in by GetPlugInDescToolSide.
ParameterDescRunTime TimeStretch::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 1.0, 15.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_ENUM, 0.0, 1.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_ENUM, 1.0, 32.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.5, 2.0, NULL }
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x83162768
PlugInDescRunTime *TimeStretch::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Frees the sample buffers.
*/
// 0x83162778
void TimeStretch::ReleaseEvent()
{
    if (mpBuffers)
    {
        GetSystem()->Free(mpBuffers);
        mpBuffers = 0;
    }
}

/**
  \brief Gives the size of a time stretch instance: the plug-in and the per-channel state (the sample buffers are
  allocated separately).
  \param pPlugInConfig  The output channel count.
  \return               The size in bytes.
*/
// 0x83175B18
unsigned int TimeStretch::GetSize(PlugInConfig *pPlugInConfig)
{
    unsigned int size = sizeof(TimeStretch);
    LinearAllocAddSize(size, pPlugInConfig->outputChannels * sizeof(TSChanData), 8);
    return size;
}

/**
  \brief Constructs a time stretch: takes the window size, multichannel mode and efficiency (defaults 9 ms,
  independent channels, EFFICIENCY_6), lays out the per-channel state after the plug-in, allocates every channel's
  two input windows and output buffer (plus two combined input windows in combined mode) in one block, and starts
  unstretched.
  \param pPlugIn             The plug-in's memory (GetSize bytes).
  \param pConstructorParams  ConstructorParams, or NULL for the defaults.
  \return                    True.
*/
// 0x83183A10
bool TimeStretch::CreateInstance(PlugIn *pPlugIn, void *pConstructorParams)
{
    TimeStretch *pThis = static_cast<TimeStretch *>(pPlugIn);
    Initialize(pThis, offsetof(TimeStretch, mAttribute));

    System *pSystem = pThis->GetSystem();

    float windowSize;
    int multiChannelMode;
    int efficiency;
    if (pConstructorParams)
    {
        ConstructorParams *pParams = static_cast<ConstructorParams *>(pConstructorParams);
        windowSize = pParams->windowSize;
        multiChannelMode = static_cast<int>(pParams->multiChannelMode);
        efficiency = static_cast<int>(pParams->efficiency);
    }
    else
    {
        windowSize = WINDOWSIZEDEFAULT;
        multiChannelMode = MULTICHANNELMODE_INDEPENDENT_CHANNELS;
        efficiency = EFFICIENCY_6;
    }

    int windowSizeSamples = CalcWindowSizeInSamples(windowSize, pSystem->GetSampleRate());

    unsigned int cursor = reinterpret_cast<unsigned int>(pThis) + sizeof(TimeStretch);
    int channels = pThis->GetOutputChannels();
    unsigned int tsChanDataAddress;
    LinearAlloc(tsChanDataAddress, cursor, channels * sizeof(TSChanData), 8);
    pThis->mTSChanDataOffset = static_cast<unsigned short>(tsChanDataAddress - reinterpret_cast<unsigned int>(pThis));
    TSChanData *pTSChanData = pThis->GetTSChanData();

    // Buffer sizes, rounded up to the DMA alignment.
    unsigned int bufferSizeTotal = 0;
    int inputBufferWindowSize = AlignUp(windowSizeSamples * static_cast<int>(sizeof(float)), 16);
    pThis->mInputBufferWindowSize = inputBufferWindowSize;
    pThis->mOutputBufferSizeSamples = OUTPUTBUFFERWINDOWS * windowSizeSamples;
    int outputBufferSize = AlignUp(pThis->mOutputBufferSizeSamples * static_cast<int>(sizeof(float)), 16);
    pThis->mOutputBufferSize = outputBufferSize;

    for (int i = 0; i < channels; i++)
    {
        for (int j = 0; j < INPUTBUFFERWINDOWS; j++)
            LinearAllocAddSize(bufferSizeTotal, static_cast<unsigned int>(inputBufferWindowSize), 16);
        LinearAllocAddSize(bufferSizeTotal, static_cast<unsigned int>(outputBufferSize), 16);
    }

    if (multiChannelMode == MULTICHANNELMODE_COMBINED_CHANNELS)
    {
        for (int j = 0; j < INPUTBUFFERWINDOWS; j++)
            LinearAllocAddSize(bufferSizeTotal, static_cast<unsigned int>(inputBufferWindowSize), 16);
    }

    pThis->mpBuffers = pSystem->Alloc(bufferSizeTotal, "rw::audio::core::TimeStretch - Samples Buffers");
    cursor = reinterpret_cast<unsigned int>(pThis->mpBuffers);

    for (int i = 0; i < channels; i++)
    {
        for (int j = 0; j < INPUTBUFFERWINDOWS; j++)
            LinearAlloc(pTSChanData[i].pInBuffer[j], cursor, static_cast<unsigned int>(inputBufferWindowSize), 16);
        LinearAlloc(pTSChanData[i].pOutBuffer, cursor, static_cast<unsigned int>(outputBufferSize), 16);
    }

    if (multiChannelMode == MULTICHANNELMODE_COMBINED_CHANNELS)
    {
        for (int j = 0; j < INPUTBUFFERWINDOWS; j++)
            LinearAlloc(pThis->mpCombinedInBuffer[j], cursor, static_cast<unsigned int>(inputBufferWindowSize), 16);
    }

    pThis->mStretchRatio = STRETCHRATIODEFAULT;
    pThis->mAttribute[ATTRIBUTE_STRETCHRATIO].f32 = STRETCHRATIODEFAULT;
    pThis->mNumChannels = static_cast<unsigned int>(channels);
    pThis->mWindowSize = windowSize;
    pThis->mWindowSizeSamples = windowSizeSamples;
    pThis->mCoarseCorrGranularity = efficiency;
    pThis->mMultiChannelMode = multiChannelMode;
    pThis->mpBufferStart = 0;
    pThis->mInputBufferSamples = 0;
    pThis->mOldestInBuffer = 0;
    pThis->mPeakCorrChannel = 0;

    if (pThis->mStretchRatio == 1.0f)
        pThis->mTSState = TSSTATE_NOTSTRETCHING;
    else
        pThis->mTSState = TSSTATE_STRETCHING;

    for (int i = 0; i < channels; i++)
    {
        pTSChanData[i].sampleError = 0.0f;
        pTSChanData[i].outputSamplesBuffered = 0;
        pTSChanData[i].outputBufferStart = 0;
    }

    return true;
}

} // namespace core
} // namespace audio
} // namespace rw

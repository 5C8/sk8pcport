// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Resample: the resampler plug-in's run-time description, size and creation (the processing is in
/// resampleprocess.cpp, the tool-side description in resampletoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name comes from the Skate 2 PDB (rwaudiocore 4.04.00, resample.cpp:91-104), the code follows
/// EAAudioCore's resample.cpp. The descriptions are the binary's data (.data 0x8447B8E4-0x8447B93B).

#include <stddef.h>
#include "rw/audio/core/plugins/resample.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"
#include "../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/// Channel configurations: any input, the same number of output channels.
ChannelMapPair Resample::sChannelMaps[] =
{
    { CHANNELMAPVALUE_ANY, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the pitch attribute (a ratio).
ParameterDescRunTime Resample::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 32.0, NULL }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime Resample::sPlugInDescRunTime =
{
    "Resample",
    Resample::GetSize,
    Resample::CreateInstance,
    Resample::PreProcess,
    Resample::Process,
    Resample::sChannelMaps,
    Resample::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    Resample::GUID,
    PLUGINTYPE_INPUT_RESAMPLE,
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
// 0x83160968
PlugInDescRunTime *Resample::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Size of a resampler: the plug-in and its history buffer (MAX_RESAMPLE_HISTORY samples per channel).
  \param pPlugInConfig  The configuration (output channels).
  \return               The size in bytes.
*/
// 0x83174418
unsigned int Resample::GetSize(PlugInConfig *pPlugInConfig)
{
    return sizeof(Resample) + pPlugInConfig->outputChannels * MAX_RESAMPLE_HISTORY * sizeof(float);
}

/**
  \brief Constructs a resampler: places and clears the history buffer after the plug-in, pitch 1, the source rate
  taken as the system's, and an impossible requested ratio so the first PreProcess calculates the increment.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x83182630
bool Resample::CreateInstance(PlugIn *pPlugIn, void *)
{
    Resample *pThis = static_cast<Resample *>(pPlugIn);
    Initialize(pThis, offsetof(Resample, mAttribute));

    // The history buffer is located via an offset from the this pointer.
    unsigned int historyBufferSize = pThis->GetOutputChannels() * MAX_RESAMPLE_HISTORY * sizeof(float);
    unsigned int pHistoryBuffer = AlignUp(reinterpret_cast<unsigned int>(pThis) + sizeof(Resample), 8);
    pThis->mHistoryBufferOffset = static_cast<unsigned short>(pHistoryBuffer - reinterpret_cast<unsigned int>(pThis));
    MemSet(pThis->GetHistoryBuffer(), 0, historyBufferSize);

    pThis->mIncr16_16 = 0;
    pThis->mAcc16_16 = 0;
    pThis->mCurrentHistorySamples = 0;
    pThis->mTargetHistorySamples = 2;
    pThis->mPreviousSampleRate = pThis->GetSystem()->GetSampleRate();
    pThis->mAttribute[ATTRIBUTE_SETPITCH].f32 = 1.0f;
    pThis->mRequestedResampleRatio = -1.0f;
    return true;
}

} // namespace core
} // namespace audio
} // namespace rw

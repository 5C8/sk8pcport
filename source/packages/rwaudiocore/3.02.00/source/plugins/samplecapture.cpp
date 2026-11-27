// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SampleCapture: the sample capture plug-in's run-time description, size, creation, events and the
/// timer client that hands the captured samples to the client (the processing is in samplecaptureprocess.cpp, the
/// tool-side description in samplecapturetoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name and the functions' order come from the Skate 2 PDB (rwaudiocore 4.04.00, samplecapture.cpp:175-384),
/// the code follows EAAudioCore's samplecapture.cpp. The descriptions are the binary's data
/// (.data 0x8447BCF8-0x8447BDFF, in the binary's order).

#include <math.h>
#include <stddef.h>
#include <string.h>
#include "rw/audio/core/plugins/samplecapture.h"
#include "rw/audio/core/channel.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"
#include "../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/// Channel configurations: any standard input, the same number of output channels.
ChannelMapPair SampleCapture::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime SampleCapture::sPlugInDescRunTime =
{
    "SampleCapture",
    SampleCapture::GetSize,
    SampleCapture::CreateInstance,
    NULL,                   // no pre-process
    SampleCapture::Process,
    SampleCapture::sChannelMaps,
    SampleCapture::sParameterDescRunTime,
    SampleCapture::sEventDescRunTime,
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    SampleCapture::GUID,
    PLUGINTYPE_STANDARD,
    0,                      // constructor parameters
    ATTRIBUTE_MAX,
    2,                      // events
    0,
    0,
    0
};

/// Run-time descriptions of the is-recording attribute (an output) and the EVENT_START parameters (StartParams).
ParameterDescRunTime SampleCapture::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 1.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 4000.0, 192000.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 8.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 0.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_POINTER, 0.0, 0.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_POINTER, 0.0, 0.0, NULL }
};

/// Run-time descriptions of the events: EVENT_START (NUM_STARTPARAMS parameters) and EVENT_STOP.
EventDescRunTime SampleCapture::sEventDescRunTime[] =
{
    { NUM_STARTPARAMS, NULL },
    { NUM_STOPPARAMS, NULL }
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x831613B0
PlugInDescRunTime *SampleCapture::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Size of a sample capture plug-in: the plug-in and its resampling history (MAX_RESAMPLE_HISTORY samples for
  each of MAX_CHANNELS channels).
  \return  The size in bytes.
*/
// 0x83174BD8
unsigned int SampleCapture::GetSize(PlugInConfig *)
{
    unsigned int size = sizeof(SampleCapture);
    unsigned int historyBufferSize = MAX_CHANNELS * MAX_RESAMPLE_HISTORY * sizeof(float);
    LinearAllocAddSize(size, historyBufferSize, 8);
    return size;
}

/**
  \brief Constructs a sample capture plug-in: not recording, no buffer, and a cleared history buffer placed after the
  plug-in.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x83183280
bool SampleCapture::CreateInstance(PlugIn *pPlugIn, void *)
{
    SampleCapture *pThis = static_cast<SampleCapture *>(pPlugIn);
    Initialize(pThis, offsetof(SampleCapture, mAttribute));

    pThis->mpBuf = NULL;
    pThis->mNumBytesBuffered = 0;
    pThis->mCallback = NULL;

    // The history buffer is located via an offset from the this pointer.
    unsigned int historyBufferSize = MAX_CHANNELS * MAX_RESAMPLE_HISTORY * sizeof(float);
    unsigned int pMemBlock = reinterpret_cast<unsigned int>(pThis) + sizeof(SampleCapture);
    unsigned int pHistoryBuffer;
    LinearAlloc(pHistoryBuffer, pMemBlock, historyBufferSize, 8);
    pThis->mHistoryBufferOffset = static_cast<unsigned short>(pHistoryBuffer - reinterpret_cast<unsigned int>(pThis));

    pThis->mAttribute[ATTRIBUTE_ISRECORDING].f32 = 0.0f;
    MemSet(pThis->GetHistoryBuffer(), 0, historyBufferSize);
    return true;
}

/**
  \brief Releases the plug-in: stops any recording and frees the capture buffer.
*/
// 0x8318BEF8
void SampleCapture::ReleaseEvent()
{
    // Run the stop handler directly to remove the timer client.
    Command command;
    command.pObject = this;
    StopHandler(&command);

    if (mpBuf)
        GetSystem()->Free(mpBuf);
}

/**
  \brief Queues an event's command for the mixer thread.
  \param event             The event (EventId).
  \param pParameterBuffer  EVENT_START: the StartParams.
*/
// 0x83193A70
void SampleCapture::EventEvent(int event, void *pParameterBuffer)
{
    System *pSystem = GetSystem();

    if (event == EVENT_START)
    {
        // The Command header, the size of the whole command (so the handler can return it), then the StartParams.
        const unsigned int commandLength = AlignUp(
            static_cast<unsigned int>(sizeof(Command) + sizeof(unsigned int) + sizeof(StartParams)),
            System::COMMAND_ALIGNMENT);

        Command *pCommand = pSystem->GetCommandSlot(commandLength);
        pCommand->handler = StartHandler;
        pCommand->pObject = this;

        unsigned int *pSizeOfCommand = reinterpret_cast<unsigned int *>(pCommand + 1);
        *pSizeOfCommand = commandLength;
        memcpy(pSizeOfCommand + 1, pParameterBuffer, sizeof(StartParams));
    }
    else if (event == EVENT_STOP)
    {
        pSystem->SetHandler(StopHandler, this);
    }
}

/**
  \brief Command handler of EVENT_START: takes the recording format and callback, allocates the capture buffer (one
  mixer frame resampled to the recording rate) and adds the timer client that hands the samples to the client.
  Ignored while recording.
  \param pCommand  The command EventEvent queued (Command, its size, the StartParams).
  \return          The size of the command; 0 when the buffer cannot be allocated (binary behaviour, kept).
*/
// 0x8318BF70
int SampleCapture::StartHandler(Command *pCommand)
{
    SampleCapture *pThis = static_cast<SampleCapture *>(pCommand->pObject);
    unsigned int *pSizeOfCommand = reinterpret_cast<unsigned int *>(pCommand + 1);
    StartParams *pStartParams = reinterpret_cast<StartParams *>(pSizeOfCommand + 1);

    // Detect duplicate starts and ignore them, or resources would leak.
    if (pThis->mCallback)
        return *pSizeOfCommand;

    pThis->mNumBytesBuffered = 0;
    pThis->mSamplingRate = pStartParams->samplingRate;
    pThis->mSamplingFormat = static_cast<unsigned int>(pStartParams->samplingFormat);
    pThis->mNumChannels = static_cast<unsigned int>(pStartParams->numChannels);
    pThis->mCallback = pStartParams->callback;
    pThis->mUserData = pStartParams->userData;

    switch (pThis->mSamplingFormat)
    {
    case FORMAT_16BIT_INT_LE:
        pThis->mSizeOfSample = sizeof(short);
        break;
    default:
        break;
    }

    pThis->mNumResampledSamples =
        static_cast<unsigned int>(ceilf((MIXER_FRAME_SIZE * pThis->mSamplingRate) / pThis->GetSystem()->GetSampleRate()));

    // The buffer size is a multiple of 16.
    pThis->mSizeOfBuffer = (pThis->mSizeOfSample * pThis->mNumChannels * pThis->mNumResampledSamples + 15) & ~15;

    pThis->mpBuf = static_cast<short *>(pThis->GetSystem()->Alloc(pThis->mSizeOfBuffer,
        "rw::audio::core::SampleCapture::mpBuf"));
    if (!pThis->mpBuf)
        return 0;

    // Resampling starts afresh; the impossible requested ratio forces Process to calculate the increment.
    pThis->mIncr16_16 = 0;
    pThis->mAcc16_16 = 0;
    pThis->mCurrentHistorySamples = 0;
    pThis->mTargetHistorySamples = 2;
    pThis->mTimerClient.SetContext(pThis);
    pThis->mRequestedResampleRatio = -1.0f;
    pThis->mTimerClient.SetCallback(RwacTimerClient);

    pThis->GetSystem()->AddTimerClient(&pThis->mTimerClient, TimerClient::STAGE_BEFORE_PROCESS);
    pThis->mAttribute[ATTRIBUTE_ISRECORDING].f32 = 1.0f;
    return *pSizeOfCommand;
}

/**
  \brief Command handler of EVENT_STOP: stops recording (removes the timer client). Ignored when not recording.
  \param pCommand  The command.
  \return          Size of the command.
*/
// 0x83183318
int SampleCapture::StopHandler(Command *pCommand)
{
    SampleCapture *pThis = static_cast<SampleCapture *>(pCommand->pObject);

    if (pThis->mCallback)
    {
        pThis->mCallback = NULL;
        pThis->GetSystem()->RemoveTimerClient(&pThis->mTimerClient);
        pThis->mAttribute[ATTRIBUTE_ISRECORDING].f32 = 0.0f;
    }

    return sizeof(*pCommand);
}

/**
  \brief Timer client (STAGE_BEFORE_PROCESS): hands the samples Process buffered to the client's callback, or a
  buffer of silence when Process produced none, so the recording keeps the timing of the signal.
  \param pContext  The SampleCapture.
*/
// 0x831613C0
void SampleCapture::RwacTimerClient(void *pContext, float)
{
    SampleCapture *pThis = static_cast<SampleCapture *>(pContext);

    unsigned int numBytesBuffered = pThis->mNumBytesBuffered;
    if (numBytesBuffered == 0)
    {
        MemSet(pThis->mpBuf, 0, pThis->mSizeOfBuffer);
        numBytesBuffered = pThis->mSizeOfBuffer;
    }

    pThis->mCallback(pThis->mpBuf, numBytesBuffered, pThis->mUserData);
    pThis->mNumBytesBuffered = 0;
}

} // namespace core
} // namespace audio
} // namespace rw

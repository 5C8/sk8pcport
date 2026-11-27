// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ReverbIR1: the impulse response (convolution) reverb plug-in's run-time description, creation,
/// events and filter configuration (the processing is in reverbir1process.cpp, the tool-side description in
/// reverbir1toolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name and the functions' order come from the Skate 2 PDB (rwaudiocore 4.04.00, reverbir1.cpp:143-267).
/// The descriptions are the binary's data (.data 0x8447B970-0x8447B9E3).

#include "rw/audio/core/plugins/reverbir1.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"

namespace rw {
namespace audio {
namespace core {

/// Channel configurations: any standard input to the same count, or mono to 2, 4 or 6 channels.
ChannelMapPair ReverbIR1::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, CHANNELMAPVALUE_SAMEASINPUT },
    { 1, 2 },
    { 1, 4 },
    { 1, 6 },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the EVENT_APPLYREVERB parameter (the impulse response file).
ParameterDescRunTime ReverbIR1::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_POINTER, 0.0, 0.0, NULL }
};

/// Run-time descriptions of the events: EVENT_APPLYREVERB (one parameter) and EVENT_STOPREVERB.
EventDescRunTime ReverbIR1::sEventDescRunTime[] =
{
    { 1, NULL },
    { 0, NULL }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime ReverbIR1::sPlugInDescRunTime =
{
    "ReverbIR1",
    ReverbIR1::GetSize,
    ReverbIR1::CreateInstance,
    NULL,                   // no pre-process
    ReverbIR1::Process,
    ReverbIR1::sChannelMaps,
    ReverbIR1::sParameterDescRunTime,
    ReverbIR1::sEventDescRunTime,
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    ReverbIR1::GUID,
    PLUGINTYPE_STANDARD,
    0,                      // constructor parameters
    0,                      // attributes
    2,                      // events
    0,
    0,
    0
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x83160F68
PlugInDescRunTime *ReverbIR1::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a reverb: no impulse response yet, the convolution engine set to the plug-in's channels.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x831936E0
bool ReverbIR1::CreateInstance(PlugIn *pPlugIn, void *)
{
    ReverbIR1 *pThis = static_cast<ReverbIR1 *>(pPlugIn);
    Initialize(pThis, 0);

    pThis->mFilter[0].pFilter = NULL;
    pThis->mFastFirEngine[0].SetChannels(pThis->GetInputChannels(), pThis->GetOutputChannels());
    pThis->mFilterState = FILTERSTATE_OFF;
    return true;
}

/**
  \brief Queues an event's command for the mixer thread: EVENT_APPLYREVERB with the impulse response file, any
  other event stops the reverb.
  \param event             The event (EventId).
  \param pParameterBuffer  The ReverbParams of EVENT_APPLYREVERB.
*/
// 0x83195688
void ReverbIR1::EventEvent(int event, void *pParameterBuffer)
{
    System *pSystem = GetSystem();

    if (event == EVENT_APPLYREVERB)
    {
        ApplyReverbCommand *pCommand =
            static_cast<ApplyReverbCommand *>(pSystem->GetCommandSlot(sizeof(ApplyReverbCommand)));
        pCommand->handler = ApplyReverbHandler;
        pCommand->pObject = this;
        pCommand->pReverbIRFile = static_cast<ReverbParams *>(pParameterBuffer)->pReverbIRFile;
    }
    else
    {
        Command *pCommand = pSystem->GetCommandSlot(sizeof(Command));
        pCommand->handler = StopReverbHandler;
        pCommand->pObject = this;
    }
}

/**
  \brief Command handler of EVENT_APPLYREVERB: reads the impulse response file's header, raises the voice's CPU
  estimate to the engine's, configures the engine and turns the reverb on.
  \param pCommand  The ApplyReverbCommand.
  \return          Size of the command.
*/
// 0x83193748
int ReverbIR1::ApplyReverbHandler(Command *pCommand)
{
    ReverbIR1 *pThis = static_cast<ReverbIR1 *>(pCommand->pObject);
    ApplyReverbCommand *pApplyCommand = static_cast<ApplyReverbCommand *>(pCommand);

    // The file starts with the filter header (FilterInfo without the filter pointer).
    int *pHeader = static_cast<int *>(pApplyCommand->pReverbIRFile);
    pThis->mRequest.pReverbIRFile = pHeader;
    pThis->mFilter[0].id = *pHeader++;
    pThis->mFilter[0].version = *pHeader++;
    pThis->mFilter[0].numChannels = *pHeader++;
    pThis->mFilter[0].numSamplesPerChannel = *pHeader++;
    pThis->mFilter[0].sampleRate = *pHeader++;
    pThis->mFilter[0].samplesPerBlock = *pHeader++;
    pThis->mFilter[0].samplesPerBlockRetained = *pHeader++;
    pThis->mFilter[0].samplesPerFFTRetained = *pHeader++;
    pThis->mpFilterBigEndianField = pHeader;
    pThis->mFilter[0].bigEndian = *pHeader;

    float load = pThis->mFastFirEngine[0].EstimateLoad(pThis->mFilter[0].numSamplesPerChannel,
        pThis->mFilter[0].samplesPerBlock, pThis->mFilter[0].samplesPerBlockRetained, MIXER_FRAME_SIZE);
    pThis->GetVoice()->ProvideCpuEstimate(load);

    pThis->Configure(0);
    pThis->mFilterState = FILTERSTATE_ON;
    return sizeof(ApplyReverbCommand);
}

/**
  \brief Command handler of EVENT_STOPREVERB: resets the engine and turns the reverb off.
  \param pCommand  The command.
  \return          Size of the command.
*/
// 0x831826F0
int ReverbIR1::StopReverbHandler(Command *pCommand)
{
    ReverbIR1 *pThis = static_cast<ReverbIR1 *>(pCommand->pObject);
    pThis->mFastFirEngine[0].Reset();
    pThis->mFilter[0].pFilter = NULL;
    pThis->mFilterState = FILTERSTATE_OFF;
    return sizeof(Command);
}

/**
  \brief Configures a convolution engine for its filter: the filter data follow the file header; the plug-in's
  latency is the block size beyond a mixer frame, its decay the filter length plus that latency.
  \param firFilterNumber  Index of the filter and engine.
*/
// 0x8318BD08
void ReverbIR1::Configure(int firFilterNumber)
{
    if (mFilter[firFilterNumber].pFilter)
        mFastFirEngine[firFilterNumber].Reset();

    mFilter[firFilterNumber].pFilter = reinterpret_cast<short *>(static_cast<char *>(mRequest.pReverbIRFile) + 0x30);
    mFastFirEngine[firFilterNumber].Configure(MIXER_FRAME_SIZE, mFilter[firFilterNumber].samplesPerBlock,
        mFilter[firFilterNumber].samplesPerBlockRetained, mFilter[firFilterNumber].samplesPerFFTRetained,
        mFilter[firFilterNumber].numChannels, mFilter[firFilterNumber].numSamplesPerChannel,
        mFilter[firFilterNumber].pFilter, false);

    float latency = static_cast<float>(mFilter[firFilterNumber].samplesPerBlock - MIXER_FRAME_SIZE);
    SetLatency(latency);
    SetDecay(static_cast<float>(mFilter[firFilterNumber].numSamplesPerChannel) + latency);
}

} // namespace core
} // namespace audio
} // namespace rw

// (c) Electronic Arts. All Rights Reserved.
// PC twin of plugins/dac.cpp (Skate 1 PC port): the XAudio source voice and the Xenon output thread are replaced
// by the platform audio sink (port/audio/pc, sk8pc/audiosink.h), whose thread pulls one packet at a time
// (SinkPull / PullPacket: one iteration of the console's XenonThread). The mixer, the 5.1 / 48 kHz output, the
// 256-frame packets, the events, the offline processing mode and the descriptions are the console's. The sink
// folds 5.1 down when the device has fewer channels. Everything else below is dac.cpp as it is.

/// \file
/// rw::audio::core::Dac: the output plug-in's descriptions, creation and release, events and their commands, and the
/// Xenon output thread that feeds the XAudio source voice (the processing is in dacprocess.cpp, the tool-side
/// description in dactoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB (the functions it lacks
/// placed by the binary's emission runs), and the names of the locals are reconstructions (Skate 2's where it has
/// them). The descriptions are the binary's data (.data 0x84479C10-0x84479DAF, .rdata 0x82280C2C-0x82280C9F, in this
/// order). gMixerExecuteParams and gDacInterleaveOutBuffer sit with Dac's data in the Skate 2 binary and only Dac
/// uses them (UNPROVEN that they are this file's).

#include <new>
#include <stddef.h>
#include <xtl.h>
#include "rw/audio/core/plugins/dac.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"
#include "eathread/eathread.h"
#include "eathread/eathread_thread.h"
#include "eathread/eathread_mutex.h"
#include "../../cmn/reorderwave.h"
#include "sk8pc/audiosink.h"

#include <stdio.h>
#include <string.h>

/// The mixer frame in wave channel order, ramped in after a start and clipped (XenonDownMix): the next packet's
/// data (XenonThread copies it into mXAudioPackets). File static; the name is Skate 2's.
static __declspec(align(128)) float gDacInterleaveOutBuffer[6 * rw::audio::core::MIXER_FRAME_SIZE];

namespace rw {
namespace audio {
namespace core {

/// Parameters of the mixer frame Mix executes (filled from the system each frame).
MixerExecuteParams gMixerExecuteParams;

/// Whether the output thread runs: cleared by ReleaseEvent to end XenonThread; the XAudio callbacks only signal the
/// thread while it is set.
volatile bool gXenonThreadActive;

Dac::ProcessingMode Dac::sProcessingMode;
Profiler *Dac::spProfiler;
CpuLoadBalancer Dac::sCpuLoadBalancer;
float Dac::sCapSampleRates[7];
Dac::Mode Dac::sCapModes[6];
unsigned char Dac::sCapNumSampleRates;
unsigned char Dac::sCapNumModes;
unsigned char Dac::sStarted;
unsigned char Dac::sChannels;
unsigned char Dac::sStartRequested;

/// Sample rates the platform can output; the unused entries are 0 (Xenon: 48 kHz only).
const float Dac::sPossibleSampleRates[7] = { 48000.0f };

/// Output modes the platform can output (Xenon: 5.1 only).
const Dac::Mode Dac::sPossibleModes[6] = { MODE_5POINT1 };

/// Names of the output modes (EVENT_ENUMERATEMODE).
const char *Dac::sModeNames[6] =
{
    "Mono",
    "Stereo",
    "Quad",
    "5.1",
    "7.1",
    "Dolby Pro Logic II"
};

/// Mixer channels of each output mode (Pro Logic II is mixed in stereo).
const unsigned char Dac::sDacModeToChannelMap[6] = { 1, 2, 4, 6, 8, 2 };

/// Channel configurations: six input channels (the 5.1 mix), no output.
ChannelMapPair Dac::sChannelMaps[] =
{
    { 6, 0 },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime Dac::sPlugInDescRunTime =
{
    "Dac",
    Dac::GetSize,
    Dac::CreateInstance,
    NULL,                   // no pre-process
    Dac::Process,
    Dac::sChannelMaps,
    Dac::sParameterDescRunTime,
    Dac::sEventDescRunTime,
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    Dac::GUID,
    PLUGINTYPE_STANDARD,
    0,                      // constructor parameters
    ATTRIBUTE_MAX,
    EVENT_MAX,
    0,
    0,
    0
};

/// Run-time descriptions of the three attributes, then of the event parameters (EnumerateModeParams, SetModeParams,
/// SetSampleRateParams, SetProcessingModeParams). The tool-side pointers are filled in by GetPlugInDescToolSide.
ParameterDescRunTime Dac::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_ENUM, 0.0, 5.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 22050.0, 192000.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 1.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_ENUM, 0.0, 5.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 1.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_POINTERTOSTRING, 0.0, 0.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_ENUM, 0.0, 5.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 22050.0, 192000.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_ENUM, 0.0, 1.0, NULL }
};

/// Run-time descriptions of the events: their numbers of parameters.
EventDescRunTime Dac::sEventDescRunTime[] =
{
    { 3, NULL },            // EVENT_ENUMERATEMODE
    { 1, NULL },            // EVENT_SETMODE
    { 1, NULL },            // EVENT_SETSAMPLERATE
    { 0, NULL },            // EVENT_START
    { 0, NULL },            // EVENT_STOP
    { 1, NULL }             // EVENT_SETPROCESSINGMODE
};

/**
  \brief Fades interleaved output in or out linearly: frame i is scaled by i / numSamples (rampUp) or by
         (numSamples - i) / numSamples.
  \param pData       Interleaved samples, sChannels per frame.
  \param numSamples  Frames to ramp.
  \param rampUp      True to fade in, false to fade out.
*/
// 0x8315C600
void Dac::RampOutput(float *pData, int numSamples, bool rampUp)
{
    float *pEnd = pData + sChannels * numSamples;
    float gainStep = 1.0f / numSamples;

    if (rampUp)
    {
        float gain = 0.0f;
        for (; pData < pEnd; pData += sChannels)
        {
            for (int channel = 0; channel < sChannels; ++channel)
            {
                pData[channel] = pData[channel] * (gain * gainStep);
            }
            gain += 1.0f;
        }
    }
    else
    {
        float gain = static_cast<float>(numSamples);
        for (; pData < pEnd; pData += sChannels)
        {
            for (int channel = 0; channel < sChannels; ++channel)
            {
                pData[channel] = pData[channel] * (gain * gainStep);
            }
            gain -= 1.0f;
        }
    }
}

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x8315C708
PlugInDescRunTime *Dac::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Switches between real-time output (the XAudio thread mixes) and offline processing (the caller mixes each
         frame with OfflineModeMixFrame). Going offline waits until the mixer thread has run the command; going back
         to real time mixes frames here until the command has run.
  \param processingMode  The new mode.
*/
// 0x83194EC8
void Dac::SetProcessingMode(Dac::ProcessingMode processingMode)
{
    if (sProcessingMode == PROCESSINGMODE_REALTIME)
    {
        if (processingMode == PROCESSINGMODE_OFFLINE)
        {
            System *pSystem = GetSystem();
            pSystem->Lock();
            SetProcessingModeParams params;
            params.processingMode = static_cast<float>(PROCESSINGMODE_OFFLINE);
            EventEvent(EVENT_SETPROCESSINGMODE, &params);
            unsigned int commandTimeStamp = pSystem->GetCommandTimeStamp();
            pSystem->Unlock();

            do
            {
                __lwsync();
            } while (pSystem->GetCommandTimeStamp() <= commandTimeStamp);
        }
    }
    else if (sProcessingMode == PROCESSINGMODE_OFFLINE && processingMode == PROCESSINGMODE_REALTIME)
    {
        System *pSystem = GetSystem();
        pSystem->Lock();
        SetProcessingModeParams params;
        params.processingMode = static_cast<float>(PROCESSINGMODE_REALTIME);
        EventEvent(EVENT_SETPROCESSINGMODE, &params);

        // Nothing else runs the commands while offline.
        while (sProcessingMode != PROCESSINGMODE_REALTIME)
        {
            OfflineModeMixFrame();
        }
        pSystem->Unlock();
    }
}

/**
  \brief Constructs the DAC: resets the CPU load balancer, creates the profiler and the mixer, sets the output to
         5.1 at 48 kHz (the only Xenon capabilities) and, in real time, starts XAudio with a six channel float source
         voice, its two packets and the output thread.
  \param pPlugIn  The plug-in's memory.
  \return         False when the profiler or the mixer cannot be created.
*/
// 0x83195030
bool Dac::CreateInstance(PlugIn *pPlugIn, void *)
{
    Dac *pThis = static_cast<Dac *>(pPlugIn);
    Initialize(pThis, offsetof(Dac, mAttribute));
    pThis->mpMixer = NULL;

    new (&sCpuLoadBalancer) CpuLoadBalancer;
    sCpuLoadBalancer.Init(pThis->GetSystem());

    spProfiler = pThis->GetSystem()->GetProfiler();
    if (!spProfiler)
    {
        return false;
    }

    pThis->GetSystem()->New2(&pThis->mpMixer, 0, 0, 128);
    if (!pThis->mpMixer)
    {
        return false;
    }
    pThis->mpMixer->SetSystem(pThis->GetSystem());

    sStarted = 0;
    sStartRequested = 0;
    pThis->mAttribute[ATTRIBUTE_GETLATENCY].f32 = 0.0f;
    sCapNumSampleRates = 0;
    sCapNumModes = 0;

    pThis->mAttribute[ATTRIBUTE_GETMODE].f32 = static_cast<float>(MODE_5POINT1);
    pThis->mAttribute[ATTRIBUTE_GETSAMPLERATE].f32 = 48000.0f;
    sChannels = sDacModeToChannelMap[MODE_5POINT1];
    sCapModes[sCapNumModes++] = MODE_5POINT1;
    for (int i = 0; i < 7; ++i)
    {
        if (sPossibleSampleRates[i] > 0.0f)
        {
            sCapSampleRates[sCapNumSampleRates++] = sPossibleSampleRates[i];
        }
    }
    pThis->GetSystem()->SetSampleRate(pThis->mAttribute[ATTRIBUTE_GETSAMPLERATE].f32);

    gXenonThreadActive = true;
    pThis->mpSink = NULL;
    pThis->mbSinkThreadKnown = false;

    if (sProcessingMode == PROCESSINGMODE_REALTIME)
    {
        // The sink's thread takes the place of the Xenon output thread (its id is told to the system on its
        // first pull); a device of fewer than six channels gets the sink's fold-down of the 5.1 packets.
        sk8pc::audio::SinkDesc sinkDesc;
        sinkDesc.sampleRate = static_cast<int>(pThis->GetSystem()->GetSampleRate());
        sinkDesc.channels = XENON_DAC_CHANNELS;
        sinkDesc.framesPerPacket = MIXER_FRAME_SIZE;
        sinkDesc.queuedPackets = 3;
        sinkDesc.pull = SinkPull;
        sinkDesc.user = pThis;
        sinkDesc.backend = NULL;
        sinkDesc.threadName = "RWAudioCore Dac";
        const char *pWhy = "";
        pThis->mpSink = sk8pc::audio::OpenSink(sinkDesc, &pWhy);
        if (pThis->mpSink)
        {
            printf("rw::audio::core::Dac: output %s, %d channels\n", pThis->mpSink->BackendName(),
                   pThis->mpSink->DeviceChannels());
            pThis->mpSink->Start();
        }
        else
        {
            printf("rw::audio::core::Dac: no audio output (%s)\n", pWhy);
        }
    }

    return true;
}

/**
  \brief Releases the DAC: ends the output thread, shuts XAudio down (real time), clears the system's audio thread
         id, stops the output and frees the mixer.
*/
// 0x83172CB0
void Dac::ReleaseEvent()
{
    gXenonThreadActive = false;

    // The sink's thread is joined here: no pull runs after this.
    if (mpSink)
    {
        sk8pc::audio::CloseSink(mpSink);
        mpSink = NULL;
    }

    EA::Thread::ThreadId threadId = EA::Thread::kThreadIdInvalid;
    GetSystem()->SetRwAudioCoreThreadId(&threadId);

    StopImmediate();

    if (mpMixer)
    {
        GetSystem()->Delete(mpMixer);
    }
}

/**
  \brief Handles an event: answers EVENT_ENUMERATEMODE at once (the mode's name and whether it is supported) and
         queues the others as commands for the mixer thread.
  \param event             The event (EventId).
  \param pParameterBuffer  The event's parameters (EnumerateModeParams, SetModeParams, SetSampleRateParams or
                           SetProcessingModeParams; none for EVENT_START and EVENT_STOP).
*/
// 0x831954D8
void Dac::EventEvent(int event, void *pParameterBuffer)
{
    System *pSystem = GetSystem();

    if (event == EVENT_ENUMERATEMODE)
    {
        EnumerateModeParams *pParams = static_cast<EnumerateModeParams *>(pParameterBuffer);
        pParams->pModeName = sModeNames[static_cast<int>(pParams->mode)];
        pParams->isSupported = 0.0f;
        for (int i = 0; i < sCapNumModes; ++i)
        {
            if (pParams->mode == static_cast<float>(sCapModes[i]))
            {
                pParams->isSupported = 1.0f;
                break;
            }
        }
    }
    else if (event == EVENT_SETMODE)
    {
        pSystem->SetParamHandler(static_cast<SetModeParams *>(pParameterBuffer), SetModeHandler, this);
    }
    else if (event == EVENT_SETSAMPLERATE)
    {
        pSystem->SetParamHandler(static_cast<SetSampleRateParams *>(pParameterBuffer), SetSampleRateHandler, this);
    }
    else if (event == EVENT_START)
    {
        pSystem->SetHandler(StartHandler, this);
    }
    else if (event == EVENT_STOP)
    {
        pSystem->SetHandler(StopHandler, this);
    }
    else if (event == EVENT_SETPROCESSINGMODE)
    {
        SetProcessingModeCommand *pCommand =
            static_cast<SetProcessingModeCommand *>(pSystem->GetCommandSlot(sizeof(SetProcessingModeCommand)));
        pCommand->handler = SetProcessingModeHandler;
        pCommand->pObject = this;
        pCommand->processingMode = static_cast<ProcessingMode>(
            static_cast<int>(static_cast<SetProcessingModeParams *>(pParameterBuffer)->processingMode));
    }
}

/**
  \brief Command handler of EVENT_SETMODE: takes the requested mode or, when the platform lacks it, the next one
         down of 5.1, quad, stereo and mono it supports; restarts a running output with the new channel count.
  \param pCommand  A SetModeCommand.
  \return          The size of the command.
*/
// 0x83172D70
int Dac::SetModeHandler(Command *pCommand)
{
    Dac *pThis;
    SetModeCommand *pSetModeCommand;
    System::HandlerGetThis(pCommand, &pThis, &pSetModeCommand);

    if (sCapNumModes == 0)
    {
        pThis->mAttribute[ATTRIBUTE_GETMODE].f32 = static_cast<float>(MODE_STEREO);
        return sizeof(SetModeCommand);
    }

    // The modes to fall back through, most channels first; the search starts at the requested one.
    Mode modeFallbacks[4] = { MODE_5POINT1, MODE_QUAD, MODE_STEREO, MODE_MONO };
    int firstFallback = 0;
    for (int i = 0; i < 4; ++i)
    {
        if (pSetModeCommand->mode == static_cast<float>(modeFallbacks[i]))
        {
            firstFallback = i;
            break;
        }
    }

    bool modeFound = false;
    for (int i = firstFallback; i < 4 && !modeFound; ++i)
    {
        for (int j = 0; j < sCapNumModes; ++j)
        {
            if (modeFallbacks[i] == sCapModes[j])
            {
                modeFound = true;
                pThis->mAttribute[ATTRIBUTE_GETMODE].f32 = static_cast<float>(modeFallbacks[i]);
                break;
            }
        }
    }

    sChannels = sDacModeToChannelMap[static_cast<int>(pThis->mAttribute[ATTRIBUTE_GETMODE].f32)];
    if (sStarted)
    {
        pThis->StopImmediate();
        pThis->StartImmediate();
    }
    return sizeof(SetModeCommand);
}

/**
  \brief Command handler of EVENT_SETSAMPLERATE: the Xenon output always runs at 48 kHz, so the request is ignored.
  \param pCommand  A SetSampleRateCommand.
  \return          The size of the command.
*/
// 0x83172F60
int Dac::SetSampleRateHandler(Command *pCommand)
{
    Dac *pThis;
    SetSampleRateCommand *pSetSampleRateCommand;
    System::HandlerGetThis(pCommand, &pThis, &pSetSampleRateCommand);
    return sizeof(SetSampleRateCommand);
}

/**
  \brief Command handler of EVENT_START: starts the output and restarts the CPU load measurement.
  \param pCommand  The command.
  \return          The size of the command.
*/
// 0x83172F68
int Dac::StartHandler(Command *pCommand)
{
    if (!sStarted)
    {
        static_cast<Dac *>(pCommand->pObject)->StartImmediate();
        sCpuLoadBalancer.Reset();
        sCpuLoadBalancer.ResumeOverheadCounting();
    }
    return sizeof(Command);
}

/**
  \brief Command handler of EVENT_SETPROCESSINGMODE: switches between real-time and offline processing.
  \param pCommand  A SetProcessingModeCommand.
  \return          The size of the command.
*/
// 0x83172FD8
int Dac::SetProcessingModeHandler(Command *pCommand)
{
    Dac *pThis;
    SetProcessingModeCommand *pSetProcessingModeCommand;
    System::HandlerGetThis(pCommand, &pThis, &pSetProcessingModeCommand);
    sProcessingMode = pSetProcessingModeCommand->processingMode;
    return sizeof(SetProcessingModeCommand);
}

/**
  \brief Command handler of EVENT_STOP: stops the output and lets the CPU load balancer expel what it must.
  \param pCommand  The command.
  \return          The size of the command.
*/
// 0x83192E10
int Dac::StopHandler(Command *pCommand)
{
    Dac *pThis = static_cast<Dac *>(pCommand->pObject);
    if (sStarted)
    {
        pThis->StopImmediate();
        sCpuLoadBalancer.Balance();
    }
    return sizeof(Command);
}

/**
  \brief Starts the output: the next frame is ramped in (XenonDownMix) and, in real time, the voice is turned up.
*/
// 0x8315C718
void Dac::StartImmediate()
{
    if (!sStarted)
    {
        // (The console turned its voice up here; the sink plays silence while the DAC is stopped.)
        sStartRequested = 1;
        sStarted = 1;
    }
}

/**
  \brief Stops the output: in real time the voice is muted (it keeps running).
*/
// 0x8315C788
void Dac::StopImmediate()
{
    if (sStarted)
    {
        // (The console muted its voice here; the sink plays silence while the DAC is stopped.)
        sStarted = 0;
    }
}

/**
  \brief Mixes one frame: balances the CPU load, executes the mixer with the system's time, voices and sample rate,
         then advances the system time.
  \return  The mixer's status (BUFFERSTATUS_AVAILABLE when the frame was mixed).
*/
// 0x83192E80
BufferStatus Dac::Mix()
{
    sCpuLoadBalancer.Balance();

    gMixerExecuteParams.systemTime = GetSystem()->GetTime();
    gMixerExecuteParams.pVoiceListNodes = GetSystem()->GetVoiceListNodes();
    gMixerExecuteParams.outputSampleRate = GetSystem()->GetSampleRate();
    gMixerExecuteParams.numVoices = static_cast<unsigned short>(GetSystem()->GetNumActiveVoices());
    gMixerExecuteParams.verifyFloats =
        System::GetInstance()->IsDebugFeatureEnabled(System::DEBUGFEATURE_ASSERTONINVALIDSAMPLEDATA);
    BufferStatus bufferStatus = mpMixer->Execute(&gMixerExecuteParams);

    GetSystem()->SetMixerCpuCycles(mpMixer->GetCpuCycles());
    GetSystem()->AdvanceTime();
    sCpuLoadBalancer.ResumeOverheadCounting();
    return bufferStatus;
}

/**
  \brief Offline processing: runs the queued commands and mixes one frame, as the output thread does in real time.
*/
// 0x83192F40
void Dac::OfflineModeMixFrame()
{
    System *pSystem = GetSystem();
    pSystem->ExecuteCommandsLock();

    if (gXenonThreadActive)
    {
        spProfiler->Start();

        // Only a DAC that was started before the commands ran mixes this frame.
        if (!sStarted)
        {
            pSystem->ExecuteCommands();
            if (!gXenonThreadActive)
            {
                // Released while the commands ran.
                goto unlock;
            }
        }
        else
        {
            sCpuLoadBalancer.ResumeOverheadCounting();
            pSystem->ExecuteCommands();
            if (!gXenonThreadActive)
            {
                goto unlock;
            }
            if (sStarted)
            {
                Mix();
            }
        }

        if (sStarted)
        {
            sCpuLoadBalancer.PauseOverheadCounting();
        }
        else
        {
            // As in XenonThread, where the idle frame ends the profile and leaves the loop; here the profile is
            // ended twice (binary behaviour, kept).
            spProfiler->End();
        }
        spProfiler->End();
    }

unlock:
    pSystem->ExecuteCommandsUnlock();
}

/**
  \brief The sink's pull (PC; replaces the console's output thread and XAudio callbacks): one packet.
  \param pContext      The Dac.
  \param pInterleaved  Receives MIXER_FRAME_SIZE frames of XENON_DAC_CHANNELS interleaved channels (wave order).
  \param numFrames     MIXER_FRAME_SIZE.
*/
void Dac::SinkPull(void *pContext, float *pInterleaved, int numFrames)
{
    (void)numFrames;
    static_cast<Dac *>(pContext)->PullPacket(pInterleaved);
}

/**
  \brief One iteration of the console's XenonThread for a free packet: in real time, runs the queued commands under
         the command lock and mixes a frame when the DAC was started before they ran (silence otherwise); offline,
         the caller runs the commands and mixes (OfflineModeMixFrame) and the device gets silence. The console's
         thread kept the command lock for as long as it ran in real time; here each pull takes it, so the offline
         switch needs no hand-over.
  \param pInterleaved  The packet.
*/
void Dac::PullPacket(float *pInterleaved)
{
    const unsigned int packetFloats = XENON_PACKET_BYTES / sizeof(float);
    bool mixed = false;

    if (gXenonThreadActive && sProcessingMode == PROCESSINGMODE_REALTIME)
    {
        System *pSystem = GetSystem();
        if (!mbSinkThreadKnown)
        {
            EA::Thread::ThreadId threadId = EA::Thread::GetThreadId();
            pSystem->SetRwAudioCoreThreadId(&threadId);
            mbSinkThreadKnown = true;
        }

        pSystem->ExecuteCommandsLock();
        spProfiler->Start();
        if (!sStarted)
        {
            pSystem->ExecuteCommands();
            spProfiler->End();
        }
        else
        {
            sCpuLoadBalancer.ResumeOverheadCounting();
            pSystem->ExecuteCommands();
            if (gXenonThreadActive && sStarted && sProcessingMode == PROCESSINGMODE_REALTIME)
            {
                mixed = Mix() == BUFFERSTATUS_AVAILABLE;
                if (mixed)
                    memcpy(pInterleaved, gDacInterleaveOutBuffer, XENON_PACKET_BYTES);
            }
            if (sStarted)
                sCpuLoadBalancer.PauseOverheadCounting();
            spProfiler->End();
        }
        pSystem->ExecuteCommandsUnlock();
    }

    if (!mixed)
        memset(pInterleaved, 0, packetFloats * sizeof(float));
}

/**
  \brief Takes the mixer's frame into gDacInterleaveOutBuffer in wave channel order, ramps it in after a start and
         clips it to [-1, 1].
*/
// 0x8315C7D0
void Dac::XenonDownMix()
{
    ReOrderRwAudioCoreToWave(gDacInterleaveOutBuffer, mpMixer->GetSrcSampleBuffer(), sChannels, MIXER_FRAME_SIZE);

    if (sStartRequested)
    {
        RampOutput(gDacInterleaveOutBuffer, MIXER_FRAME_SIZE / 2, true);
        sStartRequested = 0;
    }

    float *pEnd = gDacInterleaveOutBuffer + sizeof(gDacInterleaveOutBuffer) / sizeof(gDacInterleaveOutBuffer[0]);
    for (float *pSample = gDacInterleaveOutBuffer; pSample < pEnd; ++pSample)
    {
        if (*pSample < -1.0f)
        {
            *pSample = -1.0f;
        }
        else if (*pSample > 1.0f)
        {
            *pSample = 1.0f;
        }
    }
}

} // namespace core
} // namespace audio
} // namespace rw

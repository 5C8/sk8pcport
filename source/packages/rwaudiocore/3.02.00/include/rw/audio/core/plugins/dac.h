// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Dac, the output plug-in that hands the mix to the Xbox 360 audio hardware through XAudio.

#ifndef RW_AUDIO_CORE_PLUGINS_DAC_H
#define RW_AUDIO_CORE_PLUGINS_DAC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/private/cpuloadbalancer.h"

#include <xauddefs.h>
#include <xaudio.h>

#if !defined(EA_PLATFORM_XENON)
namespace sk8pc { namespace audio { class Sink; } }
#endif

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Output plug-in (the mastering voice's last plug-in): mixes its input down to the output mode (mono to 7.1, or
/// Pro Logic II) and feeds an XAudio source voice of XENON_DAC_CHANNELS channels from XENON_NUM_XAUDIO_PACKETS packets
/// of XENON_PACKET_BYTES, refilled by its own thread (XenonThread). Events enumerate and set the mode and sample rate,
/// start and stop the output and switch between real time and offline processing (OfflineModeMixFrame mixes one frame
/// on demand). The class-wide state (started, capabilities, processing mode, CPU load balancer) is static: there is
/// one DAC.
class Dac : public PlugIn
{
public:
    enum Mode
    {
        MODE_MONO = 0,
        MODE_STEREO = 1,
        MODE_QUAD = 2,
        MODE_5POINT1 = 3,
        MODE_7POINT1 = 4,
        MODE_PROLOGIC2 = 5,
        MODE_MAX = 6,
    };

    enum Attribute
    {
        ATTRIBUTE_GETMODE = 0,
        ATTRIBUTE_GETSAMPLERATE = 1,
        ATTRIBUTE_GETLATENCY = 2,
        ATTRIBUTE_MAX = 3,
    };

    enum EventId
    {
        EVENT_ENUMERATEMODE = 0,
        EVENT_SETMODE = 1,
        EVENT_SETSAMPLERATE = 2,
        EVENT_START = 3,
        EVENT_STOP = 4,
        EVENT_SETPROCESSINGMODE = 5,
        EVENT_MAX = 6,
    };

    struct EnumerateModeParams
    {
        float mode;
        float isSupported;
        const char *pModeName;
    };

    struct SetModeParams
    {
        float mode;
    };

    struct SetSampleRateParams
    {
        float sampleRate;
    };

    struct SetProcessingModeParams
    {
        float processingMode;
    };

    enum ProcessingMode
    {
        PROCESSINGMODE_REALTIME = 0,
        PROCESSINGMODE_OFFLINE = 1,
        PROCESSINGMODE_MAX = 2,
    };

    struct SetProcessingModeCommand : public Command
    {
        Dac::ProcessingMode processingMode;
    };

    struct SetModeCommand : public Command, public Dac::SetModeParams
    {
    };

    struct SetSampleRateCommand : public Command, public Dac::SetSampleRateParams
    {
    };

    enum PACKET_STATUS
    {
        STATUS_FREE = 0,
        STATUS_READY = 1,
        STATUS_SUBMITTED = 2,
        STATUS_MAX = 3,
    };

    static const unsigned int GUID = ((static_cast<int>('D') << 24) | (static_cast<int>('a') << 16) | (static_cast<int>('c') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static PlugInDescToolSide sPlugInDescToolSide;
    static ChannelMapPair sChannelMaps[];
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static EventDescRunTime sEventDescRunTime[];
    static EventDescToolSide sEventDescToolSide[];
    static Dac::ProcessingMode sProcessingMode;
    static const float sPossibleSampleRates[7];
    static const Dac::Mode sPossibleModes[6];
    static const char *sModeNames[6];
    static const unsigned char sDacModeToChannelMap[6];
    static Profiler *spProfiler;
    static CpuLoadBalancer sCpuLoadBalancer;
    static float sCapSampleRates[7];
    static Dac::Mode sCapModes[6];
    static unsigned char sCapNumSampleRates;
    static unsigned char sCapNumModes;
    static unsigned char sStarted;
    static unsigned char sChannels;
    static unsigned char sStartRequested;
    Mixer *mpMixer;
    PlugIn::Attribute_t mAttribute[3];
    static const int XENON_DAC_CHANNELS = 6;
    static const int XENON_PACKET_BYTES = 6144;
    static const int XENON_NUM_XAUDIO_PACKETS = 2;
#if defined(EA_PLATFORM_XENON)
    IXAudioSourceVoice *mpXenonVoice;
    float mpXAudioDataBuffer[3072];
    int mNextPacketToSubmit;
    int mNextPacketToMixInto;
    void *mXAudioEvent;
    XAUDIOPACKET mXAudioPackets[2];
    volatile Dac::PACKET_STATUS mXAudioPacketStatus[2];
#else
    /// PC (plugins/pc/dac_pc.cpp): the platform audio sink (port/audio/pc) whose thread pulls the packets, and
    /// whether that thread was told to the system as the audio thread.
    sk8pc::audio::Sink *mpSink;
    bool mbSinkThreadKnown;
#endif

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

    void SetProcessingMode(Dac::ProcessingMode processingMode);

    void OfflineModeMixFrame();

private:
    // 0x831284F0
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(Dac);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

    virtual void ReleaseEvent();

    virtual void EventEvent(int event, void *pParameterBuffer);

    static int SetModeHandler(Command *pCommand);

    static int SetSampleRateHandler(Command *pCommand);

    static int StartHandler(Command *pCommand);

    static int StopHandler(Command *pCommand);

    static int SetProcessingModeHandler(Command *pCommand);

    void StartImmediate();

    void StopImmediate();

    void RampOutput(float *pData, int numSamples, bool rampUp);

    BufferStatus Mix();

#if defined(EA_PLATFORM_XENON)
    void XenonThread();

    static int XenonThreadFunc(void *);
#else
    /// The sink's pull: one packet of the 5.1 mix, as an iteration of the console's XenonThread.
    static void SinkPull(void *pContext, float *pInterleaved, int numFrames);

    void PullPacket(float *pInterleaved);
#endif

    void XenonDownMix();

#if defined(EA_PLATFORM_XENON)
    static void XenonProcessCb(const XAUDIOVOICEPROCESSCALLBACK *);

    static void XenonPacketCompleteCb(const XAUDIOVOICEPACKETCALLBACK *);
#endif
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_DAC_H

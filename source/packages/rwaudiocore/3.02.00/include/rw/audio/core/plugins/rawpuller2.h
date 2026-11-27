// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::RawPuller2, the plug-in that pulls raw samples from a callback.

#ifndef RW_AUDIO_CORE_PLUGINS_RAWPULLER2_H
#define RW_AUDIO_CORE_PLUGINS_RAWPULLER2_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Source plug-in that pulls float samples from the caller: EVENT_PLAY (PlayParams: channel count, sample rate, context
/// and pull callback, queued as a PlayCommand with System::SetParamHandler) starts it, EVENT_STOP stops it. PreProcess
/// only records the samples the mixer requests; Process calls the callback for them.
class RawPuller2 : public PlugIn
{
public:
    enum EventId
    {
        EVENT_PLAY = 0,
        EVENT_STOP = 1,
    };

    struct PlayParams
    {
        float numChannels;
        float sampleRate;
        void *pContext;
        bool (*pPullCallback)(int numSamples, float *pDest, float pitch, void *pContext);
    };

    struct PlayCommand : public Command, public RawPuller2::PlayParams
    {
    };

    static const unsigned int GUID = ((static_cast<int>('R') << 24) | (static_cast<int>('a') << 16) | (static_cast<int>('P') << 8) | static_cast<int>('2'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static EventDescRunTime sEventDescRunTime[];
    static EventDescToolSide sEventDescToolSide[];
    bool (*mpPullCallback)(int, float *, float, void *);
    void *mpContext;
    float mPlaySampleRate;
    int mSamplesRequested;
    unsigned char mFormatChanged;
    unsigned char mPlayNumChannels;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x83128798
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(RawPuller2);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

    static int PreProcess(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity, int outputSamplesRequested);

private:
    virtual void EventEvent(int event, void *pParameterBuffer);

    static int PlayHandler(Command *pCommand);

    static int StopHandler(Command *pCommand);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_RAWPULLER2_H

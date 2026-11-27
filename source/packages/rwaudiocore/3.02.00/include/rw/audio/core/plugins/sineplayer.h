// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SinePlayer, the sine wave test tone plug-in.

#ifndef RW_AUDIO_CORE_PLUGINS_SINEPLAYER_H
#define RW_AUDIO_CORE_PLUGINS_SINEPLAYER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Test tone source: plays a sine wave at ATTRIBUTE_SETFREQUENCY from the start time of EVENT_PLAY until EVENT_STOP
/// (both queued as commands).
class SinePlayer : public PlugIn
{
public:
    enum Attribute
    {
        ATTRIBUTE_SETFREQUENCY = 0,
        ATTRIBUTE_MAX = 1,
    };

    enum EventId
    {
        EVENT_PLAY = 0,
        EVENT_STOP = 1,
    };

    struct PlayParams
    {
        double startTime;
    };

    struct PlayCommand : public Command, public SinePlayer::PlayParams
    {
    };

    static const unsigned int GUID = ((static_cast<int>('S') << 24) | (static_cast<int>('i') << 16) | (static_cast<int>('n') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static EventDescRunTime sEventDescRunTime[];
    static EventDescToolSide sEventDescToolSide[];
    double mStartTime;
    PlugIn::Attribute_t mAttribute[1];
    float mAngle;
    bool mPlaying;
    int mOutputSamplesRequested;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x83128858
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(SinePlayer);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static int PreProcess(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity, int outputSamplesRequested);

    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    virtual void EventEvent(int event, void *pParameterBuffer);

    static int PlayHandler(Command *pCommand);

    static int StopHandler(Command *pCommand);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_SINEPLAYER_H

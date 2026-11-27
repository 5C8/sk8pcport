// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Route, the plug-in that adds a range of its input channels into channels of a submix it is connected to by pointer.

#ifndef RW_AUDIO_CORE_PLUGINS_ROUTE_H
#define RW_AUDIO_CORE_PLUGINS_ROUTE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Route plug-in: mixes mNumChannels of its input channels, from mSourceStartChannel on, into the channels of the
/// submix plug-in it is connected to, from mTargetStartChannel on (unity gain). EVENT_CONNECTBYPOINTER
/// (ConnectByPointerParams) connects it, through a command handled on the mixer thread; the last mixed sample of
/// each channel is kept for declicking.
class Route : public PlugIn
{
public:
    enum EventId
    {
        EVENT_CONNECTBYPOINTER = 0,
    };

    /// Parameters of EVENT_CONNECTBYPOINTER: the submix plug-in and the channel range (floats, as all event parameters).
    struct ConnectByPointerParams
    {
        PlugIn *pSubMix;
        float sourceChannel;
        float targetChannel;
        float numChannels;
    };

    /// The connect request queued to the mixer thread (handled by ConnectByPointerHandler).
    struct ConnectByPointerCommand : public Command, public Route::ConnectByPointerParams
    {
    };

    static const unsigned int GUID = ((static_cast<int>('R') << 24) | (static_cast<int>('o') << 16) | (static_cast<int>('u') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static EventDescRunTime sEventDescRunTime[];
    static EventDescToolSide sEventDescToolSide[];
    SubMixConnector mSubMixConnector;
    float mDeClickValue[6];
    unsigned char mSourceStartChannel;
    unsigned char mTargetStartChannel;
    unsigned char mNumChannels;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x83128838
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(Route);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    virtual void ReleaseEvent();

    virtual void EventEvent(int event, void *pParameterBuffer);

    static int ConnectByPointerHandler(Command *pCommand);

    void DisconnectImmediate();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_ROUTE_H

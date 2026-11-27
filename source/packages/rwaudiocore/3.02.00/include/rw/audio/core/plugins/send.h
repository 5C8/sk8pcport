// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Send, the plug-in that sends its input to a sub mix.

#ifndef RW_AUDIO_CORE_PLUGINS_SEND_H
#define RW_AUDIO_CORE_PLUGINS_SEND_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Send plug-in: adds its input, scaled by ATTRIBUTE_SETGAIN, into a SubMix it is connected to through mSubMixConnector
/// (EVENT_CONNECTBYPOINTER, or EVENT_CONNECTBYNAME by the sub mix name; queued as commands), with a de-click ramp on
/// discontinuities.
class Send : public PlugIn
{
public:
    enum Attribute
    {
        ATTRIBUTE_SETGAIN = 0,
        ATTRIBUTE_MAX = 1,
    };

    enum EventId
    {
        EVENT_CONNECTBYPOINTER = 0,
        EVENT_CONNECTBYNAME = 1,
    };

    struct ConnectByPointerParams
    {
        PlugIn *pSubMix;
    };

    struct ConnectByNameParams
    {
        const char *pName;
    };

    struct ConnectByPointerCommand : public Command, public Send::ConnectByPointerParams
    {
    };

    struct ConnectByNameCommand : public Command, public Send::ConnectByNameParams
    {
    };

    static const unsigned int GUID = ((static_cast<int>('S') << 24) | (static_cast<int>('e') << 16) | (static_cast<int>('n') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static EventDescRunTime sEventDescRunTime[];
    static EventDescToolSide sEventDescToolSide[];
    PlugIn::Attribute_t mAttribute[1];
    SubMixConnector mSubMixConnector;
    float mDeClickValue[6];
    float mPreviousGain;
    unsigned char mDiscontinuity;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x83128850
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(Send);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    virtual void ReleaseEvent();

    virtual void EventEvent(int event, void *pParameterBuffer);

    static int ConnectByPointerHandler(Command *pCommand);

    static int ConnectByNameHandler(Command *pCommand);

    void DisconnectImmediate();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_SEND_H

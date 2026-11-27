// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Rechannel, the channel count conversion plug-in.

#ifndef RW_AUDIO_CORE_PLUGINS_RECHANNEL_H
#define RW_AUDIO_CORE_PLUGINS_RECHANNEL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Converts its input to the voice's output channel count (no state of its own; PreProcess passes the request through).
class Rechannel : public PlugIn
{
public:
    static const unsigned int GUID = ((static_cast<int>('R') << 24) | (static_cast<int>('c') << 16) | (static_cast<int>('h') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static EventDescRunTime sEventDescRunTime[];
    static EventDescToolSide sEventDescToolSide[];

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x831287A0
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(Rechannel);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

    static int PreProcess(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity, int outputSamplesRequested);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_RECHANNEL_H

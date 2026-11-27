// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Limiter1, the peak limiter plug-in.

#ifndef RW_AUDIO_CORE_PLUGINS_LIMITER1_H
#define RW_AUDIO_CORE_PLUGINS_LIMITER1_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"
#include "rw/audio/core/private/compressorlimiter1.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Peak limiter plug-in on CompressorLimiter1. ATTRIBUTE_SETTHRESHOLD (initially INIT_THRESHOLD;
/// MAX_THRESHOLD or more turns it off and clears the limiter state), ATTRIBUTE_SETRELEASETIME (initially 0.1 s) and
/// ATTRIBUTE_SETCHANNELMODE (independent or grouped channels); Process reconfigures (Configure) when one of them or the
/// sample rate changes.
class Limiter1 : public PlugIn
{
public:
    enum ChannelMode
    {
        CHANNELMODE_INDEPENDENT = 0,
        CHANNELMODE_GROUPED = 1,
        CHANNELMODE_MAX = 2,
    };

    enum Attribute
    {
        ATTRIBUTE_SETTHRESHOLD = 0,
        ATTRIBUTE_SETRELEASETIME = 1,
        ATTRIBUTE_SETCHANNELMODE = 2,
        ATTRIBUTE_MAX = 3,
    };

    enum State
    {
        STATE_OFF = 0,
        STATE_ON = 1,
        NUM_STATES = 2,
    };

    static const unsigned int GUID = ((static_cast<int>('L') << 24) | (static_cast<int>('i') << 16) | (static_cast<int>('1') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static EnumMemberDesc sChannelModeEnumMemberDesc[];
    static EnumDesc sChannelModeEnumDesc[];
    static const unsigned char INIT_THRESHOLD = 120;
    static const unsigned char MAX_THRESHOLD = 20;
    static const float LIMITER_RATIO;
    static const float ATTACKTIME;
    static const float MAX_ATTACKTIME;
    static const float INIT_RELEASETIME;
    static const float MAX_RELEASETIME;
    static const unsigned char FILTER_ORDER = 2;
    PlugIn::Attribute_t mAttribute[3];
    CompressorLimiter1 mCompressorLimiter1;
    float mLastThreshold;
    float mLastReleaseTime;
    float mLastChannelMode;
    float mLastSampleRate;
    Limiter1::State mState;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x831285F0
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(Limiter1);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    void Configure(float sampleRate);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_LIMITER1_H

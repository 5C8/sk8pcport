// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Compressor1, the dynamic range compressor plug-in.

#ifndef RW_AUDIO_CORE_PLUGINS_COMPRESSOR1_H
#define RW_AUDIO_CORE_PLUGINS_COMPRESSOR1_H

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

/// Compressor plug-in on CompressorLimiter1: threshold (dB), ratio, attack and release times (seconds) and channel
/// mode (channels compressed independently or grouped on the first) are attributes; when one of them or the sample
/// rate changes, Configure recalculates the compressor's settings. mState tracks whether the compressor is on.
class Compressor1 : public PlugIn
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
        ATTRIBUTE_SETRATIO = 1,
        ATTRIBUTE_SETATTACKTIME = 2,
        ATTRIBUTE_SETRELEASETIME = 3,
        ATTRIBUTE_SETCHANNELMODE = 4,
        ATTRIBUTE_MAX = 5,
    };

    enum State
    {
        STATE_OFF = 0,
        STATE_ON = 1,
        NUM_STATES = 2,
    };

    static const unsigned int GUID = ((static_cast<int>('C') << 24) | (static_cast<int>('o') << 16) | (static_cast<int>('1') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static EnumMemberDesc sChannelModeEnumMemberDesc[];
    static EnumDesc sChannelModeEnumDesc[];
    static const float INIT_ATTACKTIME;
    static const float MAX_ATTACKTIME;
    static const float INIT_RELEASETIME;
    static const float MAX_RELEASETIME;
    static const short MIN_THRESHOLD = -500;
    static const unsigned char INIT_RATIO = 1;
    static const unsigned char FILTER_ORDER = 2;
    static const unsigned char INIT_THRESHOLD = 120;
    static const unsigned char MAX_THRESHOLD = 20;
    PlugIn::Attribute_t mAttribute[5];
    CompressorLimiter1 mCompressorLimiter1;
    float mLastThreshold;
    float mLastRatio;
    float mLastAttackTime;
    float mLastReleaseTime;
    float mLastChannelMode;
    float mLastSampleRate;
    Compressor1::State mState;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x831283A0
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(Compressor1);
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

#endif // RW_AUDIO_CORE_PLUGINS_COMPRESSOR1_H

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Delay, the delay line plug-in with feedback.

#ifndef RW_AUDIO_CORE_PLUGINS_DELAY_H
#define RW_AUDIO_CORE_PLUGINS_DELAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"
#include "rw/audio/core/private/delayline.h"
#include "rw/audio/core/private/delayfilter.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Delay effect plug-in: a delay line with feedback; delay time and feedback are attributes.
class Delay : public PlugIn
{
public:
    struct ConstructorParams
    {
        float maxDelaySeconds;
    };

    enum Attribute
    {
        ATTRIBUTE_SETDELAYTIME = 0,
        ATTRIBUTE_SETFEEDBACK = 1,
        ATTRIBUTE_MAX = 2,
    };

    enum FilterState
    {
        FILTERSTATE_OFF = 0,
        FILTERSTATE_ON = 1,
        FILTERSTATE_PENDING = 2,
        MAX_STATES = 3,
    };

    static const unsigned int GUID = ((static_cast<int>('D') << 24) | (static_cast<int>('e') << 16) | (static_cast<int>('l') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    PlugIn::Attribute_t mAttribute[2];
    Delay::FilterState mFilterState;
    float mSampleRate;
    float mMaxDelaySeconds;
    DelayFilter mDelayFilter;
    DelayLine mDelayLine;
    TimerClient mTimerClient;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x831285C8
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(Delay);
    }

    static bool CreateInstance(PlugIn *, void *);

    static void RwacTimerClient(void *, float);

public:
    static BufferStatus Process(PlugIn *, Mixer *, bool);

private:
    virtual void ReleaseEvent();

    void UpdateLatencyAndDecay();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_DELAY_H

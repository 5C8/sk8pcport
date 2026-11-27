// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::VuMeter, the level meter plug-in.

#ifndef RW_AUDIO_CORE_PLUGINS_VUMETER_H
#define RW_AUDIO_CORE_PLUGINS_VUMETER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;
class SampleBuffer;

/// Level meter: collects the RMS and peak level of each output channel (up to MAX_CHANNELS) over blocks of
/// mBlockSamples; a timer client publishes them as the read-only attributes (RMS, peak and largest peak per
/// speaker). EVENT_RESET (queued as a command) clears the collected levels.
class VuMeter : public PlugIn
{
public:
    enum EventId
    {
        EVENT_RESET = 0,
    };

    enum Attribute
    {
        ATTRIBUTE_GETRMS_FRONTLEFT = 0,
        ATTRIBUTE_GETRMS_CENTER = 1,
        ATTRIBUTE_GETRMS_FRONTRIGHT = 2,
        ATTRIBUTE_GETRMS_REARLEFT = 3,
        ATTRIBUTE_GETRMS_REARRIGHT = 4,
        ATTRIBUTE_GETRMS_LFE = 5,
        ATTRIBUTE_GETPEAK_FRONTLEFT = 6,
        ATTRIBUTE_GETPEAK_CENTER = 7,
        ATTRIBUTE_GETPEAK_FRONTRIGHT = 8,
        ATTRIBUTE_GETPEAK_REARLEFT = 9,
        ATTRIBUTE_GETPEAK_REARRIGHT = 10,
        ATTRIBUTE_GETPEAK_LFE = 11,
        ATTRIBUTE_GETLARGESTPEAK_FRONTLEFT = 12,
        ATTRIBUTE_GETLARGESTPEAK_CENTER = 13,
        ATTRIBUTE_GETLARGESTPEAK_FRONTRIGHT = 14,
        ATTRIBUTE_GETLARGESTPEAK_REARLEFT = 15,
        ATTRIBUTE_GETLARGESTPEAK_REARRIGHT = 16,
        ATTRIBUTE_GETLARGESTPEAK_LFE = 17,
        ATTRIBUTE_MAX = 18,
    };

    static const unsigned int GUID = ((static_cast<int>('V') << 24) | (static_cast<int>('u') << 16) | (static_cast<int>('M') << 8) | static_cast<int>('0'));
private:
    static const unsigned char MAX_CHANNELS = 6;
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static EventDescRunTime sEventDescRunTime[];
    static EventDescToolSide sEventDescToolSide[];
    TimerClient mTimerClient;
    int mBlockSamples;
    int mCurBlockSamples;
    PlugIn::Attribute_t mAttribute[18];
    float mRMSCollected[MAX_CHANNELS];
    float mRMSLevel[MAX_CHANNELS];
    float mPeakCollected[MAX_CHANNELS];
    float mPeakLevel[MAX_CHANNELS];
    float mMaxPeakLevel[MAX_CHANNELS];
    unsigned char mUpdateAvailable;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x83128920
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(VuMeter);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

    virtual void ReleaseEvent();

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    virtual void EventEvent(int event, void *pParameterBuffer);

    static void RwacTimerClient(void *pContext, float timeToNextCall);

    static int ResetHandler(Command *pCommand);

    void ResetFunc();

    void ResetCollectedData(int channel);

    void ResetNonMaxAttributes();

    void CalculateLevels(int channel);

    void UpdateAttributes();

    void UpdateRunningPeakandRMS(SampleBuffer *pSrcSampleBuffer, int inputNumSamples);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_VUMETER_H

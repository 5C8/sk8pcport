// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SampleCapture, the plug-in that records its input for a callback.

#ifndef RW_AUDIO_CORE_PLUGINS_SAMPLECAPTURE_H
#define RW_AUDIO_CORE_PLUGINS_SAMPLECAPTURE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Recorder plug-in (no 2.11.00 reference): EVENT_START (StartParams: sampling rate, channel count, format, callback and
/// user data) starts converting its input to 16-bit little endian samples at the requested rate (linear resampling
/// as in Resample, history behind the plug-in) into a buffer that a timer client hands to the callback; EVENT_STOP
/// stops it. ATTRIBUTE_ISRECORDING reads whether it is recording.
class SampleCapture : public PlugIn
{
    typedef void (*RecordingCallbackFunc)(void *, unsigned int, void *);
public:
    enum Attribute
    {
        ATTRIBUTE_ISRECORDING = 0,
        ATTRIBUTE_MAX = 1,
    };

    enum EventId
    {
        EVENT_START = 0,
        EVENT_STOP = 1,
    };

    enum Format
    {
        FORMAT_16BIT_INT_LE = 0,
        FORMAT_MAX = 1,
    };

    struct StartParams
    {
        float samplingRate;
        float numChannels;
        float samplingFormat;
        void (*callback)(void *, unsigned int, void *);
        void *userData;
    };

    enum Boolean
    {
        BOOLEAN_FALSE = 0,
        BOOLEAN_TRUE = 1,
        BOOLEAN_MAX = 2,
    };

    struct IsRecordingParams
    {
        float isRecording;
    };

    enum
    {
        NUM_STARTPARAMS = 5,
        NUM_STOPPARAMS = 0,
    };

    static const unsigned int GUID = ((static_cast<int>('S') << 24) | (static_cast<int>('c') << 16) | (static_cast<int>('p') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static EventDescRunTime sEventDescRunTime[];
    static EventDescToolSide sEventDescToolSide[];
    TimerClient mTimerClient;
    static const unsigned int MAX_OUTPUTSIZE = 8192;
    static const unsigned char MAX_RESAMPLE_RATIO = 4;
    static const unsigned char MAX_RESAMPLE_HISTORY = 2 + MAX_RESAMPLE_RATIO;
    PlugIn::Attribute_t mAttribute[1];
    float mSamplingRate;
    unsigned int mNumChannels;
    unsigned int mSamplingFormat;
    void (*mCallback)(void *, unsigned int, void *);
    void *mUserData;
    float mRequestedResampleRatio;
    unsigned int mNumResampledSamples;
    unsigned int mIncr16_16;
    unsigned int mAcc16_16;
    unsigned int mSizeOfBuffer;
    unsigned int mNumBytesBuffered;
    unsigned short mHistoryBufferOffset;
    unsigned short mSizeOfSample;
    short *mpBuf;
    unsigned char mCurrentHistorySamples;
    unsigned char mTargetHistorySamples;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    static unsigned int GetSize(PlugInConfig *pPlugInConfig);

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

    virtual void ReleaseEvent();

    virtual void EventEvent(int event, void *pParameterBuffer);

    static void RwacTimerClient(void *pContext, float timeToNextCall);

    static int StartHandler(Command *pCommand);

    static int StopHandler(Command *pCommand);

    // 0x83128840
    float *GetHistoryBuffer()
    {
        return reinterpret_cast<float *>(reinterpret_cast<uintptr_t>(this) + mHistoryBufferOffset);
    }

    unsigned int GetOutputSamples(unsigned int inputSamplesAvailable);

    void SetResampleIncrement(float resampleRatio);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_SAMPLECAPTURE_H

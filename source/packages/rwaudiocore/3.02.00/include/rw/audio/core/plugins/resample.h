// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Resample, the sample rate conversion (pitch) plug-in.

#ifndef RW_AUDIO_CORE_PLUGINS_RESAMPLE_H
#define RW_AUDIO_CORE_PLUGINS_RESAMPLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Resampler: ATTRIBUTE_SETPITCH and the sample rate ratio set a 16.16 fixed point increment (mIncr16_16, at most
/// MAX_RESAMPLE_RATIO); PreProcess asks upstream for the input samples the requested output needs and Process
/// interpolates linearly, keeping the last input samples in the history buffer behind the plug-in (GetSize).
class Resample : public PlugIn
{
public:
    enum ResampleMethod
    {
        LINEAR_INTERPOLATION = 0,
        MAX_METHODS = 1,
    };

    enum Attribute
    {
        ATTRIBUTE_SETPITCH = 0,
        ATTRIBUTE_MAX = 1,
    };

    static const unsigned int GUID = ((static_cast<int>('R') << 24) | (static_cast<int>('s') << 16) | (static_cast<int>('p') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static EventDescRunTime sEventDescRunTime[];
    static EventDescToolSide sEventDescToolSide[];
    static const unsigned int RESAMPLE_UNITY = 0x010000;
    static const unsigned char MAX_RESAMPLE_RATIO = 4;
    static const unsigned char MAX_RESAMPLE_HISTORY = 2 + MAX_RESAMPLE_RATIO;
    static const unsigned int MAX_INPUTSIZE = 8192;
    static const unsigned int MAX_OUTPUTSIZE = 8192;
    PlugIn::Attribute_t mAttribute[1];
    float mActualResampleRatio;
    float mRequestedResampleRatio;
    float mPreviousSampleRate;
    unsigned int mIncr16_16;
    unsigned int mAcc16_16;
    unsigned short mHistoryBufferOffset;
    unsigned short mOutputSamplesRequested;
    unsigned char mCurrentHistorySamples;
    unsigned char mTargetHistorySamples;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    static unsigned int GetSize(PlugInConfig *pPlugInConfig);

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static int PreProcess(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity, int outputSamplesRequested);

    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    void LinearInterpolate(unsigned int frames, float *__restrict pSrc, float *__restrict pDst, unsigned int *pAccWhole, unsigned int *pAccFrac, unsigned int inc);

    int GetInputSamples(int outputSamplesrequested);

    unsigned int GetOutputSamples(unsigned int inputSamplesAvailable);

    void SetResampleIncrement(float resampleRatio);

    // 0x831287A8
    float *GetHistoryBuffer()
    {
        return reinterpret_cast<float *>(reinterpret_cast<uintptr_t>(this) + mHistoryBufferOffset);
    }
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_RESAMPLE_H

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::DelayLine, the multichannel circular delay buffer of the audio core's delay and reverb effects.

#ifndef RW_AUDIO_CORE_PRIVATE_DELAYLINE_H
#define RW_AUDIO_CORE_PRIVATE_DELAYLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilter.h"

namespace rw {
namespace audio {
namespace core {

class SampleBuffer;

/// Multichannel circular delay buffer of the Delay and ReverbModel1 plug-ins. Init allocates mChannels rows of mSize
/// floats ("rw::audio::core::DelayLine::DelayBuffer", 128-byte aligned): the maximum delay (at least the read size +
/// 255 samples) and the read size, in whole BLOCK_SIZE_SAMPLES blocks. ApplyFilter marshals each channel's input and
/// delay taps into IFilter::LocationParams and runs the filter set with SetFilter over them; after SetDelay changes
/// the delay (the old one is kept in mLastDelaySamples) it cross-fades from the old to the new delay over
/// CROSSFADE_SIZE_SAMPLES samples.
class DelayLine
{
public:
    /// One channel's row of the delay buffer (CalcChannelPointers): its bounds, the start of the overflow area at its
    /// end and the zero-delay point.
    struct ChannelPointers
    {
        float *pBegin;
        float *pEnd;
        float *pOverflow;
        float *pDelayZero;
    };

    /// A read tap (delay and length in samples): LoadTaps reads the taps into the local buffer in block-aligned pieces,
    /// in the order the lookup indexes give (of two taps, the longer delay first), and points pData at each one's samples.
    struct Tap
    {
        int delay;
        int length;
        int lookup;
        float *pData;
    };

    static const int BLOCK_SIZE_SAMPLES = 32;
    static const int CROSSFADE_SIZE_SAMPLES = 128;
private:
    float *mpBuffer;
    IFilter *mpFilter;
    float *mpLocalBuffer;
    int mMaxDelaySamples;
    int mMaxReadSize;
    int mSize;
    int mOverflowSize;
    int mLocalBufferSize;
    int mValidSamples;
    int mWrittenSamples;
    int mCurrDelaySamples;
    int mLastDelaySamples;
    int mChannels;
    int mZeroIndex;
    bool mIsCrossFade;

public:
    DelayLine();

    ~DelayLine();

    bool Init(int numChannels, int maxDelaySamples, int readSize);

    bool Resize(int maxDelaySamples);

    void Release();

    void Reset(int delaySamples);

    // 0x831285B0
    int GetMaxDelaySamples()
    {
        return mMaxDelaySamples;
    }

    int GetValidDelaySamples();

    void SetFilter(IFilter *pFilter);

    void SetDelay(int delaySamples);

    // 0x831285B8
    int GetDelay()
    {
        return mCurrDelaySamples;
    }

    void SetLocalBuffer(float *pLocalBuffer, int localBufferSize);

    void ApplyFilter(int numSamples, SampleBuffer *pSrcSampleBuffer, SampleBuffer *pDstSampleBuffer, IFilter::FilterOutputMode mode);

private:
    int MarshalDelayData(int channel, int numSamples, int numProcessed, IFilter::LocationParams *pParams);

    void UnmarshalDelayData(int channel, int numProcessed, IFilter::LocationParams *pParams);

    void IncrementalClean(int numMarshaled, int numProcessed, IFilter::LocationParams *pParams);

    void CalcChannelPointers(DelayLine::ChannelPointers &delayLine, int channel, int advance);

    int ReadData(DelayLine::ChannelPointers &delayLine, float *pDst, int delay, int samples);

    void WriteData(DelayLine::ChannelPointers &delayLine, float *pSrc, int delay, int samples);

    float *LoadTaps(DelayLine::ChannelPointers &delayLine, DelayLine::Tap *pAllTaps, int tapCount);

    float *GetPointerToDelay(DelayLine::ChannelPointers &delayLine, int delaySamples);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_DELAYLINE_H

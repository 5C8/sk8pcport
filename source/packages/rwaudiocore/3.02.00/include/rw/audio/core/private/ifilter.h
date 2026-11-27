// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::IFilter: base of the DSP filters of the audio core.

#ifndef RW_AUDIO_CORE_PRIVATE_IFILTER_H
#define RW_AUDIO_CORE_PRIVATE_IFILTER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

/// Base of the DSP filters of the audio core. A derived filter installs its apply and reset functions and
/// sets its read length and channel count; Apply runs the filter over a location (input, delay lines,
/// cross-fade coefficients, output) with an output mode.
class IFilter
{
public:
    /// How a filter writes its output buffer: replace the content or add to it.
    enum FilterOutputMode
    {
        OVERWRITE = 0,
        ADD = 1,
    };

    /// Pointers a filter works on: the input, the full, cross and zero delay lines, the cross-fade coefficients and
    /// the output; Advance moves all of them forward by a number of samples.
    struct LocationParams
    {
        float *pInput;
        float *pDelayFull;
        float *pDelayCross;
        float *pCrossFadeCoeff;
        float *pDelayZero;
        float *pOutput;

        // 0x831284F8
        void Advance(int numSamples)
        {
            pInput += numSamples;
            pDelayFull += numSamples;
            pDelayCross += numSamples;
            pCrossFadeCoeff += numSamples;
            pDelayZero += numSamples;
            pOutput += numSamples;
        }
    };

    typedef void (*ApplyFunc)(IFilter *, int, IFilter::FilterOutputMode, int, IFilter::LocationParams *);
    typedef void (*ResetFunc)(IFilter *);
private:
    void (*mpApplyFunc)(IFilter *, int, IFilter::FilterOutputMode, int, IFilter::LocationParams *);
    void (*mpResetFunc)(IFilter *);
    int mReadLength;
    int mChannels;

public:
    // 0x83128548
    IFilter() : mpApplyFunc(0), mpResetFunc(0), mReadLength(0), mChannels(0)
    {
    }

    // 0x83128560
    ~IFilter()
    {
    }

    // 0x83128568
    void Apply(int numSamples, IFilter::FilterOutputMode mode, int channel, IFilter::LocationParams *pParams)
    {
        mpApplyFunc(this, numSamples, mode, channel, pParams);
    }

    // 0x83128578
    void Reset()
    {
        mpResetFunc(this);
    }

    int GetChannels();

    bool IsChannelSupported(int channels);

    // 0x83128588
    int GetReadLength()
    {
        return mReadLength;
    }

protected:
    // 0x83128590
    void SetApplyFunc(ApplyFunc applyFunc)
    {
        mpApplyFunc = applyFunc;
    }

    // 0x83128598
    void SetResetFunc(ResetFunc resetFunc)
    {
        mpResetFunc = resetFunc;
    }

    // 0x831285A0
    void SetReadLength(int readLength)
    {
        mReadLength = readLength;
    }

    // 0x831285A8
    void SetChannels(int channels)
    {
        mChannels = channels;
    }

private:
    static void DefaultResetFunc(IFilter *);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_IFILTER_H

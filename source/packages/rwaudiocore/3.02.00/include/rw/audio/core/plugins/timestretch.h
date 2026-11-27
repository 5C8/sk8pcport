// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::TimeStretch, the time stretching (tempo change without pitch change) plug-in.

#ifndef RW_AUDIO_CORE_PLUGINS_TIMESTRETCH_H
#define RW_AUDIO_CORE_PLUGINS_TIMESTRETCH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Time stretcher: changes the tempo by ATTRIBUTE_STRETCHRATIO without changing the pitch, by cross-fading windows
/// (ConstructorParams window size in ms) at the delay where the input correlates best; channels are handled
/// independently or combined (MultiChannelMode), and the correlation search is coarser with a higher Efficiency.
class TimeStretch : public PlugIn
{
public:
    enum MultiChannelMode
    {
        MULTICHANNELMODE_INDEPENDENT_CHANNELS = 0,
        MULTICHANNELMODE_COMBINED_CHANNELS = 1,
        MULTICHANNELMODE_MAX = 2,
    };

    enum Efficiency
    {
        EFFICIENCY_1 = 1,
        EFFICIENCY_2 = 2,
        EFFICIENCY_3 = 4,
        EFFICIENCY_4 = 8,
        EFFICIENCY_5 = 12,
        EFFICIENCY_6 = 16,
        EFFICIENCY_7 = 20,
        EFFICIENCY_8 = 24,
        EFFICIENCY_9 = 28,
        EFFICIENCY_10 = 32,
    };

    struct ConstructorParams
    {
        float windowSize;
        float multiChannelMode;
        float efficiency;
    };

    enum Attribute
    {
        ATTRIBUTE_STRETCHRATIO = 0,
        ATTRIBUTE_MAX = 1,
    };

    enum TSState
    {
        TSSTATE_NOTSTRETCHING = 0,
        TSSTATE_STRETCHING = 1,
        TSSTATE_FLUSHING_UNSYNCD = 2,
        TSSTATE_FLUSHING_SYNCD = 3,
        TSSTATE_MAX = 4,
    };

    struct TSChanData
    {
        float sampleError;
        float *pInBuffer[2];
        float *pOutBuffer;
        int peakCorrDelay;
        int outputSamplesBuffered;
        int outputBufferStart;
    };

    struct AutoCorrData
    {
        float autoCorr;
        int delay;
        bool dataValid;
    };

    static const unsigned int GUID = ((static_cast<int>('T') << 24) | (static_cast<int>('S') << 16) | (static_cast<int>('t') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static EventDescRunTime sEventDescRunTime[];
    static EventDescToolSide sEventDescToolSide[];
    static const float STRETCHRATIODEFAULT;
    static const float WINDOWSIZEDEFAULT;
    static const int INPUTBUFFERWINDOWS = 2;
    static const int OUTPUTBUFFERWINDOWS = 3;
    static const int FADEOUT_SAMPLES_MAX = 16;
    float *mpBufferStart;
    float *mpCombinedInBuffer[2];
    void *mpBuffers;
    PlugIn::Attribute_t mAttribute[1];
    int mMultiChannelMode;
    float mStretchRatio;
    float mWindowSize;
    int mWindowSizeSamples;
    int mOutputBufferSizeSamples;
    int mCoarseCorrGranularity;
    unsigned int mNumChannels;
    int mInputBufferSamples;
    int mOutputSamplesRequested;
    int mInputSamplesRequested;
    int mMinOutputSamplesAvailable;
    TimeStretch::TSState mTSState;
    int mPeakCorrChannel;
    int mOutputBufferSize;
    int mInputBufferWindowSize;
    unsigned char mOldestInBuffer;
    unsigned short mTSChanDataOffset;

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
    virtual void ReleaseEvent();

    void MoveInputDataToBuffers(float **pLoadedInBuf, float **pLoadedCombinedInBuf, int firstCopySamples, int secondCopySamples, int inputBufferSamples, float *pSrc, bool firstChannel);

    void CrossFade(float *pSrc1, float *pSrc2, float *pDst, int delta);

    int DetermineAction(TimeStretch::TSChanData *pTSChanData);

    void ApplyAction(float *pInBuf1, float *pInBuf2, float *pOutBuf, TimeStretch::TSChanData *pTSChanData, int delta);

    int TransferData(float *pSrc, TimeStretch::TSChanData *pTSChanData, int outputSamples, float *pOutputData);

    void UpdateLatencyAndDecay();

    void Reset();

    float Correlate(float *pIn1, float *pIn2, int numSamples);

    int FindCorrPeak(float *pInWindow0, float *pInWindow1);

    float CalcNormdCorr(float *pInWindow0, float *pInWindow1, int delay, TimeStretch::AutoCorrData *pAutoCorrData);

    void CalcAutocorr(float *pInWindow0, float *pInWindow1, int delay, TimeStretch::AutoCorrData *pAutoCorrData);

    /**
      \brief Converts a window size to samples, rounded to a multiple of 8 (a remainder above 4 rounds up).
      \param windowSize  Window size in milliseconds.
      \param sampleRate  Sample rate in Hz.
      \return            The window size in samples.
    */
    // 0x831288B0
    static int CalcWindowSizeInSamples(float windowSize, float sampleRate)
    {
        int windowSizeSamples = static_cast<int>(sampleRate * windowSize / 1000.0f);

        if (windowSizeSamples % 8 != 0)
        {
            int flooredSamples = windowSizeSamples & ~0x7;
            int leftOvers = windowSizeSamples - flooredSamples;

            if (leftOvers > 4)
                windowSizeSamples = flooredSamples + 8;
            else
                windowSizeSamples = flooredSamples;
        }
        return windowSizeSamples;
    }

    // 0x83128908
    TimeStretch::TSChanData *GetTSChanData()
    {
        return reinterpret_cast<TSChanData *>(reinterpret_cast<uintptr_t>(this) + mTSChanDataOffset);
    }

    static void *LoadBuffer(void *pBuffer, void *pLs, int size);

    static void SaveBuffer(void *pBuffer, void *pLs, int size);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_TIMESTRETCH_H

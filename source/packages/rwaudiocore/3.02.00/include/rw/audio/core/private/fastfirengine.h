// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::FastFirEngine, the FFT (partitioned convolution) FIR filter engine of the ReverbIR1 plug-in.

#ifndef RW_AUDIO_CORE_PRIVATE_FASTFIRENGINE_H
#define RW_AUDIO_CORE_PRIVATE_FASTFIRENGINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

class SampleBuffer;
class System;

/// Each block of the impulse response starts with a 16-byte header whose first short is the block's scale (the filter
/// samples are divided by it), then mFFTSamplesRetained samples (EAAudioCore: ImpResponseBlockHeader in
/// impresponsefileformat.h, which this tree lacks).
enum
{
    FILTER_BLOCK_HEADER_SHORTS = 8
};

/// FFT convolution engine of the ReverbIR1 plug-in: Configure splits the impulse response (16-bit samples, optionally
/// byte-swapped) into mBlocks frequency-domain blocks, and Filter convolves the input with them by FFT, complex
/// multiply-accumulate over the blocks and inverse FFT with overlap-add, spreading the work over the mFramesPerFFT mix
/// frames between two FFTs (mpMixFrameWork). EstimateLoad and LoadDistributionCalc weigh the FFT, multiply-accumulate
/// and overlap-add work with the cost factors K_FFT (25.15), K_MAC (19.22) and K_OADD (50.09).
class FastFirEngine
{
public:
    /// The share of one mix frame: multiply-accumulate blocks, input channels to FFT and output channels to inverse FFT.
    struct MixFrameWork
    {
        int MACBlocks;
        int FFTChannels;
        int IFFTChannels;
    };

private:
    void *mpBufStart;
    float *mpFFTBuf[2];
    float *mpSignalBuf;
    short *mpFilterBuf;
    float *mpIFFTBuf;
    float *mpOverlapAddBuf[2];
    int mIFFTBufSize;
    int mIFFTBufStride;
    int mFilterChannels;
    int mBlocks;
    int mCurrentBlock;
    int mLastBlockSamples;
    int mNumMixFrameSamples;
    int mFFTInputSamples;
    int mFFTSamples;
    int mFFTSamplesRetained;
    int mFFTBufStride;
    int mSignalBufStride;
    int mOADDBufStride;
    int mFramesPerFFT;
    int mFilterBlockStride;
    int mFrameCounter;
    float mPercentHighFrequencyCut;
    int mOverlapAddBufActive;
    int mFFTBufQueuing;
    DataDescriptor mFFTInstance;
    int mInputChannels;
    int mOutputChannels;
    static const float K_FFT;
    static const float K_MAC;
    static const float K_OADD;
    FastFirEngine::MixFrameWork *mpMixFrameWork;
    int mChannelsFFTd;
    int mBlocksMACd;
    int mChannelsIFFTd;

public:
    FastFirEngine();

    ~FastFirEngine();

    void Filter(SampleBuffer *pSrcSampleBuffer, SampleBuffer *pDstSampleBuffer, System *pSystem);

    int Configure(int numMixFrameSamples, int numBlockSamples, int numRetainedBlockSamples, int numRetainedFFTSamples, int numFilterChannels, int numFilterSamples, short *pFastFirEngineIR, bool swapData);

    void Reset();

    int SetChannels(int inputChannels, int outputChannels);

    float EstimateLoad(int filterLength, int blockSize, int samplesRetained, int mixFrameSamples);

private:
    void MultiplyAccumulateComplex(float *__restrict pInput, short *__restrict pFilter, float *__restrict pOutput);

    void LoadDistributionCalc(int fftOrder, int blocks);

    // not in the binary (inline, as in the rwaudiocore 2.11.00 reference)
    static void *LoadBuffer(void *pBuffer, void *pLs, int size)
    {
        return pBuffer;
    }

    // not in the binary (inline, as in the rwaudiocore 2.11.00 reference)
    void SaveBuffer(void *pBuffer, void *pLs, int size)
    {
    }
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_FASTFIRENGINE_H

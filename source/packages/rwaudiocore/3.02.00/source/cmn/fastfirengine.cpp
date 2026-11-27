// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::FastFirEngine set-up: construction, load estimate and load balancing over the mix frames,
/// configuration from an impulse response, reset.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name and the definition order follow the Skate 2 PDB (rwaudiocore 4.04.00 fastfirengine.cpp: constructor
/// line 19, destructor 35, SetChannels 45, EstimateLoad 54, LoadDistributionCalc 89, Configure 264, Reset 511);
/// EAAudioCore's later fastfirengine.cpp (two filters, envelopes) gives the comments. Names of locals are
/// reconstructions.

#include <math.h>
#include "rw/audio/core/private/fastfirengine.h"
#include "rw/audio/core/private/fft.h"
#include "rw/audio/core/system.h"
#include "ibase.h"
#include "../extern/endian.h"

namespace rw {
namespace audio {
namespace core {

/// Alignment of each channel's FFT buffer, in floats.
enum
{
    FFT_BUFFER_ALIGN_FLOATS = 16
};

/**
  \brief Constructs an unconfigured engine (no buffers, no FFT instance).
*/
// 0x83142640
FastFirEngine::FastFirEngine()
{
    mpBufStart = 0;
    mFrameCounter = 0;
    mCurrentBlock = 0;
    mOverlapAddBufActive = 0;
    mFFTBufQueuing = 0;
    mChannelsFFTd = 0;
    mBlocksMACd = 0;
    mChannelsIFFTd = 0;
}

/**
  \brief Frees the buffers and the FFT instance.
*/
// 0x8317E708
FastFirEngine::~FastFirEngine()
{
    if (mpBufStart)
        System::GetInstance()->Free(mpBufStart);
    if (mFFTInstance.pData)
        FFT_Free(&mFFTInstance);
}

/**
  \brief Sets the number of input and output channels (before Configure).
  \param inputChannels   Channels filtered.
  \param outputChannels  Channels produced.
  \return                1.
*/
// 0x83142670
int FastFirEngine::SetChannels(int inputChannels, int outputChannels)
{
    mInputChannels = inputChannels;
    mOutputChannels = outputChannels;

    return 1;
}

/**
  \brief Estimates the mean load of one mix frame: the FFT, multiply-accumulate, inverse FFT and overlap-add work of
         one FFT block, divided over the mix frames of the block.
  \param filterLength      Impulse response length in samples.
  \param blockSize         FFT block size in samples.
  \param samplesRetained   FFT samples kept for the multiply-accumulate.
  \param mixFrameSamples   Samples per mix frame.
  \return                  The estimated load (cycle units of the K_ factors).
*/
// 0x83142688
float FastFirEngine::EstimateLoad(int filterLength, int blockSize, int samplesRetained, int mixFrameSamples)
{
    // N log2 N with N = blockSize: although the FFT has length 2N, it uses the redundancy of a real signal's
    // complex FFT, so its complexity stays of order N log N.
    float Nlog2N = static_cast<float>(blockSize * log(static_cast<float>(blockSize)) / log(2.0f));

    // Load_FFT = K_FFT * N log2 N * InputChannels
    float fftCpuEstimate = K_FFT * Nlog2N * mInputChannels;
    // Load_IFFT = K_FFT * N log2 N * OutputChannels
    float ifftCpuEstimate = K_FFT * Nlog2N * mOutputChannels;
    // Load_MAC = K_MAC * L * OutputChannels * (samplesRetained / blockSize)
    float macCpuEstimate = K_MAC * filterLength * mOutputChannels *
        (static_cast<float>(samplesRetained) / static_cast<float>(blockSize));
    // Load_OADD = K_OADD * N * OutputChannels
    float oaddCpuEstimate = K_OADD * blockSize * mOutputChannels;

    float totalCpuEstimate = fftCpuEstimate + ifftCpuEstimate + macCpuEstimate + oaddCpuEstimate;

    int numMixFrames = blockSize / mixFrameSamples;

    float meanMixFrameCpuEstimate = totalCpuEstimate / numMixFrames;

    return meanMixFrameCpuEstimate;
}

/**
  \brief Spreads one FFT block's work over its mix frames (mpMixFrameWork): FFTs first, then the multiply-accumulates,
         then the inverse FFTs, each frame taking its share of the load still to schedule.
  \param fftOrder  Order of the (zero padded, double length) FFT.
  \param blocks    Impulse response blocks (multiply-accumulates per output channel).
*/
// 0x831427C8
void FastFirEngine::LoadDistributionCalc(int fftOrder, int blocks)
{
    // Doing several mix frames' samples in one FFT block saves a lot of work, but the FFTs, multiply-accumulates
    // (MACs) and inverse FFTs then come only every nth frame. To even the load, they are spread over the frames:
    // this decides how many of each every mix frame does (Filter schedules them from mpMixFrameWork). With large N the
    // overlap-add work counts too.
    //
    // Load_total ~= Load_FFT + Load_MAC + Load_IFFT + Load_OADD, normalized to the load of one channel's FFT
    // (divided by K_FFT * N log2 N), where log2 N = fftOrder - 1 (the FFT is the zero padded double length one):
    //   loadMAC  = (K_MAC * M * OutputChannels * (1 - PercentHighFreqCut / 100)) / (K_FFT * log2 N), M = blocks
    //   loadOADD = (K_OADD * OutputChannels) / (K_FFT * log2 N)
    float loadMAC = (K_MAC * blocks * mOutputChannels * (1.0f - mPercentHighFrequencyCut * 0.01f)) /
        (K_FFT * (fftOrder - 1));
    float loadOADD = (K_OADD * mOutputChannels) / (K_FFT * (fftOrder - 1));

    float loadTotal = mInputChannels + loadMAC + mOutputChannels + loadOADD;

    // Load of the finest unit of each kind of work.
    const float unitLoadFFT = 1.0f;
    const float unitLoadIFFT = 1.0f;
    float unitLoadMAC = loadMAC / static_cast<float>(blocks);

    int scheduledChannelsFFT = 0;
    int scheduledBlocksMAC = 0;
    int scheduledChannelsIFFT = 0;

    // mpMixFrameWork was zeroed with the rest of the buffer by Configure.
    float loadTotalRemaining = loadTotal;

    float unitLoadCurrent = unitLoadFFT;

    for (int i = 0; i < mFramesPerFFT; i++)
    {
        // This frame's share of the work still to schedule.
        float loadPerFrameCurrent = loadTotalRemaining / static_cast<float>(mFramesPerFFT - i);

        float remainingLoadThisFrame = loadPerFrameCurrent;

        // No work is scheduled when what is left of the frame's share is small against a unit of the current work
        // (a whole FFT for a few hundredths would make the load spiky); the finer MACs use it up instead. The last
        // frame's share always covers the inverse FFTs still to do (the overlap-add, always in the last frame, is
        // not scheduled).
        while (remainingLoadThisFrame >= 0.50f * unitLoadCurrent)
        {
            if (scheduledChannelsFFT < mInputChannels)
            {
                mpMixFrameWork[i].FFTChannels += 1;
                scheduledChannelsFFT += 1;
                remainingLoadThisFrame -= unitLoadFFT;

                if (scheduledChannelsFFT >= mInputChannels)
                    unitLoadCurrent = unitLoadMAC;
            }
            else if (scheduledBlocksMAC < blocks)
            {
                mpMixFrameWork[i].MACBlocks += 1;
                scheduledBlocksMAC += 1;
                remainingLoadThisFrame -= unitLoadMAC;

                if (scheduledBlocksMAC >= blocks)
                    unitLoadCurrent = unitLoadIFFT;
            }
            else if (scheduledChannelsIFFT < mOutputChannels)
            {
                mpMixFrameWork[i].IFFTChannels += 1;
                scheduledChannelsIFFT += 1;
                remainingLoadThisFrame -= unitLoadIFFT;
            }
            else
            {
                // Everything is scheduled.
                remainingLoadThisFrame = 0;
            }
        }

        loadTotalRemaining -= (loadPerFrameCurrent - remainingLoadThisFrame);

        // Inverse FFTs left over at the last frame go into it (should never happen).
        if ((i == (mFramesPerFFT - 1)) && (scheduledChannelsIFFT < mOutputChannels))
        {
            mpMixFrameWork[mFramesPerFFT - 1].IFFTChannels += (mOutputChannels - scheduledChannelsIFFT);
        }
    }
}

/**
  \brief Sets the engine up for an impulse response: splits it into blocks, sizes and allocates the buffers (one
         zeroed allocation), allocates the FFT instance once and balances the load over the mix frames.
  \param numMixFrameSamples       Samples per mix frame.
  \param numBlockSamples          FFT block size in samples (a multiple of numMixFrameSamples).
  \param numRetainedBlockSamples  Block samples whose frequencies are kept (the rest is the high frequency cut).
  \param numRetainedFFTSamples    FFT samples kept per block for the multiply-accumulate.
  \param numFilterChannels        Channels of the impulse response (1, or one per output channel).
  \param numFilterSamples         Impulse response length in samples.
  \param pFastFirEngineIR         The impulse response blocks (each a block header, then the FFT samples).
  \param swapData                 Whether the data is in the file's byte order and needs converting.
  \return                         1.
*/
// 0x8318A3A0
int FastFirEngine::Configure(int numMixFrameSamples, int numBlockSamples, int numRetainedBlockSamples,
                             int numRetainedFFTSamples, int numFilterChannels, int numFilterSamples,
                             short *pFastFirEngineIR, bool swapData)
{
    if (mpBufStart)
        Reset();

    // How many blocks the filter is made of; the last one may be partial.
    int overFlowSamples = numFilterSamples % numBlockSamples;
    if (overFlowSamples == 0)
    {
        mBlocks = numFilterSamples / numBlockSamples;
        mLastBlockSamples = numBlockSamples;
    }
    else
    {
        mBlocks = (numFilterSamples / numBlockSamples) + 1;
        mLastBlockSamples = overFlowSamples;
    }

    mNumMixFrameSamples = numMixFrameSamples;
    mFFTInputSamples = numBlockSamples;

    // A real FFT of size N gives N/2 + 1 complex outputs (N + 2 floats); N zeroes are added for a linear (not
    // circular) convolution.
    mFFTSamples = (2 * numBlockSamples) + 2;

    mPercentHighFrequencyCut = 100.0f *
        (static_cast<float>(numBlockSamples - numRetainedBlockSamples) / numBlockSamples);

    // Each channel's FFT buffer starts on a cache line.
    int FFTAlignBlocks = mFFTSamples / FFT_BUFFER_ALIGN_FLOATS;
    if (mFFTSamples % FFT_BUFFER_ALIGN_FLOATS != 0)
        FFTAlignBlocks++;
    mFFTBufStride = FFTAlignBlocks * FFT_BUFFER_ALIGN_FLOATS;

    unsigned int fftBufSize = mInputChannels * mFFTBufStride * sizeof(float);

    mFFTSamplesRetained = numRetainedFFTSamples;

    // numRetainedFFTSamples is a multiple of 32, so the signal buffer's stride is the retained sample count.
    mSignalBufStride = numRetainedFFTSamples;

    // The inverse FFT buffer is aligned like the FFT buffer (MultiplyAccumulateComplex needs 16-byte alignment).
    int iFFTAlignBlocks = FFTAlignBlocks;
    mIFFTBufStride = iFFTAlignBlocks * FFT_BUFFER_ALIGN_FLOATS;
    mIFFTBufSize = static_cast<int>(mOutputChannels * mIFFTBufStride * sizeof(float));

    unsigned int signalBufSize = mBlocks * mInputChannels * numRetainedFFTSamples * sizeof(float);

    mFramesPerFFT = numBlockSamples / numMixFrameSamples;

    mOADDBufStride = numBlockSamples;

    unsigned int overlapAddBufSize = mOutputChannels * (2 * mOADDBufStride) * sizeof(float);

    // The load spreading array (one MixFrameWork per mix frame) goes at the end.
    unsigned int mixFrameWorkSize = static_cast<unsigned int>(mFramesPerFFT * sizeof(MixFrameWork));

    // One zeroed allocation for every buffer (the FFT buffer is double buffered).
    unsigned int bufferSizeTotal = 2 * fftBufSize + signalBufSize + mIFFTBufSize + overlapAddBufSize + mixFrameWorkSize;
    mpBufStart = System::GetInstance()->Alloc(bufferSizeTotal, "Reverb IR Buffer");
    MemSet(mpBufStart, 0, bufferSizeTotal);

    char *pMem = reinterpret_cast<char *>(mpBufStart);
    mpFFTBuf[0] = reinterpret_cast<float *>(pMem);
    pMem += fftBufSize;
    mpFFTBuf[1] = reinterpret_cast<float *>(pMem);
    pMem += fftBufSize;
    mpSignalBuf = reinterpret_cast<float *>(pMem);
    pMem += signalBufSize;
    mpIFFTBuf = reinterpret_cast<float *>(pMem);
    pMem += mIFFTBufSize;
    mpOverlapAddBuf[0] = reinterpret_cast<float *>(pMem);    // first half of the buffer
    pMem += overlapAddBufSize / 2;
    mpOverlapAddBuf[1] = reinterpret_cast<float *>(pMem);    // second half of the buffer
    pMem += overlapAddBufSize / 2;
    mpMixFrameWork = reinterpret_cast<MixFrameWork *>(pMem);

    int fftOrder = 0;
    int temp = (2 * numBlockSamples);
    while (temp > 1)
    {
        temp /= 2;
        fftOrder++;
    }

    // The FFT instance is kept over reconfigurations.
    if (!mFFTInstance.pData)
    {
        FFT_Alloc(fftOrder, false, &mFFTInstance);
        FFT_Init(mFFTInstance.pData);
    }

    mpFilterBuf = pFastFirEngineIR;
    mFilterChannels = numFilterChannels;
    mFilterBlockStride = mFFTSamplesRetained + FILTER_BLOCK_HEADER_SHORTS;

    if (swapData == true)
    {
        // The impulse response is big-endian, the native order here: each sample is stored back as it is.
        short *pFilter = pFastFirEngineIR;
        for (int i = 0; i < mBlocks * mFilterBlockStride * mFilterChannels; i++)
        {
            ENDIAN::PutB(*pFilter, *pFilter);
            pFilter++;
        }
    }

    LoadDistributionCalc(fftOrder, mBlocks);

    return 1;
}

/**
  \brief Frees the buffers and the FFT instance and restarts the block and frame counters.
*/
// 0x8317E7A0
void FastFirEngine::Reset()
{
    if (mpBufStart)
    {
        System::GetInstance()->Free(mpBufStart);
        mpBufStart = 0;
    }

    if (mFFTInstance.pData)
    {
        FFT_Free(&mFFTInstance);
        mFFTInstance.pData = 0;
    }

    mFrameCounter = 0;
    mCurrentBlock = 0;
    mOverlapAddBufActive = 0;
    mFFTBufQueuing = 0;
    mChannelsFFTd = 0;
    mBlocksMACd = 0;
    mChannelsIFFTd = 0;
}

} // namespace core
} // namespace audio
} // namespace rw

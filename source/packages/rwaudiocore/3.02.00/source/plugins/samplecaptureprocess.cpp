// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SampleCapture: the sample capture plug-in's processing: fold to the recording channel count,
/// resample to the recording rate, convert to 16-bit little-endian samples and buffer them for the timer client.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name and Process come from the Skate 2 PDB (rwaudiocore 4.04.00, samplecaptureprocess.cpp:45); the code
/// follows EAAudioCore's samplecaptureprocess.cpp, cmn/resamplecmn.cpp and cmn/linearinterpolate.cpp. In 3.02 the
/// resampling helpers are members as in Resample, and the linear interpolation is a file static copy of
/// Resample::LinearInterpolate (no public symbol; name UNPROVEN). Positions are 16.16 fixed point.

#include "rw/audio/core/plugins/samplecapture.h"
#include "rw/audio/core/channel.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/stackallocator.h"
#include "rw/audio/core/system.h"
#include "../cmn/ibase.h"
#include "../cmn/rechannelgainwrite.h"
#include "../extern/endian.h"
#include "../extern/ftoi.h"

namespace rw {
namespace audio {
namespace core {

/// 1 / 65536: a 16-bit fraction to float.
#define RESAMPLE_ONE_OVER_65536 0.000015258789f

/**
  \brief Sets the 16.16 position increment for a resample ratio, clipped to MAX_RESAMPLE_RATIO.
  \param resampleRatio  Source samples per output sample.
*/
// 0x83161420
void SampleCapture::SetResampleIncrement(float resampleRatio)
{
    int pitchMult = FToI::Round(resampleRatio * 65536.0f);

    // Clip the pitchMult to the maximum allowable.
    if (pitchMult > (0x10000 * MAX_RESAMPLE_RATIO))
        pitchMult = 0x10000 * MAX_RESAMPLE_RATIO;

    mRequestedResampleRatio = resampleRatio;
    mIncr16_16 = static_cast<unsigned int>(pitchMult);
}

/**
  \brief How many output samples the available input (history included) gives, keeping mTargetHistorySamples back.
  \param inputSamplesAvailable  Source samples available, history included.
  \return                       Output samples (MAX_OUTPUTSIZE when the increment is 0).
*/
// 0x83161480
unsigned int SampleCapture::GetOutputSamples(unsigned int inputSamplesAvailable)
{
    int samples = static_cast<int>(inputSamplesAvailable - mTargetHistorySamples + 1);

    if (samples <= 0)
        return 0;

    if (mIncr16_16 == 0)
        return MAX_OUTPUTSIZE;

    return ((samples << 16) - mAcc16_16 - 1) / mIncr16_16;
}

/**
  \brief Linear interpolation of frames output samples from pSrc, eight per pass, then the rest one by one.
  \param frames     Output samples.
  \param pSrc       Source samples (history first).
  \param pDst       Receives the output samples.
  \param pAccWhole  In: whole source position; out: the position after the last output sample.
  \param pAccFrac   In and out: the fractional position, in its upper 16 bits.
  \param inc        16.16 increment per output sample.
*/
// 0x831614D0
static void LinearInterpolate(unsigned int frames, float *__restrict pSrc, float *__restrict pDst,
                              unsigned int *pAccWhole, unsigned int *pAccFrac, unsigned int inc)
{
    const float *__restrict pAlignedEnd = pDst + (frames & 0xfff8);
    const float *__restrict pUnalignedEnd = pDst + frames;
    unsigned int accFracLocal = *pAccFrac >> 16;
    unsigned int accWholeLocal = *pAccWhole;

    const unsigned int incrementor1 = inc * 2;
    const unsigned int incrementor2 = inc * 3;
    const unsigned int incrementor3 = inc * 4;
    const unsigned int incrementor4 = inc * 5;
    const unsigned int incrementor5 = inc * 6;
    const unsigned int incrementor6 = inc * 7;
    const unsigned int incrementor7 = inc * 8;

    while (pDst < pAlignedEnd)
    {
        unsigned int accFrac1 = accFracLocal + inc;
        unsigned int accFrac2 = accFracLocal + incrementor1;
        unsigned int accFrac3 = accFracLocal + incrementor2;
        unsigned int accFrac4 = accFracLocal + incrementor3;
        unsigned int accFrac5 = accFracLocal + incrementor4;
        unsigned int accFrac6 = accFracLocal + incrementor5;
        unsigned int accFrac7 = accFracLocal + incrementor6;

        const float *pSrc0 = pSrc + accWholeLocal;
        const float *pSrc1 = pSrc + accWholeLocal + (accFrac1 >> 16);
        const float *pSrc2 = pSrc + accWholeLocal + (accFrac2 >> 16);
        const float *pSrc3 = pSrc + accWholeLocal + (accFrac3 >> 16);
        const float *pSrc4 = pSrc + accWholeLocal + (accFrac4 >> 16);
        const float *pSrc5 = pSrc + accWholeLocal + (accFrac5 >> 16);
        const float *pSrc6 = pSrc + accWholeLocal + (accFrac6 >> 16);
        const float *pSrc7 = pSrc + accWholeLocal + (accFrac7 >> 16);

        pDst[0] = (pSrc0[1] - pSrc0[0]) * (static_cast<float>(accFracLocal) * RESAMPLE_ONE_OVER_65536) + pSrc0[0];
        pDst[1] = (pSrc1[1] - pSrc1[0]) * (static_cast<float>(accFrac1 & 0xffff) * RESAMPLE_ONE_OVER_65536) + pSrc1[0];
        pDst[2] = (pSrc2[1] - pSrc2[0]) * (static_cast<float>(accFrac2 & 0xffff) * RESAMPLE_ONE_OVER_65536) + pSrc2[0];
        pDst[3] = (pSrc3[1] - pSrc3[0]) * (static_cast<float>(accFrac3 & 0xffff) * RESAMPLE_ONE_OVER_65536) + pSrc3[0];
        pDst[4] = (pSrc4[1] - pSrc4[0]) * (static_cast<float>(accFrac4 & 0xffff) * RESAMPLE_ONE_OVER_65536) + pSrc4[0];
        pDst[5] = (pSrc5[1] - pSrc5[0]) * (static_cast<float>(accFrac5 & 0xffff) * RESAMPLE_ONE_OVER_65536) + pSrc5[0];
        pDst[6] = (pSrc6[1] - pSrc6[0]) * (static_cast<float>(accFrac6 & 0xffff) * RESAMPLE_ONE_OVER_65536) + pSrc6[0];
        pDst[7] = (pSrc7[1] - pSrc7[0]) * (static_cast<float>(accFrac7 & 0xffff) * RESAMPLE_ONE_OVER_65536) + pSrc7[0];
        pDst += 8;

        accFracLocal += incrementor7;
        accWholeLocal += (accFracLocal >> 16);
        accFracLocal &= 0x0000ffff;
    }

    while (pDst < pUnalignedEnd)
    {
        float frac = static_cast<float>(accFracLocal) * RESAMPLE_ONE_OVER_65536;
        pDst[0] = (pSrc[accWholeLocal + 1] - pSrc[accWholeLocal]) * frac + pSrc[accWholeLocal];
        pDst += 1;

        accFracLocal += inc;
        accWholeLocal += (accFracLocal >> 16);
        accFracLocal &= 0x0000ffff;
    }

    *pAccFrac = accFracLocal << 16;
    *pAccWhole = accWholeLocal;
}

/**
  \brief Captures one mixer frame while recording: folds the source buffer to the recording channel count, resamples
  it to the recording rate, converts it to interleaved 16-bit little-endian samples (hard clipped) and copies them
  into the capture buffer the timer client hands to the client. The source buffer passes through unchanged.
  \param pPlugIn  The sample capture plug-in.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x8318C0D0
BufferStatus SampleCapture::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    SampleCapture *pThis = static_cast<SampleCapture *>(pPlugIn);

    // Not recording: pass the data along.
    if (!pThis->mCallback)
        return BUFFERSTATUS_AVAILABLE;

    // Initialized here so that every buffer can be freed at the end.
    StackMemoryHandle stackRechannelMemoryHandle;
    stackRechannelMemoryHandle.AvertWarning();
    StackMemoryHandle stackResampleSrcMemoryHandle;
    stackResampleSrcMemoryHandle.AvertWarning();
    StackMemoryHandle stackResampleDstMemoryHandle;
    stackResampleDstMemoryHandle.AvertWarning();
    StackMemoryHandle stackInterleaveMemoryHandle;

    unsigned int numSrcSamples = MIXER_FRAME_SIZE;
    const unsigned int numSrcChannels = static_cast<unsigned int>(pThis->GetOutputChannels());
    const unsigned int numDstChannels = pThis->mNumChannels;
    const float srcSampleRate = pMixer->GetOutputSampleRate();

    float *pSrcPointers[MAX_CHANNELS];
    SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
    for (unsigned int i = 0; i < numSrcChannels; i++)
        pSrcPointers[i] = pSrcSampleBuffer->LockChannel(i);

    // First fold to the recording channel count (if necessary).
    if (numSrcChannels != numDstChannels)
    {
        pThis->GetSystem()->GetStackAllocator()->Alloc(&stackRechannelMemoryHandle,
            static_cast<int>(numDstChannels * MIXER_FRAME_SIZE * sizeof(float)));
        float *pRechannelBuffer = static_cast<float *>(stackRechannelMemoryHandle.pMem);

        float *pDstPointers[MAX_CHANNELS];
        for (unsigned int i = 0; i < numDstChannels; i++)
            pDstPointers[i] = &pRechannelBuffer[i * MIXER_FRAME_SIZE];

        ReChannelGainWrite(pDstPointers, pSrcPointers, 1.0f, numDstChannels, numSrcChannels, numSrcSamples);

        for (unsigned int i = 0; i < numDstChannels; i++)
            pSrcPointers[i] = pDstPointers[i];
    }

    // Then resample to the recording rate (if necessary).
    if (srcSampleRate != pThis->mSamplingRate)
    {
        float resampleRatio = srcSampleRate / pThis->mSamplingRate;

        // The first time, mRequestedResampleRatio is an impossible value, which forces the calculation.
        if (pThis->mRequestedResampleRatio != resampleRatio)
            pThis->SetResampleIncrement(resampleRatio);

        const unsigned int numSrcPlusHistorySamples = numSrcSamples + pThis->mCurrentHistorySamples;

        // A buffer for the source data and the history (never empty).
        pThis->GetSystem()->GetStackAllocator()->Alloc(&stackResampleSrcMemoryHandle,
            static_cast<int>((numSrcSamples + MAX_RESAMPLE_HISTORY) * sizeof(float)));
        float *__restrict pResampleSrcBuffer = static_cast<float *>(stackResampleSrcMemoryHandle.pMem);

        // The resampled channels.
        pThis->GetSystem()->GetStackAllocator()->Alloc(&stackResampleDstMemoryHandle,
            static_cast<int>(pThis->mNumResampledSamples * sizeof(float) * pThis->mNumChannels));
        float *pResampleDstBuffer = static_cast<float *>(stackResampleDstMemoryHandle.pMem);

        float *pDstPointers[MAX_CHANNELS];
        for (unsigned int i = 0; i < numDstChannels; i++)
            pDstPointers[i] = &pResampleDstBuffer[i * pThis->mNumResampledSamples];

        float *__restrict pHistoryBuffer = pThis->GetHistoryBuffer();
        unsigned int outputSamples = pThis->GetOutputSamples(numSrcPlusHistorySamples);

        unsigned int accFrac = 0;
        unsigned int newHistorySize = 0;

        for (unsigned int i = 0; i < numDstChannels; i++)
        {
            float *pDst = pDstPointers[i];

            // The saved history first, then the source data.
            for (unsigned int j = 0; j < pThis->mCurrentHistorySamples; j++)
                pResampleSrcBuffer[j] = pHistoryBuffer[i * MAX_RESAMPLE_HISTORY + j];

            MemCpy(&pResampleSrcBuffer[pThis->mCurrentHistorySamples], pSrcPointers[i], numSrcSamples * sizeof(float));

            // Each pass starts at whole position 0.
            unsigned int accWhole = 0;
            accFrac = pThis->mAcc16_16 << 16;
            LinearInterpolate(outputSamples, pResampleSrcBuffer, pDst, &accWhole, &accFrac, pThis->mIncr16_16);

            // Save the samples not consumed for the next frame.
            newHistorySize = numSrcPlusHistorySamples - accWhole;
            for (unsigned int j = 0; j < newHistorySize; j++)
                pHistoryBuffer[i * MAX_RESAMPLE_HISTORY + j] = pResampleSrcBuffer[accWhole + j];
        }

        // Update the history and the fraction once, after all channels.
        pThis->mCurrentHistorySamples = static_cast<unsigned char>(newHistorySize);
        pThis->mAcc16_16 = accFrac >> 16;

        for (unsigned int i = 0; i < numDstChannels; i++)
            pSrcPointers[i] = pDstPointers[i];

        numSrcSamples = outputSamples;
    }

    // A buffer for the interleaved samples.
    unsigned int numBytesToFormat = pThis->mSizeOfSample * numDstChannels * numSrcSamples;
    pThis->GetSystem()->GetStackAllocator()->Alloc(&stackInterleaveMemoryHandle, static_cast<int>(numBytesToFormat));
    short *pTempInterleaveBuffer = static_cast<short *>(stackInterleaveMemoryHandle.pMem);

    if (pTempInterleaveBuffer)
    {
        // Then convert the data.
        if (pThis->mSamplingFormat == FORMAT_16BIT_INT_LE)
        {
            for (unsigned int i = 0; i < numDstChannels; i++)
            {
                float *pSrc = pSrcPointers[i];

                for (unsigned int j = 0; j < numSrcSamples; j++)
                {
                    // Hard clip the samples.
                    float tempFloat = pSrc[j];
                    if (tempFloat > 1.0f)
                        tempFloat = 1.0f;
                    else if (tempFloat < -1.0f)
                        tempFloat = -1.0f;

                    short temp = static_cast<short>(tempFloat * 32767.0f);
                    ENDIAN::PutL(pTempInterleaveBuffer[j * numDstChannels + i], temp);
                }
            }
        }

        // Finally copy to the capture buffer (at most its size).
        pThis->mNumBytesBuffered = numBytesToFormat;
        if (numBytesToFormat > pThis->mSizeOfBuffer)
            pThis->mNumBytesBuffered = pThis->mSizeOfBuffer;

        MemCpy(pThis->mpBuf, pTempInterleaveBuffer, pThis->mNumBytesBuffered);
        pThis->GetSystem()->GetStackAllocator()->Free(&stackInterleaveMemoryHandle);
    }

    if (stackResampleDstMemoryHandle.pMem)
        pThis->GetSystem()->GetStackAllocator()->Free(&stackResampleDstMemoryHandle);

    if (stackResampleSrcMemoryHandle.pMem)
        pThis->GetSystem()->GetStackAllocator()->Free(&stackResampleSrcMemoryHandle);

    if (stackRechannelMemoryHandle.pMem)
        pThis->GetSystem()->GetStackAllocator()->Free(&stackRechannelMemoryHandle);

    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Resample: the resampler plug-in's increment calculation, linear interpolation and processing.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name comes from the Skate 2 PDB (rwaudiocore 4.04.00, resampleprocess.cpp:31-83), the code follows
/// EAAudioCore's resampleprocess.cpp and cmn/linearinterpolate.cpp (here members of Resample). Positions are 16.16
/// fixed point.

#include "rw/audio/core/plugins/resample.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/stackallocator.h"
#include "rw/audio/core/system.h"
#include "../cmn/ibase.h"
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
// 0x83160978
void Resample::SetResampleIncrement(float resampleRatio)
{
    int pitchMult = FToI::Round(resampleRatio * 65536.0f);

    // Clip the pitchMult to the maximum allowable.
    if (pitchMult > (0x10000 * MAX_RESAMPLE_RATIO))
    {
        pitchMult = 0x10000 * MAX_RESAMPLE_RATIO;
        mActualResampleRatio = static_cast<float>(MAX_RESAMPLE_RATIO);
    }
    else
    {
        mActualResampleRatio = resampleRatio;
    }

    mRequestedResampleRatio = resampleRatio;
    mIncr16_16 = static_cast<unsigned int>(pitchMult);
}

/**
  \brief How many output samples the available input (history included) gives, keeping mTargetHistorySamples back.
  \param inputSamplesAvailable  Source samples available, history included.
  \return                       Output samples (MAX_OUTPUTSIZE when the increment is 0).
*/
// 0x831609F0
unsigned int Resample::GetOutputSamples(unsigned int inputSamplesAvailable)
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
// 0x83160A40
void Resample::LinearInterpolate(unsigned int frames, float *__restrict pSrc, float *__restrict pDst,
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
  \brief Works out how many source samples the requested output needs at the current pitch (recalculating the
  increment when the pitch or source rate changed) and scales the mixer's pitch by the actual ratio.
  \param pPlugIn                 The resampler.
  \param pMixer                  The mixer running the voice.
  \param discontinuity           Not used.
  \param outputSamplesRequested  The number of samples the mixer wants.
  \return                        The number of source samples to ask for.
*/
// 0x83160E78
int Resample::PreProcess(PlugIn *pPlugIn, Mixer *pMixer, bool, int outputSamplesRequested)
{
    Resample *pThis = static_cast<Resample *>(pPlugIn);

    float resampleRatio = pThis->mPreviousSampleRate / pMixer->GetOutputSampleRate()
        * pThis->mAttribute[ATTRIBUTE_SETPITCH].f32;

    // The first time, mRequestedResampleRatio is an impossible value, which forces the calculation.
    if (pThis->mRequestedResampleRatio != resampleRatio)
        pThis->SetResampleIncrement(resampleRatio);

    int inputSamples = static_cast<int>((pThis->mIncr16_16 * outputSamplesRequested + pThis->mAcc16_16) >> 16);
    inputSamples -= pThis->mCurrentHistorySamples;
    inputSamples += pThis->mTargetHistorySamples;
    if (inputSamples < 0)
        inputSamples = 0;

    // Remember this value since we must not output more than this.
    pThis->mOutputSamplesRequested = static_cast<unsigned short>(outputSamplesRequested);

    // Inform the mixer of the pitch that we will be outputting.
    pMixer->SetPitch(pThis->mActualResampleRatio * pMixer->GetPitch());
    return inputSamples;
}

/**
  \brief Resamples every channel: the saved history and the new source samples go into a stack buffer, are linearly
  interpolated into the destination, and the samples not consumed are saved as the next history. A source sample
  rate change (sent with zero samples) is only recorded and passed on as the mixer's rate.
  \param pPlugIn  The resampler.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x83174430
BufferStatus Resample::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    Resample *pThis = static_cast<Resample *>(pPlugIn);

    if (pMixer->GetSrcSampleRate() != pThis->mPreviousSampleRate)
    {
        // A new sample rate: record it and pass the mixer's on.
        pThis->mPreviousSampleRate = pMixer->GetSrcSampleRate();
        pMixer->SetSrcSampleRate(pMixer->GetOutputSampleRate());
        return BUFFERSTATUS_AVAILABLE;
    }

    const unsigned int numSrcSamples = static_cast<unsigned int>(pMixer->GetSrcNumSamples());
    const unsigned int numSrcPlusHistorySamples = numSrcSamples + pThis->mCurrentHistorySamples;

    // A buffer big enough for the source data and the history (never empty).
    StackMemoryHandle stackMemoryHandle;
    StackAllocator *pStackAllocator = pThis->GetSystem()->GetStackAllocator();
    pStackAllocator->Alloc(&stackMemoryHandle, static_cast<int>((numSrcSamples + MAX_RESAMPLE_HISTORY) * sizeof(float)));
    float *__restrict pLinearSrc = static_cast<float *>(stackMemoryHandle.pMem);

    SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
    SampleBuffer *pDstSampleBuffer = pMixer->GetDstSampleBuffer();

    // Fewer source samples than asked for give fewer output samples.
    unsigned int outputSamples = pThis->GetOutputSamples(numSrcPlusHistorySamples);
    if (outputSamples > pThis->mOutputSamplesRequested)
        outputSamples = pThis->mOutputSamplesRequested;

    float *__restrict pHistoryBuffer = pThis->GetHistoryBuffer();
    unsigned int accFrac = 0;
    unsigned int newHistorySize = 0;

    for (unsigned int i = 0; i < static_cast<unsigned int>(pThis->GetOutputChannels()); i++)
    {
        // The saved history first.
        for (unsigned int j = 0; j < pThis->mCurrentHistorySamples; j++)
            pLinearSrc[j] = pHistoryBuffer[i * MAX_RESAMPLE_HISTORY + j];

        float *pDst = pDstSampleBuffer->LockChannel(i);

        // Then the source data.
        MemCpy(&pLinearSrc[pThis->mCurrentHistorySamples], pSrcSampleBuffer->LockChannel(i),
            numSrcSamples * sizeof(float));

        // Each pass starts at whole position 0.
        unsigned int accWhole = 0;
        accFrac = pThis->mAcc16_16 << 16;
        pThis->LinearInterpolate(outputSamples, pLinearSrc, pDst, &accWhole, &accFrac, pThis->mIncr16_16);

        // Save the samples not consumed for the next frame.
        newHistorySize = numSrcPlusHistorySamples - accWhole;
        for (unsigned int j = 0; j < newHistorySize; j++)
            pHistoryBuffer[i * MAX_RESAMPLE_HISTORY + j] = pLinearSrc[accWhole + j];
    }

    // Update the history and the fraction once, after all channels.
    pThis->mCurrentHistorySamples = static_cast<unsigned char>(newHistorySize);
    pThis->mAcc16_16 = accFrac >> 16;

    pMixer->SetSrcNumSamples(static_cast<int>(outputSamples));
    pMixer->SwapBuffers();
    pMixer->SetSrcSampleRate(pMixer->GetOutputSampleRate());

    pStackAllocator->Free(&stackMemoryHandle);
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw

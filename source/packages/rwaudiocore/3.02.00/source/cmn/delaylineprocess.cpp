// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::DelayLine processing: runs the filter over each channel's input and delay taps, with the
/// cross-fade after a delay change, and writes the input back into the delay buffer.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB, and the names of the
/// locals are reconstructions.

#include "rw/audio/core/private/delayline.h"
#include "rw/audio/core/private/pbase.h"
#include "rw/audio/core/samplebuffer.h"
#include "ibase.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Sets the filter ApplyFilter runs.
  \param pFilter  The filter.
*/
// 0x83141E30
void DelayLine::SetFilter(IFilter *pFilter)
{
    mpFilter = pFilter;
}

/**
  \brief Sets a new delay; the next ApplyFilter cross-fades from the old delay to it.
  \param delaySamples  The delay in samples.
*/
// 0x83141E38
void DelayLine::SetDelay(int delaySamples)
{
    if (delaySamples != mCurrDelaySamples)
    {
        mLastDelaySamples = mCurrDelaySamples;
        mCurrDelaySamples = delaySamples;
        mIsCrossFade = true;
    }
}

/**
  \brief Sets the scratch buffer the delay taps are read into.
  \param pLocalBuffer     The buffer.
  \param localBufferSize  Its size in samples.
*/
// 0x83141E58
void DelayLine::SetLocalBuffer(float *pLocalBuffer, int localBufferSize)
{
    mpLocalBuffer = pLocalBuffer;
    mLocalBufferSize = localBufferSize;
}

/**
  \brief Returns how many samples of delay hold valid data.
  \return The valid samples, at most the maximum delay.
*/
// 0x83141E68
int DelayLine::GetValidDelaySamples()
{
    return mValidSamples < mMaxDelaySamples ? mValidSamples : mMaxDelaySamples;
}

/**
  \brief Runs the filter over every channel: reads the delay taps (MarshalDelayData), applies the filter, the
         first CROSSFADE_SIZE_SAMPLES samples after a delay change with the old delay's tap and fading
         coefficients, then writes the input into the delay buffer (UnmarshalDelayData). Afterwards the zero-delay
         point advances by numSamples.
  \param numSamples        Samples per channel.
  \param pSrcSampleBuffer  The input.
  \param pDstSampleBuffer  The output.
  \param mode              Whether the filter overwrites or adds to the output.
*/
// 0x8317E310
void DelayLine::ApplyFilter(int numSamples, SampleBuffer *pSrcSampleBuffer, SampleBuffer *pDstSampleBuffer,
                            IFilter::FilterOutputMode mode)
{
    // Fade-out coefficients of the old delay's tap: 127/128 down to 0.
    float crossFadeCoeffs[CROSSFADE_SIZE_SAMPLES];
    if (mIsCrossFade)
    {
        float coeff = 1.0f - 1.0f / CROSSFADE_SIZE_SAMPLES;
        for (int i = 0; i < CROSSFADE_SIZE_SAMPLES; i++)
        {
            crossFadeCoeffs[i] = coeff;
            coeff -= 1.0f / CROSSFADE_SIZE_SAMPLES;
        }
    }

    for (int channel = 0; channel < mChannels; channel++)
    {
        int crossFadeRemaining = 0;
        IFilter::LocationParams params;
        params.pInput = pSrcSampleBuffer->LockChannel(channel);
        params.pOutput = pDstSampleBuffer->LockChannel(channel);
        params.pDelayCross = 0;
        params.pCrossFadeCoeff = 0;
        if (mIsCrossFade)
        {
            crossFadeRemaining = CROSSFADE_SIZE_SAMPLES;
            params.pCrossFadeCoeff = crossFadeCoeffs;
        }

        int numProcessed = 0;
        while (numProcessed < numSamples)
        {
            int numMarshaled = MarshalDelayData(channel, numSamples, numProcessed, &params);
            int numPlain = numMarshaled;
            if (crossFadeRemaining != 0)
            {
                int numCrossFade = crossFadeRemaining < numMarshaled ? crossFadeRemaining : numMarshaled;
                params.pCrossFadeCoeff = &crossFadeCoeffs[CROSSFADE_SIZE_SAMPLES - crossFadeRemaining];
                mpFilter->Apply(numCrossFade, mode, channel, &params);
                numProcessed += numCrossFade;
                crossFadeRemaining -= numCrossFade;
                params.Advance(numCrossFade);
                numPlain = numMarshaled - numCrossFade;
            }

            if (numPlain != 0)
            {
                params.pDelayCross = 0;
                params.pCrossFadeCoeff = 0;
                mpFilter->Apply(numPlain, mode, channel, &params);
                numProcessed += numPlain;
                params.Advance(numPlain);
            }

            UnmarshalDelayData(channel, numProcessed, &params);
        }
    }

    mZeroIndex = (mZeroIndex + numSamples) % mSize;
    // The overflow area at the start of each row is not part of the ring.
    mZeroIndex = mZeroIndex > mOverflowSize ? mZeroIndex : mOverflowSize;
    mWrittenSamples = numSamples + mWrittenSamples < mSize ? numSamples + mWrittenSamples : mSize;
    mValidSamples = mValidSamples + numSamples < mSize ? mValidSamples + numSamples : mSize;
    mIsCrossFade = false;
}

/**
  \brief Copies samples from the delay buffer, wrapping around the end of the channel's row.
  \param delayLine  The channel's row.
  \param pDst       Destination.
  \param delay      Delay of the first sample to read.
  \param samples    Samples to read (at most delay: reading stops at the zero-delay point).
  \return           The samples read.
*/
// 0x8316C5A8
int DelayLine::ReadData(DelayLine::ChannelPointers &delayLine, float *pDst, int delay, int samples)
{
    if (samples == 0)
        return 0;

    if (samples >= delay)
        samples = delay;

    float *pSrc = GetPointerToDelay(delayLine, delay);
    int samplesToEnd = delayLine.pEnd - pSrc;
    int firstSamples = samples < samplesToEnd ? samples : samplesToEnd;
    MemCpy(pDst, pSrc, firstSamples * sizeof(float));
    MemCpy(pDst + firstSamples, delayLine.pBegin, (samples - firstSamples) * sizeof(float));
    return samples;
}

/**
  \brief Copies samples into the delay buffer, wrapping around the end of the channel's row; nothing is written
         when they do not fit in the row.
  \param delayLine  The channel's row.
  \param pSrc       Source.
  \param delay      Delay of the first sample to write.
  \param samples    Samples to write.
*/
// 0x8316C660
void DelayLine::WriteData(DelayLine::ChannelPointers &delayLine, float *pSrc, int delay, int samples)
{
    float *pDst = GetPointerToDelay(delayLine, delay);
    if (samples < delayLine.pEnd - delayLine.pBegin)
    {
        int samplesToEnd = delayLine.pEnd - pDst;
        int firstSamples = samples < samplesToEnd ? samples : samplesToEnd;
        MemCpy(pDst, pSrc, firstSamples * sizeof(float));
        MemCpy(delayLine.pBegin, pSrc + firstSamples, (samples - firstSamples) * sizeof(float));
    }
}

/**
  \brief Reads the taps' samples into the local buffer in block-aligned pieces, the longest delay first; where the
         second tap overlaps samples already read, only the rest is read.
  \param delayLine  The channel's row.
  \param pAllTaps   The taps (one, or two during a cross-fade); each one's pData is set to its first sample.
  \param tapCount   Number of taps.
  \return           The end of the data read into the local buffer.
*/
// 0x8316C708
float *DelayLine::LoadTaps(DelayLine::ChannelPointers &delayLine, DelayLine::Tap *pAllTaps, int tapCount)
{
    pAllTaps[0].lookup = 0;
    if (tapCount == 2)
    {
        if (pAllTaps[0].delay < pAllTaps[1].delay)
        {
            pAllTaps[0].lookup = 1;
            pAllTaps[1].lookup = 0;
        }
        else
        {
            pAllTaps[0].lookup = 0;
            pAllTaps[1].lookup = 1;
        }
    }

    float *pDst = mpLocalBuffer;
    // Delay of the next sample to read into pDst.
    int readDelay = AlignUp(pAllTaps[pAllTaps[0].lookup].delay, BLOCK_SIZE_SAMPLES);
    for (int i = 0; i < tapCount; i++)
    {
        Tap *pTap = &pAllTaps[pAllTaps[i].lookup];
        int alignedDelay = AlignUp(pTap->delay, BLOCK_SIZE_SAMPLES);
        int offset = alignedDelay - pTap->delay;
        int alignedLength = AlignUp(pTap->length + offset, BLOCK_SIZE_SAMPLES);
        // Delay just past the tap's last aligned sample.
        int endDelay = alignedDelay - alignedLength;
        int samplesRead;
        if (alignedDelay <= readDelay)
        {
            pTap->pData = &pDst[offset];
            samplesRead = ReadData(delayLine, pDst, alignedDelay, alignedLength);
            readDelay = alignedDelay - samplesRead;
        }
        else
        {
            // The tap starts before the data already read: point into it and read only what is missing.
            int samples = readDelay - endDelay;
            pTap->pData = &pDst[offset - alignedDelay + readDelay];
            if (samples < 0)
                samples = 0;
            samplesRead = ReadData(delayLine, pDst, readDelay, samples);
            readDelay += samplesRead;
        }
        pDst += samplesRead;
    }
    return pDst;
}

/**
  \brief Reads one channel's delay taps for the next samples and points the filter's parameters at them: the
         current delay's tap (pDelayFull), the old delay's during a cross-fade (pDelayCross) and the zero-delay
         data behind them (pDelayZero).
  \param channel       The channel.
  \param numSamples    Samples to process.
  \param numProcessed  Samples of this call already processed.
  \param pParams       The filter's parameters.
  \return              The samples the taps cover (numSamples).
*/
// 0x8316C848
int DelayLine::MarshalDelayData(int channel, int numSamples, int numProcessed, IFilter::LocationParams *pParams)
{
    float *pDelayCross = 0;
    int tapCount = 1;
    ChannelPointers delayLine;
    CalcChannelPointers(delayLine, channel, numProcessed);

    Tap taps[2];
    taps[0].delay = mCurrDelaySamples;
    taps[0].length = mMaxReadSize + numSamples - 1;
    taps[0].pData = 0;
    if (mIsCrossFade)
    {
        taps[1].delay = mLastDelaySamples;
        taps[1].length = mMaxReadSize + (numSamples < CROSSFADE_SIZE_SAMPLES ? numSamples : CROSSFADE_SIZE_SAMPLES) - 1;
        taps[1].pData = 0;
        tapCount = 2;
    }

    pParams->pDelayZero = LoadTaps(delayLine, taps, tapCount);
    pParams->pDelayFull = taps[0].pData;
    if (mIsCrossFade)
        pDelayCross = taps[1].pData;
    pParams->pDelayCross = pDelayCross;
    IncrementalClean(numSamples, numProcessed, pParams);
    return numSamples;
}

/**
  \brief Writes the processed input samples of one channel into the delay buffer, ending at the zero-delay point.
  \param channel       The channel.
  \param numProcessed  Samples processed.
  \param pParams       The filter's parameters (pDelayZero is just past the processed samples).
*/
// 0x8316C980
void DelayLine::UnmarshalDelayData(int channel, int numProcessed, IFilter::LocationParams *pParams)
{
    ChannelPointers delayLine;
    CalcChannelPointers(delayLine, channel, 0);
    WriteData(delayLine, pParams->pDelayZero - numProcessed, 0, numProcessed);
}

/**
  \brief Until the whole buffer has been written once, zeroes the part of the taps that reaches back past the
         samples written so far (the buffer holds no valid data there).
  \param numMarshaled  Samples the taps cover.
  \param numProcessed  Samples of this call already processed.
  \param pParams       The filter's parameters.
*/
// 0x83141E88
void DelayLine::IncrementalClean(int numMarshaled, int numProcessed, IFilter::LocationParams *pParams)
{
    if (mWrittenSamples < mSize)
    {
        int numToClear = mCurrDelaySamples - mWrittenSamples - numProcessed;
        int tapLength = numMarshaled + mMaxReadSize - 1;
        if (numToClear >= tapLength)
            numToClear = tapLength;
        if (numToClear <= 0)
            numToClear = 0;
        for (int i = 0; i < numToClear; i++)
            pParams->pDelayFull[i] = 0.0f;

        if (pParams->pDelayCross)
        {
            int numCrossToClear = mLastDelaySamples - numProcessed - mWrittenSamples;
            if (numCrossToClear >= mMaxReadSize + CROSSFADE_SIZE_SAMPLES - 1)
                numCrossToClear = mMaxReadSize + CROSSFADE_SIZE_SAMPLES - 1;
            int crossTapLength = mMaxReadSize + numMarshaled - 1;
            if (numCrossToClear >= crossTapLength)
                numCrossToClear = crossTapLength;
            if (numCrossToClear <= 0)
                numCrossToClear = 0;
            for (int i = 0; i < numCrossToClear; i++)
                pParams->pDelayCross[i] = 0.0f;
        }
    }
}

} // namespace core
} // namespace audio
} // namespace rw

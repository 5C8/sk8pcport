// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::TimeStretch: the time stretch plug-in's processing. The input is gathered into two windows; the
/// delay at which the newer window best matches the older one (FindCorrPeak) decides where the windows are spliced
/// with a crossfade, which repeats (stretch) or drops (contract) about a window's worth of samples while keeping the
/// pitch.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// following EAAudioCore's timestretchprocess.cpp (names, order; timestretchprocess.cpp:130-1727 in the Skate 2 PDB).
/// TransferData sits in this file's address run. GetPlugInDescToolSide, which the run places after Reset, is in
/// timestretchtoolside.cpp (tool-side code goes there, as for every plug-in). 3.02.00 differs from EAAudioCore:
/// PreProcess clamps the attribute itself and compares it with mStretchRatio, and the latency and decay are the
/// buffered input samples (not twice that). Correlate's XMVectorSet carries the XMVectorSet XMASSERTs in the binary
/// (the only XMAssert calls in the library): this unit was built with XMDEBUG (_DEBUG) in effect, see the queue note.

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <xtl.h>
#include "rw/audio/core/plugins/timestretch.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"
#include "../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Crossfades a window from the first input window into its delayed copy (and on into the second window).
  \param pSrc1  The older input window.
  \param pSrc2  The newer input window (follows pSrc1).
  \param pDst   Receives mWindowSizeSamples samples.
  \param delta  The splice offset: positive fades out pSrc1 against pSrc1 delayed by delta (stretch), negative fades
                in (contract).
*/
// 0x831627D0
void TimeStretch::CrossFade(float *pSrc1, float *pSrc2, float *pDst, int delta)
{
    float fade;
    float fadeRate;
    int delay;

    if (delta > 0)
    {
        fade = 1.0f;
        fadeRate = -1.0f / mWindowSizeSamples;
        delay = delta;
    }
    else
    {
        fade = 0.0f;
        fadeRate = 1.0f / mWindowSizeSamples;
        delay = -delta;
    }

    for (int i = delay; i < mWindowSizeSamples; ++i)
    {
        pDst[i - delay] = fade * pSrc1[i] + (1.0f - fade) * pSrc1[i - delay];
        fade += fadeRate;
    }

    for (int i = 0; i < delay; ++i)
    {
        pDst[(mWindowSizeSamples - delay) + i] = fade * pSrc2[i] + (1.0f - fade) * pSrc1[(mWindowSizeSamples - delay) + i];
        fade += fadeRate;
    }
}

/**
  \brief Decides whether this pair of windows is spliced: keeps the running sample error (how far the output is from
  the exact stretch ratio) smallest, either by not splicing or by splicing at the correlation peak.
  \param pTSChanData  The channel (its peakCorrDelay; its sampleError is updated).
  \return             0 to not splice, else the splice offset (the peak delay, negative when contracting).
*/
// 0x831629D8
int TimeStretch::DetermineAction(TimeStretch::TSChanData *pTSChanData)
{
    float error1;
    float error2;
    int delay = pTSChanData->peakCorrDelay;

    if (mStretchRatio < 1.0f)
    {
        // Contracting: two windows are consumed per pass.
        error1 = pTSChanData->sampleError + (2 * mWindowSizeSamples * (1.0f - mStretchRatio));
        error2 = pTSChanData->sampleError + (2 * mWindowSizeSamples * (1.0f - mStretchRatio)) - delay;

        if (fabs(error1) < fabs(error2))
        {
            pTSChanData->sampleError = error1;
            return 0;
        }
        pTSChanData->sampleError = error2;
        return -delay;
    }
    else
    {
        // Stretching: one window is consumed per pass.
        error1 = pTSChanData->sampleError + (mWindowSizeSamples * (1.0f - mStretchRatio));
        error2 = pTSChanData->sampleError + (mWindowSizeSamples * (1.0f - mStretchRatio)) + delay;

        if (fabs(error1) < fabs(error2))
        {
            pTSChanData->sampleError = error1;
            return 0;
        }
        pTSChanData->sampleError = error2;
        return delay;
    }
}

/**
  \brief Appends the output of this pass to a channel's output buffer (after moving what is left to its start):
  stretching copies the older window, or with a splice its first delta samples and the crossfade; contracting
  copies both windows, or the crossfade and the rest of the newer window.
  \param pInBuf1      The older input window.
  \param pInBuf2      The newer input window.
  \param pOutBuf      The channel's output buffer.
  \param pTSChanData  The channel.
  \param delta        DetermineAction's result.
*/
// 0x83162AA8
void TimeStretch::ApplyAction(float *pInBuf1, float *pInBuf2, float *pOutBuf, TimeStretch::TSChanData *pTSChanData, int delta)
{
    if (pTSChanData->outputSamplesBuffered > 0)
    {
        memmove(pOutBuf, &pOutBuf[pTSChanData->outputBufferStart], pTSChanData->outputSamplesBuffered * sizeof(float));
        pTSChanData->outputBufferStart = 0;
    }

    if (mStretchRatio >= 1.0f)
    {
        // Stretching.
        if (delta == 0)
        {
            MemCpy(&pOutBuf[pTSChanData->outputSamplesBuffered], pInBuf1, mWindowSizeSamples * sizeof(float));
            pTSChanData->outputSamplesBuffered += mWindowSizeSamples;
        }
        else
        {
            MemCpy(&pOutBuf[pTSChanData->outputSamplesBuffered], pInBuf1, delta * sizeof(float));
            CrossFade(pInBuf1, pInBuf2, &pOutBuf[pTSChanData->outputSamplesBuffered + delta], delta);
            pTSChanData->outputSamplesBuffered += mWindowSizeSamples + delta;
        }
    }
    else
    {
        // Contracting (the output buffer holds three windows since two are copied here).
        if (delta == 0)
        {
            MemCpy(&pOutBuf[pTSChanData->outputSamplesBuffered], pInBuf1, mWindowSizeSamples * sizeof(float));
            MemCpy(&pOutBuf[pTSChanData->outputSamplesBuffered + mWindowSizeSamples], pInBuf2, mWindowSizeSamples * sizeof(float));
            pTSChanData->outputSamplesBuffered += 2 * mWindowSizeSamples;
        }
        else
        {
            // delta is negative.
            CrossFade(pInBuf1, pInBuf2, &pOutBuf[pTSChanData->outputSamplesBuffered], delta);
            MemCpy(&pOutBuf[pTSChanData->outputSamplesBuffered + mWindowSizeSamples], pInBuf2 - delta,
                   (mWindowSizeSamples + delta) * sizeof(float));
            pTSChanData->outputSamplesBuffered += 2 * mWindowSizeSamples + delta;
        }
    }
}

/**
  \brief Copies buffered output of a channel to the mixer's buffer.
  \param pSrc          The channel's buffered output (at its outputBufferStart).
  \param pTSChanData   The channel.
  \param outputSamples Samples wanted.
  \param pOutputData   Where they go.
  \return              Samples copied (at most those buffered).
*/
// 0x83162C30
int TimeStretch::TransferData(float *pSrc, TimeStretch::TSChanData *pTSChanData, int outputSamples, float *pOutputData)
{
    int count;
    if (outputSamples <= pTSChanData->outputSamplesBuffered)
        count = outputSamples;
    else
        count = pTSChanData->outputSamplesBuffered;

    MemCpy(pOutputData, pSrc, count * sizeof(float));

    pTSChanData->outputSamplesBuffered -= count;
    if (pTSChanData->outputSamplesBuffered <= 0)
        pTSChanData->outputBufferStart = 0;
    else
        pTSChanData->outputBufferStart += count;

    return count;
}

/**
  \brief Appends a frame's input samples of one channel to its two input windows (and adds them to the combined
  windows in combined mode, the first channel copying, the others adding).
  \param pLoadedInBuf          The channel's two input windows.
  \param pLoadedCombinedInBuf  The combined windows, or NULL.
  \param firstCopySamples      Samples that go into the older window.
  \param secondCopySamples     Samples that go into the newer window.
  \param inputBufferSamples    Samples buffered so far.
  \param pSrc                  The input samples.
  \param firstChannel          True for channel 0.
*/
// 0x83162CA8
void TimeStretch::MoveInputDataToBuffers(float **pLoadedInBuf, float **pLoadedCombinedInBuf, int firstCopySamples, int secondCopySamples,
                                         int inputBufferSamples, float *pSrc, bool firstChannel)
{
    int newestInBuffer = mOldestInBuffer ^ 1;

    if (firstCopySamples > 0)
    {
        MemCpy(&pLoadedInBuf[mOldestInBuffer][inputBufferSamples], pSrc, firstCopySamples * sizeof(float));

        if (mMultiChannelMode == MULTICHANNELMODE_COMBINED_CHANNELS && pLoadedCombinedInBuf)
        {
            if (firstChannel)
            {
                MemCpy(&pLoadedCombinedInBuf[mOldestInBuffer][inputBufferSamples], pSrc, firstCopySamples * sizeof(float));
            }
            else
            {
                for (int j = 0; j < firstCopySamples; j++)
                    pLoadedCombinedInBuf[mOldestInBuffer][inputBufferSamples + j] += pSrc[j];
            }
        }

        inputBufferSamples += firstCopySamples;
    }

    if (secondCopySamples > 0)
    {
        pSrc += firstCopySamples;
        MemCpy(&pLoadedInBuf[newestInBuffer][inputBufferSamples - mWindowSizeSamples], pSrc, secondCopySamples * sizeof(float));

        if (mMultiChannelMode == MULTICHANNELMODE_COMBINED_CHANNELS && pLoadedCombinedInBuf)
        {
            if (firstChannel)
            {
                MemCpy(&pLoadedCombinedInBuf[newestInBuffer][inputBufferSamples - mWindowSizeSamples], pSrc,
                       secondCopySamples * sizeof(float));
            }
            else
            {
                for (int j = 0; j < secondCopySamples; j++)
                    pLoadedCombinedInBuf[newestInBuffer][inputBufferSamples - mWindowSizeSamples + j] += pSrc[j];
            }
        }
    }
}

/**
  \brief Restarts the stretch: empties the input windows and every channel's output buffer and error.
*/
// 0x83162FD0
void TimeStretch::Reset()
{
    TSChanData *pTSChanData = GetTSChanData();

    mInputBufferSamples = 0;
    mOldestInBuffer = 0;

    for (unsigned int i = 0; i < mNumChannels; i++)
    {
        pTSChanData[i].sampleError = 0.0f;
        pTSChanData[i].outputSamplesBuffered = 0;
        pTSChanData[i].outputBufferStart = 0;
    }
}

/**
  \brief Dot product of two sample runs. Blocks of 16 samples are multiplied in four VMX accumulators (aligned
  loads when both runs are 16-byte aligned, else unaligned loads), prefetching 384 bytes ahead; the rest is summed
  one sample at a time.
  \param pIn1        The first run.
  \param pIn2        The second run.
  \param numSamples  Samples in each.
  \return            The sum of the products.
*/
// 0x83175B28
float TimeStretch::Correlate(float *pIn1, float *pIn2, int numSamples)
{
    float corr = 0.0f;
    float *pIn1Current = pIn1;
    float *pIn2Current = pIn2;

    __dcbt(0, pIn1);
    __dcbt(128, pIn1);
    __dcbt(256, pIn1);
    __dcbt(384, pIn1);
    __dcbt(0, pIn2);
    __dcbt(128, pIn2);
    __dcbt(256, pIn2);
    __dcbt(384, pIn2);

    int numBlocks = numSamples / 16;
    int vectorSamples = numBlocks * 16;

    XMVECTOR sum0 = XMVectorSetInt(0, 0, 0, 0);
    XMVECTOR sum1 = XMVectorSetInt(0, 0, 0, 0);
    XMVECTOR sum2 = XMVectorSetInt(0, 0, 0, 0);
    XMVECTOR sum3 = XMVectorSetInt(0, 0, 0, 0);
    XMVECTOR result = XMVectorSetInt(0, 0, 0, 0);

    if (((reinterpret_cast<unsigned int>(pIn1) | reinterpret_cast<unsigned int>(pIn2)) & 15) == 0)
    {
        for (int block = 0; block < numBlocks; block++)
        {
            XMVECTOR *pVec1 = reinterpret_cast<XMVECTOR *>(pIn1Current);
            XMVECTOR *pVec2 = reinterpret_cast<XMVECTOR *>(pIn2Current);
            pIn1Current += 16;
            pIn2Current += 16;
            __dcbt(384, pIn1Current);
            __dcbt(384, pIn2Current);

            sum0 = __vmaddfp(pVec1[0], pVec2[0], sum0);
            sum1 = __vmaddfp(pVec1[1], pVec2[1], sum1);
            sum2 = __vmaddfp(pVec1[2], pVec2[2], sum2);
            sum3 = __vmaddfp(pVec1[3], pVec2[3], sum3);
        }
    }
    else
    {
        for (int block = 0; block < numBlocks; block++)
        {
            // Unaligned loads: the left and right parts of each vector, all loaded before they are combined.
            XMVECTOR in1aLeft = __lvlx(pIn1Current, 0);
            XMVECTOR in1aRight = __lvrx(pIn1Current, 16);
            XMVECTOR in1bLeft = __lvlx(pIn1Current, 16);
            XMVECTOR in1bRight = __lvrx(pIn1Current, 32);
            XMVECTOR in1cLeft = __lvlx(pIn1Current, 32);
            XMVECTOR in1cRight = __lvrx(pIn1Current, 48);
            XMVECTOR in1dLeft = __lvlx(pIn1Current, 48);
            XMVECTOR in1dRight = __lvrx(pIn1Current, 64);
            XMVECTOR in2aLeft = __lvlx(pIn2Current, 0);
            XMVECTOR in2aRight = __lvrx(pIn2Current, 16);
            XMVECTOR in2bLeft = __lvlx(pIn2Current, 16);
            XMVECTOR in2bRight = __lvrx(pIn2Current, 32);
            XMVECTOR in2cLeft = __lvlx(pIn2Current, 32);
            XMVECTOR in2cRight = __lvrx(pIn2Current, 48);
            XMVECTOR in2dLeft = __lvlx(pIn2Current, 48);
            XMVECTOR in2dRight = __lvrx(pIn2Current, 64);
            pIn1Current += 16;
            pIn2Current += 16;

            // The binary prefetches the first run twice (the second run is not prefetched here).
            __dcbt(384, pIn1Current);
            __dcbt(384, pIn1Current);

            XMVECTOR in1a = __vor(in1aLeft, in1aRight);
            XMVECTOR in1b = __vor(in1bLeft, in1bRight);
            XMVECTOR in1c = __vor(in1cLeft, in1cRight);
            XMVECTOR in1d = __vor(in1dLeft, in1dRight);
            XMVECTOR in2a = __vor(in2aLeft, in2aRight);
            XMVECTOR in2b = __vor(in2bLeft, in2bRight);
            XMVECTOR in2c = __vor(in2cLeft, in2cRight);
            XMVECTOR in2d = __vor(in2dLeft, in2dRight);

            sum0 = __vmaddfp(in1a, in2a, sum0);
            sum1 = __vmaddfp(in1b, in2b, sum1);
            sum2 = __vmaddfp(in1c, in2c, sum2);
            sum3 = __vmaddfp(in1d, in2d, sum3);
        }
    }

    // Horizontal sum of the four accumulators.
    XMVECTOR sum01 = __vaddfp(sum0, sum1);
    XMVECTOR sum23 = __vaddfp(sum2, sum3);
    XMVECTOR sum = __vaddfp(sum01, sum23);
    result = XMVector4Dot(sum, XMVectorSet(1.0f, 1.0f, 1.0f, 1.0f));
    corr = result.v[0];

    for (int i = vectorSamples; i < numSamples; i++)
        corr += pIn1[i] * pIn2[i];

    return corr;
}

/**
  \brief Finds the delay (half a window to a window) at which the newer window best continues the older one: a
  coarse search in steps of mCoarseCorrGranularity, then a fine search around the coarse peak, first to the right,
  then to the left, each stopping when the correlation drops.
  \param pInWindow0  The older input window.
  \param pInWindow1  The newer input window.
  \return            The delay of the correlation peak.
*/
// 0x8318CF30
int TimeStretch::FindCorrPeak(float *pInWindow0, float *pInWindow1)
{
    int peakCorrIndex = 0;
    float peakCorr = -1.0f;
    float peakAutoCorr = 0.0f;
    int peakCorrDelay = mWindowSizeSamples / 2;

    // The autocorrelation is invalid until the first one is computed.
    AutoCorrData autoCorrData;
    autoCorrData.dataValid = false;

    // Coarse loops, and how many fine steps at the right edge of the window.
    int numCoarseLoops = (mWindowSizeSamples / 2) / mCoarseCorrGranularity;
    int leftOverSamples = (mWindowSizeSamples / 2) % mCoarseCorrGranularity;
    if (leftOverSamples > 0)
        numCoarseLoops++;

    for (int i = 0; i < numCoarseLoops; i++)
    {
        int delay = (mWindowSizeSamples / 2) + (i * mCoarseCorrGranularity);
        float normdCorr = CalcNormdCorr(pInWindow0, pInWindow1, delay, &autoCorrData);
        if (normdCorr > peakCorr)
        {
            peakCorr = normdCorr;
            peakCorrDelay = delay;
            peakAutoCorr = autoCorrData.autoCorr;
            peakCorrIndex = i;
        }

        if (i == 0)
            autoCorrData.dataValid = true;
    }

    // Fine tune from the coarse peak: re-seed the running autocorrelation there.
    autoCorrData.autoCorr = peakAutoCorr;
    autoCorrData.delay = peakCorrDelay;
    autoCorrData.dataValid = true;

    // First look to the right.
    bool peakToRight = false;
    int numFineLoopsMax;
    if (peakCorrIndex == numCoarseLoops - 1)
        numFineLoopsMax = leftOverSamples - 1;      // rightmost coarse correlation
    else
        numFineLoopsMax = mCoarseCorrGranularity - 1;

    int startDelay = peakCorrDelay;
    for (int i = 0; i < numFineLoopsMax; i++)
    {
        int delay = startDelay + (i + 1);
        float normdCorr = CalcNormdCorr(pInWindow0, pInWindow1, delay, &autoCorrData);
        if (normdCorr > peakCorr)
        {
            peakCorr = normdCorr;
            peakCorrDelay = delay;
            peakAutoCorr = autoCorrData.autoCorr;
            if (i == 0)
                peakToRight = true;
        }
        else
        {
            break;      // the correlation is dropping
        }
    }

    // Then to the left, unless the peak is to the right.
    if (!peakToRight)
    {
        autoCorrData.autoCorr = peakAutoCorr;
        autoCorrData.delay = peakCorrDelay;

        if (peakCorrIndex == 0)
            numFineLoopsMax = 0;                    // leftmost coarse correlation
        else
            numFineLoopsMax = mCoarseCorrGranularity - 1;

        startDelay = peakCorrDelay;
        for (int i = 0; i < numFineLoopsMax; i++)
        {
            int delay = startDelay - (i + 1);
            float normdCorr = CalcNormdCorr(pInWindow0, pInWindow1, delay, &autoCorrData);
            if (normdCorr > peakCorr)
            {
                peakCorr = normdCorr;
                peakCorrDelay = delay;
            }
            else
            {
                break;  // the correlation is dropping
            }
        }
    }

    return peakCorrDelay;
}

/**
  \brief Normalized cross-correlation of the window pair at a delay: the correlation of the first window with
  itself delayed (its tail, then the start of the second window), divided by the energy of the delayed span.
  \param pInWindow0     The older input window.
  \param pInWindow1     The newer input window (follows pInWindow0).
  \param delay          The delay in samples.
  \param pAutoCorrData  The running autocorrelation (updated by CalcAutocorr).
  \return               The normalized correlation, 0 when the delayed span is silent.
*/
// 0x83183CB0
float TimeStretch::CalcNormdCorr(float *pInWindow0, float *pInWindow1, int delay, TimeStretch::AutoCorrData *pAutoCorrData)
{
    float corr = Correlate(pInWindow0, pInWindow0 + delay, mWindowSizeSamples - delay);       // first part
    corr += Correlate(pInWindow0 + (mWindowSizeSamples - delay), pInWindow1, delay);          // second part

    CalcAutocorr(pInWindow0, pInWindow1, delay, pAutoCorrData);

    float normdCorr;
    if (pAutoCorrData->autoCorr != 0.0f)
        normdCorr = corr / pAutoCorrData->autoCorr;
    else
        normdCorr = 0.0f;
    return normdCorr;
}

/**
  \brief Updates the energy of the delayed span for a new delay: computed in full the first time, else the running
  value is adjusted by the samples that leave and enter the span.
  \param pInWindow0     The older input window.
  \param pInWindow1     The newer input window.
  \param delay          The new delay.
  \param pAutoCorrData  The running autocorrelation (its delay and value are updated).
*/
// 0x83175F48
void TimeStretch::CalcAutocorr(float *pInWindow0, float *pInWindow1, int delay, TimeStretch::AutoCorrData *pAutoCorrData)
{
    float autoCorr;

    if (pAutoCorrData->dataValid == false)
    {
        autoCorr = Correlate(pInWindow0 + delay, pInWindow0 + delay, mWindowSizeSamples - delay);
        autoCorr += Correlate(pInWindow1, pInWindow1, delay);
    }
    else
    {
        autoCorr = pAutoCorrData->autoCorr;

        float *pCorrToRemoveStart;
        float *pCorrToAddStart;
        int corrSamples;
        int delayDelta = delay - pAutoCorrData->delay;
        if (delayDelta > 0)
        {
            pCorrToRemoveStart = pInWindow0 + pAutoCorrData->delay;
            pCorrToAddStart = pInWindow1 + pAutoCorrData->delay;
            corrSamples = delayDelta;
        }
        else
        {
            pCorrToRemoveStart = pInWindow1 + delay;
            pCorrToAddStart = pInWindow0 + delay;
            corrSamples = abs(delayDelta);
        }

        float corrToRemove = Correlate(pCorrToRemoveStart, pCorrToRemoveStart, corrSamples);
        autoCorr -= corrToRemove;
        float corrToAdd = Correlate(pCorrToAddStart, pCorrToAddStart, corrSamples);
        autoCorr += corrToAdd;
    }

    pAutoCorrData->delay = delay;
    pAutoCorrData->autoCorr = autoCorr;
}

/**
  \brief Follows the stretch ratio attribute and gives the input samples needed for the samples the mixer wants.
  A ratio change to 1 starts flushing; a change away from 1 restarts stretching. With several independent channels
  the ratio is limited to 0.75..1.5 (in the attribute itself).
  \param pPlugIn                 The time stretch.
  \param outputSamplesRequested  The number of samples the mixer wants.
  \return                        The input samples wanted: all of them while not stretching, else enough to fill both
                                 input windows (stretching) or to cover the request (flushing).
*/
// 0x83176038
int TimeStretch::PreProcess(PlugIn *pPlugIn, Mixer *, bool, int outputSamplesRequested)
{
    TimeStretch *pThis = static_cast<TimeStretch *>(pPlugIn);
    TSChanData *pTSChanData = pThis->GetTSChanData();

    if (pThis->mAttribute[ATTRIBUTE_STRETCHRATIO].f32 != pThis->mStretchRatio)
    {
        if (pThis->mAttribute[ATTRIBUTE_STRETCHRATIO].f32 == 1.0f)
        {
            pThis->mTSState = TSSTATE_FLUSHING_UNSYNCD;
        }
        else if (pThis->mStretchRatio == 1.0f)
        {
            pThis->Reset();
            pThis->mTSState = TSSTATE_STRETCHING;
        }

        if (pThis->mNumChannels > 1 && pThis->mMultiChannelMode == MULTICHANNELMODE_INDEPENDENT_CHANNELS)
        {
            if (pThis->mAttribute[ATTRIBUTE_STRETCHRATIO].f32 > 1.5f)
                pThis->mAttribute[ATTRIBUTE_STRETCHRATIO].f32 = 1.5f;
            else if (pThis->mAttribute[ATTRIBUTE_STRETCHRATIO].f32 < 0.75f)
                pThis->mAttribute[ATTRIBUTE_STRETCHRATIO].f32 = 0.75f;
        }

        pThis->mStretchRatio = pThis->mAttribute[ATTRIBUTE_STRETCHRATIO].f32;
    }

    if (pThis->mTSState == TSSTATE_NOTSTRETCHING)
        return outputSamplesRequested;

    int minOutputSamplesAvailable = 0;
    for (unsigned int i = 0; i < pThis->mNumChannels; i++)
    {
        if (i == 0)
            minOutputSamplesAvailable = pTSChanData[i].outputSamplesBuffered;
        else if (pTSChanData[i].outputSamplesBuffered < minOutputSamplesAvailable)
            minOutputSamplesAvailable = pTSChanData[i].outputSamplesBuffered;
    }
    pThis->mMinOutputSamplesAvailable = minOutputSamplesAvailable;

    int inputSamplesNeeded;
    if (pThis->mTSState == TSSTATE_STRETCHING)
    {
        inputSamplesNeeded = (INPUTBUFFERWINDOWS * pThis->mWindowSizeSamples) - pThis->mInputBufferSamples;
    }
    else
    {
        // Flushing (synchronized or not).
        int minSamplesAvailable = minOutputSamplesAvailable + pThis->mInputBufferSamples;
        if (minSamplesAvailable < outputSamplesRequested)
            inputSamplesNeeded = outputSamplesRequested - minSamplesAvailable;
        else
            inputSamplesNeeded = 0;
    }

    pThis->mOutputSamplesRequested = outputSamplesRequested;
    pThis->mInputSamplesRequested = inputSamplesNeeded;
    return inputSamplesNeeded;
}

/**
  \brief Reports the buffered input as the plug-in's latency and decay.
*/
// 0x83176198
inline void TimeStretch::UpdateLatencyAndDecay()
{
    float latency = static_cast<float>(mInputBufferSamples);
    SetLatency(latency);
    SetDecay(latency);
}

/**
  \brief Time-stretches the mixer's frame: buffers the input into the windows, and once both are full (or while
  flushing) splices them per DetermineAction into each channel's output buffer; then outputs as many samples of
  every channel as all channels have. Flushing outputs what is buffered and then returns to the unstretched state.
  \param pPlugIn  The time stretch.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x8318D260
BufferStatus TimeStretch::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    int firstCopySamples = 0;
    int secondCopySamples = 0;
    int initialInputBufferSamples = 0;
    int inputSamplesUsed = 0;
    int samplesToTransfer = 0;
    int samplesTransferred = 0;
    int currentMinOutSamplesAvailable = 0;
    int outputSamplesStillRequired = 0;
    int delta = 0;
    int maxCorrDelay = 0;
    bool inBufsFilled = false;
    float *pDestination;
    float *pSource;
    float *pLoadedInBuf[INPUTBUFFERWINDOWS];
    float *pLoadedCombinedInBuf[INPUTBUFFERWINDOWS];
    float *pLoadedOutBuf = 0;

    TimeStretch *pThis = static_cast<TimeStretch *>(pPlugIn);

    if (pThis->mTSState == TSSTATE_NOTSTRETCHING)
        return BUFFERSTATUS_AVAILABLE;

    int newestInBuffer = pThis->mOldestInBuffer ^ 1;
    int inputSamples = pMixer->GetSrcNumSamples();
    SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
    SampleBuffer *pDstSampleBuffer = pMixer->GetDstSampleBuffer();
    TSChanData *pTSChanData = pThis->GetTSChanData();
    initialInputBufferSamples = pThis->mInputBufferSamples;

    // Output is only made from the input when what is buffered does not cover the request.
    bool needToUseInputData;
    if (pThis->mMinOutputSamplesAvailable < pThis->mOutputSamplesRequested)
        needToUseInputData = true;
    else
        needToUseInputData = false;

    // Stretching needs both windows full.
    bool sufficientInputData;
    if (pThis->mTSState == TSSTATE_STRETCHING)
    {
        if (pThis->mInputBufferSamples + inputSamples >= 2 * pThis->mWindowSizeSamples)
            sufficientInputData = true;
        else
            sufficientInputData = false;
    }
    else
    {
        sufficientInputData = true;
    }

    bool accessInputData;
    if (needToUseInputData && sufficientInputData)
        accessInputData = true;
    else
        accessInputData = false;

    if (pThis->mMultiChannelMode == MULTICHANNELMODE_COMBINED_CHANNELS && (accessInputData || inputSamples > 0))
    {
        for (int i = 0; i < INPUTBUFFERWINDOWS; i++)
            pLoadedCombinedInBuf[i] = pThis->mpCombinedInBuffer[i];
    }

    if (inputSamples > 0)
    {
        // The first part fills the older window, the rest goes into the newer one.
        if (pThis->mInputBufferSamples < pThis->mWindowSizeSamples)
        {
            if (inputSamples < pThis->mWindowSizeSamples - pThis->mInputBufferSamples)
                firstCopySamples = inputSamples;
            else
                firstCopySamples = pThis->mWindowSizeSamples - pThis->mInputBufferSamples;
        }
        else
        {
            firstCopySamples = 0;
        }
        secondCopySamples = inputSamples - firstCopySamples;
        pThis->mInputBufferSamples += inputSamples;

        if (pThis->mMultiChannelMode == MULTICHANNELMODE_COMBINED_CHANNELS)
        {
            // Combined mode buffers every channel first, so the correlation runs over the sum of the channels.
            for (int i = 0; i < static_cast<int>(pThis->mNumChannels); i++)
            {
                for (int j = 0; j < INPUTBUFFERWINDOWS; j++)
                    pLoadedInBuf[j] = pTSChanData[i].pInBuffer[j];

                float *pSrc = pSrcSampleBuffer->LockChannel(static_cast<unsigned int>(i));
                pThis->MoveInputDataToBuffers(pLoadedInBuf, pLoadedCombinedInBuf, firstCopySamples, secondCopySamples,
                                              initialInputBufferSamples, pSrc, !i);
                pSrcSampleBuffer->UnlockChannel(static_cast<unsigned int>(i));
            }
            inBufsFilled = true;
        }
    }

    if (pThis->mMultiChannelMode == MULTICHANNELMODE_COMBINED_CHANNELS && accessInputData && pThis->mTSState == TSSTATE_STRETCHING)
    {
        // One splice for all channels.
        maxCorrDelay = pThis->FindCorrPeak(pLoadedCombinedInBuf[pThis->mOldestInBuffer], pLoadedCombinedInBuf[newestInBuffer]);
        pTSChanData[0].peakCorrDelay = maxCorrDelay;
        delta = pThis->DetermineAction(&pTSChanData[0]);
    }

    for (unsigned int i = 0; i < pThis->mNumChannels; i++)
    {
        pLoadedOutBuf = pTSChanData[i].pOutBuffer;

        if (accessInputData || inputSamples > 0)
        {
            for (int j = 0; j < INPUTBUFFERWINDOWS; j++)
                pLoadedInBuf[j] = pTSChanData[i].pInBuffer[j];

            if (!inBufsFilled && inputSamples > 0)
            {
                float *pSrc = pSrcSampleBuffer->LockChannel(i);
                pThis->MoveInputDataToBuffers(pLoadedInBuf, 0, firstCopySamples, secondCopySamples, initialInputBufferSamples,
                                              pSrc, !i);
                pSrcSampleBuffer->UnlockChannel(i);
            }
        }

        if (accessInputData)
        {
            if (pThis->mTSState == TSSTATE_STRETCHING)
            {
                if (pThis->mStretchRatio >= 1.0f)
                    inputSamplesUsed = pThis->mWindowSizeSamples;           // lengthening
                else
                    inputSamplesUsed = 2 * pThis->mWindowSizeSamples;       // contracting

                if (pThis->mMultiChannelMode == MULTICHANNELMODE_INDEPENDENT_CHANNELS)
                {
                    // A splice per channel.
                    int corrPeak = pThis->FindCorrPeak(pLoadedInBuf[pThis->mOldestInBuffer], pLoadedInBuf[newestInBuffer]);
                    pTSChanData[i].peakCorrDelay = corrPeak;
                    delta = pThis->DetermineAction(&pTSChanData[i]);
                }
            }

            if (pThis->mTSState == TSSTATE_STRETCHING)
            {
                // Output what all channels have, then splice this pass in after the rest.
                pDestination = pDstSampleBuffer->LockChannel(i);
                samplesTransferred = pThis->TransferData(&pLoadedOutBuf[pTSChanData[i].outputBufferStart], &pTSChanData[i],
                                                         pThis->mMinOutputSamplesAvailable, pDestination);
                pDstSampleBuffer->UnlockChannel(i);

                if (pTSChanData[i].outputSamplesBuffered > 0)
                {
                    memmove(pLoadedOutBuf, &pLoadedOutBuf[pTSChanData[i].outputBufferStart],
                            pTSChanData[i].outputSamplesBuffered * sizeof(float));
                    pTSChanData[i].outputBufferStart = 0;
                }

                pThis->ApplyAction(pLoadedInBuf[pThis->mOldestInBuffer], pLoadedInBuf[newestInBuffer], pLoadedOutBuf,
                                   &pTSChanData[i], delta);
            }
            else if (pThis->mTSState == TSSTATE_FLUSHING_UNSYNCD)
            {
                // First flush pass: append the buffered input, fading from the shortest channel's end into it.
                if (pTSChanData[i].outputSamplesBuffered > 0)
                {
                    memmove(pLoadedOutBuf, &pLoadedOutBuf[pTSChanData[i].outputBufferStart],
                            pTSChanData[i].outputSamplesBuffered * sizeof(float));
                    pTSChanData[i].outputBufferStart = 0;
                }

                if (i == 0)
                {
                    inputSamplesUsed = pThis->mInputBufferSamples;
                    if (pThis->mInputBufferSamples > pThis->mWindowSizeSamples)
                    {
                        firstCopySamples = pThis->mWindowSizeSamples;
                        secondCopySamples = pThis->mInputBufferSamples - pThis->mWindowSizeSamples;
                    }
                    else
                    {
                        firstCopySamples = pThis->mInputBufferSamples;
                        secondCopySamples = 0;
                    }
                }

                if (pTSChanData[i].outputSamplesBuffered == pThis->mMinOutputSamplesAvailable)
                {
                    pDestination = &pLoadedOutBuf[pTSChanData[i].outputSamplesBuffered];
                    pSource = pLoadedInBuf[pThis->mOldestInBuffer];
                    MemCpy(pDestination, pSource, firstCopySamples * sizeof(float));
                    pTSChanData[i].outputSamplesBuffered += firstCopySamples;
                }
                else
                {
                    int crossFadeStart = pThis->mMinOutputSamplesAvailable;
                    int crossFadeEnd = pTSChanData[i].outputSamplesBuffered;
                    int crossFadeLength;
                    if ((crossFadeEnd - crossFadeStart) < FADEOUT_SAMPLES_MAX)
                        crossFadeLength = crossFadeEnd - crossFadeStart;
                    else
                        crossFadeLength = FADEOUT_SAMPLES_MAX;

                    if (firstCopySamples < crossFadeLength)
                        crossFadeLength = firstCopySamples;

                    pDestination = &pLoadedOutBuf[pThis->mMinOutputSamplesAvailable];
                    pSource = pLoadedInBuf[pThis->mOldestInBuffer];
                    float fade = 1.0f;
                    float fadeRate = -1.0f / crossFadeLength;
                    for (int j = 0; j < crossFadeLength; j++)
                    {
                        pDestination[j] = fade * pDestination[j] + (1.0f - fade) * pSource[j];
                        fade += fadeRate;
                    }

                    pTSChanData[i].outputSamplesBuffered = pThis->mMinOutputSamplesAvailable + crossFadeLength;

                    int firstPartRemaining = firstCopySamples - crossFadeLength;
                    if (firstPartRemaining > 0)
                    {
                        pDestination = &pLoadedOutBuf[pTSChanData[i].outputSamplesBuffered];
                        pSource = &pLoadedInBuf[pThis->mOldestInBuffer][crossFadeLength];
                        MemCpy(pDestination, pSource, firstPartRemaining * sizeof(float));
                        pTSChanData[i].outputSamplesBuffered += firstPartRemaining;
                    }
                }

                if (secondCopySamples > 0)
                {
                    pDestination = &pLoadedOutBuf[pTSChanData[i].outputSamplesBuffered];
                    pSource = pLoadedInBuf[newestInBuffer];
                    MemCpy(pDestination, pSource, secondCopySamples * sizeof(float));
                    pTSChanData[i].outputSamplesBuffered += secondCopySamples;
                }

                if (i >= pThis->mNumChannels - 1)
                    pThis->mTSState = TSSTATE_FLUSHING_SYNCD;
            }
            else
            {
                // TSSTATE_FLUSHING_SYNCD: output what all channels have, append the buffered input.
                pDestination = pDstSampleBuffer->LockChannel(i);
                samplesTransferred = pThis->TransferData(&pLoadedOutBuf[pTSChanData[i].outputBufferStart], &pTSChanData[i],
                                                         pThis->mMinOutputSamplesAvailable, pDestination);
                pDstSampleBuffer->UnlockChannel(i);

                if (pTSChanData[i].outputSamplesBuffered > 0)
                {
                    memmove(pLoadedOutBuf, &pLoadedOutBuf[pTSChanData[i].outputBufferStart],
                            pTSChanData[i].outputSamplesBuffered * sizeof(float));
                    pTSChanData[i].outputBufferStart = 0;
                }

                if (i == 0)
                {
                    inputSamplesUsed = pThis->mInputBufferSamples;
                    if (pThis->mInputBufferSamples > pThis->mWindowSizeSamples)
                    {
                        firstCopySamples = pThis->mWindowSizeSamples;
                        secondCopySamples = pThis->mInputBufferSamples - pThis->mWindowSizeSamples;
                    }
                    else
                    {
                        firstCopySamples = pThis->mInputBufferSamples;
                        secondCopySamples = 0;
                    }
                }

                pDestination = &pLoadedOutBuf[pTSChanData[i].outputSamplesBuffered];
                pSource = pLoadedInBuf[pThis->mOldestInBuffer];
                MemCpy(pDestination, pSource, firstCopySamples * sizeof(float));
                pTSChanData[i].outputSamplesBuffered += firstCopySamples;

                if (secondCopySamples > 0)
                {
                    pDestination = &pLoadedOutBuf[pTSChanData[i].outputSamplesBuffered];
                    pSource = pLoadedInBuf[newestInBuffer];
                    MemCpy(pDestination, pSource, secondCopySamples * sizeof(float));
                    pTSChanData[i].outputSamplesBuffered += secondCopySamples;
                }
            }
        }

        // Track the least output any channel has; that much more is output from every channel.
        if (i == 0)
        {
            currentMinOutSamplesAvailable = pTSChanData[i].outputSamplesBuffered;
            outputSamplesStillRequired = pThis->mOutputSamplesRequested - samplesTransferred;
        }
        else if (pTSChanData[i].outputSamplesBuffered < currentMinOutSamplesAvailable)
        {
            currentMinOutSamplesAvailable = pTSChanData[i].outputSamplesBuffered;
        }

        if (outputSamplesStillRequired <= currentMinOutSamplesAvailable)
            samplesToTransfer = outputSamplesStillRequired;
        else
            samplesToTransfer = currentMinOutSamplesAvailable;

        pDestination = pDstSampleBuffer->LockChannel(i) + samplesTransferred;
        MemCpy(pDestination, &pLoadedOutBuf[pTSChanData[i].outputBufferStart], samplesToTransfer * sizeof(float));
        pDstSampleBuffer->UnlockChannel(i);
    }

    int outputSamplesProduced = samplesTransferred + samplesToTransfer;

    for (unsigned int i = 0; i < pThis->mNumChannels; i++)
    {
        pTSChanData[i].outputSamplesBuffered -= samplesToTransfer;
        if (pTSChanData[i].outputSamplesBuffered <= 0)
            pTSChanData[i].outputBufferStart = 0;
        else
            pTSChanData[i].outputBufferStart += samplesToTransfer;
    }

    pThis->mInputBufferSamples -= inputSamplesUsed;
    if (inputSamplesUsed == pThis->mWindowSizeSamples)
        pThis->mOldestInBuffer ^= 1;

    if (pThis->mTSState == TSSTATE_FLUSHING_SYNCD)
    {
        if (pThis->mInputBufferSamples <= 0 && pTSChanData[0].outputSamplesBuffered <= 0)
            pThis->mTSState = TSSTATE_NOTSTRETCHING;
    }

    pMixer->SwapBuffers();
    pMixer->SetSrcNumSamples(outputSamplesProduced);

    pThis->UpdateLatencyAndDecay();
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw

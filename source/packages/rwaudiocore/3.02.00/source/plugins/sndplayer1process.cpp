// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SndPlayer1: the sample player plug-in's processing: waiting for a request's start time, decoding
/// the current request's chunks into the mixer, and declicking a request that was stopped.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name and the functions' order come from the Skate 2 PDB (rwaudiocore 4.04.00, sndplayer1process.cpp:100-
/// 194); the code follows EAAudioCore's sndplayer1process.cpp where the binary matches it (3.02 has no mix-ahead
/// info, no skip bookkeeping in the request, and gathers the declick values after the mixer's channel count is set).

#include "rw/audio/core/plugins/sndplayer1.h"
#include "rw/audio/core/decoder.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/stackallocator.h"
#include "rw/audio/core/system.h"
#include "../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Works out whether a request starts in this mixer frame.
  \param pMixer          The mixer running the voice.
  \param startTime       The request's start time (system time, seconds).
  \param pSilentSamples  Receives the number of silent (output) samples before the start in this frame.
  \return                False when the request does not start in this frame.
*/
// 0x831621C8
bool SndPlayer1::WaitForStartTime(Mixer *pMixer, double startTime, unsigned int *pSilentSamples)
{
    // Time in seconds from the beginning of this frame until the start.
    double timeToStart = startTime - pMixer->GetTime();

    if (timeToStart > 0.0)
    {
        float samplesUntilStart = static_cast<float>(timeToStart * pMixer->GetOutputSampleRate());

        // Not starting in this frame.
        if (samplesUntilStart >= MIXER_FRAME_SIZE)
            return false;

        *pSilentSamples = static_cast<unsigned int>(pMixer->GetPitch() * samplesUntilStart);
    }
    else
    {
        *pSilentSamples = 0;
    }

    return true;
}

/**
  \brief Continues the declick of a stopped request: ramps the last output value of each channel to zero over
  mNumDeclickSamples samples (spread over several frames when fewer samples are requested), keeping the current
  channel count and sample rate until the declick is done.
  \param pMixer  The mixer running the voice.
  \return        BUFFERSTATUS_AVAILABLE.
*/
// 0x83162248
BufferStatus SndPlayer1::Declick(Mixer *pMixer)
{
    float *__restrict pDeclickBuffer = GetDeclickBuffer();
    SampleBuffer *pDstSampleBuffer = pMixer->GetDstSampleBuffer();

    const unsigned int maxDeclickSamples = mNumDeclickSamples < mSamplesRequested ? mNumDeclickSamples : mSamplesRequested;

    for (unsigned int i = 0; i < static_cast<unsigned int>(GetOutputChannels()); i++)
    {
        const float declickDecrement = pDeclickBuffer[i] / static_cast<float>(mNumDeclickSamples);

        float *__restrict pDst = pDstSampleBuffer->LockChannel(i);

        for (unsigned int j = 0; j < maxDeclickSamples; j++)
        {
            pDeclickBuffer[i] -= declickDecrement;
            pDst[j] = pDeclickBuffer[i];
        }
    }

    mNumDeclickSamples = static_cast<unsigned char>(mNumDeclickSamples - static_cast<unsigned char>(maxDeclickSamples));

    pMixer->SwapBuffers();
    pMixer->SetSrcNumChannels(GetOutputChannels());
    pMixer->SetSrcSampleRate(mPreviousSampleRate);
    pMixer->SetSrcNumSamples(static_cast<int>(maxDeclickSamples));

    // Once the declick is over, new declick values may be gathered.
    if (mNumDeclickSamples == 0)
        mDcOffsetsGathered = 0;

    return BUFFERSTATUS_AVAILABLE;
}

/**
  \brief Notes how many samples the mixer wants from this source plug-in.
  \param pPlugIn                 The sample player.
  \param outputSamplesRequested  Samples to produce in Process.
  \return                        0: a source plug-in needs no input.
*/
// 0x831623E0
int SndPlayer1::PreProcess(PlugIn *pPlugIn, Mixer *, bool, int outputSamplesRequested)
{
    SndPlayer1 *pThis = static_cast<SndPlayer1 *>(pPlugIn);
    pThis->mSamplesRequested = static_cast<unsigned short>(outputSamplesRequested);
    return 0;
}

/**
  \brief Produces the next samples of the current request: declicks a stopped request first, skips empty requests,
  announces a change of sample rate or channel count with an empty frame, outputs silence until the start time,
  then decodes the current feed slot's chunk (after skipping the request's leading samples) into the mixer, updates
  the playback status, moves on to the next request at the end of a one-shot sample and frees the decoded feed
  slots. The last value of each channel is kept for the declick.
  \param pPlugIn  The sample player.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_UNAVAILABLE when nothing could be produced, else BUFFERSTATUS_AVAILABLE.
*/
// 0x831752C8
BufferStatus SndPlayer1::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    SndPlayer1 *pThis = static_cast<SndPlayer1 *>(pPlugIn);

    // Start or continue the declick between stopping and starting a request.
    if (pThis->mNumDeclickSamples && pThis->mDcOffsetsGathered)
        return pThis->Declick(pMixer);

    // Stack memory for the loaded decoder (on PS3 the decoder instance is loaded there).
    StackMemoryHandle stackLoadedDecoderMemoryHandle;
    stackLoadedDecoderMemoryHandle.AvertWarning();

    int skippedSamples = 0;
    int writtenSamples = 0;

    pThis->mpLoadedDecoder = NULL;

    RequestInternal *pRequest = pThis->GetRequestInternal(pThis->mCurrentRequest);

    if (!pThis->IsRequestActive(pRequest->state))
        goto abort;

    // Skip requests without samples (an error case).
    while (pRequest->numSamples == 0)
    {
        pRequest->state = REQUESTSTATE_COMPLETE;
        pThis->AdvanceCurrentRequest();

        pRequest = pThis->GetRequestInternal(pThis->mCurrentRequest);

        if (!pThis->IsRequestActive(pRequest->state))
            goto abort;
    }

    if ((pRequest->sampleRate != pThis->mPreviousSampleRate) || (pRequest->numChannels != pThis->GetOutputChannels()))
    {
        // Send zero samples through to make the following plug-ins take the new format.
        pMixer->SetSrcNumSamples(0);
        pMixer->SetSrcNumChannels(pRequest->numChannels);
        pMixer->SetSrcSampleRate(pRequest->sampleRate);

        pThis->mPreviousSampleRate = pRequest->sampleRate;
        pThis->SetOutputChannels(pRequest->numChannels);

        return BUFFERSTATUS_AVAILABLE;
    }

    // Skip free feed slots (left by removed requests).
    while ((pThis->mFeedDesc[pThis->mNextFeedSlotToFree].feedState == FEEDSTATE_FREE)
        && (pThis->mNextFeedSlotToFree != pThis->mNextFeedSlotToFill))
    {
        pThis->mNextFeedSlotToFree = IncrementCircularIndex(pThis->mNextFeedSlotToFree, MAX_DECODERFEEDS);
    }

    if (pThis->mFeedDesc[pThis->mNextFeedSlotToFree].feedState == FEEDSTATE_FED)
    {
        if (pRequest->startTime != 0)
        {
            unsigned int silentSamples;

            if (!pThis->WaitForStartTime(pMixer, pRequest->startTime, &silentSamples))
            {
                // Playback has yet to start.
                pThis->mCurrentRequestSamplesPlayed = 0;
                goto abort;
            }

            if (silentSamples)
            {
                // Output silence up to the start.
                silentSamples = silentSamples < pThis->mSamplesRequested ? silentSamples : pThis->mSamplesRequested;

                unsigned int silentBytes = silentSamples * sizeof(float);
                SampleBuffer *pDstSampleBuffer = pMixer->GetDstSampleBuffer();

                for (unsigned int chan = 0; chan < pRequest->numChannels; ++chan)
                    MemSet(pDstSampleBuffer->LockChannel(chan), 0, silentBytes);

                pMixer->SwapBuffers();
                pMixer->SetSrcNumSamples(static_cast<int>(silentSamples));
                pMixer->SetSrcNumChannels(pRequest->numChannels);
                pMixer->SetSrcSampleRate(pRequest->sampleRate);

                // Playback has yet to start.
                pThis->mCurrentRequestSamplesPlayed = 0;

                return BUFFERSTATUS_AVAILABLE;
            }

            // No need to test the start time again.
            pRequest->startTime = 0;
        }

        // Load the current decoder.
        pThis->GetSystem()->GetStackAllocator()->Alloc(&stackLoadedDecoderMemoryHandle, pRequest->decoderInstanceSize);
        pThis->mpLoadedDecoder = pRequest->pDecoder;

        int decodeSamplesLeftThisChunk = pThis->mpLoadedDecoder->GetSamplesRemaining(
            pThis->mFeedDesc[pThis->mNextFeedSlotToFree].decoderRequestHandle);

        // Skip as many of the request's leading samples as the chunk has, then decode what the mixer wants of the
        // rest of the chunk.
        int samplesToSkip = decodeSamplesLeftThisChunk < pRequest->playerSkipRemaining ?
            decodeSamplesLeftThisChunk : pRequest->playerSkipRemaining;
        int samplesToDecode = pThis->mSamplesRequested < decodeSamplesLeftThisChunk - samplesToSkip ?
            pThis->mSamplesRequested : decodeSamplesLeftThisChunk - samplesToSkip;

        SampleBuffer *pDstSampleBuffer = pMixer->GetDstSampleBuffer();

        // The binary takes the request again here.
        pRequest = pThis->GetRequestInternal(pThis->mCurrentRequest);

        // The sample buffer holds one mixer frame: skip in pieces of at most that.
        while (samplesToSkip != 0)
        {
            int limitedSamplesToSkip = samplesToSkip < MIXER_FRAME_SIZE ? samplesToSkip : MIXER_FRAME_SIZE;
            samplesToSkip -= limitedSamplesToSkip;
            skippedSamples += pThis->mpLoadedDecoder->Decode(pDstSampleBuffer, limitedSamplesToSkip);
        }

        // Decode the new data and make it the mixer's source.
        writtenSamples = pThis->mpLoadedDecoder->Decode(pDstSampleBuffer, samplesToDecode);

        pMixer->SwapBuffers();
        pMixer->SetSrcNumSamples(writtenSamples);
        pMixer->SetSrcNumChannels(pRequest->numChannels);
        pMixer->SetSrcSampleRate(pRequest->sampleRate);

        // Playback status. The first decode of a request also counts the samples the stream and decoder skipped.
        pThis->mCurrentRequestHandle = pRequest->requestHandle;
        if (pThis->mCurrentRequestSamplesPlayed == 0)
            pThis->mCurrentRequestSamplesPlayed = pRequest->streamSkip + pRequest->decoderSkip;
        pThis->mCurrentRequestSamplesPlayed += writtenSamples + skippedSamples;
        pThis->mCurrentRequestSampleRate = pRequest->sampleRate;
        pThis->mCurrentRequestNumSamples = pRequest->numSamples;

        pThis->mFeedDesc[pThis->mNextFeedSlotToFree].chunkSamplesPlayed += writtenSamples + skippedSamples;

        decodeSamplesLeftThisChunk -= writtenSamples + skippedSamples;

        if (pThis->mCurrentRequestSamplesPlayed == pRequest->numSamples)
        {
            if (pRequest->loopStart >= 0)
            {
                // A looping sample: the position goes back to the loop start.
                pThis->mCurrentRequestSamplesPlayed = pRequest->loopStart;
            }
            else
            {
                // The end of a one-shot sample: the timer client frees the request.
                pRequest->state = REQUESTSTATE_COMPLETE;

                if (pThis->mpLoadedDecoder)
                {
                    pThis->mpLoadedDecoder = NULL;
                    pThis->GetSystem()->GetStackAllocator()->Free(&stackLoadedDecoderMemoryHandle);
                }

                pThis->AdvanceCurrentRequest();

                pRequest = pThis->GetRequestInternal(pThis->mCurrentRequest);

                // The next request's decoder exists only once the streamer has handed out data.
                if (pThis->IsRequestActive(pRequest->state) && pRequest->pDecoder)
                {
                    pThis->GetSystem()->GetStackAllocator()->Alloc(&stackLoadedDecoderMemoryHandle,
                        pRequest->decoderInstanceSize);
                    pThis->mpLoadedDecoder = pRequest->pDecoder;
                }
            }
        }

        // Free the feed slots whose chunks are fully decoded.
        while ((decodeSamplesLeftThisChunk == 0)
            && (pThis->mFeedDesc[pThis->mNextFeedSlotToFree].feedState == FEEDSTATE_FED))
        {
            pThis->mFeedDesc[pThis->mNextFeedSlotToFree].feedState = FEEDSTATE_DECODECOMPLETED;

            pThis->mNextFeedSlotToFree = IncrementCircularIndex(pThis->mNextFeedSlotToFree, MAX_DECODERFEEDS);

            if ((pThis->mpLoadedDecoder)
                && (pThis->mFeedDesc[pThis->mNextFeedSlotToFree].feedState == FEEDSTATE_FED))
            {
                decodeSamplesLeftThisChunk = pThis->mpLoadedDecoder->GetSamplesRemaining(
                    pThis->mFeedDesc[pThis->mNextFeedSlotToFree].decoderRequestHandle);
            }
        }
    }

abort:
    // Unload the decoder.
    if (pThis->mpLoadedDecoder)
    {
        pThis->mpLoadedDecoder = NULL;

        if (stackLoadedDecoderMemoryHandle.pMem)
            pThis->GetSystem()->GetStackAllocator()->Free(&stackLoadedDecoderMemoryHandle);
    }

    // Always set the format this plug-in outputs, even without samples, so that the following plug-ins keep it.
    pMixer->SetSrcNumChannels(pThis->GetOutputChannels());
    pMixer->SetSrcSampleRate(pThis->mPreviousSampleRate);

    if (writtenSamples == 0)
    {
        // Nothing produced (and no samples skipped): the following plug-ins have nothing to do either.
        if (skippedSamples == 0 && pThis->mSamplesRequested)
            return BUFFERSTATUS_UNAVAILABLE;

        pMixer->SetSrcNumSamples(0);
        return BUFFERSTATUS_AVAILABLE;
    }

    // Keep the last value of each channel for a declick (clamped to the channels the declick buffer has).
    unsigned char chans = pMixer->GetSrcNumChannels() < pThis->mMaxChannels ?
        static_cast<unsigned char>(pMixer->GetSrcNumChannels()) : pThis->mMaxChannels;

    SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
    float *pDeclickBuffer = pThis->GetDeclickBuffer();

    for (unsigned int i = 0; i < chans; i++)
        pDeclickBuffer[i] = pSrcSampleBuffer->LockChannel(i)[writtenSamples - 1];

    pThis->mDcOffsetsGathered = 1;
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw

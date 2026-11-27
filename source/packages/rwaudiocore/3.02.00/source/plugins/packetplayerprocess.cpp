// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::PacketPlayer: the packet player plug-in's processing (decoding the fed packets into the mixer,
/// declicking a stop).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// following EAAudioCore's packetplayerprocess.cpp (names, order; packetplayerprocess.cpp:66-124 in the Skate 2 PDB).
/// GetPlugInDescToolSide, which the address run places after PreProcess, is in packetplayertoolside.cpp (tool-side
/// code goes there, as for every plug-in).

#include "rw/audio/core/plugins/packetplayer.h"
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
  \brief Continues the declick of a stopped request: ramps each channel from its last sample (kept in the declick
  buffer) towards 0 over mNumDeclickSamples samples, as many as the mixer wants this frame, in the format of the
  stopped request. Declicks of a few samples per frame carry on over several frames.
  \param pMixer  The mixer running the voice.
  \return        BUFFERSTATUS_AVAILABLE.
*/
// 0x8315DC78
BufferStatus PacketPlayer::Declick(Mixer *pMixer)
{
    float *__restrict pDeclickBuffer = GetDeclickBuffer();
    SampleBuffer *pDstSampleBuffer = pMixer->GetDstSampleBuffer();

    const unsigned int maxDeclickSamples = mNumDeclickSamples < mSamplesRequested ? mNumDeclickSamples : mSamplesRequested;

    for (unsigned int channel = 0; channel < static_cast<unsigned int>(GetOutputChannels()); channel++)
    {
        const float declickDecrement = pDeclickBuffer[channel] / static_cast<float>(mNumDeclickSamples);
        float *__restrict pDst = pDstSampleBuffer->LockChannel(channel);

        for (unsigned int sample = 0; sample < maxDeclickSamples; sample++)
        {
            pDeclickBuffer[channel] -= declickDecrement;
            pDst[sample] = pDeclickBuffer[channel];
        }

        pDstSampleBuffer->UnlockChannel(channel);
    }

    mNumDeclickSamples = static_cast<unsigned char>(mNumDeclickSamples - static_cast<unsigned char>(maxDeclickSamples));

    pMixer->SwapBuffers();
    pMixer->SetSrcNumChannels(GetOutputChannels());
    pMixer->SetSrcSampleRate(mPreviousSampleRate);
    pMixer->SetSrcNumSamples(static_cast<int>(maxDeclickSamples));

    // Once the declick is over, the next stop may gather new DC offsets.
    if (mNumDeclickSamples == 0)
        mDcOffsetsGathered = 0;

    return BUFFERSTATUS_AVAILABLE;
}

/**
  \brief Notes how many samples the mixer wants (Process decodes up to that many).
  \param pPlugIn                 The player.
  \param outputSamplesRequested  The number of samples the mixer wants.
  \return                        0.
*/
// 0x8315DE10
int PacketPlayer::PreProcess(PlugIn *pPlugIn, Mixer *, bool, int outputSamplesRequested)
{
    PacketPlayer *pThis = static_cast<PacketPlayer *>(pPlugIn);
    pThis->mSamplesRequested = static_cast<unsigned short>(outputSamplesRequested);
    return 0;
}

/**
  \brief Decodes the packet in the oldest fed slot into the mixer: up to the samples wanted and left in the packet,
  marks the packets the decoder finishes as decoded (FeedCleanup frees them), and keeps the last sample of each
  channel for the declick of a stop. A change of sample rate or channel count only passes the new format to the
  mixer (no samples this frame); a stop being declicked runs Declick instead.
  \param pPlugIn  The player.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_UNAVAILABLE when nothing was decoded although samples were wanted, else
                  BUFFERSTATUS_AVAILABLE.
*/
// 0x83173D08
BufferStatus PacketPlayer::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    PacketPlayer *pThis = static_cast<PacketPlayer *>(pPlugIn);

    if (pThis->mNumDeclickSamples && pThis->mDcOffsetsGathered)
        return pThis->Declick(pMixer);

    StackMemoryHandle stackMemoryHandle;
    stackMemoryHandle.AvertWarning();

    pThis->mpLoadedDecoder = 0;
    int writtenSamples = 0;

    // Nothing playing: only the output format below.
    if (!IsPlaying(pThis->mPlayRequestInfo.state))
        goto abort;

    if (pThis->mPlayRequestInfo.sampleRate != pThis->mPreviousSampleRate
        || pThis->mPlayRequestInfo.numChannels != pThis->GetOutputChannels())
    {
        // A new format: pass it down the voice with no samples.
        pMixer->SetSrcNumSamples(0);
        pMixer->SetSrcNumChannels(pThis->mPlayRequestInfo.numChannels);
        pMixer->SetSrcSampleRate(pThis->mPlayRequestInfo.sampleRate);

        pThis->mPreviousSampleRate = pThis->mPlayRequestInfo.sampleRate;
        pThis->SetOutputChannels(pThis->mPlayRequestInfo.numChannels);
        return BUFFERSTATUS_AVAILABLE;
    }

    // Skip the slots freed by a stop.
    while (pThis->mFeedDesc[pThis->mNextFeedSlotToFree].feedState == FEEDSTATE_FREE
           && pThis->mNextFeedSlotToFree != pThis->mNextFeedSlotToFill)
    {
        pThis->mNextFeedSlotToFree = IncrementCircularIndex(pThis->mNextFeedSlotToFree, MAX_DECODERFEEDS);
    }

    if (pThis->mFeedDesc[pThis->mNextFeedSlotToFree].feedState == FEEDSTATE_FED)
    {
        // Scratch space to load the decoder into.
        pThis->GetSystem()->GetStackAllocator()->Alloc(&stackMemoryHandle, pThis->mPlayRequestInfo.decoderInstanceSize);
        pThis->mpLoadedDecoder = pThis->mPlayRequestInfo.pDecoder;

        int decodeSamplesLeftThisPacket =
            pThis->mpLoadedDecoder->GetSamplesRemaining(pThis->mFeedDesc[pThis->mNextFeedSlotToFree].decoderRequestHandle);
        int samplesToDecode = pThis->mSamplesRequested < decodeSamplesLeftThisPacket ? pThis->mSamplesRequested
                                                                                      : decodeSamplesLeftThisPacket;

        SampleBuffer *pDstSampleBuffer = pMixer->GetDstSampleBuffer();
        writtenSamples = pThis->mpLoadedDecoder->Decode(pDstSampleBuffer, samplesToDecode);

        pMixer->SwapBuffers();
        pMixer->SetSrcNumSamples(writtenSamples);
        pMixer->SetSrcNumChannels(pThis->mPlayRequestInfo.numChannels);
        pMixer->SetSrcSampleRate(pThis->mPlayRequestInfo.sampleRate);

        pThis->mCurrentSamplesPlayed += writtenSamples;
        pThis->mFeedDesc[pThis->mNextFeedSlotToFree].packetSamplesPlayed += writtenSamples;
        decodeSamplesLeftThisPacket -= writtenSamples;

        // Retire every packet the decoder has finished (an empty packet finishes at once).
        while (decodeSamplesLeftThisPacket == 0
               && pThis->mFeedDesc[pThis->mNextFeedSlotToFree].feedState == FEEDSTATE_FED)
        {
            pThis->mFeedDesc[pThis->mNextFeedSlotToFree].feedState = FEEDSTATE_DECODECOMPLETED;
            pThis->mNextFeedSlotToFree = IncrementCircularIndex(pThis->mNextFeedSlotToFree, MAX_DECODERFEEDS);

            if (pThis->mpLoadedDecoder && pThis->mFeedDesc[pThis->mNextFeedSlotToFree].feedState == FEEDSTATE_FED)
            {
                decodeSamplesLeftThisPacket =
                    pThis->mpLoadedDecoder->GetSamplesRemaining(pThis->mFeedDesc[pThis->mNextFeedSlotToFree].decoderRequestHandle);
            }
        }
    }

abort:
    if (pThis->mpLoadedDecoder)
    {
        pThis->mpLoadedDecoder = 0;
        if (stackMemoryHandle.pMem)
            pThis->GetSystem()->GetStackAllocator()->Free(&stackMemoryHandle);
    }

    // Always leave the format we output, even when nothing is produced.
    pMixer->SetSrcNumChannels(pThis->GetOutputChannels());
    pMixer->SetSrcSampleRate(pThis->mPreviousSampleRate);

    if (writtenSamples == 0 && pThis->mSamplesRequested)
        return BUFFERSTATUS_UNAVAILABLE;

    if (writtenSamples)
    {
        // Keep the last sample of each channel for the declick of a stop.
        SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
        unsigned char numChannels = static_cast<unsigned char>(pMixer->GetSrcNumChannels()) < pThis->mMaxChannels
                                        ? static_cast<unsigned char>(pMixer->GetSrcNumChannels())
                                        : pThis->mMaxChannels;
        float *pDeclickBuffer = pThis->GetDeclickBuffer();

        for (unsigned int channel = 0; channel < numChannels; channel++)
        {
            float *pSrc = pSrcSampleBuffer->LockChannel(channel);
            pDeclickBuffer[channel] = pSrc[writtenSamples - 1];
            pSrcSampleBuffer->UnlockChannel(channel);
        }

        pThis->mDcOffsetsGathered = true;
    }
    else
    {
        pMixer->SetSrcNumSamples(0);
    }

    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw

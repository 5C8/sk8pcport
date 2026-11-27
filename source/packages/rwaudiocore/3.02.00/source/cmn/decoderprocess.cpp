// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Decoder::Decode and AdvanceDecodeState: decoding of the queued requests into a SampleBuffer,
/// through the decoder's own sample buffer for block based decoders.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj)
/// along EAAudioCore's decoderprocess.cpp (a later version of the same code: DecoderBaseModule::DecodeImpl, which
/// also limits a block request to the sample buffer's size), whose names and comments it follows.

#include "rw/audio/core/system.h"
#include "rw/audio/core/decoder.h"
#include "rw/audio/core/samplebuffer.h"
#include "ibase.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Counts decoded samples against the request in the decode slot; a request decoded to its end is retired
         and the decode slot steps to the next request (its decoder skip becomes the decoded count).
  \param numSamples  Samples just decoded (at most what is left of the request).
*/
// 0x83141508
void Decoder::AdvanceDecodeState(int numSamples)
{
    RequestDesc *pRequestDesc = GetRequestDesc(mDecodeSlot);

    mDecodeSlotSamplesDecoded += numSamples;

    if (mDecodeSlotSamplesDecoded == pRequestDesc->numSamples)
    {
        pRequestDesc->numSamples = 0;
        AdvanceSlot(&mDecodeSlot);
        pRequestDesc = GetRequestDesc(mDecodeSlot);
        mDecodeSlotSamplesDecoded = pRequestDesc->decoderSkip;
    }
}

/**
  \brief Decodes up to numSamples samples of the queued requests into a sample buffer. Block based decoders decode
         into the decoder's own sample buffer and the samples are copied out, the rest kept for the next call;
         others decode straight into the destination, one request at a time.
  \param pDecodedSampleBuffer  The destination (one channel block per decoder channel).
  \param numSamples            Samples asked for.
  \return                      Samples decoded: fewer than asked when the queued requests run out.
*/
// 0x83141590
int Decoder::Decode(SampleBuffer *pDecodedSampleBuffer, int numSamples)
{
    SampleBuffer *pSampleBuffer = 0;
    int totalSamplesDecoded = 0;

    // Decoders that produce blocks of data and utilize the buffers managed in the base layer are managed
    // differently than ones that just pass data straight along to the output buffer.
    if (mIsBlockBased)
    {
        pSampleBuffer = GetSampleBuffer();

        // If there is residual remaining, flush it out.
        if (mDecodedSamplesAvailable > 0)
        {
            int samplesWanted = numSamples - totalSamplesDecoded;
            int maxSampleCopy = mDecodedSamplesAvailable < samplesWanted ? mDecodedSamplesAvailable : samplesWanted;

            for (unsigned int i = 0; i < GetChannels(); i++)
            {
                float *pSampleBufferDst = pSampleBuffer->LockChannel(i);
                float *pDestChannel = pDecodedSampleBuffer->LockChannel(i);
                MemCpy(pDestChannel + totalSamplesDecoded,
                    &pSampleBufferDst[pSampleBuffer->GetNumSamples() - mDecodedSamplesAvailable],
                    maxSampleCopy * sizeof(float));
                pSampleBuffer->UnlockChannel(i);
                pDecodedSampleBuffer->UnlockChannel(i);
            }

            mDecodedSamplesAvailable = static_cast<unsigned short>(mDecodedSamplesAvailable - maxSampleCopy);
            totalSamplesDecoded += maxSampleCopy;
            AdvanceDecodeState(maxSampleCopy);
        }

        while (totalSamplesDecoded < numSamples)
        {
            // Return what we have decoded so far when nothing is left to decode.
            RequestDesc *pRequestDesc = GetRequestDesc(mDecodeSlot);
            if (!pRequestDesc->numSamples)
            {
                break;
            }

            // Decode a block of sample data into the PCM buffer.
            int blockSamplesDecoded = mpDecodeEvent(this, pSampleBuffer, numSamples - totalSamplesDecoded);

            // Set the number of samples in the buffer to the actual number, which may be a partial block.
            int remainingSamplesInRequest = pRequestDesc->numSamples - mDecodeSlotSamplesDecoded;
            mDecodedSamplesAvailable = static_cast<unsigned short>(
                blockSamplesDecoded < remainingSamplesInRequest ? blockSamplesDecoded : remainingSamplesInRequest);
            pSampleBuffer->SetNumSamples(mDecodedSamplesAvailable);

            // Copy out as much as possible; if partially copied, the rest stays as residual.
            int samplesWanted = numSamples - totalSamplesDecoded;
            int maxSampleCopy = mDecodedSamplesAvailable < samplesWanted ? mDecodedSamplesAvailable : samplesWanted;

            for (unsigned int i = 0; i < GetChannels(); i++)
            {
                float *pSampleBufferDst = pSampleBuffer->LockChannel(i);
                float *pDestChannel = pDecodedSampleBuffer->LockChannel(i);
                MemCpy(pDestChannel + totalSamplesDecoded, pSampleBufferDst, maxSampleCopy * sizeof(float));
                pSampleBuffer->UnlockChannel(i);
                pDecodedSampleBuffer->UnlockChannel(i);
            }

            mDecodedSamplesAvailable = static_cast<unsigned short>(mDecodedSamplesAvailable - maxSampleCopy);
            totalSamplesDecoded += maxSampleCopy;
            AdvanceDecodeState(maxSampleCopy);
        }
    }
    else
    {
        while (totalSamplesDecoded < numSamples)
        {
            // Return what we have decoded so far when nothing is left to decode.
            RequestDesc *pRequestDesc = GetRequestDesc(mDecodeSlot);
            if (!pRequestDesc->numSamples)
            {
                break;
            }

            // Clamp the amount of samples to decode such that they do not span a request. This keeps the
            // DecodeEvent implementation simpler as it doesn't have to deal with it.
            int samplesWanted = numSamples - totalSamplesDecoded;
            int remainingSamplesInRequest = pRequestDesc->numSamples - mDecodeSlotSamplesDecoded;
            int maxSamples = samplesWanted < remainingSamplesInRequest ? samplesWanted : remainingSamplesInRequest;

            mpDecodeEvent(this, pDecodedSampleBuffer, maxSamples);
            totalSamplesDecoded += maxSamples;
            AdvanceDecodeState(maxSamples);
        }
    }

    return totalSamplesDecoded;
}

} // namespace core
} // namespace audio
} // namespace rw

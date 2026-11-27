// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EaLayer31Dec decoding: the EA Layer 3 (3.1) decoder's decode event, which decodes one granule per channel pair
/// with the EALayer3Core instances, skips the decoder latency and seek samples, and inserts the uncompressed sample
/// blocks some granules carry.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB module file list (rwaudiocore 4.04.00: decoders\ealayer31\
/// decealayer3process.cpp; the 3.02 queue had only decealayer3.cpp), the function order from Skate It's copy
/// (Reset, SkipBlocks, DecodeSpecialBlock, DecodeGranule, DecodeEvent; 4.04's DecodePcm is not in 3.02). Placing them
/// here rather than in decealayer3.cpp is UNPROVEN (the unit's ALPHA emission order fits both). Reset sits in the
/// unit's first emission run (0x83152CC8), the rest in a later one (0x83180738).
/// A granule is a flag byte (nonzero: an uncompressed block follows), the EA Layer 3 granule, and then the optional
/// block: sample count and output offset (big-endian 32-bit), then 16-bit samples per channel.

#include "rw/audio/core/decoders/decealayer31.h"
#include "rw/audio/core/samplebuffer.h"
#include "../../cmn/ibase.h"
#include "../../cmn/scalesamples.h"
#include "../../extern/endian.h"

#include <string.h>

namespace rw {
namespace audio {
namespace core {

/**
  \brief Restarts the latency skip of a new stream.
*/
// 0x83152CC8
void EaLayer31Dec::Reset()
{
    mLatency = MPEG_AUDIO_LAYER_LATENCY[3];
    mSkipSamples = 0;
}

/**
  \brief Skips the whole granules of the samples to skip at the start of a request (seeking): steps the encoded
         data past them using the granule sizes of the request's seek data, and keeps the rest of the skip (and of
         the latency) for DecodeGranule.
*/
// 0x83180738
void EaLayer31Dec::SkipBlocks()
{
    int skipSamples = mSkipSamples;
    if (skipSamples > 0)
    {
        // The latency is only skipped on a new feed that starts within the first granule (47 is the binary's
        // threshold, meaning unknown).
        if (mNewFeed && skipSamples < 47)
        {
            mLatency = mLatency - EALAYER3_BLOCKSAMPLES;
        }
        else
        {
            mLatency = 0;
        }

        int skipBlocks;
        int skippedSamples = 0;
        if (mNewFeed)
        {
            // A new feed counts the latency in.
            skipBlocks = (skipSamples + MPEG_AUDIO_LAYER_LATENCY[3]) / EALAYER3_BLOCKSAMPLES;
            if (skipBlocks > 1)
            {
                skippedSamples = EALAYER3_BLOCKSAMPLES * skipBlocks - MPEG_AUDIO_LAYER_LATENCY[3];
            }
        }
        else
        {
            skipBlocks = skipSamples / EALAYER3_BLOCKSAMPLES;
            skippedSamples = EALAYER3_BLOCKSAMPLES * skipBlocks;
        }

        mSkipSamples = skipSamples - skippedSamples;

        // The seek data lists the size in bytes of each granule.
        const short *pBlockSizes = static_cast<const short *>(GetDecodingRequestDesc()->pSeekData);
        int skipBytes = 0;
        for (int i = 0; i < skipBlocks; ++i)
        {
            skipBytes += pBlockSizes[i];
        }

        mpEncodedSample += skipBytes;
    }
}

/**
  \brief Writes the uncompressed block that follows a granule into the decoded samples.
  \param pBlock    The block: sample count, output offset, then the 16-bit samples of each channel (big-endian).
  \param ppOutput  The channels' output (from the granule's first sample after the latency skip).
  \param pCore     The core the granule was decoded with (its channel count).
  \return          The block's size in bytes.
*/
// 0x83180848
int EaLayer31Dec::DecodeSpecialBlock(unsigned char *pBlock, float **ppOutput, EALayer3Core *pCore)
{
    int numSamples;
    int offset;
    ENDIAN::PutUB(numSamples, *reinterpret_cast<int *>(pBlock));
    ENDIAN::PutUB(offset, *reinterpret_cast<int *>(pBlock + 4));

    short *pSamples = reinterpret_cast<short *>(pBlock + 8);
    for (int ch = 0; ch < pCore->mChannels; ++ch)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            short sample;
            ENDIAN::PutUB(sample, *pSamples++);
            ppOutput[ch][offset + i] = (float)sample;
        }
    }

    // 8 header bytes and 2 bytes per sample.
    return 2 * (pCore->mChannels * numSamples + 4);
}

/**
  \brief Decodes one granule of one channel pair and drops the samples still to skip (latency, then seek).
  \param pGranule         The granule: flag byte, EA Layer 3 granule, optional uncompressed block.
  \param ppOutput         The pair's channel buffers; receive the samples kept, from their start.
  \param pCore            The pair's core.
  \param pSamplesDecoded  Receives the samples kept per channel.
  \param pLatencySkipped  Receives the latency samples skipped.
  \param pSamplesSkipped  Receives the seek samples skipped (set only while some are left).
  \return                 The granule's size in bytes.
*/
// 0x83180A40
int EaLayer31Dec::DecodeGranule(unsigned char *pGranule, float **ppOutput, EALayer3Core *pCore, int *pSamplesDecoded,
                                int *pLatencySkipped, int *pSamplesSkipped)
{
    // Nonzero first byte: an uncompressed block follows the granule.
    int hasSpecialBlock = 0;
    if (pGranule[0])
    {
        hasSpecialBlock = 1;
    }
    unsigned char *pData = pGranule + 1;
    int ch;

    if (mNewFeed)
    {
        pCore->Open(pData, 0);
    }
    else
    {
        pCore->Seek(pData);
    }

    if (pCore->Decode(ppOutput) < 0)
    {
        for (ch = 0; ch < pCore->mChannels; ++ch)
        {
            MemSet(ppOutput[ch], 0, pCore->mFrameSamples * sizeof(float));
        }
    }

    int granuleSize = pCore->cFrameSize + 1;
    unsigned char *pSpecialBlock = pData + pCore->cFrameSize;
    int dropSamples = 0;

    *pSamplesDecoded = EALAYER3_BLOCKSAMPLES;
    *pLatencySkipped = 0;

    if (mLatency > 0)
    {
        if (mLatency < *pSamplesDecoded)
        {
            *pLatencySkipped = mLatency;
            *pSamplesDecoded -= mLatency;
            dropSamples = mLatency;
        }
        else
        {
            *pLatencySkipped = *pSamplesDecoded;
            *pSamplesDecoded = 0;
        }
    }

    if (mSkipSamples > 0)
    {
        if (mSkipSamples < *pSamplesDecoded)
        {
            *pSamplesSkipped = mSkipSamples;
            *pSamplesDecoded -= mSkipSamples;
            dropSamples += mSkipSamples;
        }
        else
        {
            *pSamplesSkipped = *pSamplesDecoded;
            *pSamplesDecoded = 0;
        }
    }

    if (hasSpecialBlock)
    {
        // The block's offsets count from the first sample after the latency.
        float *ppSpecialOutput[2];
        for (ch = 0; ch < pCore->mChannels; ++ch)
        {
            ppSpecialOutput[ch] = ppOutput[ch] + *pLatencySkipped;
        }

        granuleSize += DecodeSpecialBlock(pSpecialBlock, ppSpecialOutput, pCore);
    }

    // Move the samples kept to the start of the buffers.
    if (*pSamplesDecoded > 0 && dropSamples > 0)
    {
        for (ch = 0; ch < pCore->mChannels; ++ch)
        {
            memmove(ppOutput[ch], ppOutput[ch] + dropSamples, *pSamplesDecoded * sizeof(float));
        }
    }

    return granuleSize;
}

/**
  \brief Decodes the next granule of every channel pair into the sample buffer (DecoderDesc::pDecodeEvent),
         starting the next request first when the current one is used up; granules whose samples are all skipped
         are decoded and dropped until some samples are left.
  \param pDecoder       The decoder instance (an EaLayer31Dec).
  \param pSampleBuffer  Receives the samples, scaled from the 16-bit range to [-1, 1).
  \param numSamples     Unused.
  \return               The samples decoded per channel (at most the request's remaining samples), or -1 if a granule
                        failed to decode (the buffer is cleared and the read position kept).
*/
// 0x83180C58
int EaLayer31Dec::DecodeEvent(Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples)
{
    EaLayer31Dec *pThis = static_cast<EaLayer31Dec *>(pDecoder);
    unsigned int ch;

    if (pThis->mRemainingSamples <= 0)
    {
        RequestDesc *pRequestDesc = pThis->GetCurrentRequestDesc();
        if (pRequestDesc->feedType == FEEDTYPE_NEW)
        {
            pThis->mNewFeed = true;
            pThis->Reset();
        }

        pThis->mpEncodedSample = static_cast<unsigned char *>(pRequestDesc->pSrc);
        pThis->mSkipSamples = pRequestDesc->decoderSkip;
        pThis->mRemainingSamples = pRequestDesc->numSamples - pThis->mSkipSamples;
        if (pThis->mSkipSamples > 0)
        {
            pThis->SkipBlocks();
        }
    }

    int samplesDecoded = 0;
    int latencySkipped = 0;
    int samplesSkipped = 0;

    do
    {
        unsigned char *pEncodedSample = pThis->mpEncodedSample;
        int firstChannel = 0;

        for (int i = 0; i < pThis->mNumEaLayer3CoreInstances; ++i)
        {
            unsigned char *pGranule = pThis->mpEncodedSample;
            pThis->mpLoadedEALayer3Core = pThis->mppEaLayer3Core[i];

            // The last core of an odd channel count decodes one channel.
            int endChannel = firstChannel + ((i == pThis->mTotalChannels / 2) ? 1 : 2);
            float *ppOutput[2];
            for (int channel = firstChannel; channel < endChannel; ++channel)
            {
                ppOutput[channel - firstChannel] = pSampleBuffer->LockChannel(channel);
            }

            int granuleSize = pThis->DecodeGranule(pGranule, ppOutput, pThis->mpLoadedEALayer3Core,
                                                   &samplesDecoded, &latencySkipped, &samplesSkipped);
            if (granuleSize < 0)
            {
                for (ch = 0; ch < pThis->GetChannels(); ++ch)
                {
                    MemSet(pSampleBuffer->LockChannel(ch), 0, EALAYER3_BLOCKSAMPLES * sizeof(float));
                }

                pThis->mpEncodedSample = pEncodedSample;
                return -1;
            }

            pThis->mpEncodedSample += granuleSize;
            firstChannel += 2;
        }

        if (pThis->mNewFeed)
        {
            pThis->mNewFeed = false;
        }
        if (pThis->mLatency > 0)
        {
            pThis->mLatency -= latencySkipped;
        }
        if (pThis->mSkipSamples > 0)
        {
            pThis->mSkipSamples -= samplesSkipped;
        }

        for (ch = 0; ch < pThis->GetChannels(); ++ch)
        {
            ScaleSamples(pSampleBuffer->LockChannel(ch), 1.0f / 32768.0f, samplesDecoded);
        }
    } while (samplesDecoded <= 0);

    if (pThis->mRemainingSamples < samplesDecoded)
    {
        samplesDecoded = pThis->mRemainingSamples;
    }
    if (pThis->mRemainingSamples >= 0)
    {
        pThis->mRemainingSamples -= samplesDecoded;
    }

    return samplesDecoded;
}

} // namespace core
} // namespace audio
} // namespace rw

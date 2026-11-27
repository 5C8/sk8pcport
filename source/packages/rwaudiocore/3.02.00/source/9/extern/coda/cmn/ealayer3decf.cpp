// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CEALayer3DecF, CODA's float sample decoder for EA Layer 3 data (the SND9 mixer's ealayer3 unpack filters use it):
/// Feed hands it a buffer of blocks, Decode returns planar float samples, skipping the decoder latency at the start.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB module file list (rwaudiocore 4.04.00); local names follow Skate It's
/// CEALayer3DecF::Decode (transferred), the rest are reconstructions. Decode sits in a later emission run of the
/// bulk unit than the other members (after svol.cpp's code); it is defined last here, in address order.

#include <string.h>
#include "codai.h"
#include "lbmpeg.h"

/// First byte of a block whose decoded frame is followed by raw big-endian 16-bit samples that replace its end.
#define EALAYER3_PCMMARKER 0xEE

/// Samples per channel in the decoder's frame buffer (the channels follow one another).
#define EALAYER3_CHANNELSAMPLES 576

namespace Snd {

/**
  \brief Allocates a decoder through the CODA allocation hook.
*/
// 0x8312E8C8
void *CEALayer3DecF::operator new(unsigned int size)
{
    return CODANew(size);
}

/**
  \brief Frees a decoder through the CODA free hook.
*/
// 0x8312E8D8
void CEALayer3DecF::operator delete(void *pMemory)
{
    CODADelete(pMemory);
}

/**
  \brief Hands the decoder the next buffer of EA Layer 3 blocks.
  \param pSampleData  The blocks.
  \param numBytes     Size of the buffer.
  \param maxSamples   Samples to decode from it per channel, or negative for all.
  \return             CODA_OK; CODAERR_NOT_READY while the previous buffer is still being decoded;
                      CODAERR_UNSUPPORTED if the buffer is too small to hold a block.
*/
// 0x8312E8E8
int CEALayer3DecF::Feed(void *pSampleData, int numBytes, int maxSamples)
{
    // Still busy: samples left to decode, or (no sample limit) input left.
    if (mMaxSamples < 0)
    {
        if (mInputSize > 0)
        {
            return CODAERR_NOT_READY;
        }
    }
    else if (mMaxSamples > 0)
    {
        return CODAERR_NOT_READY;
    }

    if (numBytes < 10)
    {
        return CODAERR_UNSUPPORTED;
    }

    mInputData = (unsigned char *)pSampleData;
    mInputSize = numBytes;
    mMaxSamples = maxSamples;
    mDecodedCount = 0;
    return CODA_OK;
}

/**
  \brief Forgets the input; the next block reopens the decoder.
*/
// 0x8312E938
void CEALayer3DecF::Reset()
{
    mInputSize = 0;
    mMaxSamples = 0;
    mDecodedCount = 0;
    mReset = true;
}

/**
  \brief Returns the channel count of the stream (known once the first block is decoded).
*/
// 0x8312E958
int CEALayer3DecF::GetNumChannels()
{
    return mDecoder.mChannels;
}

/**
  \brief Decodes up to numSamples samples per channel into planar float buffers.
  \param pDstBuf     One buffer per channel.
  \param numSamples  Samples wanted per channel.
  \return            Samples written per channel.
*/
// 0x8317BD40
int CEALayer3DecF::Decode(float *pDstBuf[], int numSamples)
{
    if (mMaxSamples >= 0)
    {
        if (mMaxSamples == 0)
        {
            return 0;
        }
        if (numSamples > mMaxSamples)
        {
            numSamples = mMaxSamples;
        }
    }

    int transferred = 0;

    while (numSamples > 0)
    {
        if (mDecodedCount == 0)
        {
            if (mInputSize == 0)
            {
                return transferred;
            }

            // Each block starts with a byte of its own; the decoder reads the granules after it. The first block
            // opens the decoder, later blocks only move its read position.
            if (mReset)
            {
                mDecoder.Open(mInputData + 1, 0);
                mLatency = MPEG_AUDIO_LAYER_LATENCY[3];
                mReset = false;
            }
            else
            {
                mDecoder.Seek(mInputData + 1);
            }

            if (mDecoder.Decode() < 0 && mDecoder.mpDecodedFrame)
            {
                memset(mDecoder.mpDecodedFrame, 0, mDecoder.mFrameSize);
            }

            unsigned char *pBlock = mInputData + mDecoder.cFrameSize + 1;
            mDecodedStart = 0;
            mInputData = pBlock;
            mInputSize = mInputSize - mDecoder.cFrameSize - 1;
            mDecodedCount = mDecoder.mFrameSize / (sizeof(float) * mDecoder.mChannels);

            if (*pBlock == EALAYER3_PCMMARKER)
            {
                // Raw samples replace the end of the decoded frame: the offset back from the frame's end and the
                // sample count, then the samples (interleaved for stereo), each 16-bit big-endian after the marker.
                short offset;
                short count;
                ((unsigned char *)&offset)[0] = mInputData[1];
                ((unsigned char *)&offset)[1] = mInputData[2];
                mInputData += 2;
                ((unsigned char *)&count)[0] = mInputData[1];
                ((unsigned char *)&count)[1] = mInputData[2];
                mInputData += 2;

                float *pDst = &mDecoder.mpDecodedFrame[mDecodedCount - offset];
                if (mDecoder.mChannels == 2)
                {
                    for (int i = 0; i < count; i++)
                    {
                        short sample;
                        ((unsigned char *)&sample)[0] = mInputData[1];
                        ((unsigned char *)&sample)[1] = mInputData[2];
                        pDst[0] = (float)sample;
                        ((unsigned char *)&sample)[0] = mInputData[3];
                        ((unsigned char *)&sample)[1] = mInputData[4];
                        pDst[EALAYER3_CHANNELSAMPLES] = (float)sample;
                        pDst++;
                        mInputData += 4;
                    }
                }
                else
                {
                    for (int i = 0; i < count; i++)
                    {
                        short sample;
                        ((unsigned char *)&sample)[0] = mInputData[1];
                        ((unsigned char *)&sample)[1] = mInputData[2];
                        mInputData += 2;
                        pDst[i] = (float)sample;
                    }
                }

                // Past the marker, the two counts and the samples.
                int pcmBytes = mDecoder.mChannels * count * sizeof(short);
                mInputData = pBlock + pcmBytes + 5;
                mInputSize = mInputSize - pcmBytes - 5;
            }
        }

        if (mLatency > 0)
        {
            if (mLatency >= mDecodedCount)
            {
                // The whole block is decoder delay.
                mLatency -= mDecodedCount;
                mDecodedCount = 0;
                continue;
            }

            mDecodedCount -= mLatency;
            mDecodedStart += mLatency;
            mLatency = 0;
        }

        if (mDecodedCount > 0)
        {
            int count = numSamples;
            if (mDecodedCount <= numSamples)
            {
                count = mDecodedCount;
            }

            for (int ch = 0; ch < mDecoder.mChannels; ++ch)
            {
                Coda::gpMemCpy(pDstBuf[ch] + transferred,
                               &mDecoder.mpDecodedFrame[ch * EALAYER3_CHANNELSAMPLES + mDecodedStart],
                               count * sizeof(float));
            }

            mDecodedCount -= count;
            mDecodedStart += count;
            if (mMaxSamples >= 0)
            {
                mMaxSamples -= count;
            }
            transferred += count;
            numSamples -= count;
        }
    }

    return transferred;
}

} // namespace Snd

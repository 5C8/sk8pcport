// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CMpegL3DecF, CODA's float sample decoder for MPEG layer 3 data (the SND9 mixer's mpeg unpack filters use it):
/// Feed hands it a buffer of frames, Decode returns planar float samples, skipping the decoder latency at the start.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB module file list (rwaudiocore 4.04.00); local names follow Skate It's
/// CEALayer3DecF::Decode (ealayer3decf.cpp: transferred), the rest are reconstructions.

#include <string.h>
#include "codai.h"
#include "lbmpeg.h"

namespace Snd {

/**
  \brief Allocates a decoder through the CODA allocation hook.
*/
// 0x831376D8
void *CMpegL3DecF::operator new(unsigned int size)
{
    return CODANew(size);
}

/**
  \brief Frees a decoder through the CODA free hook.
*/
// 0x831376E8
void CMpegL3DecF::operator delete(void *pMemory)
{
    CODADelete(pMemory);
}

/**
  \brief Hands the decoder the next buffer of MPEG layer 3 frames.
  \param pSampleData  The frames.
  \param numBytes     Size of the buffer.
  \param maxSamples   Samples to decode from it per channel, or negative for all.
  \return             CODA_OK; CODAERR_NOT_READY while the previous buffer is still being decoded;
                      CODAERR_UNSUPPORTED if the data does not start with a layer 3 frame header.
*/
// 0x831376F8
int CMpegL3DecF::Feed(void *pSampleData, int numBytes, int maxSamples)
{
    // Still busy: samples left to decode, or (no sample limit) input left.
    if ((mMaxSamples < 0) ? (mInputSize > 0) : (mMaxSamples > 0))
    {
        return CODAERR_NOT_READY;
    }

    if (numBytes < 4)
    {
        return CODAERR_UNSUPPORTED;
    }

    mInputData = (unsigned char *)pSampleData;

    unsigned int hdr = (((((mInputData[0] << 8) + mInputData[1]) << 8) + mInputData[2]) << 8) + mInputData[3];
    if (mDecoder.ProcessHeader(hdr) < 0 || mDecoder.mLayer != 3)
    {
        return CODAERR_UNSUPPORTED;
    }

    mInputSize = numBytes;
    mMaxSamples = maxSamples;
    mDecodedCount = 0;
    return CODA_OK;
}

/**
  \brief Decodes up to numSamples samples per channel into planar float buffers.
  \param pDstBuf     One buffer per channel.
  \param numSamples  Samples wanted per channel.
  \return            Samples written per channel.
*/
// 0x831377B8
int CMpegL3DecF::Decode(float *pDstBuf[], int numSamples)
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

            // The first frame opens the decoder; later frames only move its read position.
            if (mReset)
            {
                mDecoder.Open(mInputData, 0);
                mLatency = MPEG_AUDIO_LAYER_LATENCY[mDecoder.mLayer];
                mReset = false;
            }
            else
            {
                mDecoder.Seek(mInputData);
            }

            if (mDecoder.Decode(mDecoder.mFrameBuf) < 0)
            {
                memset(mDecoder.mFrameBuf, 0, sizeof(mDecoder.mFrameBuf));
            }

            int consumed = mDecoder.cFrameSize + 4;
            mDecodedStart = 0;
            mInputData += consumed;
            mDecodedCount = mDecoder.mFrameSize / (2 * mDecoder.mChannels);
            mInputSize -= consumed;
        }

        if (mLatency > 0)
        {
            if (mLatency >= mDecodedCount)
            {
                // The whole frame is decoder delay.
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
                Coda::gpMemCpy(pDstBuf[ch] + transferred, &mDecoder.mFrameBuf[ch * 1152 + mDecodedStart],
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

/**
  \brief Forgets the input; the next frame reopens the decoder.
*/
// 0x83137A00
void CMpegL3DecF::Reset()
{
    mInputSize = 0;
    mMaxSamples = 0;
    mDecodedCount = 0;
    mReset = true;
}

} // namespace Snd

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// HELPER_CEALayer3DecF, the float sample decoder of the EA Layer 3 (3.0) decoder plug-in: decodes a block of EA
/// Layer 3 granules for any number of channels (one HELPER_CEALayer3 per pair of channels) into a SampleBuffer,
/// skipping the decoder latency and splicing in blocks of uncompressed samples.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB module file list (rwaudiocore 4.04.00), the parameter names from the
/// Skate 2 PDB, the function order from Skate It's copy (helper_ealayer3decf.cpp lines). The members sit in three
/// emission runs of the unit (Reset/GetNumChannels 0x8314BB58, the constructor 0x83170698, DecodeGranules/Decode
/// 0x8317FF80, Feed 0x83192B50, the destructor 0x83194D90).

#include "rw/audio/core/private/coda_ealayer30.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/system.h"
#include "../../cmn/ibase.h"

#include <new>

namespace rw {
namespace audio {
namespace core {

const int HELPER_CEALayer3DecF::EALAYER3_BLOCKSAMPLES = 576;

/**
  \brief Constructs a decoder with no input and no decoder instances.
*/
// 0x83170698
HELPER_CEALayer3DecF::HELPER_CEALayer3DecF()
{
    MemSet(this, 0, sizeof(HELPER_CEALayer3DecF));
    Reset();
    mppResidueArrays = 0;
}

/**
  \brief Destroys the decoder instances and frees the memory Feed allocated.
*/
// 0x83194D90
HELPER_CEALayer3DecF::~HELPER_CEALayer3DecF()
{
    if (mppResidueArrays)
    {
        for (int i = 0; i < decoderInstanceCount; ++i)
        {
            pDecoderInstanceArray[i].~EaLayer3DecoderInstance();
        }

        if (mppResidueArrays)
        {
            System::GetInstance()->Free(mppResidueArrays);
        }
    }
}

/**
  \brief Hands the decoder the next block of data. The first call also sets the channel count and allocates the
         per-channel output arrays and the decoder instances (one per pair of channels) in one block.
  \param pSampleData  The block.
  \param numSamples   Samples per channel the block decodes to.
  \param numChannels  Channels of the stream.
  \return             0, or -1 if the previous block is not used up yet or the allocation failed.
*/
// 0x83192B50
int HELPER_CEALayer3DecF::Feed(void *pSampleData, int numSamples, int numChannels)
{
    if (mMaxSamples > 0)
    {
        return -1;
    }

    mInputData = (unsigned char *)pSampleData;
    mMaxSamples = numSamples;

    if (mppResidueArrays == 0)
    {
        mNumChannels = numChannels;

        // Channels are decoded in pairs, so an odd channel count gets one spare output array.
        if (numChannels % 2)
        {
            mResidueArrayInstances = numChannels + 1;
        }
        else
        {
            mResidueArrayInstances = numChannels;
        }

        if (numChannels == 1 || numChannels == 2)
        {
            decoderInstanceCount = 1;
        }
        else
        {
            int pairs = numChannels / 2;
            if (numChannels % 2)
            {
                ++pairs;
            }
            decoderInstanceCount = pairs;
        }

        // Layout: the array pointers, the arrays (three blocks of samples each), the decoder instances.
        const unsigned int arrayBytes = 3 * EALAYER3_BLOCKSAMPLES * sizeof(float);
        void *pMemory = System::GetInstance()->Alloc(
            mResidueArrayInstances * (sizeof(float *) + arrayBytes) + decoderInstanceCount * sizeof(EaLayer3DecoderInstance),
            "CEALayer3DecF-Arrays");
        if (pMemory == 0)
        {
            return -1;
        }

        mppResidueArrays = (float **)pMemory;
        unsigned char *pCursor = (unsigned char *)pMemory + mResidueArrayInstances * sizeof(float *);
        for (int i = 0; i < mResidueArrayInstances; ++i)
        {
            mppResidueArrays[i] = (float *)pCursor;
            pCursor += arrayBytes;
        }

        pDecoderInstanceArray = (EaLayer3DecoderInstance *)pCursor;
        for (int i = 0; i < decoderInstanceCount; ++i)
        {
            new (&pDecoderInstanceArray[i]) EaLayer3DecoderInstance;
            pDecoderInstanceArray[i].mLatency = HELPER_MPEG_AUDIO_LAYER_LATENCY[3];
            pDecoderInstanceArray[i].mDecodedCount = 0;
            pDecoderInstanceArray[i].mpRawIntData = 0;
            pDecoderInstanceArray[i].mReset = true;
        }
    }

    return 0;
}

/**
  \brief Decodes granuleCount granules of one decoder instance (a pair of channels) into its two output arrays.
         Each granule is a flag byte (nonzero: a block of uncompressed samples follows the granule), the EA Layer 3
         granule, and optionally the uncompressed block: sample count, offset into the granule, then the 16-bit
         samples of each channel.
  \param dstArray1      Output of the pair's first channel.
  \param dstArray2      Output of the pair's second channel.
  \param decoderIndex   The decoder instance.
  \param granuleCount   Granules to decode.
  \param framesDecoded  Receives the samples per channel written to the arrays.
  \return               Bytes of input used, or -1 if the decoder could not be opened.
*/
// 0x8317FF80
int HELPER_CEALayer3DecF::DecodeGranules(float *dstArray1, float *dstArray2, int decoderIndex, int granuleCount,
                                         int *framesDecoded)
{
    float *dstArrays[2] = { dstArray1, dstArray2 };
    int bytesUsed = 0;
    int dstOffset = 0;

    *framesDecoded = 0;

    for (; granuleCount != 0; --granuleCount)
    {
        int hasRawSamples = 0;
        if (*mInputData++)
        {
            hasRawSamples = 1;
        }
        int bytesWithFlag = bytesUsed + 1; // the flag byte

        if (pDecoderInstanceArray[decoderIndex].mReset)
        {
            if (pDecoderInstanceArray[decoderIndex].mDecoder.Open(mInputData, 0) < 0)
            {
                --mInputData;
                return -1;
            }
            pDecoderInstanceArray[decoderIndex].mReset = false;
        }
        else
        {
            pDecoderInstanceArray[decoderIndex].mDecoder.Seek(mInputData);
        }

        // A granule that does not decode plays as silence.
        if (pDecoderInstanceArray[decoderIndex].mDecoder.Decode() < 0)
        {
            if (pDecoderInstanceArray[decoderIndex].mDecoder.mpDecodedFrame)
            {
                MemSet(pDecoderInstanceArray[decoderIndex].mDecoder.mpDecodedFrame, 0,
                       pDecoderInstanceArray[decoderIndex].mDecoder.mChannels *
                           pDecoderInstanceArray[decoderIndex].mDecoder.mFrameSamples * sizeof(float));
            }
        }

        bytesUsed = pDecoderInstanceArray[decoderIndex].mDecoder.cFrameSize + bytesWithFlag;
        mInputData += pDecoderInstanceArray[decoderIndex].mDecoder.cFrameSize;
        pDecoderInstanceArray[decoderIndex].mDecodedCount = EALAYER3_BLOCKSAMPLES;
        pDecoderInstanceArray[decoderIndex].mDecodedStart = 0;

        if (hasRawSamples)
        {
            unsigned int *pRawHeader = (unsigned int *)mInputData;
            pDecoderInstanceArray[decoderIndex].mRawSamples = *pRawHeader++;
            pDecoderInstanceArray[decoderIndex].mRawOffset = *pRawHeader++;
            short *pRawSamples = (short *)pRawHeader;

            pDecoderInstanceArray[decoderIndex].mpRawIntData = static_cast<float *>(System::GetInstance()->Alloc(
                pDecoderInstanceArray[decoderIndex].mDecoder.mChannels * pDecoderInstanceArray[decoderIndex].mRawSamples *
                    sizeof(float),
                "CEALayer3DecF-rawSamples"));
            if (pDecoderInstanceArray[decoderIndex].mpRawIntData == 0)
            {
                return -1;
            }

            pDecoderInstanceArray[decoderIndex].mRawSamplesConsumed = 0;

            // At most two channels per instance: the first channel's samples, then the second's.
            float *pRawDst = pDecoderInstanceArray[decoderIndex].mpRawIntData;
            int i;
            for (i = 0; i < pDecoderInstanceArray[decoderIndex].mRawSamples; ++i)
            {
                *pRawDst++ = (float)*pRawSamples++;
            }
            if (pDecoderInstanceArray[decoderIndex].mDecoder.mChannels > 1)
            {
                for (i = 0; i < pDecoderInstanceArray[decoderIndex].mRawSamples; ++i)
                {
                    *pRawDst++ = (float)*pRawSamples++;
                }
            }

            // The 8 bytes of count and offset plus the samples.
            int rawBytes = 2 * (pDecoderInstanceArray[decoderIndex].mDecoder.mChannels *
                                    pDecoderInstanceArray[decoderIndex].mRawSamples +
                                4);
            bytesUsed += rawBytes;
            mInputData += rawBytes;
        }

        // Skip the decoder latency at the start of the stream.
        if (pDecoderInstanceArray[decoderIndex].mLatency > 0)
        {
            if (pDecoderInstanceArray[decoderIndex].mLatency >= pDecoderInstanceArray[decoderIndex].mDecodedCount)
            {
                pDecoderInstanceArray[decoderIndex].mLatency -= pDecoderInstanceArray[decoderIndex].mDecodedCount;
                pDecoderInstanceArray[decoderIndex].mDecodedCount = 0;
            }
            else
            {
                pDecoderInstanceArray[decoderIndex].mDecodedStart += pDecoderInstanceArray[decoderIndex].mLatency;
                pDecoderInstanceArray[decoderIndex].mDecodedCount -= pDecoderInstanceArray[decoderIndex].mLatency;
                pDecoderInstanceArray[decoderIndex].mLatency = 0;
                *framesDecoded += pDecoderInstanceArray[decoderIndex].mDecodedCount;
            }
        }
        else
        {
            *framesDecoded += pDecoderInstanceArray[decoderIndex].mDecodedCount;
        }

        if (pDecoderInstanceArray[decoderIndex].mDecodedCount > 0)
        {
            int count = (pDecoderInstanceArray[decoderIndex].mDecodedCount > EALAYER3_BLOCKSAMPLES)
                            ? EALAYER3_BLOCKSAMPLES
                            : pDecoderInstanceArray[decoderIndex].mDecodedCount;
            int ch;

            for (ch = 0; ch < pDecoderInstanceArray[decoderIndex].mDecoder.mChannels; ++ch)
            {
                MemCpy(&dstArrays[ch][dstOffset],
                       &pDecoderInstanceArray[decoderIndex].mDecoder.mpDecodedFrame
                            [ch * EALAYER3_BLOCKSAMPLES + pDecoderInstanceArray[decoderIndex].mDecodedStart],
                       count * sizeof(float));
            }

            // Overwrite part of the granule with the uncompressed samples until they are used up.
            float *pRawData = pDecoderInstanceArray[decoderIndex].mpRawIntData;
            if (pRawData)
            {
                int rawCount = count;
                if (count >= pDecoderInstanceArray[decoderIndex].mRawSamples -
                                 pDecoderInstanceArray[decoderIndex].mRawSamplesConsumed)
                {
                    rawCount = pDecoderInstanceArray[decoderIndex].mRawSamples -
                               pDecoderInstanceArray[decoderIndex].mRawSamplesConsumed;
                }

                for (ch = 0; ch < pDecoderInstanceArray[decoderIndex].mDecoder.mChannels; ++ch)
                {
                    MemCpy(&dstArrays[ch][pDecoderInstanceArray[decoderIndex].mRawOffset + dstOffset],
                           &pRawData[pDecoderInstanceArray[decoderIndex].mRawSamplesConsumed], rawCount * sizeof(float));
                    pRawData += pDecoderInstanceArray[decoderIndex].mRawSamples;
                }

                pDecoderInstanceArray[decoderIndex].mRawSamplesConsumed += rawCount;
                if (pDecoderInstanceArray[decoderIndex].mRawSamplesConsumed ==
                    pDecoderInstanceArray[decoderIndex].mRawSamples)
                {
                    if (pDecoderInstanceArray[decoderIndex].mpRawIntData)
                    {
                        System::GetInstance()->Free(pDecoderInstanceArray[decoderIndex].mpRawIntData);
                        pDecoderInstanceArray[decoderIndex].mpRawIntData = 0;
                    }
                }
            }

            dstOffset += count;
            pDecoderInstanceArray[decoderIndex].mDecodedStart += count;
            pDecoderInstanceArray[decoderIndex].mDecodedCount -= count;
        }
    }

    return bytesUsed;
}

/**
  \brief Decodes the block Feed handed over: per pair of channels a granule count byte (the first pair's count is
         used for every pair) and the pair's granules, copied into the sample buffer's channels.
  \param pSampleBuffer    Receives the samples.
  \param pSamplesDecoded  Receives the samples per channel decoded, limited to what the block still had.
  \return                 Bytes of input used, or -1 if a decoder could not be opened (the input is rewound).
*/
// 0x831804A0
int HELPER_CEALayer3DecF::Decode(SampleBuffer *pSampleBuffer, int *pSamplesDecoded)
{
    int bytesUsed = 0;
    int haveGranuleCount = 0;
    int decoderIndex = 0;
    unsigned char granuleCount = 0;

    *pSamplesDecoded = 0;
    unsigned char *pBlockStart = mInputData;

    for (int channel = 0; channel < mResidueArrayInstances; channel += 2)
    {
        if (!haveGranuleCount)
        {
            granuleCount = *mInputData++;
            haveGranuleCount = 1;
        }
        else
        {
            ++mInputData;
        }
        int bytesWithCount = bytesUsed + 1; // the granule count byte

        int result = DecodeGranules(mppResidueArrays[channel], mppResidueArrays[channel + 1], decoderIndex,
                                    granuleCount, pSamplesDecoded);

        // The spare array of an odd channel count is not copied out.
        int pairChannels = 2;
        if (channel == mNumChannels - 1)
        {
            pairChannels = 1;
        }
        for (int ch = channel; ch < channel + pairChannels; ++ch)
        {
            MemCpy(pSampleBuffer->LockChannel(ch), mppResidueArrays[ch], *pSamplesDecoded * sizeof(float));
        }

        if (result < 0)
        {
            mInputData = pBlockStart;
            return -1;
        }

        bytesUsed = bytesWithCount + result;
        ++decoderIndex;
    }

    if (mMaxSamples < *pSamplesDecoded)
    {
        *pSamplesDecoded = mMaxSamples;
    }
    if (mMaxSamples >= 0)
    {
        mMaxSamples -= *pSamplesDecoded;
    }

    return bytesUsed;
}

/**
  \brief Restarts every decoder instance (latency skipped again, decoder reopened) and drops the input.
*/
// 0x8314BB58
void HELPER_CEALayer3DecF::Reset()
{
    for (int i = 0; i < decoderInstanceCount; ++i)
    {
        pDecoderInstanceArray[i].mLatency = HELPER_MPEG_AUDIO_LAYER_LATENCY[3];
        pDecoderInstanceArray[i].mDecodedCount = 0;
        pDecoderInstanceArray[i].mReset = true;
    }

    mMaxSamples = 0;
}

/**
  \brief Returns the channel count Feed set.
*/
// 0x8314BBB8
int HELPER_CEALayer3DecF::GetNumChannels()
{
    return mNumChannels;
}

} // namespace core
} // namespace audio
} // namespace rw

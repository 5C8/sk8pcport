// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xas1Dec decoding: one group of four XAS blocks (128 samples) per channel and call.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// Skate 2 and Skate It put DecodeEvent and DecodeChannel in decxas1process.cpp (rwaudiocore 4.04.00); the code
/// and comments follow EAAudioCore's decxas1process.cpp (its generic, non-SSE path) without its later asset
/// handles: this version advances mpEncodedSample itself. Decode30Samples is __forceinline as in the reference:
/// DecodeChannel inlines it and the binary keeps an out-of-line copy (0x8314B478, emitted before DecodeChannel).

#include "rw/audio/core/decoders/decxas1.h"
#include "rw/audio/core/samplebuffer.h"

#include <string.h>

namespace rw {
namespace audio {
namespace core {

/// Filter coefficient pairs, indexed by a block header's filter number.
// 0x8227A340
const float Xas1Dec::sFilterPairs[4][2] =
{
    { 0.0f,         0.0f        },
    { 0.9375f,      0.0f        },
    { 1.796875f,    -0.8125f    },
    { 1.53125f,     -0.859375f  }
};

// This table is used to convert the 4 bit shift values into floating point values we can multiply by the
// signed 32-bit sample data to get into the -1.0f .. 1.0f range we wish to output.
// Simplified math for table:
//      float shiftMul = static_cast<float>(1 << (12 - shift));
//      shiftMul *= (1.0f / (1 << (15 + 12 + 16)));
// 0x8227A360
const float Xas1Dec::sShiftMulLut[13] =
{
    4.65661287307739260000e-010f,
    2.32830643653869630000e-010f,
    1.16415321826934810000e-010f,
    5.82076609134674070000e-011f,
    2.91038304567337040000e-011f,
    1.45519152283668520000e-011f,
    7.27595761418342590000e-012f,
    3.63797880709171300000e-012f,
    1.81898940354585650000e-012f,
    9.09494701772928240000e-013f,
    4.54747350886464120000e-013f,
    2.27373675443232060000e-013f,
    1.13686837721616030000e-013f
};

/**
  \brief Decodes the 30 interleaved data samples of each of the four blocks of a group.
  \param pSrc      The group's data bytes (one byte of each block per step, two samples per byte).
  \param pDst      Where block 0's third sample goes (blocks are SAMPLES_PER_BLOCK apart; the two samples before
                   each are its history).
  \param shiftMul  Per block: the scale of its 4-bit samples.
  \param f0        Per block: the first filter coefficient.
  \param f1        Per block: the second filter coefficient.
*/
// 0x8314B478
__forceinline void Decode30Samples(unsigned char *pSrc, float *pDst, float shiftMul[], float f0[], float f1[])
{
    // Decode 30 samples from interleaved pSrc XAS data bytes.
    for (int i = 0; i < 15; ++i)
    {
        // Note we can't use the static const defines in here as this function is not a member of the
        // class as we are forcing it to be inline.
        for (int block = 0; block < 4 /*BLOCKS_PER_GROUP*/; block++)
        {
            // Convert sample 0 and 1 from 4-bit unsigned values to 32-bit full range signed integers.
            int s0 = pSrc[block] >> 4;
            int s1 = pSrc[block] << 28;
            s0 <<= 28;

            // Convert to float and multiply by shift value, which includes normalization to -1/1
            float s0Shifted = s0 * shiftMul[block];
            float s1Shifted = s1 * shiftMul[block];

            float *pTempDst = pDst + block * 32 /*SAMPLES_PER_BLOCK*/;
            pTempDst[0] = s0Shifted + (f0[block] * pTempDst[-1]) + (f1[block] * pTempDst[-2]);
            pTempDst[1] = s1Shifted + (f0[block] * pTempDst[0]) + (f1[block] * pTempDst[-1]);
        }

        pDst += 2;
        pSrc += 4 /*BLOCKS_PER_GROUP*/;
    }
}

/**
  \brief Decodes one group (DecoderDesc::pDecodeEvent): each channel's group of four blocks, after taking the next
         request when the current one is used up (skipping whole groups of its decoder skip, and the rest of it
         after decoding).
  \param pDecoder       The decoder instance (an Xas1Dec).
  \param pSampleBuffer  Receives the samples, one channel buffer per channel.
  \param numSamples     Unused: a whole group is always decoded.
  \return               The samples produced per channel.
*/
// 0x83170560
int Xas1Dec::DecodeEvent(Decoder *pDecoder, SampleBuffer *pSampleBuffer, int /*numSamples*/)
{
    Xas1Dec *pThis = static_cast<Xas1Dec *>(pDecoder);
    int skipRemaining = 0;

    // Check if we have to retrieve the next decode request.
    if (pThis->mRemainingSamples <= 0)
    {
        RequestDesc *pRequestDesc = pThis->GetCurrentRequestDesc();

        if (pRequestDesc->feedType == Decoder::FEEDTYPE_NEW)
            pThis->Reset();

        // Grab the pointer to the sample data.
        pThis->mpEncodedSample = static_cast<unsigned char *>(pRequestDesc->pSrc);

        // calculate the number of block groups to skip
        int groupsSkipped = pRequestDesc->decoderSkip / SAMPLES_PER_GROUP;
        pThis->mpEncodedSample += groupsSkipped * BYTES_PER_GROUP * static_cast<int>(pThis->GetChannels());

        // the remaining number of samples will be skipped after decoding occurs
        skipRemaining = pRequestDesc->decoderSkip - groupsSkipped * SAMPLES_PER_GROUP;

        pThis->mRemainingSamples = pRequestDesc->numSamples - pRequestDesc->decoderSkip;
    }

    // Current design: all headers are grouped up front, then source bytes are interleaved
    // | Head0 | Head1 | Head2 | Head3 | A0 B0 C0 D0 | A1 B1 C1 D1 |... | A14 B14 C14 D14 |

    unsigned int numChannels = pThis->GetChannels();

    for (unsigned int chan = 0; chan < numChannels; chan++)
    {
        // Obtain the channel buffer to write decoded data into.
        float *pDstBegin = pSampleBuffer->LockChannel(chan);

        // Decode one channel of an XAS1 group.
        pThis->DecodeChannel(pThis->mpEncodedSample, pDstBegin);

        // advance to the next channel's group
        pThis->mpEncodedSample += BYTES_PER_GROUP;

        // left justify the produced output in the sample buffers per channel
        if (0 < skipRemaining)
        {
            int usableSamples = SAMPLES_PER_GROUP - skipRemaining;
            memmove(pDstBegin, pDstBegin + skipRemaining, usableSamples * sizeof(float));
        }

        // We are done writing to the channel buffer, remove the lock we have on it.
        pSampleBuffer->UnlockChannel(chan);
    }

    int samplesProduced = SAMPLES_PER_GROUP;
    if (0 < skipRemaining)
    {
        samplesProduced -= skipRemaining;
    }

    pThis->mRemainingSamples -= samplesProduced;

    // We will always decode one entire block.
    // The decoder base class will determine if the block was partial and clamp if needed.
    return samplesProduced;
}

/**
  \brief Decodes one channel's group: the four block headers (filter, scale and the two 12-bit history samples
         each), then the blocks' data samples.
  \param pSrc  The channel's group.
  \param pDst  Receives SAMPLES_PER_GROUP samples (block after block).
*/
// 0x8314B688
void Xas1Dec::DecodeChannel(unsigned char *pSrc, float *pDst)
{
    float f0[BLOCKS_PER_GROUP];
    float f1[BLOCKS_PER_GROUP];
    float shiftMul[BLOCKS_PER_GROUP];
    float interleavedDst[2 * BLOCKS_PER_GROUP];
    float *pInterleavedDst = interleavedDst;

    for (int block = 0; block < BLOCKS_PER_GROUP; block++)
    {
        // Decode header and the 2 12-bit PCM samples which are re-used for the 2 history samples.
        int filt = pSrc[0] & 0x0f;

        f0[block] = sFilterPairs[filt][0];
        f1[block] = sFilterPairs[filt][1];
        pInterleavedDst[block] = static_cast<float>((pSrc[0] & 0xf0) +
            (static_cast<signed char>(pSrc[1]) << 8)) * (1.0f / 32768.0f);
        pDst[block * SAMPLES_PER_BLOCK] = pInterleavedDst[block];

        int shift = pSrc[2] & 0x0f;

        shiftMul[block] = sShiftMulLut[shift];
        pInterleavedDst[block + BLOCKS_PER_GROUP] = static_cast<float>((pSrc[2] & 0xf0) +
            (static_cast<signed char>(pSrc[3]) << 8)) * (1.0f / 32768.0f);
        pDst[block * SAMPLES_PER_BLOCK + 1] = pInterleavedDst[block + BLOCKS_PER_GROUP];

        // 4 bytes per header
        pSrc += 4;
    }

    // pDst pointing to where decoded samples should go next
    pDst += 2;

    Decode30Samples(pSrc, pDst, shiftMul, f0, f1);
}

} // namespace core
} // namespace audio
} // namespace rw

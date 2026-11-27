// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Xas1Enc, the encoder to EA XAS version 1 ADPCM data: registration record, predictor
/// coefficients, creation, block encoding, Encode and Flush.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB names encxas1.cpp (rwaudiocore 4.04.00); the code follows EAAudioCore's encxas1.cpp where this
/// version matches it. The 3.02 EncodeBlock differs from the newer one: it does not clip the scaled samples to
/// +/-30718, it clamps the rounded seed samples to 0x7FF0 and the peak error to 16 bits instead, and it keeps the
/// scaled samples of each tried predictor in their own row.

#include <string.h>
#include "rw/audio/core/encoders/encxas1.h"
#include "rw/audio/core/system.h"
#include "../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/// Absolute value (as EAAudioCore's encxas1.cpp).
#define EAAUDIOCORE_ABS(val) ((val) > 0 ? (val) : (-(val)))

/// Registration record of the encoder (EncoderRegistry): no latency, no seek data, seekable.
EncoderDesc Xas1Enc::sEncoderDesc =
{
    GUID,
    CreateInstance,
    0,
    // max latency
    0,
    // seek data version
    0,
    // seeking support
    true
};

/**
  \brief Returns the encoder's registration record.
*/
// 0x8315AE18
EncoderDesc *Xas1Enc::GetEncoderDesc()
{
    return &sEncoderDesc;
}

/// Coefficients of the four second order predictors, applied to the previous and the one before (as XasDec's).
const float Xas1Enc::sFilterPairs[4][2] =
{
    { 0.0f,         0.0f       },
    { -0.9375f,     0.0f       },
    { -1.796875f,   0.8125f    },
    { -1.53125f,    0.859375f  }
};

/**
  \brief Creates an encoder instance (EncoderDesc::CreateInstance).
  \param numChannels  Number of interleaved channels.
  \param sampleRate   Sample rate in Hz.
  \param pSystem      The system whose allocator is used.
  \return             The encoder, or NULL when out of memory.
*/
// 0x83181298
Encoder *Xas1Enc::CreateInstance(int numChannels, int sampleRate, System *pSystem)
{
    Xas1Enc *pThis;
    pSystem->New2(&pThis, 0);

    if (!pThis)
        return 0;

    // VBR and CBR do not matter in this encoder.
    float ratio = static_cast<float>(XAS_BLOCKBYTES) / static_cast<float>(XAS_BLOCKSAMPLES);

    pThis->mAverageDataRate = ratio * static_cast<float>(sampleRate * numChannels);
    pThis->mVbrQuality = 0.0f;
    pThis->mCbrRate = 4000;
    pThis->mResidualSamples = 0;

    return pThis;
}

/**
  \brief Rearranges one channel's four encoded mini blocks for the decoder: the four 4-byte headers first, then the
  data bytes interleaved (byte i of each mini block in turn).
  \param pSrcBlock  The four mini blocks, one after the other (XAS_BLOCKBYTES).
  \param pDstBlock  Receives the interleaved block (XAS_BLOCKBYTES).
*/
// 0x8315AE28
void Xas1Enc::CustomInterleaveXAS(unsigned char *pSrcBlock, unsigned char *pDstBlock)
{
    // | Head0 | Head1 | Head2 | Head3 | A0 B0 C0 D0 | A1 B1 C1 D1 | ... | A14 B14 C14 D14 |

    // Group the headers.
    for (int i = 0; i < XAS_MINIBLOCKGROUP; i++)
        MemCpy(pDstBlock + (i * 4), pSrcBlock + (i * XAS_MINIBLOCKBYTES), 4);

    // Interleave the data bytes.
    unsigned char *pSrc = pSrcBlock + 4;
    unsigned char *pDst = pDstBlock + (XAS_MINIBLOCKGROUP * 4);
    for (int i = 0; i < XAS_MINIBLOCKDATABYTES; i++)
    {
        for (int j = 0; j < XAS_MINIBLOCKGROUP; j++)
            pDst[j] = pSrc[i + j * XAS_MINIBLOCKBYTES];

        pDst += XAS_MINIBLOCKGROUP;
    }
}

/**
  \brief Encodes one block (XAS_BLOCKSAMPLES samples per channel) into XAS_BLOCKBYTES bytes per channel. Each
  32-sample mini block keeps its first two samples (rounded to 12 bits) in its header as the predictor seed, picks
  the predictor with the smallest peak error over the other 30 samples, derives a shift from that peak and
  quantizes the prediction dstarr to 4 bits.
  \param src       Interleaved source samples.
  \param dest      Receives the encoded blocks, one per channel.
  \param channels  Number of interleaved channels.
*/
// 0x8315AEB8
void Xas1Enc::EncodeBlock(float *src, unsigned char *dest, int channels)
{
    // dstarr keeps the scaled samples once per tried predictor (the quantizer reads the chosen one's row).
    float dstarr[4][XAS_MINIBLOCKSAMPLES - 2];
    float maxerror[4];
    unsigned char encodedBlocks[XAS_BLOCKBYTES];
    int filter = 0;
    unsigned char *pTempDest = dest;

    for (int chan = 0; chan < channels; chan++)
    {
        unsigned char *pBlockGroup = encodedBlocks;
        float *pTempSrc = src;

        for (int semiblock = 0; semiblock < XAS_MINIBLOCKGROUP; semiblock++)
        {
            float minError = 1e9f;
            int i;
            int j;

            // Round the first two samples to 12 bits, but shifted left by 4. The +8 rounds -8..+7 to zero.
            int s2 = static_cast<int>(pTempSrc[chan] * 32767.0f + 8.0f) & ~0xF;
            int s1 = static_cast<int>(pTempSrc[channels + chan] * 32767.0f + 8.0f) & ~0xF;

            if (s2 > 0x7FF0)
                s2 = 0x7FF0;
            if (s1 > 0x7FF0)
                s1 = 0x7FF0;

            float *pSamples = pTempSrc + 2 * channels + chan;

            // Find the best predictor (the one with the smallest maximum error).
            for (j = 0; j < 4; j++)
            {
                int smp1 = s1;
                int smp2 = s2;

                maxerror[j] = 0.0f;

                for (i = 0; i < XAS_MINIBLOCKSAMPLES - 2; i++)
                {
                    dstarr[j][i] = pSamples[i * channels] * 32767.0f;

                    // The error signal: the input minus its prediction.
                    float sample = sFilterPairs[j][0] * smp1 + sFilterPairs[j][1] * smp2
                        + pSamples[i * channels] * 32767.0f;
                    float absError = EAAUDIOCORE_ABS(sample);

                    if (maxerror[j] < absError)
                        maxerror[j] = absError;

                    smp2 = smp1;
                    smp1 = static_cast<int>(pSamples[i * channels] * 32767.0f);
                }

                if (minError > maxerror[j])
                {
                    minError = maxerror[j];
                    filter = j;
                }

                if (j == 0 && maxerror[0] <= 7.0f)
                {
                    filter = 0;
                    break;
                }
            }

            pTempSrc += XAS_MINIBLOCKSAMPLES * channels;

            // The shift comes from the peak error, the largest value to encode.
            int peak = static_cast<int>(maxerror[filter]);
            if (peak > 0x7FFF)
                peak = 0x7FFF;
            else if (peak < -0x8000)
                peak = -0x8000;

            // Find the msb. Adding bit >> 3 compensates for the 0x800 rounding added when quantizing.
            int shift;
            int bit = 1 << 14;
            for (shift = 0; shift < 12; shift++, bit >>= 1)
            {
                if ((peak + (bit >> 3)) & bit)
                    break;
            }

            // Seed the encoder with what the decoder will see.
            float d2 = static_cast<float>(s2);
            float d1 = static_cast<float>(s1);

            s2 |= filter;
            s1 |= shift;

            pBlockGroup[0] = static_cast<unsigned char>(s2);
            pBlockGroup[1] = static_cast<unsigned char>(s2 >> 8);
            pBlockGroup[2] = static_cast<unsigned char>(s1);
            pBlockGroup[3] = static_cast<unsigned char>(s1 >> 8);
            pBlockGroup += 4;

            // Quantize.
            for (i = 0; i < XAS_MINIBLOCKSAMPLES - 2; ++i)
            {
                float output = dstarr[filter][i] + sFilterPairs[filter][0] * d1 + sFilterPairs[filter][1] * d2;
                int quantized = (static_cast<int>(output * (1L << shift)) + 0x800) & ~0xFFF;

                if (quantized > 0x7FFF)
                    quantized = 0x7FFF;
                else if (quantized < -0x8000)
                    quantized = -0x8000;

                if (i & 1)
                {
                    *pBlockGroup |= (quantized >> 12) & 0x0F;
                    ++pBlockGroup;
                }
                else
                {
                    *pBlockGroup = static_cast<unsigned char>((quantized >> 8) & 0xF0);
                }

                float decoded = static_cast<float>(quantized >> shift);
                float diff = decoded - (sFilterPairs[filter][0] * d1 + sFilterPairs[filter][1] * d2);
                d2 = d1;
                d1 = diff;
            }
        }

        // Arrange the block group the way the decoder reads it.
        CustomInterleaveXAS(encodedBlocks, pTempDest);
        pTempDest += XAS_BLOCKBYTES;
    }
}

/**
  \brief Encodes interleaved float samples in whole blocks: a residue left by the previous call is completed and
  encoded first, then whole blocks straight from the source, and what is left is kept as the new residue.
  \param pSrc            Interleaved source samples.
  \param pDst            Receives the encoded data.
  \param numSamplesIn    Number of samples per channel.
  \param pBytesEncoded   Receives the number of bytes written.
  \param pSeekData       Not used.
  \param pSeekDataBytes  Receives 0 (no private seek data), if not NULL.
  \return                Number of samples per channel encoded.
*/
// 0x8315BB48
int Xas1Enc::Encode(float *pSrc, unsigned char *pDst, int numSamplesIn, int *pBytesEncoded, void *,
                    int *pSeekDataBytes)
{
    int framesEncoded = 0;
    *pBytesEncoded = 0;

    // Complete the residue from the previous call to one block and encode it.
    if (mResidualSamples)
    {
        int framesForResidue = XAS_BLOCKSAMPLES - mResidualSamples;
        if (numSamplesIn < framesForResidue)
            framesForResidue = numSamplesIn;

        memcpy(mResidueBuffer + (mResidualSamples * GetChannels()), pSrc,
            framesForResidue * GetChannels() * sizeof(float));
        pSrc += framesForResidue * GetChannels();
        mResidualSamples += framesForResidue;
        numSamplesIn -= framesForResidue;

        if (mResidualSamples == XAS_BLOCKSAMPLES)
        {
            EncodeBlock(mResidueBuffer, pDst, GetChannels());
            pDst += XAS_BLOCKBYTES * GetChannels();
            framesEncoded += XAS_BLOCKSAMPLES;
            *pBytesEncoded += XAS_BLOCKBYTES * GetChannels();
            mResidualSamples = 0;
        }
    }

    // Encode whole blocks only.
    int multiples = numSamplesIn / XAS_BLOCKSAMPLES;
    for (int i = 0; i < multiples; i++)
    {
        EncodeBlock(pSrc, pDst, GetChannels());
        pSrc += XAS_BLOCKSAMPLES * GetChannels();
        pDst += XAS_BLOCKBYTES * GetChannels();
        framesEncoded += XAS_BLOCKSAMPLES;
        numSamplesIn -= XAS_BLOCKSAMPLES;
        *pBytesEncoded += XAS_BLOCKBYTES * GetChannels();
    }

    // Keep the rest as the new residue.
    if (numSamplesIn)
    {
        mResidualSamples = numSamplesIn;
        memcpy(mResidueBuffer, pSrc, mResidualSamples * GetChannels() * sizeof(float));
    }

    // This codec does not produce private seek data.
    if (pSeekDataBytes)
        *pSeekDataBytes = 0;

    return framesEncoded;
}

/**
  \brief Encodes the residue, padded to a whole block with its last sample frame.
  \param pDst            Receives the encoded data.
  \param pBytesEncoded   Receives the number of bytes written.
  \param pSeekData       Not used.
  \param pSeekDataBytes  Receives 0 (no private seek data), if not NULL.
  \return                Number of samples per channel the residue had (0 when there was none).
*/
// 0x8315BCA8
int Xas1Enc::Flush(unsigned char *pDst, int *pBytesEncoded, void *, int *pSeekDataBytes)
{
    if ((mResidualSamples > 0) && (mResidualSamples < XAS_BLOCKSAMPLES))
    {
        // Pad the rest of the residue with the last sample frame.
        int frames = mResidualSamples;
        float *pSrc = mResidueBuffer;
        float *pPadSrc = pSrc + ((mResidualSamples - 1) * GetChannels());
        float *pPadLocation = pPadSrc + GetChannels();

        for (int j = mResidualSamples; j < XAS_BLOCKSAMPLES; j++)
        {
            for (int k = 0; k < GetChannels(); k++)
            {
                *pPadLocation = pPadSrc[k];
                pPadLocation++;
            }
        }

        EncodeBlock(pSrc, pDst, GetChannels());
        mResidualSamples = 0;
        *pBytesEncoded = XAS_BLOCKBYTES * GetChannels();

        // This codec does not produce private seek data.
        if (pSeekDataBytes)
            *pSeekDataBytes = 0;

        return frames;
    }

    // Nothing to flush.
    *pBytesEncoded = 0;

    if (pSeekDataBytes)
        *pSeekDataBytes = 0;

    return 0;
}

} // namespace core
} // namespace audio
} // namespace rw

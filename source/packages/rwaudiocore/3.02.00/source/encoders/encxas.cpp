// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::XasEnc, the encoder to EA XAS (version 0) ADPCM data: storage of its constants, registration
/// record, predictor coefficients, creation, block encoding, Encode and Flush.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// No reference names this file (UNPROVEN: the XasEnc code sits between encpcm16big.cpp's and encxas1.cpp's in the
/// alphabetical emission runs, and its registration record between theirs in .data); the code follows Xas1Enc's.
/// RegisterAllEncoders does not register this encoder.

#include <string.h>
#include "rw/audio/core/encoders/encxas.h"
#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

/// Absolute value (as EAAudioCore's encxas1.cpp).
#define EAAUDIOCORE_ABS(val) ((val) > 0 ? (val) : (-(val)))

// Storage of the in-class constants (BB_runtime.rwaudiocore.obj in the map, .rdata 0x8229FB60..0x8229FB65; no code
// reads them).
const unsigned int XasEnc::GUID;
const unsigned char XasEnc::XAS_BLOCKSAMPLES;
const unsigned char XasEnc::XAS_BLOCKBYTES;

/// Registration record of the encoder: no latency, no seek data, not seekable.
EncoderDesc XasEnc::sEncoderDesc =
{
    GUID,
    CreateInstance,
    0,
    // max latency
    0,
    // seek data version
    0,
    // seeking support
    false
};

/**
  \brief Returns the encoder's registration record.
*/
// 0x83159FE8
EncoderDesc *XasEnc::GetEncoderDesc()
{
    return &sEncoderDesc;
}

/// Coefficients of the four second order predictors, applied to the previous and the one before (as XasDec's).
const float XasEnc::sFilterPairs[4][2] =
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
// 0x831811D8
Encoder *XasEnc::CreateInstance(int numChannels, int sampleRate, System *pSystem)
{
    XasEnc *pThis;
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
  \brief Encodes one block (XAS_BLOCKSAMPLES samples per channel) into XAS_BLOCKBYTES bytes per channel, the
  channels interleaved: first every channel's 16-bit first seed (with the predictor index in its low bits), then
  every channel's second seed (with the shift), then the data bytes, one per channel in turn. The first two samples,
  rounded to 12 bits, seed the predictors; the predictor with the smallest peak error over the other 30 samples is
  used, a shift is derived from that peak and the prediction dstarr are quantized to 4 bits.
  \param src       Interleaved source samples.
  \param dest      Receives the encoded block.
  \param channels  Number of interleaved channels.
*/
// 0x83159FF8
void XasEnc::EncodeBlock(float *src, unsigned char *dest, int channels)
{
    float maxerror[4];
    float dstarr[4][XAS_BLOCKSAMPLES - 2];
    int filter = 0;

    for (int chan = 0; chan < channels; chan++)
    {
        float minError = 1e9f;
        float d1 = 0.0f;
        float d2 = 0.0f;
        int i;
        int j;

        // Round the first two samples to 12 bits, but shifted left by 4. The +8 rounds -8..+7 to zero.
        int s2 = static_cast<int>(src[chan] * 32767.0f + 8.0f) & ~0xF;
        int s1 = static_cast<int>(src[channels + chan] * 32767.0f + 8.0f) & ~0xF;

        if (s2 > 0x7FF0)
            s2 = 0x7FF0;
        if (s1 > 0x7FF0)
            s1 = 0x7FF0;

        float *pSamples = src + 2 * channels + chan;

        // Find the best predictor (the one with the smallest maximum error).
        for (j = 0; j < 4; j++)
        {
            int smp1 = s1;
            int smp2 = s2;

            maxerror[j] = 0.0f;

            for (i = 0; i < XAS_BLOCKSAMPLES - 2; i++)
            {
                float sample = pSamples[i * channels] * 32767.0f;

                // The error signal: the input minus its prediction.
                dstarr[j][i] = sFilterPairs[j][0] * smp1 + sFilterPairs[j][1] * smp2 + sample;
                float absError = EAAUDIOCORE_ABS(dstarr[j][i]);

                if (maxerror[j] < absError)
                    maxerror[j] = absError;

                smp2 = smp1;
                smp1 = static_cast<int>(sample);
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

        s2 |= filter;
        s1 |= shift;

        unsigned char *pHeader = dest + 2 * chan;
        pHeader[0] = static_cast<unsigned char>(s2);
        pHeader[1] = static_cast<unsigned char>(s2 >> 8);
        pHeader += 2 * channels;
        pHeader[0] = static_cast<unsigned char>(s1);
        pHeader[1] = static_cast<unsigned char>(s1 >> 8);

        // Quantize the dstarr, starting from a zero history (unlike Xas1Enc, which seeds it with the header samples).
        unsigned char *pData = dest + 4 * channels + chan;
        for (i = 0; i < XAS_BLOCKSAMPLES - 2; ++i)
        {
            float prediction = sFilterPairs[filter][0] * d1 + sFilterPairs[filter][1] * d2;
            float output = prediction + dstarr[filter][i];
            int quantized = (static_cast<int>(output * (1L << shift)) + 0x800) & ~0xFFF;

            if (quantized > 0x7FFF)
                quantized = 0x7FFF;
            else if (quantized < -0x8000)
                quantized = -0x8000;

            if (i & 1)
            {
                *pData |= (quantized >> 12) & 0x0F;
                pData += channels;
            }
            else
            {
                *pData = static_cast<unsigned char>((quantized >> 8) & 0xF0);
            }

            float decoded = static_cast<float>(quantized >> shift);
            d2 = d1;
            d1 = decoded - prediction;
        }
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
// 0x8315ABD8
int XasEnc::Encode(float *pSrc, unsigned char *pDst, int numSamplesIn, int *pBytesEncoded, void *,
                   int *pSeekDataBytes)
{
    // This codec does not produce private seek data.
    if (pSeekDataBytes)
        *pSeekDataBytes = 0;

    *pBytesEncoded = 0;
    int framesEncoded = 0;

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
// 0x8315AD38
int XasEnc::Flush(unsigned char *pDst, int *pBytesEncoded, void *, int *pSeekDataBytes)
{
    // This codec does not produce private seek data.
    if (pSeekDataBytes)
        *pSeekDataBytes = 0;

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
        return frames;
    }

    // Nothing to flush. Binary bug, kept: pSeekDataBytes is written without the NULL test.
    *pBytesEncoded = 0;
    *pSeekDataBytes = 0;
    return 0;
}

} // namespace core
} // namespace audio
} // namespace rw

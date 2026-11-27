// (c) Electronic Arts. All Rights Reserved.

/// \file
/// XasDec, the decoder of EA XAS (version 0) ADPCM data: registration record, instance set-up and decoding of one
/// interleaved 32-sample block per channel and call.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// Skate 2 and Skate It put every function here (rwaudiocore 4.04.00: GetDecoderDesc :32, CreateInstanceEvent :73,
/// Reset :87, DecodeEvent :93; definitions in that order). EAAudioCore dropped this decoder; the code follows its
/// Xas1Dec (same tables and sample filter), the block layout comes from the binary. This version does not apply
/// the request's decoder skip.

#include "rw/audio/core/decoders/decxas.h"
#include "rw/audio/core/samplebuffer.h"

namespace rw {
namespace audio {
namespace core {

/// Registration record of the decoder (DecoderRegistry).
DecoderDesc XasDec::sDecoderDesc =
{
    GetSize,
    CreateInstanceEvent,
    // ReleaseEvent
    0,
    DecodeEvent,
    // Link node
    0,
    GUID,
    // SampleBuffer max block size
    XAS_BLOCKSAMPLES
};

/// Filter coefficient pairs, indexed by a block header's filter number.
// 0x8227A2EC
const float XasDec::sFilterPairs[4][2] =
{
    { 0.0f,         0.0f        },
    { 0.9375f,      0.0f        },
    { 1.796875f,    -0.8125f    },
    { 1.53125f,     -0.859375f  }
};

/// Scale of the 4-bit samples (shifted into the top of a 32-bit int) per header shift value:
/// (1 << (12 - shift)) / (1 << (15 + 12 + 16)).
// 0x8227A30C
const float XasDec::sShiftMulLut[13] =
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
  \brief Returns the decoder's registration record.
*/
// 0x8314B430
DecoderDesc *XasDec::GetDecoderDesc()
{
    return &sDecoderDesc;
}

/**
  \brief Sets up a decoder instance (DecoderDesc::pCreateInstanceEvent).
  \param pDecoder  The decoder instance (an XasDec).
  \return          true.
*/
// 0x83170188
bool XasDec::CreateInstanceEvent(Decoder *pDecoder)
{
    XasDec *pThis = static_cast<XasDec *>(pDecoder);

    pThis->Reset();

    return true;
}

/**
  \brief Forgets the current request: no samples left, no source data.
*/
// 0x8314B440
void XasDec::Reset()
{
    mRemainingSamples = 0;
    mpEncodedSample = 0;
}

/**
  \brief Decodes one block (DecoderDesc::pDecodeEvent), after taking the next request when the current one is used
         up. A block holds, for all channels interleaved: the first header words (filter and first history sample),
         the second header words (shift and second history sample), then 15 data bytes per channel (two 4-bit
         samples each), XAS_BLOCKBYTES bytes per channel in all.
  \param pDecoder       The decoder instance (an XasDec).
  \param pSampleBuffer  Receives the samples, one channel buffer per channel.
  \param numSamples     Unused: a whole block is always decoded.
  \return               XAS_BLOCKSAMPLES.
*/
// 0x831701A0
int XasDec::DecodeEvent(Decoder *pDecoder, SampleBuffer *pSampleBuffer, int /*numSamples*/)
{
    XasDec *pThis = static_cast<XasDec *>(pDecoder);

    // Check if we have to retrieve the next decode request.
    if (pThis->mRemainingSamples <= 0)
    {
        RequestDesc *pRequestDesc = pThis->GetCurrentRequestDesc();

        if (pRequestDesc->feedType == Decoder::FEEDTYPE_NEW)
            pThis->Reset();

        // Grab the pointer to the sample data and the number of samples.
        pThis->mpEncodedSample = static_cast<unsigned char *>(pRequestDesc->pSrc);
        pThis->mRemainingSamples = pRequestDesc->numSamples;
    }

    unsigned int numChannels = pThis->GetChannels();

    for (unsigned int chan = 0; chan < numChannels; chan++)
    {
        float *pDst = pSampleBuffer->LockChannel(chan);
        unsigned char *pBlock = pThis->mpEncodedSample;
        unsigned char *pSecondHeaders = pBlock + numChannels * 2;
        unsigned char *pData = pSecondHeaders + numChannels * 2;

        // First header word: filter number and the first 12-bit PCM sample, which is the first history sample.
        unsigned char *pHeader = pBlock + chan * 2;
        int filt = pHeader[0] & 0x0f;
        float f0 = sFilterPairs[filt][0];
        float f1 = sFilterPairs[filt][1];
        *pDst++ = static_cast<float>((pHeader[0] & 0xf0) + (static_cast<signed char>(pHeader[1]) << 8)) *
            (1.0f / 32768.0f);

        // Second header word: shift value and the second history sample.
        pHeader = pSecondHeaders + chan * 2;
        int shift = pHeader[0] & 0x0f;
        float shiftMul = sShiftMulLut[shift];
        *pDst++ = static_cast<float>((pHeader[0] & 0xf0) + (static_cast<signed char>(pHeader[1]) << 8)) *
            (1.0f / 32768.0f);

        // The data bytes of all channels are interleaved after the headers. Each sample is stored before the next
        // one reads it back through pDst[-1] (the binary reloads the history from memory).
        unsigned char *pSrc = pData + chan;
        for (int i = 0; i < 15; ++i)
        {
            // Convert sample 0 and 1 from 4-bit unsigned values to 32-bit full range signed integers.
            int s0 = pSrc[0] >> 4;
            int s1 = pSrc[0] << 28;
            s0 <<= 28;

            // Convert to float, multiply by the shift value (which includes normalization to -1/1) and filter.
            float s0Shifted = s0 * shiftMul;
            float s1Shifted = s1 * shiftMul;
            *pDst = s0Shifted + (f1 * pDst[-2]) + (f0 * pDst[-1]);
            pDst++;
            *pDst = (f1 * pDst[-2]) + (f0 * pDst[-1]) + s1Shifted;
            pDst++;

            pSrc += numChannels;
        }

        pSampleBuffer->UnlockChannel(chan);
    }

    // Advance to the next block.
    pThis->mpEncodedSample += XAS_BLOCKBYTES * numChannels;
    pThis->mRemainingSamples -= XAS_BLOCKSAMPLES;

    return XAS_BLOCKSAMPLES;
}

} // namespace core
} // namespace audio
} // namespace rw

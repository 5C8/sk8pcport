// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EaLayer3Dec, the EA Layer 3 (3.0) decoder: registration record, instance set-up and release, and decoding through
/// the HELPER_CEALayer3DecF it keeps behind itself in its instance block.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// Skate 2 and Skate It put every function here (rwaudiocore 4.04.00: GetDecoderDesc :35, GetSize :41,
/// CreateInstanceEvent :53, ReleaseEvent :72, Reset :84, DecodeEvent :93; definitions in that order). Names of the
/// locals are reconstructions.

#include "rw/audio/core/decoders/decealayer3.h"
#include "rw/audio/core/private/coda_ealayer30.h"
#include "rw/audio/core/samplebuffer.h"
#include "../../cmn/scalesamples.h"

#include <new>

namespace rw {
namespace audio {
namespace core {

/// Registration record of the decoder (DecoderRegistry).
DecoderDesc EaLayer3Dec::sDecoderDesc =
{
    GetSize,
    CreateInstanceEvent,
    ReleaseEvent,
    DecodeEvent,
    // Link node
    0,
    GUID,
    // SampleBuffer max block size
    EALAYER3_BLOCKSAMPLES
};

/**
  \brief Returns the decoder's registration record.
*/
// 0x8314BB48
DecoderDesc *EaLayer3Dec::GetDecoderDesc()
{
    return &sDecoderDesc;
}

/**
  \brief Instance size and alignment of the decoder (DecoderDesc::pGetSize): the decoder followed by its helper
         decoder.
  \param numChannels  Number of channels (unused).
  \param pAlignment   Receives the alignment of the instance.
  \return             The instance size.
*/
// 0x83170670
unsigned int EaLayer3Dec::GetSize(unsigned int /*numChannels*/, unsigned int *pAlignment)
{
    *pAlignment = 16;
    return sizeof(EaLayer3Dec) + sizeof(HELPER_CEALayer3DecF);
}

/**
  \brief Sets up a decoder instance (DecoderDesc::pCreateInstanceEvent): constructs the helper decoder in place,
         8-byte aligned behind the decoder.
  \param pDecoder  The decoder instance (an EaLayer3Dec).
  \return          true.
*/
// 0x8317FF08
bool EaLayer3Dec::CreateInstanceEvent(Decoder *pDecoder)
{
    EaLayer3Dec *pThis = static_cast<EaLayer3Dec *>(pDecoder);

    pThis->mRemainingSamples = 0;
    pThis->mpEncodedSample = 0;
    unsigned char *pHelperMemory =
        reinterpret_cast<unsigned char *>((reinterpret_cast<unsigned int>(pThis + 1) + 7) & ~7u);
    pThis->mpHelperDecoder = pHelperMemory;
    pThis->mpHelperDecoder = new (pHelperMemory) HELPER_CEALayer3DecF;

    return true;
}

/**
  \brief Releases a decoder instance (DecoderDesc::pReleaseEvent): destroys the helper decoder, which frees what
         it allocated.
  \param pDecoder  The decoder instance (an EaLayer3Dec).
*/
// 0x831962C0
void EaLayer3Dec::ReleaseEvent(Decoder *pDecoder)
{
    EaLayer3Dec *pThis = static_cast<EaLayer3Dec *>(pDecoder);

    static_cast<HELPER_CEALayer3DecF *>(pThis->mpHelperDecoder)->~HELPER_CEALayer3DecF();
}

/**
  \brief Forgets the current request and resets the helper decoder.
*/
// 0x83170680
void EaLayer3Dec::Reset()
{
    HELPER_CEALayer3DecF *pHelperDecoder = static_cast<HELPER_CEALayer3DecF *>(mpHelperDecoder);

    mRemainingSamples = 0;
    mpEncodedSample = 0;
    pHelperDecoder->Reset();
}

/**
  \brief Decodes samples (DecoderDesc::pDecodeEvent): feeds the next request to the helper decoder when the current
         one is used up, then decodes until it produces samples and scales them from the 16-bit range to -1 .. 1.
  \param pDecoder       The decoder instance (an EaLayer3Dec).
  \param pSampleBuffer  Receives the samples, one channel buffer per channel.
  \param numSamples     Unused: the helper decodes whole granules.
  \return               The samples decoded per channel.
*/
// 0x83194C88
int EaLayer3Dec::DecodeEvent(Decoder *pDecoder, SampleBuffer *pSampleBuffer, int /*numSamples*/)
{
    EaLayer3Dec *pThis = static_cast<EaLayer3Dec *>(pDecoder);

    // Check if we have to retrieve the next decode request.
    if (pThis->mRemainingSamples <= 0)
    {
        RequestDesc *pRequestDesc = pThis->GetCurrentRequestDesc();

        if (pRequestDesc->feedType == Decoder::FEEDTYPE_NEW)
            pThis->Reset();

        pThis->mpEncodedSample = static_cast<unsigned char *>(pRequestDesc->pSrc);
        pThis->mRemainingSamples = pRequestDesc->numSamples;
        static_cast<HELPER_CEALayer3DecF *>(pThis->mpHelperDecoder)->Feed(pThis->mpEncodedSample,
            pThis->mRemainingSamples, pThis->GetChannels());
    }

    HELPER_CEALayer3DecF *pHelperDecoder = static_cast<HELPER_CEALayer3DecF *>(pThis->mpHelperDecoder);
    int samplesDecoded = 0;

    // A call may only consume header data; decode until samples come out.
    do
    {
        int bytesDecoded = pHelperDecoder->Decode(pSampleBuffer, &samplesDecoded);

        for (unsigned int channel = 0; channel < pThis->GetChannels(); channel++)
        {
            ScaleSamples(pSampleBuffer->LockChannel(channel), 1.0f / 32768.0f, samplesDecoded);
        }

        pThis->mpEncodedSample += bytesDecoded;
    } while (samplesDecoded <= 0);

    pThis->mRemainingSamples -= samplesDecoded;

    return samplesDecoded;
}

} // namespace core
} // namespace audio
} // namespace rw

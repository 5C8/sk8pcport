// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pcm16BigDec::DecodeEvent: converts big-endian (native) 16-bit PCM samples to float.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// Skate 2 and Skate It put DecodeEvent in decpcm16bigprocess.cpp (rwaudiocore 4.04.00); the code follows
/// EAAudioCore's decpcm16bigprocess.cpp without its later asset handles (the request carries a plain pointer here).
/// EAAudioCore's ConvertPCMToFloatUnVectorized helper is written out in the loop: the binary rereads the channel
/// count for every sample, which a by-value stride parameter would not.

#include "rw/audio/core/decoders/decpcm16big.h"
#include "rw/audio/core/samplebuffer.h"
#include "../extern/endian.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Decodes samples of the current request (DecoderDesc::pDecodeEvent), taking the next request when the
         current one is used up and skipping the request's decoder skip.
  \param pDecoder       The decoder instance (a Pcm16BigDec).
  \param pSampleBuffer  Receives the samples, one channel buffer per channel.
  \param numSamples     Samples per channel to decode.
  \return               numSamples.
*/
// 0x8317FCD8
int Pcm16BigDec::DecodeEvent(Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples)
{
    Pcm16BigDec *pThis = static_cast<Pcm16BigDec *>(pDecoder);

    // Check if we have to retrieve the next decode request.
    if (pThis->mRemainingSamples <= 0)
    {
        RequestDesc *pRequestDesc = pThis->GetCurrentRequestDesc();

        if (pRequestDesc->feedType == Decoder::FEEDTYPE_NEW)
            pThis->Reset();

        // Grab the pointer to the sample data and the number of samples.
        pThis->mpSrc = reinterpret_cast<unsigned int>(pRequestDesc->pSrc);
        pThis->mRemainingSamples = pRequestDesc->numSamples;

        // if we are seeking into this feed slot and this is the first decode
        if (pRequestDesc->decoderSkip)
        {
            // adjust state to skip the unwanted samples
            pThis->mRemainingSamples -= pRequestDesc->decoderSkip;
            pThis->mpSrc += pRequestDesc->decoderSkip * pThis->GetChannels() * sizeof(short);
        }
    }

    for (unsigned int channel = 0; channel < pThis->GetChannels(); channel++)
    {
        // Point to the first sample of an interleaved channel.
        short *pSrc = reinterpret_cast<short *>(pThis->mpSrc + (channel * sizeof(short)));

        // Obtain the channel buffer to write decoded data into.
        float *pDst = pSampleBuffer->LockChannel(channel);

        for (int sample = 0; sample < numSamples; sample++)
        {
            // Convert a sample to big endian if required (the native order here).
            short convertedSample;
            ENDIAN::PutB(convertedSample, *pSrc);
            pDst[sample] = static_cast<float>(convertedSample) * 0.000030517578125f;

            // Advance the interleaved source by the channel stride.
            pSrc += pThis->GetChannels();
        }

        // We are done writing to the channel buffer, remove the lock we have on it.
        pSampleBuffer->UnlockChannel(channel);
    }

    // Advance the pointer to the source data.
    pThis->mpSrc += numSamples * pThis->GetChannels() * sizeof(short);

    // Advance position in current request.
    pThis->mRemainingSamples -= numSamples;

    return numSamples;
}

} // namespace core
} // namespace audio
} // namespace rw

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pcm16LittleDec::DecodeEvent: converts little-endian 16-bit PCM samples to float.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// Skate 2 and Skate It put DecodeEvent in decpcm16littleprocess.cpp (rwaudiocore 4.04.00); the code follows
/// EAAudioCore's decpcm16littleprocess.cpp without its later asset handles. This version does not apply the
/// request's decoder skip.

#include "rw/audio/core/decoders/decpcm16little.h"
#include "rw/audio/core/samplebuffer.h"
#include "../extern/endian.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Decodes samples of the current request (DecoderDesc::pDecodeEvent), taking the next request when the
         current one is used up.
  \param pDecoder       The decoder instance (a Pcm16LittleDec).
  \param pSampleBuffer  Receives the samples, one channel buffer per channel.
  \param numSamples     Samples per channel to decode.
  \return               numSamples.
*/
// 0x8318B0B8
int Pcm16LittleDec::DecodeEvent(Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples)
{
    Pcm16LittleDec *pThis = static_cast<Pcm16LittleDec *>(pDecoder);

    // Check if we have to retrieve the next decode request.
    if (pThis->mRemainingSamples <= 0)
    {
        RequestDesc *pRequestDesc = pThis->GetCurrentRequestDesc();

        if (pRequestDesc->feedType == Decoder::FEEDTYPE_NEW)
            pThis->Reset();

        // Grab the pointer to the sample data and the number of samples.
        pThis->mpSrc = reinterpret_cast<unsigned int>(pRequestDesc->pSrc);
        pThis->mRemainingSamples = pRequestDesc->numSamples;
    }

    unsigned int numChannels = pThis->GetChannels();
    unsigned int pLoadedSrc = pThis->mpSrc;

    for (unsigned int channel = 0; channel < numChannels; channel++)
    {
        // Point to the first sample of an interleaved channel.
        short *pSrc = reinterpret_cast<short *>(pLoadedSrc + (channel * sizeof(short)));

        // Obtain the channel buffer to write decoded data into.
        float *pDst = pSampleBuffer->LockChannel(channel);

        for (int sample = 0; sample < numSamples; sample++)
        {
            // Convert a sample to big endian.
            short convertedSample;
            ENDIAN::PutL(convertedSample, *pSrc);
            pDst[sample] = static_cast<float>(convertedSample) * (1.0f / 32767.0f);

            // Advance the interleaved source by the channel stride.
            pSrc += numChannels;
        }

        // We are done writing to the channel buffer, remove the lock we have on it.
        pSampleBuffer->UnlockChannel(channel);
    }

    // Advance the pointer to the source data.
    pThis->mpSrc += numSamples * numChannels * sizeof(short);

    // Advance position in current request.
    pThis->mRemainingSamples -= numSamples;

    return numSamples;
}

} // namespace core
} // namespace audio
} // namespace rw

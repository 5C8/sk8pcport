// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::DecoderExtended: a Decoder for application code, decoding into the caller's 16-bit or float
/// buffers (one per channel, or interleaved) through its own SampleBuffer.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name is the Skate 2 PDB's (rwaudiocore 4.04.00 source\cmn\decoderextended.cpp, whose functions Skate 2
/// does not link); it fits both emission runs of the bulk unit's alphabetical order (after decoder.cpp and
/// cpuloadbalancer.cpp, before decoderprocess.cpp and decoderregistry.cpp). The order of the definitions within the
/// file (UNPROVEN) and the names of the locals are reconstructions.

#include "rw/audio/core/decoder.h"
#include "rw/audio/core/plugins/packetplayer.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/system.h"
#include "ibase.h"

namespace rw {
namespace audio {
namespace core {

/// Samples per channel of the DecoderExtended's SampleBuffer: the most one Decoder::Decode call produces.
enum
{
    DECODE_BUFFER_SAMPLES = 1024
};

/// Alignment of the SampleBuffer's sample storage in bytes.
enum
{
    DECODE_STORAGE_ALIGNMENT = 128
};

/**
  \brief Converts a float sample (-1 .. 1) to 16 bits, clamped.
  \param sample  The sample.
  \return        The 16-bit sample.
*/
// not in the binary (inlined into Decode(short *, int))
static inline short FloatToS16(float sample)
{
    float scaled = sample * 32768.0f;
    if (scaled > 32767.0f)
        return 32767;
    if (scaled < -32768.0f)
        return -32768;
    return static_cast<short>(scaled);
}

/**
  \brief Allocates a DecoderExtended with its SampleBuffer and the buffer's storage behind it (one allocation).
  \param pSystem      The audio core system.
  \param numChannels  Channels of the decoder.
  \return             The DecoderExtended.
*/
// 0x8316B858
DecoderExtended *DecoderExtended::CreateInstance(System *pSystem, unsigned int numChannels)
{
    unsigned int sampleBufferAlignment;
    unsigned int size = sizeof(DecoderExtended);
    LinearAllocAddSize(size, SampleBuffer::GetSize(numChannels, 0, DECODE_BUFFER_SAMPLES, &sampleBufferAlignment, pSystem),
                       sampleBufferAlignment);
    LinearAllocAddSize(size, SampleBuffer::CalculateStorageSize(numChannels, DECODE_BUFFER_SAMPLES),
                       DECODE_STORAGE_ALIGNMENT);

    DecoderExtended *pThis;
    pSystem->New2(&pThis, 0, size);

    unsigned int cursor = reinterpret_cast<unsigned int>(pThis) + sizeof(DecoderExtended);
    LinearAlloc(pThis->mpSampleBuffer, cursor,
                SampleBuffer::GetSize(numChannels, 0, DECODE_BUFFER_SAMPLES, &sampleBufferAlignment, pSystem),
                sampleBufferAlignment);
    LinearAlloc(pThis->mpSampleBufferStorage, cursor, SampleBuffer::CalculateStorageSize(numChannels, DECODE_BUFFER_SAMPLES),
                DECODE_STORAGE_ALIGNMENT);
    SampleBuffer::CreateInstance(numChannels, 0, DECODE_BUFFER_SAMPLES, pThis->mpSampleBuffer, pThis->mpSampleBufferStorage,
                                 pSystem);
    return pThis;
}

/**
  \brief Releases the decoder and frees the DecoderExtended.
*/
// 0x8316B900
void DecoderExtended::Release()
{
    System *pSystem = mpDecoder->GetSystem();
    mpDecoder->Release();
    pSystem->Free(this);
}

/**
  \brief Queues encoded data for decoding.
  \param pSrc        The encoded data.
  \param numSamples  Samples it holds.
  \param feedType    Whether it starts a new stream or continues the last one.
  \return            The request's slot.
*/
// 0x83141450
unsigned char DecoderExtended::Feed(void *pSrc, int numSamples, Decoder::FeedType feedType)
{
    return mpDecoder->Feed(pSrc, numSamples, feedType, 0, 0, 0);
}

/**
  \brief Converts float samples to 16 bits, clamped.
  \param pSrc        The float samples.
  \param pDst        Receives the 16-bit samples.
  \param numSamples  Samples to convert.
*/
// 0x83141468
void DecoderExtended::TranslateF32ToS16(void *pSrc, void *pDst, int numSamples)
{
    float *pSrcSample = static_cast<float *>(pSrc);
    short *pDstSample = static_cast<short *>(pDst);
    for (int i = 0; i < numSamples; i++)
    {
        float scaled = *pSrcSample * 32768.0f;
        if (scaled > 32767.0f)
            *pDstSample = 32767;
        else if (scaled < -32768.0f)
            *pDstSample = -32768;
        else
            *pDstSample = static_cast<short>(scaled);
        pSrcSample++;
        pDstSample++;
    }
}

/**
  \brief Decodes into one float buffer per channel, in pieces of at most DECODE_BUFFER_SAMPLES, until numSamples
         are decoded or the decoder runs dry.
  \param pDst        The channels' buffers.
  \param numSamples  Samples per channel to decode.
  \return            Samples per channel decoded.
*/
// 0x8316B958
int DecoderExtended::Decode(float *pDst[], int numSamples)
{
    int samplesLeft = numSamples;
    int samplesDecoded = 0;
    unsigned int numChannels = mpDecoder->mNumChannels;
    while (samplesLeft > 0)
    {
        int samplesRequested = samplesLeft < DECODE_BUFFER_SAMPLES ? samplesLeft : DECODE_BUFFER_SAMPLES;
        int samplesOut = mpDecoder->Decode(mpSampleBuffer, samplesRequested);
        for (unsigned int channel = 0; channel < numChannels; channel++)
            MemCpy(pDst[channel] + samplesDecoded, mpSampleBuffer->LockChannel(channel), samplesOut * sizeof(float));

        samplesLeft -= samplesOut;
        samplesDecoded += samplesOut;
        if (samplesOut < samplesRequested)
            break;
    }
    return samplesDecoded;
}

/**
  \brief Decodes into one interleaved float buffer, in pieces of at most DECODE_BUFFER_SAMPLES, until numSamples
         are decoded or the decoder runs dry.
  \param pDecodedSample  Receives the interleaved frames.
  \param numSamples      Samples per channel to decode.
  \return                Samples per channel decoded.
*/
// 0x8316BA20
int DecoderExtended::Decode(float *pDecodedSample, int numSamples)
{
    int samplesLeft = numSamples;
    int samplesDecoded = 0;
    unsigned int numChannels = mpDecoder->mNumChannels;
    while (samplesLeft > 0)
    {
        int samplesRequested = samplesLeft < DECODE_BUFFER_SAMPLES ? samplesLeft : DECODE_BUFFER_SAMPLES;
        int samplesOut = mpDecoder->Decode(mpSampleBuffer, samplesRequested);
        for (unsigned int channel = 0; channel < numChannels; channel++)
        {
            float *pSrc = mpSampleBuffer->LockChannel(channel);
            for (int i = 0; i < samplesOut; i++)
                pDecodedSample[i * numChannels + channel] = pSrc[i];
        }

        samplesLeft -= samplesOut;
        samplesDecoded += samplesOut;
        pDecodedSample += samplesOut * numChannels;
        if (samplesOut < samplesRequested)
            break;
    }
    return samplesDecoded;
}

/**
  \brief Decodes into one interleaved 16-bit buffer, in pieces of at most DECODE_BUFFER_SAMPLES, until numSamples
         are decoded or the decoder runs dry.
  \param pDecodedSample  Receives the interleaved frames.
  \param numSamples      Samples per channel to decode.
  \return                Samples per channel decoded.
*/
// 0x8316BBB0
int DecoderExtended::Decode(short *pDecodedSample, int numSamples)
{
    int samplesLeft = numSamples;
    int samplesDecoded = 0;
    unsigned int numChannels = mpDecoder->mNumChannels;
    while (samplesLeft > 0)
    {
        int samplesRequested = samplesLeft < DECODE_BUFFER_SAMPLES ? samplesLeft : DECODE_BUFFER_SAMPLES;
        int samplesOut = mpDecoder->Decode(mpSampleBuffer, samplesRequested);
        if (samplesOut <= 0)
            break;

        for (unsigned int channel = 0; channel < numChannels; channel++)
        {
            float *pSrc = mpSampleBuffer->LockChannel(channel);
            for (int i = 0; i < samplesOut; i++)
                pDecodedSample[i * numChannels + channel] = FloatToS16(pSrc[i]);
        }

        samplesLeft -= samplesOut;
        samplesDecoded += samplesOut;
        pDecodedSample += samplesOut * numChannels;
        if (samplesOut < samplesRequested)
            break;
    }
    return samplesDecoded;
}

/**
  \brief Decodes into one 16-bit buffer per channel, in pieces of at most DECODE_BUFFER_SAMPLES, until numSamples
         are decoded or the decoder runs dry.
  \param pDecodedSample  The channels' buffers.
  \param numSamples      Samples per channel to decode.
  \return                Samples per channel decoded.
*/
// 0x8316BE68
int DecoderExtended::Decode(short *pDecodedSample[], int numSamples)
{
    int samplesLeft = numSamples;
    int samplesDecoded = 0;
    while (samplesLeft > 0)
    {
        int samplesRequested = samplesLeft < DECODE_BUFFER_SAMPLES ? samplesLeft : DECODE_BUFFER_SAMPLES;
        int samplesOut = mpDecoder->Decode(mpSampleBuffer, samplesRequested);
        if (samplesOut <= 0)
            break;

        for (unsigned int channel = 0; channel < mpDecoder->mNumChannels; channel++)
            TranslateF32ToS16(mpSampleBuffer->LockChannel(channel), pDecodedSample[channel] + samplesDecoded, samplesOut);

        samplesDecoded += samplesOut;
        samplesLeft -= samplesOut;
        if (samplesOut < samplesRequested)
            break;
    }
    return samplesDecoded;
}

} // namespace core
} // namespace audio
} // namespace rw

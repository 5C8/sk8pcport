// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Encoder (the base of the audio encoders: data rate and memory estimates, bit rate settings) and
/// EncoderExtended, the encoder for application code that also takes 16-bit samples.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name, the split from encoderextendedfactory.cpp and encoderregistry.cpp and the definition order follow
/// EAAudioCore's encoder.cpp (Skate 2 puts Encoder::Release at line 24, GetDataRateOverhead at 30 and
/// GetSeekMemoryRequired at 51, as there); the functions sit in two emission runs of the unit's alphabetical order
/// (0x83142128, 0x8316CA20). Names of locals are reconstructions.

#include "rw/audio/core/encoder.h"
#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

static const int ENCODER_MAX_CHANNELS = 64;
static const int ENCODER_MAX_SAMPLES = 256;
static const int ENCODER_MAX_BUFSIZE = ENCODER_MAX_SAMPLES * ENCODER_MAX_CHANNELS;

/**
  \brief Frees the encoder.
*/
// 0x8316CA20
void Encoder::Release()
{
    mpSystem->Delete(this);
}

/**
  \brief Extra bytes an encoding may need beyond the average data rate (headers, padding).
  \return  10 KB per channel; encoders override it.
*/
// 0x83142128
int Encoder::GetDataRateOverhead()
{
    return 10 * 1024 * GetChannels();
}

/**
  \brief The encoder's average data rate.
  \return  Bytes per second, all channels.
*/
// 0x83142140
float Encoder::GetAverageDataRate()
{
    return mAverageDataRate;
}

/**
  \brief Estimates the memory an encoding needs.
  \param numSamples  Samples per channel to encode.
  \return            Bytes, all channels.
*/
// 0x83142148
int Encoder::GetEncodeMemoryRequired(int numSamples)
{
    return (int)(mAverageDataRate * (float)numSamples / (float)mSampleRate) + this->GetDataRateOverhead();
}

/**
  \brief Memory the encoder's seek data needs.
  \param numSamples  Samples per channel to encode.
  \return            0; only encoders with seek data override it.
*/
// 0x831421D8
int Encoder::GetSeekMemoryRequired(int /*numSamples*/)
{
    return 0;
}

/**
  \brief Selects variable bit rate encoding at a quality.
  \param quality  0 .. 1, 1 is the highest.
*/
// 0x831421E0
void Encoder::SetVbrQuality(float quality)
{
    mVbrQuality = quality;
    mBitRateManagement = BITRATEMANAGEMENT_USINGVBR;
}

/**
  \brief Allocates an EncoderExtended (its encoder is set by the factory).
  \param pSystem  The audio system.
  \return         The EncoderExtended.
*/
// 0x8316CA40
EncoderExtended *EncoderExtended::CreateInstance(System *pSystem)
{
    EncoderExtended *pThis;
    pSystem->New2(&pThis, 0);

    if (!pThis)
        return 0;

    return pThis;
}

/**
  \brief Releases the encoder, then frees the EncoderExtended.
*/
// 0x8316CA68
void EncoderExtended::Release()
{
    System *pSystem = mpEncoder->GetSystem();
    mpEncoder->Release();

    pSystem->Delete(this);
}

/**
  \brief The encoder's GetDataRateOverhead.
*/
// 0x831421F0
int EncoderExtended::GetDataRateOverhead()
{
    return mpEncoder->GetDataRateOverhead();
}

/**
  \brief The encoder's average data rate.
*/
// 0x83142208
float EncoderExtended::GetAverageDataRate()
{
    return mpEncoder->GetAverageDataRate();
}

/**
  \brief Estimates the memory an encoding needs.
  \param numSamples  Samples per channel to encode.
  \return            Bytes, all channels, with one more block of samples than asked for, just in case.
*/
// 0x83142218
int EncoderExtended::GetEncodeMemoryRequired(int numSamples)
{
    return mpEncoder->GetEncodeMemoryRequired(numSamples + ENCODER_MAX_SAMPLES);
}

/**
  \brief Memory the encoder's seek data needs, with one more block of samples than asked for.
  \param numSamples  Samples per channel to encode.
*/
// 0x83142228
int EncoderExtended::GetSeekMemoryRequired(int numSamples)
{
    return mpEncoder->GetSeekMemoryRequired(numSamples + ENCODER_MAX_SAMPLES);
}

/**
  \brief Whether the encoder's data can be seeked in.
*/
// 0x83142240
bool EncoderExtended::IsSeekable()
{
    return mpEncoder->IsSeekable();
}

/**
  \brief Selects variable bit rate encoding at a quality.
  \param quality  0 .. 1, 1 is the highest.
*/
// 0x83142250
void EncoderExtended::SetVbrQuality(float quality)
{
    mpEncoder->SetVbrQuality(quality);
}

/**
  \brief Selects constant bit rate encoding at a rate.
  \param bitsPerSecond  The bit rate.
*/
// 0x83142268
void EncoderExtended::SetCbrRate(int bitsPerSecond)
{
    mpEncoder->SetCbrRate(bitsPerSecond);
}

/**
  \brief Encodes interleaved float samples.
  \param pSampleData     The samples.
  \param pEncodedData    Receives the encoded data.
  \param numSamplesIn    Samples per channel.
  \param pBytesEncoded   Receives the bytes written to pEncodedData.
  \param pSeekData       Receives the seek data.
  \param pSeekDataBytes  Receives the bytes written to pSeekData.
  \return                Samples encoded.
*/
// 0x83142280
int EncoderExtended::Encode(float *pSampleData, unsigned char *pEncodedData, int numSamplesIn, int *pBytesEncoded,
                            void *pSeekData, int *pSeekDataBytes)
{
    return mpEncoder->Encode(pSampleData, pEncodedData, numSamplesIn, pBytesEncoded, pSeekData, pSeekDataBytes);
}

/**
  \brief Encodes 16-bit samples, one buffer per channel: converts blocks of ENCODER_MAX_SAMPLES to interleaved floats
         and encodes each.
  \param pSampleData     One sample buffer per channel.
  \param pEncodedData    Receives the encoded data.
  \param numSamplesIn    Samples per channel.
  \param pBytesEncoded   Receives the bytes written to pEncodedData.
  \param pSeekData       Receives the seek data.
  \param pSeekDataBytes  Receives the bytes written to pSeekData.
  \return                Samples encoded (the encoder may return more than numSamplesIn: it pads the last block).
*/
// 0x8316CAD0
int EncoderExtended::Encode(short *pSampleData[], unsigned char *pEncodedData, int numSamplesIn, int *pBytesEncoded,
                            void *pSeekData, int *pSeekDataBytes)
{
    int retVal = 0;
    float temp[ENCODER_MAX_BUFSIZE];
    int samplesThisBlock;
    int encodedBytes;
    int seekDataBytes;

    // TranslateS16ToF32 advances the source pointers, so it works on a copy of them.
    short *ptempSampleData[ENCODER_MAX_CHANNELS];
    for (int k = 0; k < mpEncoder->GetChannels(); k++)
    {
        ptempSampleData[k] = &pSampleData[k][0];
    }

    *pBytesEncoded = 0;
    *pSeekDataBytes = 0;
    while (numSamplesIn > 0)
    {
        samplesThisBlock = numSamplesIn < ENCODER_MAX_SAMPLES ? numSamplesIn : ENCODER_MAX_SAMPLES;

        TranslateS16ToF32(ptempSampleData, temp, mpEncoder->GetChannels(), samplesThisBlock);

        retVal += mpEncoder->Encode(temp, pEncodedData, samplesThisBlock, &encodedBytes, pSeekData, &seekDataBytes);

        *pBytesEncoded += encodedBytes;
        pEncodedData += encodedBytes;

        *pSeekDataBytes += seekDataBytes;
        pSeekData = reinterpret_cast<void *>(reinterpret_cast<unsigned int>(pSeekData) + seekDataBytes);
        numSamplesIn -= ENCODER_MAX_SAMPLES;
    }

    return retVal;
}

/**
  \brief Interleaves one 16-bit buffer per channel into floats (-1 .. 1) and advances the source pointers; a block
         shorter than ENCODER_MAX_SAMPLES is padded with each channel's last sample.
  \param pSrc        One source pointer per channel; advanced past the samples read.
  \param pDst        Receives ENCODER_MAX_SAMPLES interleaved frames.
  \param channels    Number of channels.
  \param numSamples  Samples per channel to convert.
*/
// 0x83142298
void EncoderExtended::TranslateS16ToF32(short *pSrc[], float *pDst, int channels, int numSamples)
{
    int i, j;
    for (i = 0; i < numSamples; i++)
    {
        for (j = 0; j < channels; j++)
        {
            *pDst = static_cast<float>(*pSrc[j] * (1.0f / 32768.0f));

            pDst++;
            pSrc[j]++;
        }
    }

    for (i = numSamples; i < ENCODER_MAX_SAMPLES; i++)
    {
        for (j = 0; j < channels; j++)
        {
            *pDst = (float)*(pSrc[j] - 1) * (1.0f / 32768.0f);
            pDst++;
        }
    }
}

/**
  \brief Flushes the encoder's remaining data.
  \param pEncodedData    Receives the encoded data.
  \param pBytesEncoded   Receives the bytes written to pEncodedData.
  \param pSeekData       Receives the seek data.
  \param pSeekDataBytes  Receives the bytes written to pSeekData.
  \return                The encoder's Flush result.
*/
// 0x83142528
int EncoderExtended::Flush(unsigned char *pEncodedData, int *pBytesEncoded, void *pSeekData, int *pSeekDataBytes)
{
    return mpEncoder->Flush(pEncodedData, pBytesEncoded, pSeekData, pSeekDataBytes);
}

} // namespace core
} // namespace audio
} // namespace rw

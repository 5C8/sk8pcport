// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::AudioEncoder_FlvImaAdpcm: the movie recorder's audio encoder to FLV ADPCM blocks.
/// The rwmovie_imaadpcm library shipped without debug info, so this file was rebuilt from the binary (definition
/// order from the Skate 2 PDB lines, the assert on the binary's line 86; names of locals are reconstructions).

#include "rwmovie/encoders/audioencoder_flvimaadpcm.h"
#include <new>
#include "coreallocator/icoreallocator_interface.h"
#include "eaassert/eaassert.h"
#include "rwmovie/utils/ccutils.h"
#include "../../utils/cmn/flvimaadpcm.h"

namespace rw {
namespace movie {

/// \brief Constructs the encoder; Init allocates the codec and the buffer.
// 0x839DDFF8
AudioEncoder_FlvImaAdpcm::AudioEncoder_FlvImaAdpcm()
    : mAllocator(NULL), mEncodedDataCallback(NULL), mEncodingErrorCallback(NULL), mSamplesPerSecond(0), mNumChannels(0), mFlvImaAdpcm(NULL)
{
}

/// \brief Destroys the encoder; Shutdown frees the codec and the buffer.
// 0x839DDA58
AudioEncoder_FlvImaAdpcm::~AudioEncoder_FlvImaAdpcm()
{
}

/// \brief Allocates the codec for the channel count and sample rate set before, and an encode buffer of one block.
// 0x839DDE80
void AudioEncoder_FlvImaAdpcm::Init(EA::Allocator::ICoreAllocator *allocator)
{
    mAllocator = allocator;
    mFlvImaAdpcm = static_cast<FlvImaAdpcm *>(mAllocator->Alloc(sizeof(FlvImaAdpcm), "AudioEncoder_FlvImaAdpcm internal codec.", EA::Allocator::MEM_PERM));
    mFlvImaAdpcm = new (mFlvImaAdpcm) FlvImaAdpcm(mNumChannels, mSamplesPerSecond);
    mBuffer = static_cast<unsigned char *>(mAllocator->Alloc(mFlvImaAdpcm->GetBlockSize(), "AudioEncoder_FlvImaAdpcm encode buffer.", EA::Allocator::MEM_PERM));
}

/// \brief Frees the encode buffer and the codec.
// 0x839DDA68
void AudioEncoder_FlvImaAdpcm::Shutdown()
{
    if (mAllocator != NULL)
    {
        if (mBuffer != NULL)
        {
            mAllocator->Free(mBuffer, 0);
            mBuffer = NULL;
        }
        if (mFlvImaAdpcm != NULL)
        {
            mAllocator->Free(mFlvImaAdpcm, 0);
            mFlvImaAdpcm = NULL;
        }
    }
}

/// \brief Sets the callback that receives the encoded blocks (with userData).
// 0x839DDAF8
void AudioEncoder_FlvImaAdpcm::SetEncodedDataCallback(void (*callback)(unsigned char *, unsigned int, void *), void *userData)
{
    mEncodedDataCallback = callback;
    mEncodedDataCallbackData = userData;
}

// 0x839DDB08
void (*AudioEncoder_FlvImaAdpcm::GetEncodedDataCallback())(unsigned char *, unsigned int, void *) { return mEncodedDataCallback; }

/// \brief Sets the callback that receives error messages (with userData).
// 0x839DDB10
void AudioEncoder_FlvImaAdpcm::SetEncodingErrorCallback(void (*callback)(char *, void *), void *userData)
{
    mEncodingErrorCallback = callback;
    mEncodingErrorCallbackData = userData;
}

// 0x839DDB20
void (*AudioEncoder_FlvImaAdpcm::GetEncodingErrorCallback())(char *, void *) { return mEncodingErrorCallback; }

/// \brief Sets the sample rate the samples to encode must have (one of FLV's four); call it before Init.
// 0x839DDB28
void AudioEncoder_FlvImaAdpcm::SetSamplesPerSecond(unsigned int samplesPerSecond)
{
    EA_ASSERT_MSG((samplesPerSecond == 5512) || (samplesPerSecond == 11025) || (samplesPerSecond == 22050) || (samplesPerSecond == 44100), "AudioEncoder_FlvImaAdpcm: Samples per second must be 5512, 11025, 22050, or 44100.");
    mSamplesPerSecond = samplesPerSecond;
}

/**
  \brief Returns the sample rate the samples to encode must have.
*/
// 0x839DDBC0
unsigned int AudioEncoder_FlvImaAdpcm::GetSamplesPerSecond()
{
    return mSamplesPerSecond;
}

/**
  \brief Sets the channel count (1 or 2) the samples to encode must have; call it before Init.
*/
// 0x839DDBC8
void AudioEncoder_FlvImaAdpcm::SetNumChannels(unsigned int numChannels)
{
    mNumChannels = numChannels;
}

/**
  \brief Returns the channel count the samples to encode must have.
*/
// 0x839DDBD0
unsigned int AudioEncoder_FlvImaAdpcm::GetNumChannels()
{
    return mNumChannels;
}

/**
  \brief Returns the encoded bit rate.
*/
// 0x839DDF58
unsigned int AudioEncoder_FlvImaAdpcm::GetBitsPerSecond()
{
    return mFlvImaAdpcm->GetBlockSize() * 8 * mSamplesPerSecond / mFlvImaAdpcm->GetSamplesPerBlock();
}

/**
  \brief Returns the quality; the codec has a single one.
*/
// 0x839DDBD8
unsigned int AudioEncoder_FlvImaAdpcm::GetQuality()
{
    return 10000;
}

/**
  \brief Returns the size of one encoded block (0 before Init).
*/
// 0x839DDFB0
unsigned int AudioEncoder_FlvImaAdpcm::GetBlockSize()
{
    if (mFlvImaAdpcm != NULL)
    {
        return mFlvImaAdpcm->GetBlockSize();
    }
    return 0;
}

/**
  \brief Returns the number of samples per channel in one encoded block (0 before Init).
*/
// 0x839DDBE0
unsigned int AudioEncoder_FlvImaAdpcm::GetSamplesPerBlock()
{
    if (mFlvImaAdpcm != NULL)
    {
        return mFlvImaAdpcm->GetSamplesPerBlock();
    }
    return 0;
}

/**
  \brief Returns the decoder buffer size to suggest: two seconds of encoded data.
*/
// 0x839DDC00
unsigned int AudioEncoder_FlvImaAdpcm::GetSuggestedDecoderBufferSize()
{
    return GetBitsPerSecond() / 4;
}

/**
  \brief Returns the format code of the encoded data: "flv" and 0x11 (the IMA ADPCM WAVE format tag).
*/
// 0x839DDC30
unsigned int AudioEncoder_FlvImaAdpcm::GetFormatFOURCC()
{
    return CCUtils::MakeFOURCC('f', 'l', 'v', 0x11);
}

/**
  \brief Starts an encode: the next samples initialize the codec.
*/
// 0x839DDC40
void AudioEncoder_FlvImaAdpcm::BeginEncoding()
{
    mIsFirstSample = true;
}

/**
  \brief Ends an encode: encodes the buffered samples and hands the last block to the encoded data callback.
*/
// 0x839DDC50
void AudioEncoder_FlvImaAdpcm::EndEncoding()
{
    if (mFlvImaAdpcm != NULL)
    {
        unsigned int encodedSize = mFlvImaAdpcm->EncodeTerm(mBuffer);
        if (mEncodedDataCallback != NULL && encodedSize != 0)
        {
            mEncodedDataCallback(mBuffer, encodedSize, mEncodedDataCallbackData);
        }
    }
}

/**
  \brief Hands a message to the encoding error callback, if one is set.
  \param message  The message.
*/
// 0x839DDCB8
void AudioEncoder_FlvImaAdpcm::ErrorMessage(char *message)
{
    if (mEncodingErrorCallback != NULL)
    {
        mEncodingErrorCallback(message, mEncodingErrorCallbackData);
    }
}

/**
  \brief Returns the bits per sample: 16 here, where the MS IMA ADPCM encoder returns its 4-bit codes (binary value,
         kept).
*/
// 0x839DDCE0
unsigned int AudioEncoder_FlvImaAdpcm::GetBitsPerSample()
{
    return 16;
}

/**
  \brief Encodes samples in pieces of at most one block and hands each piece's output to the encoded data
         callback; samples with another rate or channel count go to the error callback instead.
  \param samples  The samples (interleaved, little-endian).
*/
// 0x839DDCE8
void AudioEncoder_FlvImaAdpcm::Encode(AudioSamples &samples)
{
    if (samples.samplesPerSecond == mSamplesPerSecond && samples.numChannels == mNumChannels && mFlvImaAdpcm != NULL)
    {
        if (mIsFirstSample)
        {
            mFlvImaAdpcm->EncodeInit(samples.samples, samples.numSamples);
            mIsFirstSample = false;
        }

        unsigned int numSamples = samples.numSamples;
        short *samplesLE = samples.samples;
        while (numSamples != 0)
        {
            unsigned int numEncode = mFlvImaAdpcm->GetSamplesPerBlock();
            if (numSamples < numEncode)
            {
                numEncode = numSamples;
            }

            unsigned int encodedSize = mFlvImaAdpcm->Encode(samplesLE, numEncode, mBuffer);
            if (mEncodedDataCallback != NULL && encodedSize != 0)
            {
                mEncodedDataCallback(mBuffer, encodedSize, mEncodedDataCallbackData);
            }
            numSamples -= numEncode;
            samplesLE += mNumChannels * numEncode;
        }
    }
    else
    {
        ErrorMessage("AudioEncoder_FlvImaAdpcm: the supplied AudioSamples object has the wrong sampling properties.");
    }
}

} // namespace movie
} // namespace rw

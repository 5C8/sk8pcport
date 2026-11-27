// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::AudioEncoder_MsImaAdpcm: the movie recorder's audio encoder to MS IMA ADPCM blocks.
/// The rwmovie_imaadpcm library shipped without debug info, so this file was rebuilt from the binary (definition
/// order from the Skate 2 PDB lines; names of locals are reconstructions).

#include "rwmovie/encoders/audioencoder_msimaadpcm.h"

#include <new>

#include "coreallocator/icoreallocator_interface.h"
#include "rwmovie/utils/ccutils.h"
#include "../../utils/cmn/msimaadpcm.h"

namespace rw {
namespace movie {

/**
  \brief Constructs the encoder; Init allocates the codec and the buffer.
  \param bufferSize  Requested size of the encode buffer in bytes (Init rounds it down to whole blocks, at least
                     one).
*/
// 0x839DE4A0
AudioEncoder_MsImaAdpcm::AudioEncoder_MsImaAdpcm(unsigned int bufferSize)
    : mAllocator(NULL)
    , mEncodedDataCallback(NULL)
    , mEncodingErrorCallback(NULL)
    , mSamplesPerSecond(0)
    , mNumChannels(0)
    , mMsImaAdpcm(NULL)
    , mBufferSize(bufferSize)
{
}

/**
  \brief Destroys the encoder; Shutdown frees the codec and the buffer.
*/
// 0x839DE070
AudioEncoder_MsImaAdpcm::~AudioEncoder_MsImaAdpcm()
{
}

/**
  \brief Allocates the codec for the channel count set before and an encode buffer of whole blocks.
  \param allocator  Allocator of the codec and the buffer.
*/
// 0x839DE080
void AudioEncoder_MsImaAdpcm::Init(EA::Allocator::ICoreAllocator *allocator)
{
    mAllocator = allocator;
    mMsImaAdpcm = static_cast<MsImaAdpcm *>(mAllocator->Alloc(sizeof(MsImaAdpcm), "AudioEncoder_MsImaAdpcm internal codec.", EA::Allocator::MEM_PERM));
    mMsImaAdpcm = new (mMsImaAdpcm) MsImaAdpcm(mNumChannels);

    // Whole blocks only, at least one.
    mBufferSize /= mMsImaAdpcm->GetBlockSize();
    if (mBufferSize == 0)
    {
        mBufferSize = 1;
    }
    mSamplesInBuffer = mBufferSize * mMsImaAdpcm->GetSamplesPerBlock();
    mBufferSize *= mMsImaAdpcm->GetBlockSize();
    mBuffer = static_cast<unsigned char *>(mAllocator->Alloc(mBufferSize, "AudioEncoder_MsImaAdpcm encode buffer.", EA::Allocator::MEM_PERM));
}

/**
  \brief Frees the encode buffer and the codec.
*/
// 0x839DE168
void AudioEncoder_MsImaAdpcm::Shutdown()
{
    if (mAllocator != NULL)
    {
        if (mBuffer != NULL)
        {
            mAllocator->Free(mBuffer, 0);
            mBuffer = NULL;
        }
        if (mMsImaAdpcm != NULL)
        {
            mAllocator->Free(mMsImaAdpcm, 0);
            mMsImaAdpcm = NULL;
        }
    }
}

/**
  \brief Sets the callback that receives the encoded blocks.
  \param callback  Called with the encoded data, its size and userData.
  \param userData  Passed to the callback.
*/
// 0x839DE1F8
void AudioEncoder_MsImaAdpcm::SetEncodedDataCallback(void (*callback)(unsigned char *, unsigned int, void *), void *userData)
{
    mEncodedDataCallback = callback;
    mEncodedDataCallbackData = userData;
}

/**
  \brief Returns the callback that receives the encoded blocks.
*/
// 0x839DE208
void (*AudioEncoder_MsImaAdpcm::GetEncodedDataCallback())(unsigned char *, unsigned int, void *)
{
    return mEncodedDataCallback;
}

/**
  \brief Sets the callback that receives error messages.
  \param callback  Called with the message and userData.
  \param userData  Passed to the callback.
*/
// 0x839DE210
void AudioEncoder_MsImaAdpcm::SetEncodingErrorCallback(void (*callback)(char *, void *), void *userData)
{
    mEncodingErrorCallback = callback;
    mEncodingErrorCallbackData = userData;
}

/**
  \brief Returns the callback that receives error messages.
*/
// 0x839DE220
void (*AudioEncoder_MsImaAdpcm::GetEncodingErrorCallback())(char *, void *)
{
    return mEncodingErrorCallback;
}

/**
  \brief Sets the sample rate the samples to encode must have.
*/
// 0x839DE228
void AudioEncoder_MsImaAdpcm::SetSamplesPerSecond(unsigned int samplesPerSecond)
{
    mSamplesPerSecond = samplesPerSecond;
}

/**
  \brief Returns the sample rate the samples to encode must have.
*/
// 0x839DE230
unsigned int AudioEncoder_MsImaAdpcm::GetSamplesPerSecond()
{
    return mSamplesPerSecond;
}

/**
  \brief Sets the channel count (1 or 2) the samples to encode must have; call it before Init.
*/
// 0x839DE238
void AudioEncoder_MsImaAdpcm::SetNumChannels(unsigned int numChannels)
{
    mNumChannels = numChannels;
}

/**
  \brief Returns the channel count the samples to encode must have.
*/
// 0x839DE240
unsigned int AudioEncoder_MsImaAdpcm::GetNumChannels()
{
    return mNumChannels;
}

/**
  \brief Returns the encoded bit rate.
*/
// 0x839DE248
unsigned int AudioEncoder_MsImaAdpcm::GetBitsPerSecond()
{
    return mMsImaAdpcm->GetBlockSize() * 8 * mSamplesPerSecond / mMsImaAdpcm->GetSamplesPerBlock();
}

/**
  \brief Returns the quality; the codec has a single one.
*/
// 0x839DE270
unsigned int AudioEncoder_MsImaAdpcm::GetQuality()
{
    return 10000;
}

/**
  \brief Returns the size of one encoded block (0 before Init).
*/
// 0x839DE278
unsigned int AudioEncoder_MsImaAdpcm::GetBlockSize()
{
    if (mMsImaAdpcm != NULL)
    {
        return mMsImaAdpcm->GetBlockSize();
    }
    return 0;
}

/**
  \brief Returns the number of samples per channel in one encoded block (0 before Init).
*/
// 0x839DE298
unsigned int AudioEncoder_MsImaAdpcm::GetSamplesPerBlock()
{
    if (mMsImaAdpcm != NULL)
    {
        return mMsImaAdpcm->GetSamplesPerBlock();
    }
    return 0;
}

/**
  \brief Returns the decoder buffer size to suggest: two seconds of encoded data.
*/
// 0x839DE2B0
unsigned int AudioEncoder_MsImaAdpcm::GetSuggestedDecoderBufferSize()
{
    return GetBitsPerSecond() / 4;
}

/**
  \brief Returns the format code of the encoded data: "ms" with the WAVE format tag 0x0011 (IMA ADPCM).
*/
// 0x839DE2E0
unsigned int AudioEncoder_MsImaAdpcm::GetFormatFOURCC()
{
    return CCUtils::MakeFOURCC('m', 's', 0x00, 0x11);
}

/**
  \brief Starts an encode: the next samples initialize the codec.
*/
// 0x839DE2F0
void AudioEncoder_MsImaAdpcm::BeginEncoding()
{
    mIsFirstSample = true;
}

/**
  \brief Ends an encode: encodes the buffered samples and hands the last block to the encoded data callback.
*/
// 0x839DE300
void AudioEncoder_MsImaAdpcm::EndEncoding()
{
    if (mMsImaAdpcm != NULL)
    {
        unsigned int encodedSize = mMsImaAdpcm->EncodeTerm(mBuffer);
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
// 0x839DE368
void AudioEncoder_MsImaAdpcm::ErrorMessage(char *message)
{
    if (mEncodingErrorCallback != NULL)
    {
        mEncodingErrorCallback(message, mEncodingErrorCallbackData);
    }
}

/**
  \brief Returns the bits per encoded sample.
*/
// 0x839DE390
unsigned int AudioEncoder_MsImaAdpcm::GetBitsPerSample()
{
    return 4;
}

/**
  \brief Encodes samples in pieces of at most one buffer and hands each piece's blocks to the encoded data
         callback; samples with another rate or channel count go to the error callback instead.
  \param samples  The samples (interleaved, little-endian).
*/
// 0x839DE398
void AudioEncoder_MsImaAdpcm::Encode(AudioSamples &samples)
{
    if (samples.samplesPerSecond == mSamplesPerSecond && samples.numChannels == mNumChannels && mMsImaAdpcm != NULL)
    {
        if (mIsFirstSample)
        {
            mMsImaAdpcm->EncodeInit(samples.samples, samples.numSamples);
            mIsFirstSample = false;
        }

        unsigned int numSamples = samples.numSamples;
        short *samplesLE = samples.samples;
        while (numSamples != 0)
        {
            unsigned int numEncode = mSamplesInBuffer;
            if (numSamples <= numEncode)
            {
                numEncode = numSamples;
            }

            unsigned int encodedSize = mMsImaAdpcm->Encode(samplesLE, numEncode, mBuffer);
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
        ErrorMessage("AudioEncoder_MsImaAdpcm: the supplied AudioSamples object has the wrong sampling properties.");
    }
}

} // namespace movie
} // namespace rw

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::AudioDecoder_MsImaAdpcm: decodes the MS IMA ADPCM audio of a movie from its stream tap into AudioRenderables.
/// The rwmovie_imaadpcm library shipped without debug info, so this file was rebuilt from the binary (Decode's assert
/// on the binary's line 93; definition order from the Skate 2 PDB lines; names of locals are reconstructions).

#include "rwmovie/decoders/audiodecoder_msimaadpcm.h"
#include <new>
#include <string.h>
#include "coreallocator/icoreallocator_interface.h"
#include "eaassert/eaassert.h"
#include "../../utils/cmn/msimaadpcm.h"

namespace rw {
namespace movie {

/// \brief Constructs the decoder with no allocator, stream or codec yet (Init and SetStreamTapHandle set them).
// 0x839DD7D8
AudioDecoder_MsImaAdpcm::AudioDecoder_MsImaAdpcm()
    : mAllocator(NULL)
    , mStreamTapHandle(NULL)
    , mStreamRequestId(0)
    , mCurrentChunk(NULL)
    , mCurrentChunkPos(0)
    , mMsImaAdpcm(NULL)
{
}

/// \brief Destroys the decoder; Shutdown frees the codec and the buffer.
// 0x839DD600
AudioDecoder_MsImaAdpcm::~AudioDecoder_MsImaAdpcm()
{
}

/// \brief Allocates the codec and a buffer for one decoded block (nothing when allocator is NULL); numChannels is 1 or
///        2; alignment is not used (both allocations take the allocator's default alignment).
// 0x839DD610
void AudioDecoder_MsImaAdpcm::Init(EA::Allocator::ICoreAllocator *allocator, unsigned int, unsigned int numChannels, unsigned int alignment)
{
    mNumChannels = numChannels;
    mAllocator = allocator;
    if (mAllocator != NULL)
    {
        mMsImaAdpcm = static_cast<MsImaAdpcm *>(mAllocator->Alloc(sizeof(MsImaAdpcm), "AudioDecoder_MsImaAdpcm internal codec.", EA::Allocator::MEM_PERM));
        mMsImaAdpcm = new (mMsImaAdpcm) MsImaAdpcm(mNumChannels);
        // The rest of a block that Decode did not need waits here.
        mMaxBufferSamples = mMsImaAdpcm->GetSamplesPerBlock();
        mBuffer = static_cast<short *>(mAllocator->Alloc(mMaxBufferSamples * mNumChannels * sizeof(short), "AudioDecoder_MsImaAdpcm sample buffer.", EA::Allocator::MEM_PERM));
        mBufferCur = mBuffer;
        mNumBufferSamples = 0;
    }
}

/// \brief Gives back the current stream chunk and frees the buffer and the codec.
// 0x839DD6D8
void AudioDecoder_MsImaAdpcm::Shutdown()
{
    if (mCurrentChunk != NULL)
    {
        mStreamTapHandle->ReleaseChunk(mCurrentChunk);
        mCurrentChunk = NULL;
    }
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

/// \brief Sets the stream tap the encoded audio chunks come from.
// 0x839DD780
void AudioDecoder_MsImaAdpcm::SetStreamTapHandle(rw::core::filesys::Stream *streamTapHandle, int streamRequestId)
{
    mStreamTapHandle = streamTapHandle;
    mStreamRequestId = streamRequestId;
}

/// \brief Fills an AudioRenderable with decoded samples: first the rest of the last block, then whole blocks from the
///        stream chunks; of a block only partly needed, the rest is kept for the next call. The renderable's sample
///        count is lowered when the stream runs out of chunks.
// 0x839DD850
void AudioDecoder_MsImaAdpcm::Decode(AudioRenderable **ppAudioRenderable)
{
    EA_ASSERT_MSG(ppAudioRenderable, "AudioDecoder_MsImaAdpcm::Decode: audioRenderable is NULL\n");
    if (ppAudioRenderable != NULL)
    {
        unsigned int numCopy = mNumBufferSamples;
        unsigned int numSamples = (*ppAudioRenderable)->GetNumSamples();
        short *samplesLE = reinterpret_cast<short *>((*ppAudioRenderable)->GetData());

        if (numCopy != 0)
        {
            if (numSamples < numCopy)
            {
                numCopy = numSamples;
            }
            memcpy(samplesLE, mBufferCur, numCopy * mNumChannels * sizeof(short));
            numSamples -= numCopy;
            mNumBufferSamples -= numCopy;
            mBufferCur += numCopy * mNumChannels;
            samplesLE += numCopy * mNumChannels;
        }

        if (mCurrentChunk == NULL)
        {
            ReadNextChunk();
        }

        while (numSamples != 0 && mCurrentChunk != NULL)
        {
            unsigned char *input = static_cast<unsigned char *>(mCurrentChunk->pData) + mCurrentChunkPos;
            if (numSamples > mMsImaAdpcm->GetSamplesPerBlock())
            {
                mMsImaAdpcm->DecodeBlock(input, samplesLE);
                numSamples -= mMsImaAdpcm->GetSamplesPerBlock();
                samplesLE += mMsImaAdpcm->GetSamplesPerBlock() * mNumChannels;
                mCurrentChunkPos += mMsImaAdpcm->GetBlockSize();
            }
            else
            {
                // Last block: decode it into the buffer and keep what is not needed now.
                mMsImaAdpcm->DecodeBlock(input, mBuffer);
                memcpy(samplesLE, mBuffer, numSamples * mNumChannels * sizeof(short));
                mNumBufferSamples = mMsImaAdpcm->GetSamplesPerBlock() - numSamples;
                mBufferCur = mBuffer + numSamples * mNumChannels;
                numSamples = 0;
                mCurrentChunkPos += mMsImaAdpcm->GetBlockSize();
            }

            if (mCurrentChunkPos == mCurrentChunk->size)
            {
                mStreamTapHandle->ReleaseChunk(mCurrentChunk);
                ReadNextChunk();
            }
        }

        // Samples the stream could not supply are cut off.
        (*ppAudioRenderable)->SetNumSamples((*ppAudioRenderable)->GetNumSamples() - numSamples);
    }
}

/**
  \brief Takes the next chunk from the stream tap, if there is one.
*/
// 0x839DD790
void AudioDecoder_MsImaAdpcm::ReadNextChunk()
{
    if (mStreamTapHandle != NULL)
    {
        mCurrentChunk = mStreamTapHandle->GetChunk();
        mCurrentChunkPos = 0;
    }
}

} // namespace movie
} // namespace rw

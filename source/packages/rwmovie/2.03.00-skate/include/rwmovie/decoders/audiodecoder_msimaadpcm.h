// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::AudioDecoder_MsImaAdpcm: decoder of MS IMA ADPCM audio from a stream tap.

#ifndef RWMOVIE_DECODERS_AUDIODECODER_MSIMAADPCM_H
#define RWMOVIE_DECODERS_AUDIODECODER_MSIMAADPCM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/filesys/stream.h"
#include "rwmovie/idecoder.h"

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

namespace rw {
namespace movie {

class MsImaAdpcm;

/// Decoder of MS IMA ADPCM audio (the audio of the movies): Init allocates the MsImaAdpcm codec ("AudioDecoder_MsImaAdpcm
/// internal codec.", 4100 bytes) and a buffer of 1017 samples per channel; Decode fills the samples of the AudioRenderable,
/// first from the buffered ones and then by decoding the chunks that ReadNextChunk takes from the stream tap
/// (SetStreamTapHandle); Shutdown frees both.
class AudioDecoder_MsImaAdpcm : public IAudioDecoder
{
    EA::Allocator::ICoreAllocator *mAllocator;
    rw::core::filesys::Stream *mStreamTapHandle;
    int mStreamRequestId;
    rw::core::filesys::Stream::ChunkInfo *mCurrentChunk;
    unsigned int mCurrentChunkPos;
    unsigned int mNumChannels;
    MsImaAdpcm *mMsImaAdpcm;
    unsigned int mMaxBufferSamples;
    short *mBuffer;
    unsigned int mNumBufferSamples;
    short *mBufferCur;

public:
    AudioDecoder_MsImaAdpcm();

    virtual ~AudioDecoder_MsImaAdpcm();

    virtual void Init(EA::Allocator::ICoreAllocator *allocator, unsigned int, unsigned int numChannels, unsigned int alignment);

    virtual void Shutdown();

    virtual void SetStreamTapHandle(rw::core::filesys::Stream *, int);

    virtual void Decode(AudioRenderable **);

private:
    void ReadNextChunk();
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_DECODERS_AUDIODECODER_MSIMAADPCM_H

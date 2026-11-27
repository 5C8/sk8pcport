// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::AudioDecoder_FlvImaAdpcm: decoder of Flash video (FLV) IMA ADPCM audio from a stream tap.
/// The rwmovie library shipped without debug info and the binary has no code of this class (fe_lib includes the
/// header, Skate 1's PDB file list names it, but nothing creates the decoder), so these declarations are a
/// reconstruction (UNPROVEN): the class of Skate 2 (rwmovie 3.01.01) is member for member its MS IMA ADPCM sibling
/// with the FlvImaAdpcm codec, so it is written here as this version's AudioDecoder_MsImaAdpcm with FlvImaAdpcm.

#ifndef RWMOVIE_DECODERS_AUDIODECODER_FLVIMAADPCM_H
#define RWMOVIE_DECODERS_AUDIODECODER_FLVIMAADPCM_H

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

class FlvImaAdpcm;

/// Decoder of FLV IMA ADPCM audio: Init allocates the FlvImaAdpcm codec and a sample buffer; Decode fills the samples
/// of the AudioRenderable from the buffered samples and the chunks ReadNextChunk takes from the stream tap
/// (SetStreamTapHandle); Shutdown frees both. Not used by the game (no code of it in the binary).
class AudioDecoder_FlvImaAdpcm : public IAudioDecoder
{
    EA::Allocator::ICoreAllocator *mAllocator;
    rw::core::filesys::Stream *mStreamTapHandle;
    int mStreamRequestId;
    rw::core::filesys::Stream::ChunkInfo *mCurrentChunk;
    unsigned int mCurrentChunkPos;
    unsigned int mNumChannels;
    FlvImaAdpcm *mFlvImaAdpcm;
    unsigned int mMaxBufferSamples;
    short *mBuffer;
    unsigned int mNumBufferSamples;
    short *mBufferCur;

public:
    AudioDecoder_FlvImaAdpcm();

    virtual ~AudioDecoder_FlvImaAdpcm();

    virtual void Init(EA::Allocator::ICoreAllocator *allocator, unsigned int, unsigned int numChannels, unsigned int alignment);

    virtual void Shutdown();

    virtual void SetStreamTapHandle(rw::core::filesys::Stream *, int);

    virtual void Decode(AudioRenderable **);

private:
    void ReadNextChunk();
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_DECODERS_AUDIODECODER_FLVIMAADPCM_H

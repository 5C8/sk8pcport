// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::AudioDecoder_Snd9: movie audio decoder that plays the audio through the Snd9 sound stream library.

#ifndef RWMOVIE_DECODERS_AUDIODECODER_SND9_H
#define RWMOVIE_DECODERS_AUDIODECODER_SND9_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rwmovie/idecoder.h"

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

namespace rw {
namespace core {
namespace filesys {

class Stream;

} // namespace filesys
} // namespace core
} // namespace rw

namespace rw {
namespace movie {

/// Audio decoder of the movie player that does not decode anything itself: SetStreamTapHandle creates a sound stream
/// tap (Snd9, SNDSTRM_createtap) on the movie's file system Stream, with an overhead buffer from the allocator, and
/// queues the request of the movie in it; Decode does nothing; Shutdown destroys the sound stream and frees the buffer.
/// GetSndStrmHandle and GetSndRequestHandle return the sound stream and its request (-1 while there is none).
class AudioDecoder_Snd9 : public IAudioDecoder
{
    EA::Allocator::ICoreAllocator *mAllocator;
    rw::core::filesys::Stream *mStreamTapHandle;
    int mStreamRequestId;
    void *mStrmTapOverheadBuf;
    int mStrmTapSndstreamHandle;
    int mSndRequestHandle;

public:
    AudioDecoder_Snd9(EA::Allocator::ICoreAllocator *allocator);

    virtual ~AudioDecoder_Snd9();

    virtual void Init(EA::Allocator::ICoreAllocator *allocator, unsigned int, unsigned int, unsigned int);

    virtual void Shutdown();

    virtual void SetStreamTapHandle(rw::core::filesys::Stream *streamTapHandle, int streamRequestId);

    virtual void Decode(AudioRenderable **);

    int GetSndStrmHandle();

    int GetSndRequestHandle();
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_DECODERS_AUDIODECODER_SND9_H

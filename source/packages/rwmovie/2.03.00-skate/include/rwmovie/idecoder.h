// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Interfaces of the movie decoders (video, audio and subtitle), which the movie player feeds with the chunks of
/// their stream taps and which fill the renderables.
/// The rwmovie library shipped without debug info: the PDB file lists name this header but no type lists its
/// line; its contents follow the reference rwmovie 1.04.02 idecoder.h (the interfaces the generator had put in
/// renderable.h), with this version's members.

#ifndef RWMOVIE_IDECODER_H
#define RWMOVIE_IDECODER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rwmovie/renderable.h"

namespace rw {
namespace movie {

/// Interface of the video decoders (VideoDecoder_Vp6): Decode fills a video renderable with a frame.
class IVideoDecoder
{
public:
    // 0x839E0088 (out-of-line copy in rwmovie_vp6)
    virtual ~IVideoDecoder()
    {
    }

    virtual void Init(EA::Allocator::ICoreAllocator *allocator, unsigned int width, unsigned int height) = 0;

    virtual void Shutdown() = 0;

    virtual VideoRenderable::VideoFormat GetDecodedFormat() = 0;

    virtual void SetStreamTapHandle(rw::core::filesys::Stream *streamTapHandle) = 0;

    virtual bool Decode(int frameNumber, VideoRenderable *videoRenderable) = 0;

    virtual int GetCurrentFrameNumber() = 0;
};

/// Interface of the audio decoders (AudioDecoder_MsImaAdpcm, AudioDecoder_Snd9): Decode hands out audio
/// renderables.
class IAudioDecoder
{
public:
    // 0x839DD580 (out-of-line copy in rwmovie_imaadpcm)
    virtual ~IAudioDecoder()
    {
    }

    virtual void Init(EA::Allocator::ICoreAllocator *allocator, unsigned int, unsigned int, unsigned int) = 0;

    virtual void Shutdown() = 0;

    virtual void SetStreamTapHandle(rw::core::filesys::Stream *streamTapHandle, int streamRequestId) = 0;

    virtual void Decode(AudioRenderable **audioRenderable) = 0;
};

/// Interface of the subtitle decoders: Decode fills a subtitle renderable for a frame.
class ISubtitleDecoder
{
public:
    virtual ~ISubtitleDecoder()
    {
    }

    virtual void Init(EA::Allocator::ICoreAllocator *allocator) = 0;

    virtual void Shutdown() = 0;

    virtual void SetStreamTapHandle(rw::core::filesys::Stream *streamTapHandle) = 0;

    virtual void Decode(int frameNumber, SubtitleRenderable *subtitleRenderable) = 0;
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_IDECODER_H

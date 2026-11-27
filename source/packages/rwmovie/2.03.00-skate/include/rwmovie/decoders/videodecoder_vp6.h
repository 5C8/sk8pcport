// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::VideoDecoder_Vp6: decoder of On2 VP6 video from a stream tap.

#ifndef RWMOVIE_DECODERS_VIDEODECODER_VP6_H
#define RWMOVIE_DECODERS_VIDEODECODER_VP6_H

#if defined _MSC_VER
    #pragma once
#endif

#include "job_manager/entry_point.h"
#include "rwmovie/idecoder.h"

struct PB_INSTANCE;

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator

namespace Jobs {

class JobScheduler;

} // namespace Jobs
} // namespace EA

namespace rw {
namespace core {
namespace filesys {

class Stream;

} // namespace filesys
} // namespace core

namespace movie {

/// Decoder of On2 VP6 video (the video of the movies): Init (asserts allocator, width and height) starts the VP6 decoder
/// instance (VP6_StartDecoder); Decode(frameNumber, videoRenderable) asserts that frameNumber is the next frame, takes the
/// next chunk of the stream tap (SetStreamTapHandle) and decodes it into the renderable in the requested VideoFormat, on
/// the job scheduler (VP6_DecodeFrameToYUV_JOB) or on the calling thread (VP6_DecodeFrameToYUV) depending on mUseJOBs.
class VideoDecoder_Vp6 : public IVideoDecoder
{
    EA::Allocator::ICoreAllocator *mAllocator;
    rw::core::filesys::Stream *mStreamTapHandle;
    int mFrameNumber;
    unsigned int mWidth;
    unsigned int mHeight;
    PB_INSTANCE *mVp6Instance;
    VideoRenderable::VideoFormat mDecodedFormat;
    bool mUseJOBs;
    EA::Jobs::JobScheduler *mjobScheduler;
    EA::Jobs::JobAffinity mjobAffinity;

public:
    VideoDecoder_Vp6(VideoRenderable::VideoFormat, DecodeEnvironment, EA::Jobs::JobScheduler *jobScheduler, EA::Jobs::JobAffinity);

    virtual ~VideoDecoder_Vp6();

    virtual void Init(EA::Allocator::ICoreAllocator *allocator, unsigned int width, unsigned int height);

    virtual void Shutdown();

    virtual VideoRenderable::VideoFormat GetDecodedFormat();

    virtual void SetStreamTapHandle(rw::core::filesys::Stream *);

    virtual bool Decode(int frameNumber, VideoRenderable *videoRenderable);

    virtual int GetCurrentFrameNumber();

    unsigned int GetWidth();

    unsigned int GetHeight();

    rw::core::filesys::Stream *GetStreamTapHandle();
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_DECODERS_VIDEODECODER_VP6_H

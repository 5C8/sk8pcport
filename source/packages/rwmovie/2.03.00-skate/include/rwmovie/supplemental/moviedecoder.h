// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::MovieDecoder: runs the video decoder on its own thread over a pool of video renderables and
/// hands the movie player the decoded frames, the audio and the subtitles.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (class layout and
/// names from the Skate 2 PDB, rwmovie 3.01.01, which names this header; Skate 1 has the same 76-byte layout,
/// takes the decoder itself as ReleaseVideoRenderable's context and has no SetEventLogger or
/// BufferConsumedCallBack).

#ifndef RWMOVIE_SUPPLEMENTAL_MOVIEDECODER_H
#define RWMOVIE_SUPPLEMENTAL_MOVIEDECODER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA
{
    namespace Allocator
    {
        class ICoreAllocator;
    }
    namespace Thread
    {
        class Thread;
        class Semaphore;
    }
}

namespace rw
{
    namespace core
    {
        namespace filesys
        {
            class Stream;
        }
    }
}

namespace rw {
namespace movie {

class IVideoDecoder;
class IAudioDecoder;
class ISubtitleDecoder;
class IVideoRenderableOperations;
class VideoRenderable;
class AudioRenderable;
class SubtitleRenderable;
class VideoRenderableManager;
class EventLogger;

/// The decoding side of the movie player: owns the video renderables (in a VideoRenderableManager) and the
/// video decode thread, which fills EMPTY renderables in frame order while the semaphore counts them; Decode
/// hands the player the FILLED renderable of a frame, and the renderers give it back with
/// ReleaseVideoRenderable. The decoders and stream taps are set before PrepareDecoder (state CREATED).
class MovieDecoder
{
public:
    /// Life cycle of the decoder; the setters work only in STATE_CREATED.
    enum MovieDecoderState
    {
        STATE_CREATED = 0,
        STATE_PREPARED = 1,
        STATE_DECODING = 2,
        STATE_FINISHED = 3,
        STATE_SHUTDOWN = 4,
        STATE_ERROR = 5,
    };

private:
    EA::Allocator::ICoreAllocator *mAllocator;
    IVideoDecoder *mVideoDecoder;
    IAudioDecoder *mAudioDecoder;
    ISubtitleDecoder *mSubtitleDecoder;
    IVideoRenderableOperations *mVideoRenderableOperations;
    rw::core::filesys::Stream *mVideoStreamTapHandle;
    rw::core::filesys::Stream *mAudioStreamTapHandle;
    int mAudioStreamRequestId;
    rw::core::filesys::Stream *mSubtitleStreamTapHandle;
    EA::Thread::Thread *mVideoDecodeThread;
    void *mVideoDecodeThreadMem;
    EA::Thread::Semaphore *mEmptyVideoRenderablesSemaphore;
    void *mEmptyVideoRenderablesSemaphoreMem;
    VideoRenderableManager *mVideoRenderableManager;
    unsigned int mNumVideoRenderables;
    int mCurFrameNumber;
    unsigned int mTotalFrames;
    EventLogger *mEventLogger;   ///< Skate 2's name; Skate 1 only clears it.
    MovieDecoderState mState;

    MovieDecoder(const MovieDecoder &);

public:
    MovieDecoder(EA::Allocator::ICoreAllocator *);

    ~MovieDecoder();

    void SetVideoDecoder(IVideoDecoder *);

    void SetAudioDecoder(IAudioDecoder *);

    void SetSubtitleDecoder(ISubtitleDecoder *);

    void SetVideoRenderableOperations(IVideoRenderableOperations *);

    void SetVideoStreamTapHandle(rw::core::filesys::Stream *);

    void SetAudioStreamTapHandle(rw::core::filesys::Stream *, int);

    void SetSubtitleStreamTapHandle(rw::core::filesys::Stream *);

    void PrepareDecoder(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, int, unsigned int, unsigned int);

    void Decode(int, VideoRenderable **, SubtitleRenderable *);

    static void ReleaseVideoRenderable(VideoRenderable *, MovieDecoder *);

    static void AudioDecodeCallback(AudioRenderable **, IAudioDecoder *);

    void Shutdown();

private:
    MovieDecoder &operator=(const MovieDecoder &);

    static int VideoDecodeThreadFcn(void *);
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_SUPPLEMENTAL_MOVIEDECODER_H

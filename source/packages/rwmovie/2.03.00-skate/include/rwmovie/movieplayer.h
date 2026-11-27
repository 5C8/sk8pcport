// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RenderWare movie player: streams a movie file (EA chunk or AVI) with optional separate audio and
/// subtitle files, decodes it through the decoder interfaces and renders it through the renderer
/// interfaces.

#ifndef RWMOVIE_MOVIEPLAYER_H
#define RWMOVIE_MOVIEPLAYER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/filesys/stream.h"
#include "rwmovie/idecoder.h"
#include "rwmovie/irenderer.h"
#include "rwmovie/renderable.h"
#include "rwmovie/utils/aviutils.h"
#include "rwmovie/utils/eachunkutils.h"

namespace rw {
namespace movie {

class IAudioRenderer;
class IVideoRenderer;
class MovieDecoder;
class MovieRenderer;
class MovieTimer;
class EventLogger;

/// Plays one movie: opens the video (and optional audio/subtitle) files, prepares the decoders,
/// then each frame decodes ahead (Decode) and shows the frame due at the movie timer (Render), with
/// position, scale, volume, audio track and pause controls; MoviePlayerState tracks its progress.
class MoviePlayer
{
public:
    enum MoviePlayerState
    {
        STATE_CREATED = 0,
        STATE_FILESOPENED = 1,
        STATE_PREPARED = 2,
        STATE_PLAYING = 3,
        STATE_PAUSED = 4,
        STATE_FINISHED = 5,
        STATE_SHUTDOWN = 6,
        STATE_ERROR = 7,
    };

    // Initialized in-class: the library and the game use the values as immediates (OpenFiles); the storage
    // the map lists is in fe_lib.obj (values read from there).
    static const int MOVIE_STREAM_BUFFER_SIZE = 0x400000;
    static const int MOVIE_GREEDY_THRESHOLD = 0;
    static const int MOVIE_READ_BLOCK_SIZE = 0;
    static const int MOVIE_MIN_BUFFERING_SIZE = 0;
    static const int MOVIE_MAX_BUFFERING_SIZE = 0;
    static const int AUDIO_STREAM_BUFFER_SIZE = 0x20000;
    static const int AUDIO_GREEDY_THRESHOLD = 0;
    static const int SUBTITLE_STREAM_BUFFER_SIZE = 0x4000;
    static const int SUBTITLE_GREEDY_THRESHOLD = 0;
private:
    EA::Allocator::ICoreAllocator *mAllocator;
    rw::core::filesys::Stream::ParseReturnValue (*mStreamerParseFunc)(void *, unsigned int, int, void *, bool (*)(void *, void *), void *, unsigned int *);
    bool (*mStreamerVideoFilterFunc)(void *, void *);
    bool (*mStreamerAudioFilterFunc)(void *, void *);
    bool (*mStreamerDataFilterFunc)(void *, void *);
    bool (*mStreamerSubtitleFilterFunc)(void *, void *);
    StreamerContext mStreamingContext;
    StreamerContext mAudioStreamingContext;
    StreamerContext mSubtitleStreamingContext;
    IVideoDecoder *mVideoDecoder;
    IAudioDecoder *mAudioDecoder;
    ISubtitleDecoder *mSubtitleDecoder;
    IVideoRenderer *mVideoRenderer;
    IAudioRenderer *mAudioRenderer;
    ISubtitleRenderer *mSubtitleRenderer;
    IVideoRenderableOperations *mVideoRenderableOperations;
    void (*mDataCallbackFunc)(void *, unsigned int, void *);
    void *mDataCallbackFuncContext;
    const char *mVideoFilePath;
    __int64 mVideoFilePathOffset;
    unsigned __int64 mVideoFilePathSize;
    const char *mAudioFilePath;
    unsigned int mAudioFilePathSize;
    const char *mSubtitleFilePath;
    unsigned int mSubtitleFilePathSize;
    bool mPreloadVideoFile;
    bool mPreloadAudioFile;
    bool mPreloadSubtitleFile;
    int mNumberAudioTracks;
    int mSelectedAudioTrack;
    float mVolume;
    float mVideoPositionX;
    float mVideoPositionY;
    float mVideoPositionZ;
    float mVideoScaleX;
    float mVideoScaleY;
    unsigned int mWidth;
    unsigned int mHeight;
    unsigned int mTotalFrames;
    unsigned int mSamplesPerSecond;
    unsigned int mNumChannels;
    unsigned int mBitsPerSample;
    bool mHasVideo;
    bool mHasAudio;
    VideoRenderable *mCurrentVideoRenderable;
    SubtitleRenderable mCurrentSubtitleRenderable;
    float mPlaybackFps;
    float mVideoRenderingDelay;
    int mLastRenderedFrame;
    int mGoalFrame;
    int mPreviousGoalFrame;
    int mVideoDecodeThreadProcessor;
    unsigned int mNumVideoRenderables;
    MovieDecoder *mMovieDecoder;
    MovieRenderer *mMovieRenderer;
    MovieTimer *mMovieTimer;
    void *mMovieStreamBuffer;
    rw::core::filesys::Handle *mVideoFileHandle;
    rw::core::filesys::Stream *mVideoStream;
    rw::core::filesys::Stream *mDataStream;
    rw::core::filesys::Stream *mHeaderStream;
    rw::core::filesys::Stream *mNullStream;
    int mAudioStreamRequestId;
    void *mAudioStreamBuffer;
    rw::core::filesys::Handle *mAudioFileHandle;
    rw::core::filesys::Stream *mAudioStream;
    rw::core::filesys::Stream *mAudioHeaderStream;
    rw::core::filesys::Stream *mAudioNullStream;
    void *mSubtitleStreamBuffer;
    rw::core::filesys::Handle *mSubtitleFileHandle;
    rw::core::filesys::Stream *mSubtitleStream;
    rw::core::filesys::Stream *mSubtitleHeaderStream;
    rw::core::filesys::Stream *mSubtitleNullStream;
    void *mSubtitlePreloadBuffer;
    void *mAudioPreloadBuffer;
    void *mVideoPreloadBuffer;
    MoviePlayer::MoviePlayerState mState;
    EAChunkUtils::EAChunkParseData mEAChunkParseData;
    EAChunkUtils::EAChunkFilterContext mEAChunkFilterContext;
    EAChunkUtils::EAChunkFilterContext mEAChunkAudioFilterContext;
    EAChunkUtils::EAChunkFilterContext mEAChunkSubtitleFilterContext;
    bool mIsAVIFile;
    AVIUtils::AVIFilterContext mAVIFilterContext;
    bool mEnableEventLogger;
    EventLogger *mEventLogger;

public:
    MoviePlayer(EA::Allocator::ICoreAllocator *allocator);

    ~MoviePlayer();

    void SetStreamerParseFunc(rw::core::filesys::Stream::ParseReturnValue (&streamerParseFunc)(void *, unsigned int, int, void *, bool (*)(void *, void *), void *, unsigned int *));

    void SetStreamerVideoFilterFunc(bool (&streamerVideoFilterFunc)(void *, void *));

    void SetStreamerAudioFilterFunc(bool (&streamerAudioFilterFunc)(void *, void *));

    void SetStreamerSubtitleFilterFunc(bool (&streamerSubtitleFilterFunc)(void *, void *), void *streamerSubtitleFilterContext);

    void SetVideoDecoder(IVideoDecoder *videoDecoder);

    void SetAudioDecoder(IAudioDecoder *audioDecoder);

    void SetSubtitleDecoder(ISubtitleDecoder *subtitleDecoder);

    void SetVideoRenderer(IVideoRenderer *videoRenderer);

    void SetAudioRenderer(IAudioRenderer *audioRenderer);

    void SetSubtitleRenderer(ISubtitleRenderer *subtitleRenderer);

    void SetVideoRenderableOperations(IVideoRenderableOperations *videoRenderableOperations);

    void SetDataCallback(void (*dataCallbackFunc)(void *, unsigned int, void *), void *context, bool (*streamerDataFilterFunc)(void *, void *));

    void EnablePreloadVideoFile();

    void EnablePreloadAudioFile();

    void EnablePreloadSubtitleFile();

    int SetVideoFile(const char *videoFilePath, __int64 offset, __int64 size);

    int SetAudioFile(const char *audioFilePath);

    int SetSubtitleFile(const char *subtitleFilePath);

    void OpenFiles(int, int, int, int, int);

    int GetNumberAudioTracks();

    int SetAudioTrack(int audioTrackNumber);

    void SetVolume(float volume);

    float GetVolume();

    unsigned int GetVideoWidth();

    unsigned int GetVideoHeight();

    float GetVideoPlaybackFps();

    unsigned int GetNumVideoFrames();

    void SetVideoPositionX(float x);

    void SetVideoPositionY(float y);

    void SetVideoPositionZ(float z);

    float GetVideoPositionX();

    float GetVideoPositionY();

    float GetVideoPositionZ();

    void SetVideoScaleX(float sx);

    void SetVideoScaleY(float sy);

    float GetVideoScaleX();

    float GetVideoScaleY();

    void SetVideoDecodeThreadProcessor(int videoDecodeThreadProcessor);

    void SetNumVideoRenderables(unsigned int numVideoRenderables);

    void SetNumVideoRenderablesToPreDecode(unsigned int numVideoRenderablesToPreDecode);

    unsigned int GetNumVideoRenderablesDecoded();

    void EnableEventLogger();

    bool PreparePlayer(bool blockUntilPrepared);

    bool IsFinished();

    bool IsTimeForNextFrame();

    void Decode();

    void Render();

    int GetCurrentFrameNumber()
    {
        if (mCurrentVideoRenderable != NULL)
            return mCurrentVideoRenderable->GetFrameNumber();
        else
            return 0;
    }

    int GetGoalFrameNumber();

    void Pause();

    void UnPause();

    void Shutdown();

    int GetFileStreamBufferSize();

    int GetFileStreamBufferUsage();

    MoviePlayer::MoviePlayerState GetState()
    {
        return mState;
    }

    bool IsBufferFilling() const
    {
        return mStreamingContext.bufferFilling;
    }

private:
    rw::core::filesys::Handle *OpenFile(const char *filePath);

    void CloseFile(rw::core::filesys::Handle *handle);

    unsigned __int64 ReadFile(rw::core::filesys::Handle *handle, void *buffer, unsigned __int64 size, unsigned __int64 offset);
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_MOVIEPLAYER_H

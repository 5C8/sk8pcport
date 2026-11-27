// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::MoviePlayer: opens the movie file (EA chunk or AVI) and the optional separate audio and subtitle
/// files as streams, prepares the decoder and renderer from the movie header, then decodes and renders the
/// frame due at the movie clock.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (asserts on the
/// binary's lines; names from the Skate 2 PDB, rwmovie 3.01.01, which has the same file).

#include "rwmovie/movieplayer.h"
#include <new>
#include "coreallocator/icoreallocator_interface.h"
#include "eaassert/eaassert.h"
#include "eathread/eathread.h"
#include "rw/core/filesys/async.h"
#include "rw/core/filesys/directory.h"
#include "rw/core/filesys/stream.h"
#include "rwmovie/supplemental/eventlogger.h"
#include "rwmovie/supplemental/moviedecoder.h"
#include "rwmovie/supplemental/movierenderer.h"
#include "movietimer.h"

namespace rw {
namespace movie {

/**
  \brief The default data filter: selects the chunks of type 'DATA'.
  \param pData          The chunk.
  \param filterContext  Not used.
*/
// 0x839CA9D0
bool DefaultStreamerDataFilterFunc(void *pData, void *filterContext)
{
    const char *chunkType = static_cast<const char *>(pData);
    if (chunkType[0] == 'D' && chunkType[1] == 'A' && chunkType[2] == 'T' && chunkType[3] == 'A')
        return true;
    return false;
}

/// \brief The filter of the null taps: takes every chunk (they only drain the stream).
// 0x839CAA10
bool MyStreamerNullFilterFunc(void *pData, void *filterContext)
{
    return true;
}
#line 75
/**
  \brief Creates the player: default settings (volume and scale 1, 8 video renderables, decode thread on
         processor 2) and the movie decoder, renderer and timer from the allocator; state ERROR without an
         allocator.
  \param allocator  The allocator for everything the player creates.
*/
// 0x839CDAA0
MoviePlayer::MoviePlayer(EA::Allocator::ICoreAllocator *allocator)
{
    EA_ASSERT_MSG(allocator, "MoviePlayer::MoviePlayer: allocator is NULL\n");

    mAllocator = allocator;
    mStreamerParseFunc = NULL;
    mStreamerVideoFilterFunc = NULL;
    mStreamerAudioFilterFunc = NULL;
    mVideoDecoder = NULL;
    mVolume = 1.0f;
    mAudioDecoder = NULL;
    mVideoScaleX = 1.0f;
    mSubtitleDecoder = NULL;
    mVideoScaleY = 1.0f;
    mVideoRenderer = NULL;
    mAudioRenderer = NULL;
    mVideoPositionX = 0.0f;
    mSubtitleRenderer = NULL;
    mVideoPositionY = 0.0f;
    mVideoRenderableOperations = NULL;
    mVideoPositionZ = 0.0f;
    mDataCallbackFunc = NULL;
    mPlaybackFps = 0.0f;
    mStreamerDataFilterFunc = NULL;
    mVideoDecodeThreadProcessor = 2;
    mVideoRenderingDelay = 0.0f;
    mStreamerSubtitleFilterFunc = NULL;
    mVideoFilePath = NULL;
    mAudioFilePath = NULL;
    mSubtitleFilePath = NULL;
    mPreloadVideoFile = false;
    mPreloadAudioFile = false;
    mPreloadSubtitleFile = false;
    mNumberAudioTracks = 0;
    mSelectedAudioTrack = 0;
    mWidth = 0;
    mHeight = 0;
    mTotalFrames = 0;
    mSamplesPerSecond = 0;
    mNumChannels = 0;
    mBitsPerSample = 0;
    mHasVideo = false;
    mHasAudio = false;
    mCurrentVideoRenderable = NULL;
    mNumVideoRenderables = 8;
    mLastRenderedFrame = -1;
    mPreviousGoalFrame = -1;
    mGoalFrame = 0;
    mAudioStreamRequestId = 0;
    mMovieStreamBuffer = NULL;
    mVideoFileHandle = NULL;
    mVideoStream = NULL;
    mDataStream = NULL;
    mHeaderStream = NULL;
    mNullStream = NULL;
    mAudioStreamBuffer = NULL;
    mAudioFileHandle = NULL;
    mAudioStream = NULL;
    mAudioHeaderStream = NULL;
    mAudioNullStream = NULL;
    mSubtitleStreamBuffer = NULL;
    mSubtitleFileHandle = NULL;
    mSubtitleStream = NULL;
    mSubtitleHeaderStream = NULL;
    mSubtitleNullStream = NULL;
    mSubtitlePreloadBuffer = NULL;
    mAudioPreloadBuffer = NULL;
    mVideoPreloadBuffer = NULL;

    // The three EA chunk filters share the parse data.
    mEAChunkFilterContext.parseData = &mEAChunkParseData;
    mEAChunkAudioFilterContext.parseData = &mEAChunkParseData;
    mEAChunkSubtitleFilterContext.parseData = &mEAChunkParseData;

    mEnableEventLogger = false;
    mEventLogger = NULL;

    if (allocator != NULL)
    {
#line 190
        mMovieDecoder = static_cast<MovieDecoder *>(mAllocator->Alloc(sizeof(MovieDecoder), "MovieDecoder object", EA::Allocator::MEM_PERM, 4, 0));
        mMovieDecoder = new (mMovieDecoder) MovieDecoder(mAllocator);
        EA_ASSERT_MSG(mMovieDecoder, "MoviePlayer::MoviePlayer: Unable to create MovieDecoder\n");


        mMovieRenderer = static_cast<MovieRenderer *>(mAllocator->Alloc(sizeof(MovieRenderer), "MovieRenderer object", EA::Allocator::MEM_PERM, 4, 0));
        mMovieRenderer = new (mMovieRenderer) MovieRenderer(mAllocator);
        EA_ASSERT_MSG(mMovieRenderer, "MoviePlayer::MoviePlayer: Unable to create MovieRenderer\n");


        mMovieTimer = static_cast<MovieTimer *>(mAllocator->Alloc(sizeof(MovieTimer), "MovieTimer object", EA::Allocator::MEM_PERM, 4, 0));
        mMovieTimer = new (mMovieTimer) MovieTimer(mAllocator);
        EA_ASSERT_MSG(mMovieTimer, "MoviePlayer::MoviePlayer: Unable to create MovieTimer\n");

        mState = STATE_CREATED;
    }
    else
    {
        mState = STATE_ERROR;
    }

    mIsAVIFile = false;
}

/**
  \brief Dumps and destroys the event logger, then destroys the timer, renderer and decoder (Shutdown first
         releases the streams and buffers).
*/
// 0x839CDE58
MoviePlayer::~MoviePlayer()
{
    if (mEventLogger != NULL)
    {
        mEventLogger->Dump();
        mEventLogger->~EventLogger();
        mAllocator->Free(mEventLogger, 0);
        mEventLogger = NULL;
    }

    if (mMovieTimer != NULL)
    {
        mMovieTimer->~MovieTimer();
        mAllocator->Free(mMovieTimer, 0);
        mMovieTimer = NULL;
    }

    if (mMovieRenderer != NULL)
    {
        mMovieRenderer->~MovieRenderer();
        mAllocator->Free(mMovieRenderer, 0);
        mMovieRenderer = NULL;
    }

    if (mMovieDecoder != NULL)
    {
        mMovieDecoder->~MovieDecoder();
        mAllocator->Free(mMovieDecoder, 0);
        mMovieDecoder = NULL;
    }
}
#line 262
/// \brief Sets the parse function that splits the movie file into chunks (before OpenFiles).
// 0x839CAB58
void MoviePlayer::SetStreamerParseFunc(rw::core::filesys::Stream::ParseReturnValue (&streamerParseFunc)(void *, unsigned int, int, void *, bool (*)(void *, void *), void *, unsigned int *))
{
    switch (mState)
    {
        case STATE_CREATED:
            mStreamerParseFunc = streamerParseFunc;
            break;
        case STATE_FILESOPENED:
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetStreamerParseFunc: files already opened\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetStreamerParseFunc: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetStreamerParseFunc: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetStreamerParseFunc: default case error\n");
            break;
    }
}


/// \brief Sets the filter that selects the video chunks (before OpenFiles).
// 0x839CAC90
void MoviePlayer::SetStreamerVideoFilterFunc(bool (&streamerVideoFilterFunc)(void *, void *))
{
    switch (mState)
    {
        case STATE_CREATED:
            mStreamerVideoFilterFunc = streamerVideoFilterFunc;
            break;
        case STATE_FILESOPENED:
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetStreamerVideoFilterFunc: files already opened\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetStreamerVideoFilterFunc: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetStreamerVideoFilterFunc: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetStreamerVideoFilterFunc: default case error\n");
            break;
    }
}


/// \brief Sets the filter that selects the audio chunks (before OpenFiles).
// 0x839CADC8
void MoviePlayer::SetStreamerAudioFilterFunc(bool (&streamerAudioFilterFunc)(void *, void *))
{
    switch (mState)
    {
        case STATE_CREATED:
            mStreamerAudioFilterFunc = streamerAudioFilterFunc;
            break;
        case STATE_FILESOPENED:
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetStreamerAudioFilterFunc: files already opened\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetStreamerAudioFilterFunc: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetStreamerAudioFilterFunc: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetStreamerAudioFilterFunc: default case error\n");
            break;
    }
}

/// \brief Sets the filter that selects the subtitle chunks and its context (before OpenFiles).
// 0x839CAF00
void MoviePlayer::SetStreamerSubtitleFilterFunc(bool (&streamerSubtitleFilterFunc)(void *, void *), void *streamerSubtitleFilterContext)
{
    switch (mState)
    {
        case STATE_CREATED:
            mStreamerSubtitleFilterFunc = streamerSubtitleFilterFunc;
            mEAChunkParseData.subtitleFilterContext = streamerSubtitleFilterContext;
            break;
        case STATE_FILESOPENED:
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetStreamerSubtitleFilterFunc: files already opened\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetStreamerSubtitleFilterFunc: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetStreamerSubtitleFilterFunc: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetStreamerSubtitleFilterFunc: default case error\n");
            break;
    }
}


/// \brief Sets the video decoder (before PreparePlayer).
// 0x839CB040
void MoviePlayer::SetVideoDecoder(IVideoDecoder *videoDecoder)
{
    switch (mState)
    {
        case STATE_CREATED:
        case STATE_FILESOPENED:
            mVideoDecoder = videoDecoder;
            break;
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetVideoDecoder: MoviePlayer already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetVideoDecoder: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetVideoDecoder: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetVideoDecoder: default case error\n");
            break;
    }
}

/// \brief Sets the audio decoder (before PreparePlayer).
// 0x839CB178
void MoviePlayer::SetAudioDecoder(IAudioDecoder *audioDecoder)
{
    switch (mState)
    {
        case STATE_CREATED:
        case STATE_FILESOPENED:
            mAudioDecoder = audioDecoder;
            break;
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetAudioDecoder: MoviePlayer already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetAudioDecoder: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetAudioDecoder: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetAudioDecoder: default case error\n");
            break;
    }
}

/// \brief Sets the subtitle decoder (before PreparePlayer).
// 0x839CB2B0
void MoviePlayer::SetSubtitleDecoder(ISubtitleDecoder *subtitleDecoder)
{
    switch (mState)
    {
        case STATE_CREATED:
        case STATE_FILESOPENED:
            mSubtitleDecoder = subtitleDecoder;
            mMovieDecoder->SetSubtitleDecoder(subtitleDecoder);
            break;
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetSubtitleDecoder: MoviePlayer already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetSubtitleDecoder: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetSubtitleDecoder: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetSubtitleDecoder: default case error\n");
            break;
    }
}

/// \brief Sets the video renderer (before PreparePlayer).
// 0x839CB3F8
void MoviePlayer::SetVideoRenderer(IVideoRenderer *videoRenderer)
{
    switch (mState)
    {
        case STATE_CREATED:
        case STATE_FILESOPENED:
            mVideoRenderer = videoRenderer;
            break;
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetVideoRenderer: MoviePlayer already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetVideoRenderer: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetVideoRenderer: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetVideoRenderer: default case error\n");
            break;
    }
}

/// \brief Sets the audio renderer (also the movie clock) (before PreparePlayer).
// 0x839CB530
void MoviePlayer::SetAudioRenderer(IAudioRenderer *audioRenderer)
{
    switch (mState)
    {
        case STATE_CREATED:
        case STATE_FILESOPENED:
            mAudioRenderer = audioRenderer;
            mMovieTimer->SetAudioRenderer(audioRenderer);
            break;
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetAudioRenderer: MoviePlayer already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetAudioRenderer: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetAudioRenderer: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetAudioRenderer: default case error\n");
            break;
    }
}

/// \brief Sets the subtitle renderer (before PreparePlayer).
// 0x839CB678
void MoviePlayer::SetSubtitleRenderer(ISubtitleRenderer *subtitleRenderer)
{
    switch (mState)
    {
        case STATE_CREATED:
        case STATE_FILESOPENED:
            mSubtitleRenderer = subtitleRenderer;
            mMovieRenderer->SetSubtitleRenderer(subtitleRenderer);
            break;
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetSubtitleRenderer: MoviePlayer already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetSubtitleRenderer: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetSubtitleRenderer: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetSubtitleRenderer: default case error\n");
            break;
    }
}

/// \brief Sets the operations on the video renderables (before PreparePlayer).
// 0x839CB7C0
void MoviePlayer::SetVideoRenderableOperations(IVideoRenderableOperations *videoRenderableOperations)
{
    switch (mState)
    {
        case STATE_CREATED:
        case STATE_FILESOPENED:
            mVideoRenderableOperations = videoRenderableOperations;
            mMovieDecoder->SetVideoRenderableOperations(videoRenderableOperations);
            break;
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetVideoRenderableOperations: MoviePlayer already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetVideoRenderableOperations: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetVideoRenderableOperations: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetVideoRenderableOperations: default case error\n");
            break;
    }
}
/// \brief Sets the data chunks' callback (with its context) and filter (NULL: chunks of type 'DATA'); before OpenFiles.
// 0x839CB908
void MoviePlayer::SetDataCallback(void (*dataCallbackFunc)(void *, unsigned int, void *), void *context, bool (*streamerDataFilterFunc)(void *, void *))
{
    EA_ASSERT_MSG(dataCallbackFunc, "MoviePlayer::SetDataCallback: Data callback function is NULL\n");
    switch (mState)
    {
        case STATE_CREATED:
            mDataCallbackFunc = dataCallbackFunc;
            mDataCallbackFuncContext = context;
            if (streamerDataFilterFunc != NULL)
                mStreamerDataFilterFunc = streamerDataFilterFunc;
            else
                mStreamerDataFilterFunc = DefaultStreamerDataFilterFunc;
            break;

        case STATE_FILESOPENED:
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetDataCallback: MoviePlayer already opened\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetDataCallback: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetDataCallback: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetDataCallback: default case error\n");
            break;
    }
}

/// \brief Makes OpenFiles read the whole video file into memory and stream it from there.
// 0x839CBA80
void MoviePlayer::EnablePreloadVideoFile()
{
    switch (mState)
    {
        case STATE_CREATED:
            mPreloadVideoFile = true;
            break;
        case STATE_FILESOPENED:
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::EnablePreloadVideoFile: files already opened\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::EnablePreloadVideoFile: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::EnablePreloadVideoFile: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::EnablePreloadVideoFile: default case error\n");
            break;
    }
}
/// \brief Makes OpenFiles read the whole audio file into memory and stream it from there.
// 0x839CBBC0
void MoviePlayer::EnablePreloadAudioFile()
{
    switch (mState)
    {
        case STATE_CREATED:
            mPreloadAudioFile = true;
            break;
        case STATE_FILESOPENED:
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::EnablePreloadAudioFile: files already opened\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::EnablePreloadAudioFile: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::EnablePreloadAudioFile: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::EnablePreloadAudioFile: default case error\n");
            break;
    }
}
/// \brief Makes OpenFiles read the whole subtitle file into memory and stream it from there.
// 0x839CBD00
void MoviePlayer::EnablePreloadSubtitleFile()
{
    switch (mState)
    {
        case STATE_CREATED:
            mPreloadSubtitleFile = true;
            break;
        case STATE_FILESOPENED:
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::EnablePreloadSubtitleFile: files already opened\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::EnablePreloadSubtitleFile: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::EnablePreloadSubtitleFile: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::EnablePreloadSubtitleFile: default case error\n");
            break;
    }
}

#line 705
/**
  \brief Opens the movie file (the part of it from \a offset, \a size bytes; size 0: to the end); a name ending
         in ".avi" is an AVI file, any other an EA chunk file. Before OpenFiles.
  \param videoFilePath  The movie file.
  \param offset         Where the movie starts in the file.
  \param size           The movie's size in bytes, or 0.
  \return               0, or -1 when the file cannot be opened (or in a wrong state).
*/
// 0x839CDF60
int MoviePlayer::SetVideoFile(const char *videoFilePath, __int64 offset, __int64 size)
{
    switch (mState)
    {
        case STATE_CREATED:
        {
            mVideoFileHandle = OpenFile(videoFilePath);
            if (mVideoFileHandle != NULL)
            {
                mVideoFilePath = videoFilePath;
                mVideoFilePathOffset = offset;
                if (size != 0)
                    mVideoFilePathSize = size;
                else
                    mVideoFilePathSize = rw::core::filesys::GetSize(mVideoFileHandle);

                // An AVI file by its extension.
                const char *end = videoFilePath;
                while (*end != '\0')
                    ++end;
                mIsAVIFile = end - videoFilePath >= 4 && end[-4] == '.' && end[-3] == 'a' && end[-2] == 'v' && end[-1] == 'i';
                return 0;
            }

            mVideoFilePath = NULL;
            mVideoFilePathOffset = 0;
            mVideoFilePathSize = 0;
            return -1;
        }

        case STATE_FILESOPENED:
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetVideoFile: files already opened\n");
            return -1;

        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetVideoFile: MoviePlayer is shutdown\n");
            return -1;

        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetVideoFile: MoviePlayer error\n");
            return -1;

        default:
            EA_FAIL_MSG("MoviePlayer::SetVideoFile: default case error\n");
            return -1;
    }
}

#line 776
/**
  \brief Opens a separate audio file (before OpenFiles).
  \param audioFilePath  The audio file.
  \return               0, or -1 when the file cannot be opened (or in a wrong state).
*/
// 0x839CE158
int MoviePlayer::SetAudioFile(const char *audioFilePath)
{
    switch (mState)
    {
        case STATE_CREATED:
            mAudioFileHandle = OpenFile(audioFilePath);
            if (mAudioFileHandle != NULL)
            {
                mAudioFilePath = audioFilePath;
                mAudioFilePathSize = static_cast<unsigned int>(rw::core::filesys::GetSize(mAudioFileHandle));
                return 0;
            }
            mAudioFilePath = NULL;
            mAudioFilePathSize = 0;
            return -1;

        case STATE_FILESOPENED:
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetAudioFile: files already opened\n");
            return -1;

        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetAudioFile: MoviePlayer is shutdown\n");
            return -1;

        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetAudioFile: MoviePlayer error\n");
            return -1;

        default:
            EA_FAIL_MSG("MoviePlayer::SetAudioFile: default case error\n");
            return -1;
    }
}

#line 831
/**
  \brief Opens a separate subtitle file (before OpenFiles).
  \param subtitleFilePath  The subtitle file.
  \return                  0, or -1 when the file cannot be opened (or in a wrong state).
*/
// 0x839CE2D8
int MoviePlayer::SetSubtitleFile(const char *subtitleFilePath)
{
    switch (mState)
    {
        case STATE_CREATED:
            mSubtitleFileHandle = OpenFile(subtitleFilePath);
            if (mSubtitleFileHandle != NULL)
            {
                mSubtitleFilePath = subtitleFilePath;
                mSubtitleFilePathSize = static_cast<unsigned int>(rw::core::filesys::GetSize(mSubtitleFileHandle));
                return 0;
            }
            mSubtitleFilePath = NULL;
            mSubtitleFilePathSize = 0;
            return -1;

        case STATE_FILESOPENED:
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetSubtitleFile: files already opened\n");
            return -1;

        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetSubtitleFile: MoviePlayer is shutdown\n");
            return -1;

        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetSubtitleFile: MoviePlayer error\n");
            return -1;

        default:
            EA_FAIL_MSG("MoviePlayer::SetSubtitleFile: default case error\n");
            return -1;
    }
}

#line 898
/**
  \brief Creates the streams of the files set and queues the files (or, when preloading, reads each file into
         memory and queues that): the audio file's stream with header and null taps, the movie stream with taps
         for the audio (when there is no audio file), the data, the header and a null tap, the subtitle stream
         with header and null taps.
  \param movieStreamBufferSize  Size of the movie stream's buffer.
  \param movieGreedyThreshold   Greedy level of the movie stream.
  \param readBlockSize          Read block size of every stream.
  \param bufferingMinSize       Buffering limits of the streaming contexts.
  \param bufferingMaxSize
*/
// 0x839CE458
void MoviePlayer::OpenFiles(int movieStreamBufferSize, int movieGreedyThreshold, int readBlockSize, int bufferingMinSize, int bufferingMaxSize)
{
    switch (mState)
    {
        case STATE_CREATED:
        {
            if (mAudioFilePath != NULL)
            {
                mAudioStreamBuffer = mAllocator->Alloc(AUDIO_STREAM_BUFFER_SIZE, "Audio Stream Buffer", EA::Allocator::MEM_PERM, 16, 0);
                mAudioStream = rw::core::filesys::Stream::Create(2, mAudioStreamBuffer, AUDIO_STREAM_BUFFER_SIZE, readBlockSize, NULL, NULL);
                mAudioStream->SetGreedyLevel(AUDIO_GREEDY_THRESHOLD);
                int tapNum = mAudioStream->TapNum();
                mAudioStream->SetFilter(tapNum, mStreamerAudioFilterFunc, &mEAChunkAudioFilterContext);
                mAudioHeaderStream = mAudioStream->CreateTap();
                tapNum = mAudioHeaderStream->TapNum();
                mAudioStream->SetFilter(tapNum, EAChunkUtils::EAChunkStreamerHeaderFilterFunc, &mEAChunkAudioFilterContext);
                mAudioNullStream = mAudioStream->CreateTap();
                tapNum = mAudioNullStream->TapNum();
                mAudioStream->SetFilter(tapNum, MyStreamerNullFilterFunc, &mEAChunkAudioFilterContext);

                mAudioStreamingContext.streamEnd = NULL;
                mAudioStreamingContext.fileLength = mAudioFilePathSize;
                mAudioStreamingContext.bytesSoFar = 0;
                mAudioStreamingContext.bufferFilling = true;
                mAudioStreamingContext.bufferingMinSize = bufferingMinSize;
                mAudioStreamingContext.bufferingMaxSize = bufferingMaxSize;

                if (mPreloadAudioFile)
                {
                    rw::core::filesys::Handle *audioFileHandle = OpenFile(mAudioFilePath);
                    mAudioPreloadBuffer = mAllocator->Alloc(mAudioFilePathSize, "Audio Preload Buffer", EA::Allocator::MEM_PERM, 4, 0);
                    EA_ASSERT_MSG(mAudioPreloadBuffer, "Failed to allocate memory to preload the Audio file!");





                    unsigned __int64 numBytesRead = ReadFile(audioFileHandle, mAudioPreloadBuffer, mAudioFilePathSize, 0);
                    EA_ASSERT_MSG(numBytesRead == mAudioFilePathSize, " Failed to load the Audio file during the preload!");
                    CloseFile(audioFileHandle);

                    mAudioStreamRequestId = mAudioStream->QueueMem(mAudioPreloadBuffer, mAudioFilePathSize, mStreamerParseFunc, &mAudioStreamingContext);
                }
                else
                {
                    mAudioStreamRequestId = mAudioStream->QueueFile(mAudioFileHandle, 0, mStreamerParseFunc, &mAudioStreamingContext);
                }
            }

            if (mVideoFilePath != NULL)
            {
                mMovieStreamBuffer = mAllocator->Alloc(movieStreamBufferSize, "Video Stream Buffer", EA::Allocator::MEM_PERM, 16, 0);
                mVideoStream = rw::core::filesys::Stream::Create(2, mMovieStreamBuffer, movieStreamBufferSize, readBlockSize, NULL, NULL);
                mVideoStream->SetGreedyLevel(movieGreedyThreshold);

                // The taps of an AVI file filter with the AVI context, the others with the EA chunk one.
                void *filterContext = mIsAVIFile ? static_cast<void *>(&mAVIFilterContext) : static_cast<void *>(&mEAChunkFilterContext);
                int tapNum = mVideoStream->TapNum();
                mVideoStream->SetFilter(tapNum, mStreamerVideoFilterFunc, filterContext);

                // Without an audio file the audio comes from the movie stream.
                if (mAudioStreamRequestId == 0 && mStreamerAudioFilterFunc != NULL)
                {
                    mAudioStream = mVideoStream->CreateTap();
                    tapNum = mAudioStream->TapNum();
                    mVideoStream->SetFilter(tapNum, mStreamerAudioFilterFunc, filterContext);
                }

                if (mDataCallbackFunc != NULL && mStreamerDataFilterFunc != NULL)
                {
                    mDataStream = mVideoStream->CreateTap();
                    tapNum = mDataStream->TapNum();
                    mVideoStream->SetFilter(tapNum, mStreamerDataFilterFunc, filterContext);
                }

                mHeaderStream = mVideoStream->CreateTap();
                tapNum = mHeaderStream->TapNum();
                if (mIsAVIFile)
                    mHeaderStream->SetFilter(tapNum, AVIUtils::AVIStreamerHeaderFilterFunc, filterContext);
                else
                    mHeaderStream->SetFilter(tapNum, EAChunkUtils::EAChunkStreamerHeaderFilterFunc, filterContext);
                mNullStream = mVideoStream->CreateTap();
                tapNum = mNullStream->TapNum();
                mVideoStream->SetFilter(tapNum, MyStreamerNullFilterFunc, filterContext);

                mStreamingContext.streamEnd = NULL;
                mStreamingContext.fileLength = static_cast<unsigned int>(mVideoFilePathSize);
                mStreamingContext.bytesSoFar = 0;
                mStreamingContext.bufferFilling = true;
                mStreamingContext.bufferingMinSize = bufferingMinSize;
                mStreamingContext.bufferingMaxSize = bufferingMaxSize;

                // Without an audio file the movie's request is the audio stream's too.
                if (mPreloadVideoFile)
                {
                    rw::core::filesys::Handle *videoFileHandle = OpenFile(mVideoFilePath);
#line 1058
                    mVideoPreloadBuffer = mAllocator->Alloc(static_cast<unsigned int>(mVideoFilePathSize), "Video Preload Buffer", EA::Allocator::MEM_PERM, 4, 0);
                    EA_ASSERT_MSG(mVideoPreloadBuffer, "Failed to allocate memory to preload the Video file!");





                    unsigned __int64 numBytesRead = ReadFile(videoFileHandle, mVideoPreloadBuffer, mVideoFilePathSize, mVideoFilePathOffset);
                    EA_ASSERT_MSG(numBytesRead == mVideoFilePathSize, " Failed to load the Video file during the preload!");
                    CloseFile(videoFileHandle);

                    if (mAudioStreamRequestId != 0)
                        mVideoStream->QueueMem(mVideoPreloadBuffer, static_cast<unsigned int>(mVideoFilePathSize), mStreamerParseFunc, &mStreamingContext);
                    else
                        mAudioStreamRequestId = mVideoStream->QueueMem(mVideoPreloadBuffer, static_cast<unsigned int>(mVideoFilePathSize), mStreamerParseFunc, &mStreamingContext);
                }
                else
                {
                    if (mAudioStreamRequestId != 0)
                        mVideoStream->QueueFile(mVideoFileHandle, mVideoFilePathOffset, mStreamerParseFunc, &mStreamingContext);
                    else
                        mAudioStreamRequestId = mVideoStream->QueueFile(mVideoFileHandle, mVideoFilePathOffset, mStreamerParseFunc, &mStreamingContext);
                }
            }

            if (mSubtitleFilePath != NULL)
            {
                mSubtitleStreamBuffer = mAllocator->Alloc(SUBTITLE_STREAM_BUFFER_SIZE, "Subtitle Stream Buffer", EA::Allocator::MEM_PERM, 16, 0);
                mSubtitleStream = rw::core::filesys::Stream::Create(2, mSubtitleStreamBuffer, SUBTITLE_STREAM_BUFFER_SIZE, readBlockSize, NULL, NULL);
                mSubtitleStream->SetGreedyLevel(SUBTITLE_GREEDY_THRESHOLD);
                void *subtitleFilterContext = &mEAChunkSubtitleFilterContext;
                int tapNum = mSubtitleStream->TapNum();
                mSubtitleStream->SetFilter(tapNum, mStreamerSubtitleFilterFunc, subtitleFilterContext);
                mSubtitleHeaderStream = mSubtitleStream->CreateTap();
                tapNum = mSubtitleHeaderStream->TapNum();
                mSubtitleHeaderStream->SetFilter(tapNum, EAChunkUtils::EAChunkStreamerSubtitleHeaderFilterFunc, subtitleFilterContext);
                mSubtitleNullStream = mSubtitleStream->CreateTap();
                tapNum = mSubtitleNullStream->TapNum();
                mSubtitleStream->SetFilter(tapNum, MyStreamerNullFilterFunc, subtitleFilterContext);

                mSubtitleStreamingContext.streamEnd = NULL;
                mSubtitleStreamingContext.fileLength = mSubtitleFilePathSize;
                mSubtitleStreamingContext.bytesSoFar = 0;
                mSubtitleStreamingContext.bufferFilling = true;
                mSubtitleStreamingContext.bufferingMinSize = bufferingMinSize;
                mSubtitleStreamingContext.bufferingMaxSize = bufferingMaxSize;

                if (mPreloadSubtitleFile)
                {
                    rw::core::filesys::Handle *subtitleFileHandle = OpenFile(mSubtitleFilePath);
#line 1162
                    mSubtitlePreloadBuffer = mAllocator->Alloc(mSubtitleFilePathSize, "Subtitle Preload Buffer", EA::Allocator::MEM_PERM, 4, 0);
                    EA_ASSERT_MSG(mSubtitlePreloadBuffer, "Failed to allocate memory to preload the subtitle file!");





                    unsigned __int64 numBytesRead = ReadFile(subtitleFileHandle, mSubtitlePreloadBuffer, mSubtitleFilePathSize, 0);
                    EA_ASSERT_MSG(numBytesRead == mSubtitleFilePathSize, " Failed to load the subtitle file during the preload!");
                    CloseFile(subtitleFileHandle);

                    mSubtitleStream->QueueMem(mSubtitlePreloadBuffer, mSubtitleFilePathSize, mStreamerParseFunc, &mSubtitleStreamingContext);
                }
                else
                {
                    mSubtitleStream->QueueFile(mSubtitleFileHandle, 0, mStreamerParseFunc, &mSubtitleStreamingContext);
                }
            }

            mState = STATE_FILESOPENED;
            break;
        }

#line 1194
        case STATE_FILESOPENED:
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::OpenFiles: files already opened\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::OpenFiles: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::OpenFiles: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::OpenFiles: default case error\n");
            break;
    }
}


/// \brief The number of audio tracks (known after OpenFiles; 0 in a wrong state).
// 0x839CBE40
int MoviePlayer::GetNumberAudioTracks()
{
    switch (mState)
    {
        case STATE_CREATED:
            EA_FAIL_MSG("MoviePlayer::GetNumberAudioTracks: need to call MoviePlayer::OpenFiles\n");
            break;



        case STATE_FILESOPENED:
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            return mNumberAudioTracks;

        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::GetNumberAudioTracks: MoviePlayer is shutdown\n");
            break;

        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::GetNumberAudioTracks: MoviePlayer error\n");
            break;

        default: // (the binary's message names OpenFiles)
            EA_FAIL_MSG("MoviePlayer::OpenFiles: default case error\n");
            break;
    }
    return 0;
}

/// \brief Selects the audio track (below GetNumberAudioTracks()) after OpenFiles, before PreparePlayer; 0, or -1.
// 0x839CBF80
int MoviePlayer::SetAudioTrack(int audioTrackNumber)
{
    switch (mState)
    {
        case STATE_CREATED:
            EA_FAIL_MSG("MoviePlayer::SetAudioTrack: need to call MoviePlayer::OpenFiles\n");
            break;




        case STATE_FILESOPENED:
            if (audioTrackNumber < mNumberAudioTracks)
            {
                mSelectedAudioTrack = audioTrackNumber;
                return 0;
            }
            EA_FAIL_MSG("MoviePlayer::SetAudioTrack: specified audio track out of range\n");
            break;



        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetAudioTrack: must be called prior to MoviePlayer::PreparePlayer()\n");
            break;


        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetAudioTrack: MoviePlayer is shutdown\n");
            break;

        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetAudioTrack: MoviePlayer error\n");
            break;

        default:
            EA_FAIL_MSG("MoviePlayer::SetAudioTrack: default case error\n");
            break;
    }
    return -1;
}



/// \brief Sets the audio volume (also on the renderer); until the movie is finished.
// 0x839CC128
void MoviePlayer::SetVolume(float volume)
{
    switch (mState)
    {
        case STATE_CREATED: case STATE_FILESOPENED: case STATE_PREPARED:
        case STATE_PLAYING: case STATE_PAUSED:
            mVolume = volume;
            mMovieRenderer->SetVolume(volume);
            break;
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetVolume: MoviePlayer is finished\n");
            break;

        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetVolume: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetVolume: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetVolume: default case error\n");
            break;
    }
}

/// \brief The audio volume.
// 0x839CC270
float MoviePlayer::GetVolume()
{
    return mVolume;
}


/// \brief Sets the x position of the video (also on the renderer); until the movie is finished.
// 0x839CC278
void MoviePlayer::SetVideoPositionX(float x)
{
    switch (mState)
    {
        case STATE_CREATED: case STATE_FILESOPENED: case STATE_PREPARED:
        case STATE_PLAYING: case STATE_PAUSED:
            mVideoPositionX = x;
            mMovieRenderer->SetVideoPositionX(x);
            break;
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetVideoPositionX: MoviePlayer is finished\n");
            break;

        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetVideoPositionX: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetVideoPositionX: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetVideoPositionX: default case error\n");
            break;
    }
}


/// \brief Sets the y position of the video (also on the renderer); until the movie is finished.
// 0x839CC3C0
void MoviePlayer::SetVideoPositionY(float y)
{
    switch (mState)
    {
        case STATE_CREATED: case STATE_FILESOPENED: case STATE_PREPARED:
        case STATE_PLAYING: case STATE_PAUSED:
            mVideoPositionY = y;
            mMovieRenderer->SetVideoPositionY(y);
            break;
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetVideoPositionY: MoviePlayer is finished\n");
            break;

        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetVideoPositionY: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetVideoPositionY: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetVideoPositionY: default case error\n");
            break;
    }
}


/// \brief Sets the z position of the video (also on the renderer); until the movie is finished.
// 0x839CC508
void MoviePlayer::SetVideoPositionZ(float z)
{
    switch (mState)
    {
        case STATE_CREATED: case STATE_FILESOPENED: case STATE_PREPARED:
        case STATE_PLAYING: case STATE_PAUSED:
            mVideoPositionZ = z;
            mMovieRenderer->SetVideoPositionZ(z);
            break;
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetVideoPositionZ: MoviePlayer is finished\n");
            break;

        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetVideoPositionZ: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetVideoPositionZ: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetVideoPositionZ: default case error\n");
            break;
    }
}




/// \brief Sets the horizontal scale of the video (also on the renderer); until the movie is finished.
// 0x839CC650
void MoviePlayer::SetVideoScaleX(float sx)
{
    switch (mState)
    {
        case STATE_CREATED: case STATE_FILESOPENED: case STATE_PREPARED:
        case STATE_PLAYING: case STATE_PAUSED:
            mVideoScaleX = sx;
            mMovieRenderer->SetVideoScaleX(sx);
            break;
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetVideoScaleX: MoviePlayer is finished\n");
            break;

        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetVideoScaleX: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetVideoScaleX: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetVideoScaleX: default case error\n");
            break;
    }
}


/// \brief Sets the vertical scale of the video (also on the renderer); until the movie is finished.
// 0x839CC798
void MoviePlayer::SetVideoScaleY(float sy)
{
    switch (mState)
    {
        case STATE_CREATED: case STATE_FILESOPENED: case STATE_PREPARED:
        case STATE_PLAYING: case STATE_PAUSED:
            mVideoScaleY = sy;
            mMovieRenderer->SetVideoScaleY(sy);
            break;
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetVideoScaleY: MoviePlayer is finished\n");
            break;

        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetVideoScaleY: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetVideoScaleY: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetVideoScaleY: default case error\n");
            break;
    }
}





/// \brief Sets the processor the video decode thread runs on (before PreparePlayer).
// 0x839CC8E0
void MoviePlayer::SetVideoDecodeThreadProcessor(int videoDecodeThreadProcessor)
{
    switch (mState)
    {
        case STATE_CREATED:
        case STATE_FILESOPENED:
            mVideoDecodeThreadProcessor = videoDecodeThreadProcessor;
            break;
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetVideoDecodeThreadProcessor: MoviePlayer already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetVideoDecodeThreadProcessor: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetVideoDecodeThreadProcessor: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetVideoDecodeThreadProcessor: default case error\n");
            break;
    }
}






/// \brief Sets the number of video renderables (decoded frames) the decoder keeps (before PreparePlayer).
// 0x839CCA18
void MoviePlayer::SetNumVideoRenderables(unsigned int numVideoRenderables)
{
    switch (mState)
    {
        case STATE_CREATED:
        case STATE_FILESOPENED:
            mNumVideoRenderables = numVideoRenderables;
            break;
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::SetNumVideoRenderables: MoviePlayer already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::SetNumVideoRenderables: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::SetNumVideoRenderables: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::SetNumVideoRenderables: default case error\n");
            break;
    }
}

#line 1566
/**
  \brief Reads the movie header from the header tap (waiting for it when \a blockUntilPrepared), takes the
         movie's size, frame count, frame rate and audio format from it, hands the decoders, renderers and
         streams to the movie decoder and renderer and prepares both. A movie stream without a header is
         dropped.
  \param blockUntilPrepared  Wait for the header (and the first audio and subtitle data) instead of returning.
  \return                    false while the header has not come (only without \a blockUntilPrepared) or
                             without a header stream; true otherwise.
*/
// 0x839CCB50
bool MoviePlayer::PreparePlayer(bool blockUntilPrepared)
{
    switch (mState)
    {
        case STATE_CREATED:
            EA_FAIL_MSG("MoviePlayer::PreparePlayer: need to call MoviePlayer::OpenFiles\n");
            break;

#line 1715
        case STATE_FILESOPENED:
        {
            if (mHeaderStream == NULL)
                return false;

            // Wait for the header chunk.
            rw::core::filesys::Stream::ChunkInfo *chunk = mHeaderStream->GetChunk();
            while (chunk == NULL)
            {
                if (!blockUntilPrepared)
                    return false;
                EA::Thread::ThreadSleep(EA::Thread::kTimeoutImmediate);
                if (mHeaderStream->GetState() == rw::core::filesys::Stream::STATE_STOPPED)
                {
                    // The stream ended: the header is there now or never.
                    chunk = mHeaderStream->GetChunk();
                    break;
                }
                chunk = mHeaderStream->GetChunk();
            }

            if (chunk != NULL)
            {
                // The header filter has filled the filter context; the chunk itself is not needed.
                mHeaderStream->ReleaseChunk(chunk);

                if (mIsAVIFile)
                {
                    mWidth = mAVIFilterContext.header.width;
                    mHeight = mAVIFilterContext.header.height;
                    mTotalFrames = mAVIFilterContext.header.totalFrames;
                    mSamplesPerSecond = mAVIFilterContext.waveFormatEx.samplesPerSec;
                    mNumChannels = mAVIFilterContext.waveFormatEx.channels;
                    mBitsPerSample = mAVIFilterContext.waveFormatEx.bitsPerSample;
                    mHasVideo = mAVIFilterContext.hasVideo;
                    mHasAudio = mAVIFilterContext.hasAudio;
                    mPlaybackFps = static_cast<float>(mAVIFilterContext.vidsStreamHeader.rate) / static_cast<float>(mAVIFilterContext.vidsStreamHeader.scale);
                }
                else
                {
                    mWidth = mEAChunkParseData.videoHeader.width;
                    mHeight = mEAChunkParseData.videoHeader.height;
                    mTotalFrames = mEAChunkParseData.videoHeader.totalFrames;
                    mSamplesPerSecond = 0;
                    mNumChannels = 0;
                    mBitsPerSample = 0;
                    mHasVideo = mEAChunkParseData.hasVideo;
                    mPlaybackFps = static_cast<float>(mEAChunkParseData.videoHeader.fpsNumerator) / static_cast<float>(mEAChunkParseData.videoHeader.fpsDenominator);
                    // A separate audio file has its own header stream.
                    mHasAudio = mEAChunkParseData.hasAudio || mAudioHeaderStream != NULL;
                }
            }
            else
            {
                mVideoStream = NULL;
            }

            if (mVideoStream != NULL)
            {
                mMovieDecoder->SetVideoDecoder(mVideoDecoder);
                mMovieRenderer->SetVideoRenderer(mVideoRenderer);
                mMovieDecoder->SetVideoStreamTapHandle(mVideoStream);
            }

            if (mHasAudio && mAudioStream != NULL)
            {
                // Wait for the first data of a separate audio file.
                if (mAudioFilePath != NULL)
                {
                    while (mAudioStream->Gettable() == 0)
                    {
                        EA::Thread::ThreadSleep(EA::Thread::kTimeoutImmediate);
                        if (mAudioStream->GetState() == rw::core::filesys::Stream::STATE_STOPPED)
                            break;
                    }
                }

                ++mNumberAudioTracks;
                mMovieDecoder->SetAudioDecoder(mAudioDecoder);
                mMovieDecoder->SetAudioStreamTapHandle(mAudioStream, mAudioStreamRequestId);
                mMovieRenderer->SetAudioRenderer(mAudioRenderer);
                mMovieRenderer->SetAudioDecodeCallback(MovieDecoder::AudioDecodeCallback, mAudioDecoder);
            }

            if (mSubtitleStream != NULL)
            {
                // Wait for the first subtitle data; a subtitle file without data is dropped.
                while (mSubtitleStream->Gettable() == 0)
                {
                    EA::Thread::ThreadSleep(EA::Thread::kTimeoutImmediate);
                    if (mSubtitleStream->GetState() == rw::core::filesys::Stream::STATE_STOPPED)
                        break;
                }

                if (mSubtitleStream->Gettable() > 0)
                {
                    mMovieDecoder->SetSubtitleDecoder(mSubtitleDecoder);
                    mMovieDecoder->SetSubtitleStreamTapHandle(mSubtitleStream);
                }
                else
                {
                    mSubtitleStream = NULL;
                }
            }

            VideoRenderable::VideoFormat decodedFormat = mVideoDecoder->GetDecodedFormat();
            unsigned int numVideoBuffersPerFrame = mVideoRenderer->GetNumberOfVideoBuffers(decodedFormat);
            mMovieDecoder->PrepareDecoder(mWidth, mHeight, mTotalFrames, mSamplesPerSecond, mNumChannels, mBitsPerSample,
                                          mVideoDecodeThreadProcessor, mNumVideoRenderables, numVideoBuffersPerFrame);
            mMovieRenderer->SetReleaseVideoRenderableCallback(MovieDecoder::ReleaseVideoRenderable, mMovieDecoder);
            mMovieRenderer->PrepareRenderer(mWidth, mHeight, mSamplesPerSecond, mNumChannels);
            mVideoRenderingDelay = mMovieRenderer->GetVideoAudioDelay();

            mState = STATE_PREPARED;
            break;
        }

        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        case STATE_FINISHED:
            EA_FAIL_MSG("MoviePlayer::PreparePlayer: MoviePlayer already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::PreparePlayer: MoviePlayer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::PreparePlayer: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::PreparePlayer: default case error\n");
            break;
    }
    return true;
}

/// \brief Whether the movie has ended (or the player is shut down).
// 0x839CD020
bool MoviePlayer::IsFinished()
{
    return mState == STATE_FINISHED || mState == STATE_SHUTDOWN;
}

/**
  \brief Updates the goal frame (the frame due at the movie clock plus the video rendering delay).
  \return  true when it moved on since the last call that returned true.
*/
// 0x839CD048
bool MoviePlayer::IsTimeForNextFrame()
{
    float elapsedTime = mMovieTimer->GetElapsedTime();
    mGoalFrame = static_cast<int>((mVideoRenderingDelay + elapsedTime) * (mPlaybackFps * 0.001f));
    if (mGoalFrame > mPreviousGoalFrame)
    {
        mPreviousGoalFrame = mGoalFrame;
        return true;
    }
    return false;
}

#line 1895
/**
  \brief Decodes up to the goal frame (the current video renderable and subtitle come back from the decoder),
         passes the data chunks to the data callback and drains the taps nothing reads (the video and audio
         streams without a decoder, the header and null taps).
*/
// 0x839CD0D8
void MoviePlayer::Decode()
{
    switch (mState)
    {
        case STATE_CREATED:
        case STATE_FILESOPENED:
            EA_FAIL_MSG("MoviePlayer::Decode: MoviePlayer in wrong state\n");
            break;

#line 1959
        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
        {
            float elapsedTime = mMovieTimer->GetElapsedTime();
    mGoalFrame = static_cast<int>((mVideoRenderingDelay + elapsedTime) * (mPlaybackFps * 0.001f));
            mMovieDecoder->Decode(mGoalFrame, &mCurrentVideoRenderable, &mCurrentSubtitleRenderable);

            rw::core::filesys::Stream::ChunkInfo *chunk;
            if (mVideoDecoder == NULL)
            {
                while ((chunk = mVideoStream->GetChunk()) != NULL)
                    mVideoStream->ReleaseChunk(chunk);
            }

            if (mAudioDecoder == NULL && mAudioStream != NULL)
            {
                while ((chunk = mAudioStream->GetChunk()) != NULL)
                    mAudioStream->ReleaseChunk(chunk);
            }

            // One data chunk per call.
            if (mDataStream != NULL)
            {
                chunk = mDataStream->GetChunk();
                if (chunk != NULL)
                {
                    EA_ASSERT_MSG(mDataCallbackFunc, "MoviePlayer::Decode: mDataCallbackFunc is NULL\n");
                    mDataCallbackFunc(chunk->pData, chunk->size, mDataCallbackFuncContext);
                    mDataStream->ReleaseChunk(chunk);
                }
            }

            while ((chunk = mHeaderStream->GetChunk()) != NULL)
                mHeaderStream->ReleaseChunk(chunk);

            while ((chunk = mNullStream->GetChunk()) != NULL)
                mNullStream->ReleaseChunk(chunk);

            if (mAudioHeaderStream != NULL)
            {
                while ((chunk = mAudioHeaderStream->GetChunk()) != NULL)
                    mAudioHeaderStream->ReleaseChunk(chunk);
            }

            if (mAudioNullStream != NULL)
            {
                while ((chunk = mAudioNullStream->GetChunk()) != NULL)
                    mAudioNullStream->ReleaseChunk(chunk);
            }

            if (mSubtitleHeaderStream != NULL)
            {
                while ((chunk = mSubtitleHeaderStream->GetChunk()) != NULL)
                    mSubtitleHeaderStream->ReleaseChunk(chunk);
            }

            if (mSubtitleNullStream != NULL)
            {
                while ((chunk = mSubtitleNullStream->GetChunk()) != NULL)
                    mSubtitleNullStream->ReleaseChunk(chunk);
            }
            break;
        }

#line 2061
        case STATE_FINISHED:
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::Decode: MoviePlayer in wrong state\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::Decode: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::Decode: default case error\n");
            break;
    }
}






/**
  \brief Renders the current video renderable and subtitle; the first call starts the clock and the renderer.
         The movie is finished once its last frame is rendered and the audio and data taps are empty.
*/
// 0x839CD490
void MoviePlayer::Render()
{
    switch (mState)
    {
        case STATE_CREATED:
        case STATE_FILESOPENED:
            EA_FAIL_MSG("MoviePlayer::Render: MoviePlayer in wrong state\n");
            break;

        case STATE_PREPARED:
            mState = STATE_PLAYING;
            mMovieTimer->Start();
            mMovieRenderer->Begin();
            // Fall through: render the first frame.
        case STATE_PLAYING:
        case STATE_PAUSED:
            if (mCurrentVideoRenderable != NULL)
                mLastRenderedFrame = mCurrentVideoRenderable->GetFrameNumber();
            mMovieRenderer->Render(mCurrentVideoRenderable, &mCurrentSubtitleRenderable);
            EA::Thread::ThreadSleep(EA::Thread::kTimeoutImmediate);

            // Finished: the last frame is shown and the audio and data taps are empty (a missing tap counts as empty).
            if (mLastRenderedFrame == static_cast<int>(mTotalFrames) - 1)
            {
                if ((mAudioStream ? mAudioStream->Gettable() == 0 : true) && (mDataStream ? mDataStream->Gettable() == 0 : true))
                    mState = STATE_FINISHED;
            }
            break;

#line 2161
        case STATE_FINISHED:
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::Render: MoviePlayer in wrong state\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::Render: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::Render: default case error\n");
            break;
    }
}




/// \brief Pauses the renderer and the clock.
// 0x839CD678
void MoviePlayer::Pause()
{
    switch (mState)
    {
        case STATE_CREATED:
        case STATE_FILESOPENED:
            EA_FAIL_MSG("MoviePlayer::Pause: MoviePlayer in wrong state\n");
            break;

        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
            mMovieRenderer->Pause();
            mMovieTimer->Pause();
            break;

        case STATE_FINISHED:
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::Pause: MoviePlayer in wrong state\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::Pause: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::Pause: default case error\n");
            break;
    }
}

/// \brief Resumes the renderer and the clock.
// 0x839CD7D0
void MoviePlayer::UnPause()
{
    switch (mState)
    {
        case STATE_CREATED:
        case STATE_FILESOPENED:
            EA_FAIL_MSG("MoviePlayer::UnPause: MoviePlayer in wrong state\n");
            break;

        case STATE_PREPARED:
        case STATE_PLAYING:
        case STATE_PAUSED:
            mMovieRenderer->UnPause();
            mMovieTimer->UnPause();
            break;

        case STATE_FINISHED:
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MoviePlayer::UnPause: MoviePlayer in wrong state\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MoviePlayer::UnPause: MoviePlayer error\n");
            break;
        default:
            EA_FAIL_MSG("MoviePlayer::UnPause: default case error\n");
            break;
    }
}

/**
  \brief Shuts the renderer and decoder down, destroys the streams, closes the files and frees the stream and
         preload buffers.
*/
// 0x839CECE0
void MoviePlayer::Shutdown()
{
    mMovieRenderer->Shutdown();
    mMovieDecoder->Shutdown();

    if (mAudioFilePath != NULL && mAudioStream != NULL)
    {
        // (An audio tap of the movie stream goes with the movie stream.)
        mAudioStream->Destroy();
        mAudioStream = NULL;
        mAudioFilePath = NULL;
    }
    if (mAudioFileHandle != NULL)
    {
        CloseFile(mAudioFileHandle);
        mAudioFileHandle = NULL;
    }

    if (mVideoStream != NULL)
    {
        mVideoStream->Destroy();
        mVideoStream = NULL;
    }
    if (mVideoFileHandle != NULL)
    {
        CloseFile(mVideoFileHandle);
        mVideoFileHandle = NULL;
    }

    if (mSubtitleStream != NULL)
    {
        mSubtitleStream->Destroy();
        mSubtitleStream = NULL;
    }
    if (mSubtitleFileHandle != NULL)
    {
        CloseFile(mSubtitleFileHandle);
        mSubtitleFileHandle = NULL;
    }

    if (mMovieStreamBuffer != NULL)
    {
        mAllocator->Free(mMovieStreamBuffer, 0);
        mMovieStreamBuffer = NULL;
    }
    if (mSubtitleStreamBuffer != NULL)
    {
        mAllocator->Free(mSubtitleStreamBuffer, 0);
        mSubtitleStreamBuffer = NULL;
    }
    if (mAudioStreamBuffer != NULL)
    {
        mAllocator->Free(mAudioStreamBuffer, 0);
        mAudioStreamBuffer = NULL;
    }
    if (mSubtitlePreloadBuffer != NULL)
    {
        mAllocator->Free(mSubtitlePreloadBuffer, 0);
        mSubtitlePreloadBuffer = NULL;
    }
    if (mVideoPreloadBuffer != NULL)
    {
        mAllocator->Free(mVideoPreloadBuffer, 0);
        mVideoPreloadBuffer = NULL;
    }
    if (mAudioPreloadBuffer != NULL)
    {
        mAllocator->Free(mAudioPreloadBuffer, 0);
        mAudioPreloadBuffer = NULL;
    }

    mState = STATE_SHUTDOWN;
}

/**
  \brief Opens a file for reading.
  \param filePath  The file.
  \return          Its handle, or NULL.
*/
// 0x839CD928
rw::core::filesys::Handle *MoviePlayer::OpenFile(const char *filePath)
{
    rw::core::filesys::AsyncOp localAsyncOp;
    localAsyncOp.Open(filePath, rw::core::filesys::AsyncOp::FOPEN_READONLY, NULL, NULL, 0);
    return localAsyncOp.GetResultHandle();
}

/// \brief Closes a file and waits until it is closed.
// 0x839CD990
void MoviePlayer::CloseFile(rw::core::filesys::Handle *handle)
{
    rw::core::filesys::AsyncOp localAsyncOp;
    localAsyncOp.Close(handle, NULL, NULL, 0);
    localAsyncOp.Wait();
}

/**
  \brief Reads from a file.
  \param handle    The file.
  \param buffer    Where the data goes.
  \param numBytes  How many bytes to read.
  \param offset    Where to read from.
  \return          The number of bytes read.
*/
// 0x839CD9F8
unsigned __int64 MoviePlayer::ReadFile(rw::core::filesys::Handle *handle, void *buffer, unsigned __int64 numBytes, unsigned __int64 offset)
{
    rw::core::filesys::AsyncOp localAsyncOp;
    localAsyncOp.Read(handle, buffer, offset, numBytes, NULL, NULL, 0);
    return localAsyncOp.GetResultSize();
}

} // namespace movie
} // namespace rw

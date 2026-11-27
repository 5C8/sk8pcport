// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::MovieDecoder: prepares the video, audio and subtitle decoders and a pool of video renderables,
/// runs the video decoder on its own thread and hands out the decoded frames.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (asserts on the
/// binary's lines, #line where the original's comments are lost; names from the Skate 2 PDB).

#include "rwmovie/supplemental/moviedecoder.h"
#include <new>
#include "coreallocator/icoreallocator_interface.h"
#include "eaassert/eaassert.h"
#include "eathread/eathread.h"
#include "eathread/eathread_semaphore.h"
#include "eathread/eathread_thread.h"
#include "rwmovie/idecoder.h"
#include "rwmovie/renderable.h"
#include "videorenderablemanager.h"

namespace rw {
namespace movie {

/// Pixels a VIDEOFORMAT_YV12_BORDER48 frame adds to each dimension (a 48-pixel border on both sides).
enum { kBorder48Padding = 96 };

#line 81
/**
  \brief Creates the decode thread and the semaphore counting the EMPTY renderables (in memory from the
         allocator) and the renderable manager; the decoders are set afterwards.
  \param allocator  The allocator for everything the decoder creates.
*/
// 0x839D2AF8
MovieDecoder::MovieDecoder(EA::Allocator::ICoreAllocator *allocator)
{
    EA_ASSERT_MSG(allocator, "allocator is NULL\n");

    mAllocator = allocator;
    mVideoDecoder = NULL;
    mAudioDecoder = NULL;
    mSubtitleDecoder = NULL;
    mVideoRenderableOperations = NULL;
    mVideoStreamTapHandle = NULL;
    mAudioStreamTapHandle = NULL;
    mSubtitleStreamTapHandle = NULL;

#line 107
    mVideoDecodeThreadMem = mAllocator->Alloc(EA::Thread::ThreadFactory::GetThreadSize(), "mVideoDecodeThreadMem", EA::Allocator::MEM_PERM, 16, 0);
    EA_ASSERT_MSG(mVideoDecodeThreadMem, "MovieDecoder::MovieDecoder: Unable to create mVideoDecodeThreadMem\n");
    mVideoDecodeThread = EA::Thread::ThreadFactory::ConstructThread(mVideoDecodeThreadMem);


    mEmptyVideoRenderablesSemaphoreMem = mAllocator->Alloc(EA::Thread::SemaphoreFactory::GetSemaphoreSize(), "mEmptyVideoRenderablesSemaphoreMem", EA::Allocator::MEM_PERM, 16, 0);
    EA_ASSERT_MSG(mEmptyVideoRenderablesSemaphoreMem, "MovieDecoder::MovieDecoder: Unable to create mEmptyVideoRenderablesSemaphoreMem\n");
    mEmptyVideoRenderablesSemaphore = EA::Thread::SemaphoreFactory::ConstructSemaphore(mEmptyVideoRenderablesSemaphoreMem);



    mVideoRenderableManager = static_cast<VideoRenderableManager *>(mAllocator->Alloc(sizeof(VideoRenderableManager), "VideoRenderableManager object", EA::Allocator::MEM_PERM, 4, 0));
    EA_ASSERT_MSG(mVideoRenderableManager, "MovieDecoder::MovieDecoder: Unable to create mVideoRenderableManager\n");
    mVideoRenderableManager = new (mVideoRenderableManager) VideoRenderableManager(mAllocator);

    mNumVideoRenderables = 0;
    mCurFrameNumber = 0;
    mTotalFrames = 0;
    mEventLogger = NULL;
    mState = STATE_CREATED;
}

#line 137
/**
  \brief Destroys the decode thread and the semaphore, then every video renderable of the four lists (released
         through the renderable operations) and the renderable manager. The thread must have ended (Shutdown).
*/
// 0x839D4570
MovieDecoder::~MovieDecoder()
{
    EA_ASSERT_MSG(mVideoDecodeThread->GetStatus() != EA::Thread::Thread::kStatusRunning, "MovieDecoder::~MovieDecoder: Decode thread not yet ended\n");

    // Every EMPTY renderable was posted to the semaphore, and no renderable may be lost.



    EA_ASSERT_MSG(mEmptyVideoRenderablesSemaphore->GetCount() == static_cast<int>(mVideoRenderableManager->GetNumberEmptyRenderables()), "MovieDecoder::~MovieDecoder: Semaphore count doesn't match empty renderables number\n");
#line 157
    EA_ASSERT_MSG(mVideoRenderableManager->GetNumberEmptyRenderables() + mVideoRenderableManager->GetNumberFilledRenderables() + mVideoRenderableManager->GetNumberSentToDecoderRenderables() + mVideoRenderableManager->GetNumberSentToRendererRenderables() ==mNumVideoRenderables,
                  "MovieDecoder::~MovieDecoder: lost some renderables\n");

    EA::Thread::ThreadFactory::DestructThread(mVideoDecodeThread);
    mAllocator->Free(mVideoDecodeThreadMem, 0);
    EA::Thread::SemaphoreFactory::DestructSemaphore(mEmptyVideoRenderablesSemaphore);
    mAllocator->Free(mEmptyVideoRenderablesSemaphoreMem, 0);

    // Release and free the renderables of each list.
    while (mVideoRenderableManager->GetNumberEmptyRenderables() > 0)
    {
        VideoRenderable *renderable = mVideoRenderableManager->RemoveEmptyRenderable();
#line 177
        EA_ASSERT_MSG(renderable, "MovieDecoder::~MovieDecoder: Unable to get empty VideoRenderable\n");
        mVideoRenderableOperations->Release(renderable);
        renderable->~VideoRenderable();
        mAllocator->Free(renderable, 0);
    }

    while (mVideoRenderableManager->GetNumberFilledRenderables() > 0)
    {
        VideoRenderable *renderable = mVideoRenderableManager->RemoveFilledRenderable();
#line 205
        EA_ASSERT_MSG(renderable, "MovieDecoder::~MovieDecoder: Unable to get filled Renderable\n");
        mVideoRenderableOperations->Release(renderable);
        renderable->~VideoRenderable();
        mAllocator->Free(renderable, 0);
    }

    while (mVideoRenderableManager->GetNumberSentToDecoderRenderables() > 0)
    {
        VideoRenderable *renderable = mVideoRenderableManager->RemoveSentToDecoderRenderable(0);
#line 233
        EA_ASSERT_MSG(renderable, "MovieDecoder::~MovieDecoder: Unable to get  Renderable from RemoveSentToDecoderRenderable\n");
        mVideoRenderableOperations->Release(renderable);
        renderable->~VideoRenderable();
        mAllocator->Free(renderable, 0);
    }

    while (mVideoRenderableManager->GetNumberSentToRendererRenderables() > 0)
    {
        VideoRenderable *renderable = mVideoRenderableManager->RemoveSentToRendererRenderable();
#line 260
        EA_ASSERT_MSG(renderable, "MovieDecoder::~MovieDecoder: Unable to get sent VideoRenderable\n");
        mVideoRenderableOperations->Release(renderable);
        renderable->~VideoRenderable();
        mAllocator->Free(renderable, 0);
    }

#line 288
    EA_ASSERT_MSG(mVideoRenderableManager->GetNumberEmptyRenderables() + mVideoRenderableManager->GetNumberFilledRenderables() + mVideoRenderableManager->GetNumberSentToDecoderRenderables() + mVideoRenderableManager->GetNumberSentToRendererRenderables() ==0,
                  "MovieDecoder::~MovieDecoder: lost some renderables\n");

    if (mVideoRenderableManager != NULL)
    {
        mVideoRenderableManager->~VideoRenderableManager();
        mAllocator->Free(mVideoRenderableManager, 0);
        mVideoRenderableManager = NULL;
    }
}



// 0x839D2DE0
void MovieDecoder::SetVideoDecoder(IVideoDecoder *videoDecoder)
{
    switch (mState)
    {
        case STATE_CREATED:
            mVideoDecoder = videoDecoder;
            break;

        case STATE_PREPARED:
        case STATE_DECODING:
        case STATE_FINISHED:
            EA_FAIL_MSG("MovieDecoder::SetVideoDecoder: MovieDecoder already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieDecoder::SetVideoDecoder: MovieDecoder is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieDecoder::SetVideoDecoder: MovieDecoder error\n");
            break;
        default:
            EA_FAIL_MSG("MovieDecoder::SetVideoDecoder: default case error\n");
            break;
    }
}

// 0x839D2F10
void MovieDecoder::SetAudioDecoder(IAudioDecoder *audioDecoder)
{
    switch (mState)
    {
        case STATE_CREATED:
            mAudioDecoder = audioDecoder;
            break;

        case STATE_PREPARED:
        case STATE_DECODING:
        case STATE_FINISHED:
            EA_FAIL_MSG("MovieDecoder::SetAudioDecoder: MovieDecoder already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieDecoder::SetAudioDecoder: MovieDecoder is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieDecoder::SetAudioDecoder: MovieDecoder error\n");
            break;
        default:
            EA_FAIL_MSG("MovieDecoder::SetAudioDecoder: default case error\n");
            break;
    }
}


// 0x839D3040
void MovieDecoder::SetSubtitleDecoder(ISubtitleDecoder *subtitleDecoder)
{
    switch (mState)
    {
        case STATE_CREATED:
            mSubtitleDecoder = subtitleDecoder;
            break;

        case STATE_PREPARED:
        case STATE_DECODING:
        case STATE_FINISHED:
            EA_FAIL_MSG("MovieDecoder::SetSubtitleDecoder: MovieDecoder already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieDecoder::SetSubtitleDecoder: MovieDecoder is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieDecoder::SetSubtitleDecoder: MovieDecoder error\n");
            break;
        default:
            EA_FAIL_MSG("MovieDecoder::SetSubtitleDecoder: default case error\n");
            break;
    }
}


// 0x839D3170
void MovieDecoder::SetVideoRenderableOperations(IVideoRenderableOperations *videoRenderableOperations)
{
    switch (mState)
    {
        case STATE_CREATED:
            mVideoRenderableOperations = videoRenderableOperations;
            break;

        case STATE_PREPARED:
        case STATE_DECODING:
        case STATE_FINISHED:
            EA_FAIL_MSG("MovieDecoder::SetVideoRenderableOperations: MovieDecoder already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieDecoder::SetVideoRenderableOperations: MovieDecoder is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieDecoder::SetVideoRenderableOperations: MovieDecoder error\n");
            break;
        default:
            EA_FAIL_MSG("MovieDecoder::SetVideoRenderableOperations: default case error\n");
            break;
    }
}



// 0x839D32A0
void MovieDecoder::SetVideoStreamTapHandle(rw::core::filesys::Stream *streamTapHandle)
{
    switch (mState)
    {
        case STATE_CREATED:
            mVideoStreamTapHandle = streamTapHandle;
            break;

        case STATE_PREPARED:
        case STATE_DECODING:
        case STATE_FINISHED:
            EA_FAIL_MSG("MovieDecoder::SetVideoStreamTapHandle: MovieDecoder already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieDecoder::SetVideoStreamTapHandle: MovieDecoder is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieDecoder::SetVideoStreamTapHandle: MovieDecoder error\n");
            break;
        default:
            EA_FAIL_MSG("MovieDecoder::SetVideoStreamTapHandle: default case error\n");
            break;
    }
}



// 0x839D33D0
void MovieDecoder::SetAudioStreamTapHandle(rw::core::filesys::Stream *streamTapHandle, int streamRequestId)
{
    switch (mState)
    {
        case STATE_CREATED:
            mAudioStreamTapHandle = streamTapHandle;
            mAudioStreamRequestId = streamRequestId;
            break;

        case STATE_PREPARED:
        case STATE_DECODING:
        case STATE_FINISHED:
            EA_FAIL_MSG("MovieDecoder::SetAudioStreamTapHandle: MovieDecoder already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieDecoder::SetAudioStreamTapHandle: MovieDecoder is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieDecoder::SetAudioStreamTapHandle: MovieDecoder error\n");
            break;
        default:
            EA_FAIL_MSG("MovieDecoder::SetAudioStreamTapHandle: default case error\n");
            break;
    }
}


// 0x839D3508
void MovieDecoder::SetSubtitleStreamTapHandle(rw::core::filesys::Stream *streamTapHandle)
{
    switch (mState)
    {
        case STATE_CREATED:
            mSubtitleStreamTapHandle = streamTapHandle;
            break;

        case STATE_PREPARED:
        case STATE_DECODING:
        case STATE_FINISHED:
            EA_FAIL_MSG("MovieDecoder::SetSubtitleStreamTapHandle: MovieDecoder already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieDecoder::SetSubtitleStreamTapHandle: MovieDecoder is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieDecoder::SetSubtitleStreamTapHandle: MovieDecoder error\n");
            break;
        default:
            EA_FAIL_MSG("MovieDecoder::SetSubtitleStreamTapHandle: default case error\n");
            break;
    }
}

#line 495
/**
  \brief The video decode thread: decodes the frames in order, each into an EMPTY renderable (waiting on the
         semaphore for one), until every frame is decoded or the decoder is finished or shut down.
  \param pContext  The MovieDecoder.
  \return          0.
*/
// 0x839D3638
int MovieDecoder::VideoDecodeThreadFcn(void *pContext)
{
    EA_ASSERT_MSG(pContext, "MovieDecoder::VideoDecodeThreadFcn: pContext is NULL!\n");

    MovieDecoder *that = static_cast<MovieDecoder *>(pContext);

    EA_ASSERT_MSG(that->mVideoDecoder, "MovieDecoder::VideoDecodeThreadFcn: mVideoDecoder is NULL -- why was the VideoDecodeThread started?\n");

    EA_ASSERT_MSG((that->mState>=STATE_PREPARED), "MovieDecoder::VideoDecodeThreadFcn: MovieDecoder not prepared, decode thread shouldn't be running\n");

    // The frame counter is compared signed (as in the binary).
    while (that->mCurFrameNumber < static_cast<int>(that->mTotalFrames))
    {
        // Wait for an EMPTY renderable; Shutdown posts one to wake the thread up.
        that->mEmptyVideoRenderablesSemaphore->Wait();
        if (that->mState >= STATE_FINISHED)
        {
            // Give the count back for the next waiter.
            that->mEmptyVideoRenderablesSemaphore->Post(1);
            break;
        }

        VideoRenderable *videoRenderable = that->mVideoRenderableManager->RemoveEmptyRenderable();
        videoRenderable->SetReadyToRender(false);
        // The binary has no code for this assert, only its strings: the store above already used the pointer.
        EA_ASSERT_MSG(videoRenderable, "MovieDecoder::VideoDecodeThreadFcn: got NULL empty video renderable -- this shouldn't happen as the semaphore shouldn't unblock until there is one empty!\n");
#line 539
        EA_ASSERT_MSG(videoRenderable->CheckValidity(), "MovieDecoder::VideoDecodeThreadFcn: videoRenderable is invalid\n");

#line 545
        EA_ASSERT_MSG(that->mVideoRenderableOperations, "MovieDecoder::VideoDecodeThreadFcn: mVideoRenderableOperations is NULL!\n");
        that->mVideoRenderableOperations->PreModify(videoRenderable);
        if (that->mVideoDecoder->Decode(that->mCurFrameNumber, videoRenderable))
        {
            if (videoRenderable->GetDropFrameFlag())
            {
                that->mVideoRenderableOperations->PostModify(videoRenderable);
                that->mVideoRenderableManager->AddFilledSortedRenderable(videoRenderable);
                that->mCurFrameNumber++;
            }
            else if (videoRenderable->IsReadyToRender())
            {
                that->mVideoRenderableOperations->PostModify(videoRenderable);
                that->mVideoRenderableManager->AddFilledSortedRenderable(videoRenderable);
                that->mCurFrameNumber++;
            }
            else
            {
                // Decoded but not ready yet (the decoder finishes it later): parked in SENT TO DECODER
                // without a frame number, Decode moves it on once it is ready.
                videoRenderable->SetFrameNumber(-1);
                that->mVideoRenderableManager->AddSentToDecoderRenderable(videoRenderable);
                that->mCurFrameNumber++;
            }
        }
        else
        {
            // Nothing decoded: the renderable goes back to EMPTY.
            that->mVideoRenderableOperations->PostModify(videoRenderable);
            that->mVideoRenderableManager->AddEmptyRenderable(videoRenderable);
            that->mEmptyVideoRenderablesSemaphore->Post(1);
        }
    }
    return 0;
}

#line 628
/**
  \brief Initializes the decoders and the renderable operations, creates the video renderables (all EMPTY) and
         starts the decode thread, then waits until the first frame is decoded.
  \param width                       Frame width.
  \param height                      Frame height.
  \param totalFrames                 Frames in the movie.
  \param samplesPerSecond            Audio sample rate.
  \param numChannels                 Audio channels.
  \param bitsPerSample               Audio sample size.
  \param videoDecodeThreadProcessor  Hardware thread of the decode thread.
  \param numVideoRenderables         Size of the renderable pool.
  \param numVideoBuffersPerFrame     Planes each renderable prepares.
*/
// 0x839D3938
void MovieDecoder::PrepareDecoder(unsigned int width, unsigned int height, unsigned int totalFrames, unsigned int samplesPerSecond, unsigned int numChannels, unsigned int bitsPerSample, int videoDecodeThreadProcessor, unsigned int numVideoRenderables, unsigned int numVideoBuffersPerFrame)
{
    EA_ASSERT_MSG(width>0, "MovieDecoder::MovieDecoder: width == 0\n");
    EA_ASSERT_MSG(height>0, "MovieDecoder::MovieDecoder: height == 0\n");
    EA_ASSERT_MSG(totalFrames>0, "MovieDecoder::MovieDecoder: totalFrames == 0\n");

    switch (mState)
    {
        case STATE_CREATED:
        {
            if (mVideoRenderableOperations != NULL)
            {
                mVideoRenderableOperations->Init(mAllocator);
            }

            if (mVideoDecoder != NULL)
            {
                mVideoDecoder->Init(mAllocator, width, height);
                mTotalFrames = totalFrames;
                mVideoDecoder->SetStreamTapHandle(mVideoStreamTapHandle);

                // A bordered format needs renderables with room for the border.
                VideoRenderable::VideoFormat format = mVideoDecoder->GetDecodedFormat();
                if (format == VideoRenderable::VIDEOFORMAT_YV12_BORDER48)
                {
                    width += kBorder48Padding;
                    height += kBorder48Padding;
                }

#line 679
                EA_ASSERT_MSG(mVideoRenderableOperations, "MovieDecoder::MovieDecoder: mVideoRenderableOperations is NULL!\n");

                // The pool of renderables, all EMPTY: each one is posted to the semaphore.
                for (unsigned int i = 0; i < numVideoRenderables; i++)
                {
                    VideoRenderable *renderable = static_cast<VideoRenderable *>(mAllocator->Alloc(sizeof(VideoRenderable), "VideoRenderable object", EA::Allocator::MEM_PERM, 4, 0));
#line 693
                    EA_ASSERT_MSG(renderable, "MovieDecoder::MovieDecoder: Unable to create renderable\n");
                    renderable = new (renderable) VideoRenderable;

                    mVideoRenderableOperations->Prepare(renderable, width, height, format, numVideoBuffersPerFrame);

#line 717
                    EA_ASSERT_MSG(renderable->GetUseCount()==0, "MovieDecoder::PrepareDecoder: renderable is still being used -- shouldn't be added to EMPTY\n");
                    mVideoRenderableManager->AddEmptyRenderable(renderable);
                    mNumVideoRenderables++;
                    mEmptyVideoRenderablesSemaphore->Post(1);
                }
            }

            if (mAudioDecoder != NULL)
            {
                mAudioDecoder->Init(mAllocator, samplesPerSecond, numChannels, bitsPerSample);
                mAudioDecoder->SetStreamTapHandle(mAudioStreamTapHandle, mAudioStreamRequestId);
            }

            if (mSubtitleDecoder != NULL)
            {
                mSubtitleDecoder->Init(mAllocator);
                mSubtitleDecoder->SetStreamTapHandle(mSubtitleStreamTapHandle);
            }

            mState = STATE_PREPARED;

            if (mVideoDecoder != NULL)
            {
                EA::Thread::ThreadParameters threadParameters;
                threadParameters.mpName = "VideoDecodeThread";
                mVideoDecodeThread->Begin(VideoDecodeThreadFcn, this, &threadParameters);
                mVideoDecodeThread->SetProcessor(videoDecodeThreadProcessor);

                // Wait until the decode thread has used up the EMPTY renderables and one frame is ready:
                // FILLED, or a SENT TO DECODER renderable that has become ready.
                bool isPrepared = false;
                do
                {
                    EA::Thread::ThreadSleep();
                    if (mVideoRenderableManager->GetNumberEmptyRenderables() == 0)
                    {
                        unsigned int numFilled = mVideoRenderableManager->GetNumberFilledRenderables();
                        unsigned int numSentToDecoder = mVideoRenderableManager->GetNumberSentToDecoderRenderables();
                        if (numFilled > 0)
                        {
                            break;
                        }
                        for (unsigned int i = 0; i < numSentToDecoder; i++)
                        {
                            if (mVideoRenderableManager->RetrieveSentToDecoderRenderable(i)->IsReadyToRender() == true)
                            {
                                isPrepared = true;
                            }
                        }
                    }
                } while (!isPrepared);
            }
            break;
        }

        case STATE_PREPARED:
        case STATE_DECODING:
        case STATE_FINISHED:
#line 819
            EA_FAIL_MSG("MovieDecoder::PrepareDecoder: MovieDecoder already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieDecoder::PrepareDecoder: MovieDecoder is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieDecoder::PrepareDecoder: MovieDecoder error\n");
            break;
        default:
            EA_FAIL_MSG("MovieDecoder::PrepareDecoder: default case error\n");
            break;
    }
}



/**
  \brief Hands out the video renderable for a frame: moves the renderables the decoder has finished to FILLED,
         gives the frame numbers of dropped frames to the frames before them, releases the FILLED renderables
         older than the frame (back to EMPTY, or to SENT TO RENDERER while the renderers hold them) and returns
         the first one not older, with its use count raised; then decodes the subtitle of that frame.
  \param frameNumber         The frame to show.
  \param videoRenderable     Receives the renderable (NULL without a video decoder).
  \param subtitleRenderable  Filled by the subtitle decoder, if there is one.
*/
// 0x839D3E60
void MovieDecoder::Decode(int frameNumber, VideoRenderable **videoRenderable, SubtitleRenderable *subtitleRenderable)
{
    switch (mState)
    {
        case STATE_CREATED:
            EA_FAIL_MSG("MovieDecoder::Decode: MovieDecoder in wrong state\n");
            break;

        case STATE_PREPARED:
        case STATE_DECODING:
        {
            if (mVideoDecoder != NULL)
            {
                // One variable for the whole search: without FILLED renderables the caller gets the last SENT TO
                // DECODER renderable looked at (as in the binary).
                VideoRenderable *renderable = NULL;

                // SENT TO DECODER renderables that have become ready go to FILLED.
                unsigned int numSentToDecoder = mVideoRenderableManager->GetNumberSentToDecoderRenderables();
                unsigned int i = 0;
                while (i < numSentToDecoder)
                {
                    renderable = mVideoRenderableManager->RetrieveSentToDecoderRenderable(i);
#line 883
                    EA_ASSERT_MSG(renderable, " MovieDecoder::Decode:  Could not retrieve the renderable from the SENT TO DECODER list.\n");
                    if (renderable->IsReadyToRender())
                    {
                        renderable = mVideoRenderableManager->RemoveSentToDecoderRenderable(i);
                        mVideoRenderableOperations->PostModify(renderable);
                        mVideoRenderableManager->AddFilledSortedRenderable(renderable);
                        numSentToDecoder--;
                    }
                    else
                    {
                        i++;
                    }
                }

                unsigned int numFilled = mVideoRenderableManager->GetNumberFilledRenderables();
#line 908
                EA_ASSERT_MSG(numFilled + numSentToDecoder>0, " MovieDecoder::Decode:  No video renderable to return! Make sure decoding thread has been started and that it is returning properly filled renderable objects.\n");

                unsigned int numChecked = 0;

                // From the last FILLED renderable back to the first: the one before a dropped frame takes the
                // dropped frame's number.
                unsigned int n = numFilled;
                int droppedFrameNumber = 0;
                bool nextIsDropped = false;
                while (n > 0)
                {
                    renderable = mVideoRenderableManager->RetrieveQueuedFilledRenderable(n - 1);
                    if (nextIsDropped)
                    {
                        renderable->SetFrameNumber(droppedFrameNumber);
                    }
                    if (renderable->GetDropFrameFlag())
                    {
                        droppedFrameNumber = renderable->GetFrameNumber();
                        nextIsDropped = true;
                    }
                    else
                    {
                        nextIsDropped = false;
                    }
                    n--;
                }

                if (numFilled > 0)
                {
                    // Release the FILLED renderables older than the frame; the last one is always kept.
                    while (numChecked < numFilled)
                    {
                        renderable = mVideoRenderableManager->RetrieveFilledRenderable();
                        if (renderable->GetFrameNumber() >= frameNumber)
                        {
                            break;
                        }
                        if (++numChecked >= numFilled)
                        {
                            break;
                        }

                        VideoRenderable *old = mVideoRenderableManager->RemoveFilledRenderable();
                        if (old->GetUseCount() == 0)
                        {
                            mVideoRenderableManager->AddEmptyRenderable(old);
                            mEmptyVideoRenderablesSemaphore->Post(1);
                        }
                        else
                        {
                            mVideoRenderableManager->AddSentToRendererRenderable(old);
                        }
                    }
                    renderable->IncrementUseCount();
                }
                *videoRenderable = renderable;
            }
            else
            {
                *videoRenderable = NULL;
            }

            // Binary bug, kept: reads the frame number through *videoRenderable, which is NULL without a video
            // decoder.
            if (mSubtitleDecoder != NULL)
            {
                mSubtitleDecoder->Decode((*videoRenderable)->GetFrameNumber(), subtitleRenderable);
            }
            break;
        }

        case STATE_FINISHED:
        case STATE_SHUTDOWN:
#line 1012
            EA_FAIL_MSG("MovieDecoder::Decode: MovieDecoder has finished\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieDecoder::Decode: MovieDecoder error\n");
            break;
        default:
            EA_FAIL_MSG("MovieDecoder::Decode: default case error\n");
            break;
    }
}

/**
  \brief Audio renderer callback: decodes the next audio renderable.
  \param ppAudioRenderable  Receives the audio renderable.
  \param pContext           The audio decoder.
*/
// 0x839D41C0
void MovieDecoder::AudioDecodeCallback(AudioRenderable **ppAudioRenderable, IAudioDecoder *pContext)
{
    EA_ASSERT_MSG(pContext, "MovieDecoder::AudioDecodeCallback: context NULL\n");
    pContext->Decode(ppAudioRenderable);
}


/**
  \brief Video renderer callback: a renderer is done with a renderable. Once nobody uses it, the first SENT TO
         RENDERER renderable that nobody uses any more goes back to EMPTY (the others are put back in the list).
  \param videoRenderable  The renderable the renderer is done with.
  \param pContext         The MovieDecoder.
*/
// 0x839D4258
void MovieDecoder::ReleaseVideoRenderable(VideoRenderable *videoRenderable, MovieDecoder *pContext)
{
    EA_ASSERT_MSG(videoRenderable, "MovieDecoder::ReleaseVideoRenderable: renderable NULL\n");
    EA_ASSERT_MSG(pContext, "MovieDecoder::ReleaseVideoRenderable: context NULL\n");

    videoRenderable->DecrementUseCount();

#line 1054
    EA_ASSERT_MSG(videoRenderable->GetUseCount()>=0, "MovieDecoder::ReleaseVideoRenderable: reference count negative\n");
    if (videoRenderable->GetUseCount() <= 0)
    {
        unsigned int numSentToRenderer = pContext->mVideoRenderableManager->GetNumberSentToRendererRenderables();
        for (unsigned int i = 0; i < numSentToRenderer; i++)
        {
            VideoRenderable *renderable = pContext->mVideoRenderableManager->RemoveSentToRendererRenderable();
            if (renderable->GetUseCount() <= 0)
            {
                pContext->mVideoRenderableManager->AddEmptyRenderable(renderable);
                pContext->mEmptyVideoRenderablesSemaphore->Post(1);
                break;
            }
            pContext->mVideoRenderableManager->AddSentToRendererRenderable(renderable);
        }
    }
}

#line 1096
/**
  \brief Stops the decoder: unblocks the decode thread (one renderable back to EMPTY) and waits for it to end,
         then shuts the video and audio decoders and the renderable operations down.
*/
// 0x839D43C0
void MovieDecoder::Shutdown()
{
    bool isThreadUnblocked = false;
    MovieDecoderState previousState = mState;
    mState = STATE_SHUTDOWN;

    if (previousState != STATE_CREATED && mVideoDecodeThread->GetStatus() == EA::Thread::Thread::kStatusRunning)
    {
        do
        {
            // The thread may be waiting for an EMPTY renderable: give it one, once.
            if (!isThreadUnblocked)
            {
                if (mVideoRenderableManager->GetNumberFilledRenderables() > 0)
                {
                    mVideoRenderableManager->AddEmptyRenderable(mVideoRenderableManager->RemoveFilledRenderable());
                    mEmptyVideoRenderablesSemaphore->Post(1);
                    isThreadUnblocked = true;
                }
                else if (mVideoRenderableManager->GetNumberSentToRendererRenderables() > 0)
                {
                    mVideoRenderableManager->AddEmptyRenderable(mVideoRenderableManager->RemoveSentToRendererRenderable());
                    mEmptyVideoRenderablesSemaphore->Post(1);
                    isThreadUnblocked = true;
                }
                else if (mVideoRenderableManager->GetNumberSentToDecoderRenderables() > 0)
                {
                    mVideoRenderableManager->AddEmptyRenderable(mVideoRenderableManager->RemoveSentToDecoderRenderable(0));
                    mEmptyVideoRenderablesSemaphore->Post(1);
                    isThreadUnblocked = true;
                }
                else
                {
                    EA_FAIL_MSG("MovieDecoder::Shutdown: Decode thread is blocked but there are no FILLED or SENT renderables?!\n");
                }
            }
            EA::Thread::ThreadSleep(0);
        } while (mVideoDecodeThread->GetStatus() == EA::Thread::Thread::kStatusRunning);
    }

    if (mVideoDecoder != NULL)
    {
        mVideoDecoder->Shutdown();
    }
    if (mAudioDecoder != NULL)
    {
        mAudioDecoder->Shutdown();
    }
    if (mVideoRenderableOperations != NULL)
    {
        mVideoRenderableOperations->Shutdown();
    }
}

} // namespace movie
} // namespace rw

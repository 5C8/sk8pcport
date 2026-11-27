// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::MovieRenderer: hands each decoded video frame and subtitle to the video and subtitle renderers
/// and drives the audio renderer (which pulls its own decoded audio) through a state machine of its own.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary on the layout of
/// the rwmovie 2.03.01 reference movierenderer.cpp (every assert on the binary's line).

#include <stdlib.h>
#include <new>
#include "eaassert/eaassert.h"
#include "coreallocator/icoreallocator_interface.h"
#include "rw/core/filesys/stream.h"

#include "rwmovie/renderable.h"
#include "rwmovie/idecoder.h"
#include "rwmovie/irenderer.h"
#include "rwmovie/private/struct.h"
#include "rwmovie/private/isorter.h"
#include "rwmovie/private/ilist.h"
#include "rwmovie/private/slist.h"
#include "rwmovie/private/debug.h"
#include "rwmovie/movieplayer.h"
#include "rwmovie/supplemental/movierenderer.h"

/*
    - audio rendering is handled differently from video/subtitle rendering: the audio renderer invokes the
      audio decoding itself (which in turn invokes the audio streaming), so it is not driven by Render
*/

namespace rw
{
namespace movie
{
/// \brief Creates the renderer: no renderers or callbacks yet, volume 1, video at the origin, unscaled.
// 0x839D0BC0
MovieRenderer::MovieRenderer(EA::Allocator::ICoreAllocator* allocator)
{
    rwmovieMESSAGE((" MovieRenderer::MovieRenderer\n"));

    mAllocator = allocator;

    // Reset values of member variables
    mVideoRenderer = NULL;
    mAudioRenderer = NULL;
    mSubtitleRenderer = NULL;

    mAudioDecodeCallbackFcn             = NULL;
    mAudioDecodeCallbackContext         = NULL;
    mAudioFinishedCallbackFcn           = NULL;
    mReleaseVideoRenderableCallbackFcn  = NULL;
    mReleaseVideoRenderableCallbackContext  = NULL;

    mVideoRenderingDelay    = 0.0f;
    mAudioRenderingDelay    = 0.0f;
    mVideoAudioDelay        = 0.0f;

    mVolume = 1.0f;

    mVideoPositionX = 0.0f;
    mVideoPositionY = 0.0f;
    mVideoPositionZ = 0.0f;
    mVideoScaleX    = 1.0f;
    mVideoScaleY    = 1.0f;

    mAudioState = AUDIOSTATE_CREATED;
    mState      = STATE_CREATED;
}

/// \brief Destroys the renderer (Shutdown has stopped the renderers).
// 0x839D0C28
MovieRenderer::~MovieRenderer(void)
{
    rwmovieMESSAGE((" MovieRenderer::~MovieRenderer\n"));
}

/// \brief Sets the video renderer (before PrepareRenderer only).
// 0x839D0C30
void MovieRenderer::SetVideoRenderer(IVideoRenderer *videoRenderer)
{
    switch(mState)
    {
        case STATE_CREATED:
            mVideoRenderer = videoRenderer;
            break;

        case STATE_PREPARED:
        case STATE_RENDERING:
            EA_FAIL_MSG("MovieRenderer::SetVideoRenderer: MovieRenderer already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::SetVideoRenderer: MovieRenderer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::SetVideoRenderer: MovieRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::SetVideoRenderer: default case error\n");
            break;
    }
}
/// \brief Sets the audio renderer (before PrepareRenderer only).
// 0x839D0D60
void MovieRenderer::SetAudioRenderer(IAudioRenderer *audioRenderer)
{
    switch(mAudioState)
    {
        case AUDIOSTATE_CREATED:
            mAudioRenderer = audioRenderer;
            break;

        case AUDIOSTATE_PREPARED:
        case AUDIOSTATE_RENDERING:
        case AUDIOSTATE_PAUSED:
        case AUDIOSTATE_FINISHED:
            EA_FAIL_MSG("MovieRenderer::SetAudioRenderer: MovieRenderer already prepared\n");
            break;
        case AUDIOSTATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::SetAudioRenderer: MovieRenderer is shutdown\n");
            break;
        case AUDIOSTATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::SetAudioRenderer: MovieRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::SetAudioRenderer: default case error\n");
            break;
    }
}
/// \brief Sets the subtitle renderer (before PrepareRenderer only).
// 0x839D0E98
void MovieRenderer::SetSubtitleRenderer(ISubtitleRenderer *subtitleRenderer)
{
    switch(mState)
    {
        case STATE_CREATED:
            mSubtitleRenderer = subtitleRenderer;
            break;

        case STATE_PREPARED:
        case STATE_RENDERING:
            EA_FAIL_MSG("MovieRenderer::SetSubtitleRenderer: MovieRenderer already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::SetSubtitleRenderer: MovieRenderer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::SetSubtitleRenderer: MovieRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::SetSubtitleRenderer: default case error\n");
            break;
    }
}
/// \brief Sets the function the audio renderer calls to get more decoded audio,
/// with its context (before PrepareRenderer only).
// 0x839D0FC8
void MovieRenderer::SetAudioDecodeCallback(
        void (*audioDecodeCallbackFcn)(AudioRenderable **, IAudioDecoder *),
        IAudioDecoder   *pContext
        )
{
    switch(mAudioState)
    {
        case AUDIOSTATE_CREATED:
            mAudioDecodeCallbackFcn     = audioDecodeCallbackFcn;
            mAudioDecodeCallbackContext = pContext;
            break;

        case AUDIOSTATE_PREPARED:
        case AUDIOSTATE_RENDERING:
        case AUDIOSTATE_PAUSED:
        case AUDIOSTATE_FINISHED:
            EA_FAIL_MSG("MovieRenderer::SetAudioDecodeCallback: MovieRenderer already prepared\n");
            break;
        case AUDIOSTATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::SetAudioDecodeCallback: MovieRenderer is shutdown\n");
            break;
        case AUDIOSTATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::SetAudioDecodeCallback: MovieRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::SetAudioDecodeCallback: default case error\n");
            break;
    }
}
/// \brief Sets the function the video renderer calls to release a shown video renderable
/// for reuse, with its context (before PrepareRenderer only).
// 0x839D1100
void MovieRenderer::SetReleaseVideoRenderableCallback(
        void (*releaseVideoRenderableCallbackFcn)(VideoRenderable *, MovieDecoder *),
        MovieDecoder                *pContext
        )
{
    rwmovieMESSAGE((" MovieRenderer::SetReleaseVideoRenderableCallback\n"));

    switch(mState)
    {
        case STATE_CREATED:
            mReleaseVideoRenderableCallbackFcn     = releaseVideoRenderableCallbackFcn;
            mReleaseVideoRenderableCallbackContext = pContext;
            break;

        case STATE_PREPARED:
        case STATE_RENDERING:
            EA_FAIL_MSG("MovieRenderer::SetReleaseVideoRenderableCallback: MovieRenderer already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::SetReleaseVideoRenderableCallback: MovieRenderer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::SetReleaseVideoRenderableCallback: MovieRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::SetReleaseVideoRenderableCallback: default case error\n");
            break;
    }
}
/// \brief Audio renderer callback: the audio has finished rendering (context: the MovieRenderer).
// 0x839D1230
void MovieRenderer::AudioFinishedFcn(void *pContext)
{
    rwmovieMESSAGE((" MovieRenderer::AudioFinishedFcn\n"));

    MovieRenderer    *that = static_cast<MovieRenderer*>(pContext);

    switch(that->mAudioState)
    {
        case AUDIOSTATE_CREATED:
            EA_FAIL_MSG("MovieRenderer::AudioFinishedFcn: AudioRenderer not prepared\n");
            break;

        case AUDIOSTATE_PREPARED:
        case AUDIOSTATE_PAUSED:
            EA_FAIL_MSG("MovieRenderer::AudioFinishedFcn: AudioRenderer not rendering -- how is it finished?\n");
            break;

        case AUDIOSTATE_RENDERING:
            // Next state
            that->mAudioState = AUDIOSTATE_FINISHED;
            break;

        case AUDIOSTATE_FINISHED:
            EA_FAIL_MSG("MovieRenderer::AudioFinishedFcn: AudioRenderer already finished\n");
            break;
        case AUDIOSTATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::AudioFinishedFcn: AudioRenderer is shutdown\n");
            break;
        case AUDIOSTATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::AudioFinishedFcn: AudioRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::AudioFinishedFcn: default case error\n");
            break;
    }
}
/// \brief Initializes the audio, video and subtitle renderers and readies them for rendering.
// 0x839D13C0
void MovieRenderer::PrepareRenderer(unsigned width, unsigned height, unsigned samplesPerSecond, unsigned numChannels)
{
    switch(mAudioState)
    {
        case AUDIOSTATE_CREATED:
            EA_ASSERT_MSG((mState==STATE_CREATED), ("MovieRenderer::PrepareRenderer: mAudioState and mState should be the same\n"));
            // Initialize audio renderer
            if(mAudioRenderer)
            {
                mAudioRenderer->Init(mAllocator, samplesPerSecond, numChannels);
                mAudioRenderingDelay = mAudioRenderer->GetRenderingDelay();

                mAudioRenderer->SetAudioDecodeCallback(mAudioDecodeCallbackFcn, mAudioDecodeCallbackContext);
                // The finished callback is passed with a NULL context (and is itself never set):
                // AudioFinishedFcn never reaches this renderer.
                mAudioRenderer->SetAudioFinishedCallback(mAudioFinishedCallbackFcn, NULL);
            }

            // Next state
            mAudioState = AUDIOSTATE_PREPARED;
            break;

        case AUDIOSTATE_PREPARED:
        case AUDIOSTATE_RENDERING:
        case AUDIOSTATE_PAUSED:
        case AUDIOSTATE_FINISHED:
            EA_FAIL_MSG("MovieRenderer::PrepareRenderer: MovieRenderer already prepared\n");
            break;
        case AUDIOSTATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::PrepareRenderer: MovieRenderer is shutdown\n");
            break;
        case AUDIOSTATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::PrepareRenderer: MovieRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::PrepareRenderer: default case error\n");
            break;
    }

    switch(mState)
    {
        case STATE_CREATED:
            // Initialize Renderers
            if(mVideoRenderer)
            {
                mVideoRenderer->Init(mAllocator, width, height);
                mVideoRenderingDelay = mVideoRenderer->GetRenderingDelay();

                // set callback used to release a video renderable
                mVideoRenderer->SetReleaseRenderableCallback(mReleaseVideoRenderableCallbackFcn, mReleaseVideoRenderableCallbackContext);

                // set position and scaling
                mVideoRenderer->SetPositionX(mVideoPositionX);
                mVideoRenderer->SetPositionY(mVideoPositionY);
                mVideoRenderer->SetPositionZ(mVideoPositionZ);
                mVideoRenderer->SetScaleX(mVideoScaleX);
                mVideoRenderer->SetScaleY(mVideoScaleY);
            }
            if(mSubtitleRenderer)
            {
                mSubtitleRenderer->Init(mAllocator);
            }

            mVideoAudioDelay = mVideoRenderingDelay - mAudioRenderingDelay;

            // Next state
            mState = STATE_PREPARED;

            break;

        case STATE_PREPARED:
        case STATE_RENDERING:
            EA_FAIL_MSG("MovieRenderer::PrepareRenderer: MovieRenderer already prepared\n");
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::PrepareRenderer: MovieRenderer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::PrepareRenderer: MovieRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::PrepareRenderer: default case error\n");
            break;
    }
} // void MovieRenderer::PrepareRenderer(unsigned width, unsigned height, unsigned samplesPerSecond, unsigned numChannels)


/// \brief Returns the delay between video and audio rendering in milliseconds,
/// for a/v synchronization: positive when video rendering lags audio
/// rendering, negative when it leads.
// 0x839D1788
float MovieRenderer::GetVideoAudioDelay(void)
{
    switch(mState)
    {
        case STATE_CREATED:
            EA_FAIL_MSG("MovieRenderer::GetVideoAudioDelay: MovieRenderer in wrong state\n");
            return 0;
            break;

        case STATE_PREPARED:
        case STATE_RENDERING:
            EA_ASSERT_MSG((mAudioState>=AUDIOSTATE_PREPARED), ("MovieRenderer::GetVideoAudioDelay: expected audio renderer to have been prepared\n"));
            return mVideoAudioDelay;
            break;

        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::GetVideoAudioDelay: MovieRenderer is shutdown\n");
            return 0;
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::GetVideoAudioDelay: MovieRenderer error\n");
            return 0;
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::GetVideoAudioDelay: default case error\n");
            return 0;
            break;
    }
}

/// \brief Sets the audio volume in [0, 1]; passed on to the audio renderer once it renders.
// 0x839D1920
void MovieRenderer::SetVolume(float volume)
{
    switch(mAudioState)
    {
        case AUDIOSTATE_CREATED:
        case AUDIOSTATE_PREPARED:
            mVolume = volume;
            break;

        case AUDIOSTATE_RENDERING:
        case AUDIOSTATE_PAUSED:
            mVolume = volume;
            if(mAudioRenderer)
            {
                mAudioRenderer->SetVolume(volume);
            }
            break;

        case AUDIOSTATE_FINISHED:
            EA_FAIL_MSG("MovieRenderer::SetVolume: MovieRenderer already finished\n");
            break;
        case AUDIOSTATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::SetVolume: MovieRenderer is shutdown\n");
            break;
        case AUDIOSTATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::SetVolume: MovieRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::SetVolume: default case error\n");
            break;
    }
}


/// \brief Begins rendering of the asynchronous renderables (only audio). Begin and the
/// first Render should be called close to one another for a/v synchronization.
// 0x839D1A88
void MovieRenderer::Begin(void)
{
    switch(mAudioState)
    {
        case AUDIOSTATE_CREATED:
            EA_FAIL_MSG("MovieRenderer::Begin: AudioRenderer not prepared\n");
            break;

        case AUDIOSTATE_PREPARED:
            if(mAudioRenderer)
            {
                mAudioRenderer->Begin();
            }
            mAudioState = AUDIOSTATE_RENDERING;
            break;

        case AUDIOSTATE_RENDERING:
        case AUDIOSTATE_PAUSED:
        case AUDIOSTATE_FINISHED:
            EA_FAIL_MSG("MovieRenderer::Begin: AudioRenderer already started\n");
            break;
        case AUDIOSTATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::Begin: AudioRenderer is shutdown\n");
            break;
        case AUDIOSTATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::Begin: AudioRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::Begin: default case error\n");
            break;
    }
}

/// \brief Pauses rendering of the asynchronous renderables (only audio).
// 0x839D1C18
void MovieRenderer::Pause(void)
{
    switch(mAudioState)
    {
        case AUDIOSTATE_CREATED:
            EA_FAIL_MSG("MovieRenderer::Pause: AudioRenderer not prepared\n");
            break;

        case AUDIOSTATE_PREPARED:
        case AUDIOSTATE_RENDERING:
            if(mAudioRenderer)
            {
                mAudioRenderer->Pause();
            }
            mAudioState = AUDIOSTATE_PAUSED;
            break;

        case AUDIOSTATE_PAUSED:
            EA_FAIL_MSG("MovieRenderer::Pause: AudioRenderer already paused\n");
            break;
        case AUDIOSTATE_FINISHED:
            EA_FAIL_MSG("MovieRenderer::Pause: AudioRenderer already finished\n");
            break;
        case AUDIOSTATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::Pause: AudioRenderer is shutdown\n");
            break;
        case AUDIOSTATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::Pause: AudioRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::Pause: default case error\n");
            break;
    }
}

/// \brief Resumes rendering of the asynchronous renderables (only audio).
// 0x839D1DD8
void MovieRenderer::UnPause(void)
{
    switch(mAudioState)
    {
        case AUDIOSTATE_CREATED:
            EA_FAIL_MSG("MovieRenderer::UnPause: AudioRenderer not prepared\n");
            break;
        case AUDIOSTATE_PREPARED:
        case AUDIOSTATE_RENDERING:
            EA_FAIL_MSG("MovieRenderer::UnPause: AudioRenderer not paused\n");
            break;

        case AUDIOSTATE_PAUSED:
            if(mAudioRenderer)
            {
                mAudioRenderer->UnPause();
            }
            mAudioState = AUDIOSTATE_RENDERING;
            break;

        case AUDIOSTATE_FINISHED:
            EA_FAIL_MSG("MovieRenderer::UnPause: AudioRenderer already finished\n");
            break;
        case AUDIOSTATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::UnPause: AudioRenderer is shutdown\n");
            break;
        case AUDIOSTATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::UnPause: AudioRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::UnPause: default case error\n");
            break;
    }
}

/// \brief Set the video position and scale; passed on to the video renderer once prepared.
// 0x839D1F98
void MovieRenderer::SetVideoPositionX(float x)
{
    switch(mState)
    {
        case STATE_CREATED:
            mVideoPositionX = x;
            break;

        case STATE_PREPARED:
        case STATE_RENDERING:
            mVideoPositionX = x;
            if(mVideoRenderer)
            {
                mVideoRenderer->SetPositionX(mVideoPositionX);
            }
            break;

        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::SetPositionX: MovieRenderer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::SetPositionX: MovieRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::RSetPositionX: default case error\n");
            break;
    }
}
// 0x839D20D0
void MovieRenderer::SetVideoPositionY(float y)
{
    switch(mState)
    {
        case STATE_CREATED:
            mVideoPositionY = y;
            break;

        case STATE_PREPARED:
        case STATE_RENDERING:
            mVideoPositionY = y;
            if(mVideoRenderer)
            {
                mVideoRenderer->SetPositionY(mVideoPositionY);
            }
            break;

        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::SetPositionY: MovieRenderer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::SetPositionY: MovieRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::SetPositionY: default case error\n");
            break;
    }
}
// 0x839D2208
void MovieRenderer::SetVideoPositionZ(float z)
{
    switch(mState)
    {
        case STATE_CREATED:
            mVideoPositionZ = z;
            break;

        case STATE_PREPARED:
        case STATE_RENDERING:
            mVideoPositionZ = z;
            if(mVideoRenderer)
            {
                mVideoRenderer->SetPositionZ(mVideoPositionZ);
            }
            break;

        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::SetPositionZ: MovieRenderer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::SetPositionZ: MovieRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::SetPositionZ: default case error\n");
            break;
    }
}
// 0x839D2340
void MovieRenderer::SetVideoScaleX(float sx)
{
    switch(mState)
    {
        case STATE_CREATED:
            mVideoScaleX = sx;
            break;

        case STATE_PREPARED:
        case STATE_RENDERING:
            mVideoScaleX = sx;
            if(mVideoRenderer)
            {
                mVideoRenderer->SetScaleX(mVideoScaleX);
            }
            break;

        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::SetScaleX: MovieRenderer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::SetScaleX: MovieRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::SetScaleX: default case error\n");
            break;
    }
}
// 0x839D2478
void MovieRenderer::SetVideoScaleY(float sy)
{
    switch(mState)
    {
        case STATE_CREATED:
            mVideoScaleY = sy;
            break;

        case STATE_PREPARED:
        case STATE_RENDERING:
            mVideoScaleY = sy;
            if(mVideoRenderer)
            {
                mVideoRenderer->SetScaleY(mVideoScaleY);
            }
            break;

        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::SetScaleY: MovieRenderer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::SetScaleY: MovieRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::SetScaleY: default case error\n");
            break;
    }
}

/// \brief Renders a video frame and a subtitle (the first call starts rendering).
// 0x839D25B0
void MovieRenderer::Render
(
        VideoRenderable     *videoRenderable,
        SubtitleRenderable  *subtitleRenderable
)
{
    switch(mState)
    {
        case STATE_CREATED:
            EA_FAIL_MSG("MovieRenderer::Render: MovieRenderer not yet prepared\n");
            break;

        case STATE_PREPARED:
            mState = STATE_RENDERING;
            // Fall through
        case STATE_RENDERING:
            // If renderers exist, tell'em to render
            if(mVideoRenderer)
            {
                mVideoRenderer->Render(videoRenderable);
            }
            if(mSubtitleRenderer)
            {
                mSubtitleRenderer->Render(subtitleRenderable);
            }
            break;

        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::Render: MovieRenderer is shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::Render: MovieRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::Render: default case error\n");
            break;
    }
}


/// \brief Returns the audio rendering position in milliseconds: 0 before the audio
/// renderer starts, negative once it has finished.


// 0x839D2728
float MovieRenderer::GetAudioRenderingPosition(void)
{
    float   returnValue = 0.0f;

    switch(mAudioState)
    {
        case AUDIOSTATE_CREATED:
            EA_FAIL_MSG("MovieRenderer::GetAudioRenderingPosition: AudioRenderer not yet created\n");
            break;

        case AUDIOSTATE_PREPARED:
        case AUDIOSTATE_RENDERING:
        case AUDIOSTATE_PAUSED:
        case AUDIOSTATE_FINISHED:
            EA_ASSERT_MSG(mAudioRenderer, ("MovieRenderer::GetAudioRenderingPosition: mAudioRenderer is NULL\n"));
            returnValue = mAudioRenderer->GetRenderingPosition();
            break;

        case AUDIOSTATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::GetAudioRenderingPosition: AudioRenderer already shutdown\n");
            break;
        case AUDIOSTATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::GetAudioRenderingPosition: AudioRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::GetAudioRenderingPosition: default case error\n");
            break;
    }

    return returnValue;
}

/// \brief Stops the audio renderer and shuts both state machines down.
// 0x839D28D8
void MovieRenderer::Shutdown(void)
{
    rwmovieMESSAGE((" MovieRenderer::Shutdown\n"));

    switch(mAudioState)
    {
        case AUDIOSTATE_CREATED:
        case AUDIOSTATE_PREPARED:
            mAudioState = AUDIOSTATE_SHUTDOWN;
            break;

        case AUDIOSTATE_RENDERING:
        case AUDIOSTATE_PAUSED:
            if(mAudioRenderer)
            {
                mAudioRenderer->Stop();
            }
            mAudioState = AUDIOSTATE_SHUTDOWN;
            break;

        case AUDIOSTATE_FINISHED:
            mAudioState = AUDIOSTATE_SHUTDOWN;
            break;
        case AUDIOSTATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::Shutdown: AudioRenderer already shutdown\n");
            break;
        case AUDIOSTATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::Shutdown: AudioRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::Shutdown: default case error\n");
            break;
    }

    switch(mState)
    {
        case STATE_CREATED:
        case STATE_PREPARED:
        case STATE_RENDERING:
            mState = STATE_SHUTDOWN;
            break;
        case STATE_SHUTDOWN:
            EA_FAIL_MSG("MovieRenderer::SetVideoRenderer: VideoRenderer already shutdown\n");
            break;
        case STATE_ERROR:
            EA_FAIL_MSG("MovieRenderer::SetVideoRenderer: VideoRenderer error\n");
            break;
        default:
            EA_FAIL_MSG("MovieRenderer::SetVideoRenderer: default case error\n");
            break;
    }

} // MovieRenderer::Shutdown

} // namespace movie
} // namespace rw




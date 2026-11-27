// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::MovieRenderer, which hands the decoded video, audio and subtitles of the movie player to the
/// renderers.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (Skate 2, rwmovie
/// 3.01.01, names this header and the 2.03.01 reference movierenderer.cpp includes it; Skate 2 layout, which
/// matches the Skate 1 constructor's offsets; the member functions are the ones the Skate 1 binary has, with
/// its signatures: the release callback takes the MovieDecoder as its context).

#ifndef RWMOVIE_SUPPLEMENTAL_MOVIERENDERER_H
#define RWMOVIE_SUPPLEMENTAL_MOVIERENDERER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {
class ICoreAllocator;
}
} // namespace EA

namespace rw {
namespace movie {

class AudioRenderable;
class IAudioDecoder;
class IAudioRenderer;
class ISubtitleRenderer;
class IVideoRenderer;
class MovieDecoder;
class SubtitleRenderable;
class VideoRenderable;

/// Renders the movie: shows each video frame and subtitle through the video and subtitle renderers and drives
/// the audio renderer (its own state machine for the audio), with the video position, scale and volume.
class MovieRenderer
{
public:
    enum MovieRendererAudioState
    {
        AUDIOSTATE_CREATED = 0,
        AUDIOSTATE_PREPARED = 1,
        AUDIOSTATE_RENDERING = 2,
        AUDIOSTATE_PAUSED = 3,
        AUDIOSTATE_FINISHED = 4,
        AUDIOSTATE_SHUTDOWN = 5,
        AUDIOSTATE_ERROR = 6,
    };

    enum MovieRendererState
    {
        STATE_CREATED = 0,
        STATE_PREPARED = 1,
        STATE_RENDERING = 2,
        STATE_SHUTDOWN = 3,
        STATE_ERROR = 4,
    };

private:
    EA::Allocator::ICoreAllocator *mAllocator;
    IVideoRenderer *mVideoRenderer;
    IAudioRenderer *mAudioRenderer;
    ISubtitleRenderer *mSubtitleRenderer;
    void (*mAudioDecodeCallbackFcn)(AudioRenderable **, IAudioDecoder *);
    IAudioDecoder *mAudioDecodeCallbackContext;
    void (*mAudioFinishedCallbackFcn)(void *);
    void (*mReleaseVideoRenderableCallbackFcn)(VideoRenderable *, MovieDecoder *);
    MovieDecoder *mReleaseVideoRenderableCallbackContext;
    float mVideoRenderingDelay;
    float mAudioRenderingDelay;
    float mVideoAudioDelay;
    float mVolume;
    float mVideoPositionX;
    float mVideoPositionY;
    float mVideoPositionZ;
    float mVideoScaleX;
    float mVideoScaleY;
    MovieRendererAudioState mAudioState;
    MovieRendererState mState;

public:
    MovieRenderer(EA::Allocator::ICoreAllocator *allocator);

    ~MovieRenderer();

    void SetVideoRenderer(IVideoRenderer *videoRenderer);

    void SetAudioRenderer(IAudioRenderer *audioRenderer);

    void SetSubtitleRenderer(ISubtitleRenderer *subtitleRenderer);

    void SetAudioDecodeCallback(void (*audioDecodeCallbackFcn)(AudioRenderable **, IAudioDecoder *), IAudioDecoder *context);

    void SetReleaseVideoRenderableCallback(void (*releaseVideoRenderableCallbackFcn)(VideoRenderable *, MovieDecoder *), MovieDecoder *context);

    static void AudioFinishedFcn(void *context);

    void PrepareRenderer(unsigned int width, unsigned int height, unsigned int samplesPerSecond, unsigned int numChannels);

    float GetVideoAudioDelay();

    void SetVolume(float volume);

    void Begin();

    void Pause();

    void UnPause();

    void SetVideoPositionX(float x);

    void SetVideoPositionY(float y);

    void SetVideoPositionZ(float z);

    void SetVideoScaleX(float sx);

    void SetVideoScaleY(float sy);

    void Render(VideoRenderable *videoRenderable, SubtitleRenderable *subtitleRenderable);

    float GetAudioRenderingPosition();

    void Shutdown();
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_SUPPLEMENTAL_MOVIERENDERER_H

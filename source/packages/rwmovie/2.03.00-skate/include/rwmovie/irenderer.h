// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Interfaces of the movie player's video and audio renderers (implemented by the game, e.g.
/// VideoRenderer_RwTexture and AudioRenderer_Rwac).

#ifndef RWMOVIE_IRENDERER_H
#define RWMOVIE_IRENDERER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderable.h"

namespace rw {
namespace movie {

class IAudioDecoder;
class MovieDecoder;

/// Plug-in slots of the mastering voice the audio renderers create (AudioRenderer_RWAudio::Start,
/// AudioRenderer_Rwac::Init): the "Master" sub mix, then the DAC. The PDB has it twice (no source line); its
/// users are the renderers of fe_lib, which include this header.
enum MasterPlugInIndex
{
    MASTER_SUBMIX_INDEX = 0,
    MASTER_DAC_INDEX = 1,
    MASTER_MAX_INDEX = 2,
};

/// Interface of the movie audio renderers: they play the audio renderables the decoder delivers through
/// the decode callback, and report their playback position and delay for the A/V sync.
class IAudioRenderer
{
public:
    virtual ~IAudioRenderer()
    {
    }

    virtual void Init(EA::Allocator::ICoreAllocator *, unsigned int, unsigned int) = 0;

    virtual float GetRenderingDelay() = 0;

    virtual float GetRenderingPosition() = 0;

    virtual void SetAudioDecodeCallback(void (*)(AudioRenderable **, IAudioDecoder *), IAudioDecoder *) = 0;

    virtual void SetAudioFinishedCallback(void (*)(void *), void *) = 0;

    virtual void SetVolume(float) = 0;

    virtual float GetVolume() = 0;

    virtual void Begin() = 0;

    virtual void Pause() = 0;

    virtual void UnPause() = 0;

    virtual void Stop() = 0;
};

/// Interface of the movie video renderers: they draw video renderables at a position and scale, and hand
/// each renderable back to the decoder through the release callback once it is shown.
class IVideoRenderer
{
public:
    virtual ~IVideoRenderer()
    {
    }

    virtual void Init(EA::Allocator::ICoreAllocator *, unsigned int, unsigned int) = 0;

    virtual unsigned int GetNumberOfVideoBuffers(VideoRenderable::VideoFormat) = 0;

    virtual float GetRenderingDelay() = 0;

    virtual void SetReleaseRenderableCallback(void (*)(VideoRenderable *, MovieDecoder *), MovieDecoder *) = 0;

    virtual void SetPositionX(float) = 0;

    virtual void SetPositionY(float) = 0;

    virtual void SetPositionZ(float) = 0;

    virtual float GetPositionX() = 0;

    virtual float GetPositionY() = 0;

    virtual float GetPositionZ() = 0;

    virtual void SetScaleX(float) = 0;

    virtual void SetScaleY(float) = 0;

    virtual float GetScaleX() = 0;

    virtual float GetScaleY() = 0;

    virtual void Render(VideoRenderable *) = 0;
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_IRENDERER_H

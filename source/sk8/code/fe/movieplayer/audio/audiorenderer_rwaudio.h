// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::AudioRenderer_RWAudio: movie audio renderer that drives a Snd9 sound stream.

#ifndef FE_MOVIEPLAYER_AUDIO_AUDIORENDERER_RWAUDIO_H
#define FE_MOVIEPLAYER_AUDIO_AUDIORENDERER_RWAUDIO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"
#include "rwmovie/irenderer.h"

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

namespace rw {

class IResourceAllocator;
namespace audio {
namespace core {

class PlugIn;
class System;
class Voice;

} // namespace core
} // namespace audio

namespace movie {

class AudioRenderable;
class IAudioDecoder;

/// Audio renderer of the movie player that drives the Snd9 sound stream of an AudioDecoder_Snd9 (SetSndHandles takes the
/// stream and request handles from the decode callback's context): Begin releases the hold on the request, Pause and
/// UnPause set the stream's pitch multiplier to 0 and 4096 (1.0), the rendering delay is always 0. The static Start and
/// Stop start and stop the RenderWare audio core System with its mastering voice and DAC; Initialize creates a renderer in
/// a resource (GetResourceDescriptor describes it, 36 bytes). It prints RwMovie debug messages.
class AudioRenderer_RWAudio : public IAudioRenderer
{
    rw::IResourceAllocator *mAllocator;
    int mSndStrmHandle;
    int mSndRequestHandle;
    void (*mAudioDecodeCallbackFunc)(AudioRenderable **, IAudioDecoder *);
    IAudioDecoder *mAudioDecodeCallbackFuncContext;
    void (*mAudioFinishedCallbackFunc)(void *);
    void *mAudioFinishedCallbackFuncContext;
    float mVolume;

public:
    static unsigned int Start(rw::audio::core::System *&pRwAudioCoreSystem, rw::audio::core::Voice *&pMasteringVoice, rw::audio::core::PlugIn *&pDac);

    virtual void Stop();

    static void Stop(rw::audio::core::System *pRwAudioCoreSystem, rw::audio::core::Voice *pMasteringVoice);

    static rw::ResourceDescriptor GetResourceDescriptor();

    static AudioRenderer_RWAudio *Initialize(rw::Resource &resource);

    AudioRenderer_RWAudio();

    virtual ~AudioRenderer_RWAudio();

    void Init(rw::IResourceAllocator *allocator);

    virtual void Init(EA::Allocator::ICoreAllocator *, unsigned int, unsigned int);

    virtual void Init(EA::Allocator::ICoreAllocator *allocator);

    virtual float GetRenderingDelay();

    virtual float GetRenderingPosition();

    virtual void SetAudioDecodeCallback(void (*audioDecodeCallbackFunc)(AudioRenderable **, IAudioDecoder *), IAudioDecoder *pContext);

    virtual void SetAudioFinishedCallback(void (*audioFinishedCallbackFunc)(void *), void *pContext);

    virtual void SetVolume(float volume);

    virtual float GetVolume();

    virtual void Begin();

    virtual void Pause();

    virtual void UnPause();

    void SetSndHandles();
};

} // namespace movie
} // namespace rw

#endif // FE_MOVIEPLAYER_AUDIO_AUDIORENDERER_RWAUDIO_H

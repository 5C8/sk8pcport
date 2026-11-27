// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::AudioRenderer_Rwac: movie audio renderer that plays through the RenderWare audio core.

#ifndef FE_MOVIEPLAYER_AUDIO_AUDIORENDERER_RWAC_H
#define FE_MOVIEPLAYER_AUDIO_AUDIORENDERER_RWAC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"
#include "rwmovie/irenderer.h"

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

namespace rw {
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

/// Audio renderer of the movie player that plays through the RenderWare audio core (rwaudiocore): Init builds the plug-in
/// chain (packet player, gain fader, resampler) under the mastering sub mix; Begin adds RwacTimerClient to the audio
/// System's timer clients (before the events) and starts the packet player, and each call of RwacTimerClient takes
/// the decoded audio (the decode callback) into free packets and gives back the packets that were played; Stop removes
/// the timer client and stops the packet player. RWACInit and RWACShutdown create and destroy the audio core System
/// with its mastering voice and DAC.
class AudioRenderer_Rwac : public IAudioRenderer
{
public:
    /// Ring of the audio packets handed to the packet player: Init allocates the packets, GetNextFreePacket and
    /// ConsumeNextFreePacket fill the next free one, GetOldestPacket and ReleaseOldestPacket take the played one back.
    class PacketManager
    {
        unsigned int mNumPackets;
        unsigned int mNumPacketsInUse;
        unsigned int mNumSamplesPerPacket;
        unsigned int mHead;
        unsigned int mTail;
        rw::audio::core::Packet *mPackets;

    public:
        PacketManager();

        ~PacketManager();

        void Init(EA::Allocator::ICoreAllocator *allocator, unsigned int numPackets, unsigned int numSamplesPerPacket, unsigned int numChannels);

        void Shutdown(EA::Allocator::ICoreAllocator *allocator);

        unsigned int GetNumPackets() const;

        unsigned int GetNumPacketsInUse() const;

        rw::audio::core::Packet *GetNextFreePacket();

        rw::audio::core::Packet *GetOldestPacket();

        void ConsumeNextFreePacket();

        void ReleaseOldestPacket();

        bool IsEmpty() const;

        bool IsFull() const;

    private:
        rw::audio::core::Packet *PacketAt(unsigned int i);
    };

private:
    rw::audio::core::System *mRWACSystem;
    EA::Allocator::ICoreAllocator *mAllocator;
    void (*mAudioDecodeCallbackFunc)(AudioRenderable **, IAudioDecoder *);
    IAudioDecoder *mAudioDecodeCallbackFuncContext;
    void (*mAudioFinishedCallbackFunc)(void *);
    void *mAudioFinishedCallbackFuncContext;
    float mVolume;
    unsigned int mSamplesPerSecond;
    unsigned int mNumChannels;
    AudioRenderer_Rwac::PacketManager mPacketManager;
    rw::audio::core::TimerClient mTimerClient;
    rw::audio::core::Voice *mVoice;
    rw::audio::core::PlugIn *mPacketPlayerPlugin;
    rw::audio::core::PlugIn *mGainFaderPlugin;
    rw::audio::core::PlugIn *mResamplePlugin;

public:
    static bool RWACInit(rw::audio::core::System *&pRwAudioCoreSystem, rw::audio::core::Voice *&pMasteringVoice, rw::audio::core::PlugIn *&pDac, EA::Allocator::ICoreAllocator *allocator);

    static void RWACShutdown(rw::audio::core::System *pRwAudioCoreSystem, rw::audio::core::Voice *pMasteringVoice);

    AudioRenderer_Rwac(rw::audio::core::System *rwacSystem);

    virtual ~AudioRenderer_Rwac();

    virtual void Init(EA::Allocator::ICoreAllocator *allocator, unsigned int samplesPerSecond, unsigned int numChannels);

    virtual float GetRenderingDelay();

    virtual float GetRenderingPosition();

    virtual void SetAudioDecodeCallback(void (*audioDecodeCallbackFunc)(AudioRenderable **, IAudioDecoder *), IAudioDecoder *pContext);

    virtual void SetAudioFinishedCallback(void (*audioFinishedCallbackFunc)(void *), void *pContext);

    virtual void SetVolume(float volume);

    virtual float GetVolume();

    virtual void Begin();

    virtual void Pause();

    virtual void UnPause();

    virtual void Stop();

    static void RwacTimerClient(void *pContext, float timeToNextCall);
};

} // namespace movie
} // namespace rw

#endif // FE_MOVIEPLAYER_AUDIO_AUDIORENDERER_RWAC_H

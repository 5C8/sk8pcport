// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SkateSamplePlayer and its factory: the sample player of the AEMS sound engine on the rw audio core.

#ifndef AUDIO_SK8SAMPLEPLAYERFACTORY_H
#define AUDIO_SK8SAMPLEPLAYERFACTORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "snd/sndo.h"

namespace rw {
namespace audio {
namespace core {

class PlugIn;
struct PlugInConfig;
class Voice;

} // namespace core
} // namespace audio
} // namespace rw

namespace Sk8 {
namespace Audio {

/// Sample player of the AEMS sound engine (Snd9::IAemsSamplePlayer) on the rw audio core: one voice with a chain of
/// plug-ins (sound player, resampler, high-pass and low-pass filters, wet send, gain) and up to five panner voices.
/// Pause, Unpause, SetInput (pitch, volume, azimuth, filters, ...) and GetOutputs drive it; each asserts the pause state.
class SkateSamplePlayer : public Snd9::IAemsSamplePlayer
{
public:
    /// Whether the player is running or paused.
    enum PauseState
    {
        PAUSESTATE_UNPAUSED = 0,
        PAUSESTATE_PAUSED = 1,
    };

private:
    // CreateInstance builds the player's voices in its members.
    friend class SkateSamplePlayerFactory;

    static const unsigned char MAX_SAMPLE_CHANNELS;
    rw::audio::core::Voice *mpVoice;
    rw::audio::core::PlugIn *mpSndPlayer;
    rw::audio::core::PlugIn *mpResample;
    rw::audio::core::PlugIn *mpHighPass;
    rw::audio::core::PlugIn *mpLowPass;
    rw::audio::core::PlugIn *mpSendWet;
    rw::audio::core::PlugIn *mpGain;
    rw::audio::core::Voice *mpPannerVoice[5];
    rw::audio::core::PlugIn *mpPan2D[5];
    float mPitch;
    float mVol;
    float mDryLevel;
    float mWetLevel;
    float mRequestHandle;
    double mSampleLength;
    SkateSamplePlayer::PauseState mPauseState;
    unsigned char mNumChannels;
    unsigned char mNumPannerVoices;
    unsigned int mPatchID;
    unsigned int mSkaterType;
    float mFlangeDepth;
    rw::audio::core::PlugIn *mpSendFlange;
    rw::audio::core::PlugIn *mpFlangeSubMix;

public:
    SkateSamplePlayer();

    virtual void Release();

    virtual void Pause();

    virtual void Unpause();

    virtual void SetInput(Snd9::IAemsSamplePlayer::InputSelector inputSelector, int value);

    virtual void SetAzimuth(int azimuth, const int (*pLegacyAzimuths)[6][6]);

    virtual void GetOutputs(int numOutputs, int *pValues);
};

/// Factory the game registers with the AEMS engine (gSkateSamplePlayerFactory): CreateInstance builds a
/// SkateSamplePlayer on the dry sub-mix for a RAM sample or a streamed file.
class SkateSamplePlayerFactory : public Snd9::IAemsSamplePlayerFactory
{
public:
    virtual Snd9::IAemsSamplePlayer *CreateInstance(void *pRamSample, int samplePriority, const int *pSampleAzimuths, const char *pStreamFilePath, int streamFileOffset, const Snd9::AemsPlayerInputAccessor *inputs);

    virtual void Release();
};

extern rw::audio::core::PlugInConfig gAemsSubMixPlugInConfig[3];
extern SkateSamplePlayerFactory gSkateSamplePlayerFactory;

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SK8SAMPLEPLAYERFACTORY_H

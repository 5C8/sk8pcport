// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The standard AEMS sample player: the IAemsSamplePlayer that plays an AEMS sample on rwaudiocore voices, and
/// its factory, the sample player factory AEMS uses until the game installs its own.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name and the
/// classes come from the Skate 2 PDB (rwaudiocore 4.04.00).

#ifndef SAEMSSP_H
#define SAEMSSP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "snd/sndo.h"

namespace rw {
namespace audio {
namespace core {

class PlugIn;
class Voice;

} // namespace core
} // namespace audio
} // namespace rw

namespace Snd9 {

/// The standard AEMS sample player on the rw audio core: one voice with a chain of plug-ins (sound player,
/// rechannel, resampler, high-pass and low-pass filters, wet send, gain) and, for a sample of more than one
/// channel, a panner voice per channel (at most five: the LFE channel of a 5.1 sample is routed straight to the
/// dry sub-mix). Layout of 3.02.00 (0x70 bytes, constructor 0x8312A1C8): 4.04.00 has a single mpPan2D and no
/// panner voices; the member names of the arrays are those of the game's copy of this class
/// (Sk8::Audio::SkateSamplePlayer, sk8sampleplayerfactory.h). The implicit destructor (0x8312A268) is emitted inline.
class AemsStandardSamplePlayer : public Snd9::IAemsSamplePlayer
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
    friend class AemsStandardSamplePlayerFactory;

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
    Snd9::AemsStandardSamplePlayer::PauseState mPauseState;
    unsigned char mNumChannels;
    unsigned char mNumPannerVoices;

public:
    AemsStandardSamplePlayer();

    virtual void Release();

    virtual void Pause();

    virtual void Unpause();

    virtual void SetInput(Snd9::IAemsSamplePlayer::InputSelector inputSelector, int value);

    virtual void SetAzimuth(int azimuth, const int (*pLegacyAzimuths)[6][6]);

    virtual void GetOutputs(int numOutputs, int *pValues);
};

/// Factory of AemsStandardSamplePlayer; saems.cpp's gAemsStandardSamplePlayerFactory is the default
/// sample player factory. Its implicit constructor (0x83128AA0) and destructor (0x83128AB0) are emitted inline.
class AemsStandardSamplePlayerFactory : public Snd9::IAemsSamplePlayerFactory
{
public:
    virtual Snd9::IAemsSamplePlayer *CreateInstance(void *pRamSample, int samplePriority, const int *pSampleAzimuths, const char *pStreamFilePath, int streamFileOffset, const Snd9::AemsPlayerInputAccessor *);

    virtual void Release();
};

} // namespace Snd9

#endif // SAEMSSP_H

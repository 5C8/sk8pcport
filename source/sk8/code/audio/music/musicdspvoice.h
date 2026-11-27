// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::MusicDspVoice: DSP plug-in chain (delay, filters, send) of the music voice.

#ifndef AUDIO_MUSIC_MUSICDSPVOICE_H
#define AUDIO_MUSIC_MUSICDSPVOICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "musicsystem.h"
#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

class Voice;

} // namespace core
} // namespace audio
} // namespace rw

namespace Sk8 {
namespace Audio {

/// DSP chain of the music voice: a submix followed by optional delay, peaking IIR2, high pass IIR2 and low pass IIR2
/// plug-ins and a send (eDspPluginIndexes; configurations in mPluginsConfig). CreateDspSubMix builds the chain; the
/// setters store the wanted values and flag what changed, CheckAttribulator reads the filter and delay settings of the
/// aud_music attribute record (mMusicDspInfo, selected by SetDspInfoKey), CheckGameSpeed applies the game speed effects
/// (low pass, pitch down, slow down) and Update pushes the changes to the plug-ins.
class MusicDspVoice
{
public:
    enum eDspPluginIndexes
    {
        DSP_SUBMIX_INDEX = 0,
        DSP_DELAY_INDEX = 1,
        DSP_PEAKINGIIR2_INDEX = 2,
        DSP_HIGHPASSIIR2_INDEX = 3,
        DSP_LOWPASSIIR2_INDEX = 4,
        DSP_SEND_INDEX = 5,
        DSP_PLUGIN_MAX_INDEX = 6,
    };

private:
    bool mMonoReverbGainChanged;
    bool mEnableGameSpeedDSPChanged;
    bool mGameSpeedChanged;
    bool mTimeStretchChanged;
    bool mPitchMultChanged;
    int mPathTrackID;
    int mReverbChannelSet;
    float mReverbChannelSetGain;
    float mMonoReverbGain;
    bool mEnableGameSpeedDSP;
    float mGameSpeed;
    float mTimeStretch;
    float mPitchMult;
    rw::audio::core::Voice *mpDspVoice;
    rw::audio::core::PlugIn **mpDspPlugInPtrs;
    rw::audio::core::PlugInConfig mPluginsConfig[6];
    int mNumPlugins;
    bool mEnableDelay;
    bool mEnablePeakingIir2;
    bool mEnableHighPass;
    bool mEnableLowPass;
    int mPluginIndex_Submix;
    int mPluginIndex_Delay;
    int mPluginIndex_PeakingIir2;
    int mPluginIndex_HighPassIir2;
    int mPluginIndex_LowPassIir2;
    int mPluginIndex_Send;
    bool mMustUpdate;
    bool mForceUpdate;
    Attrib::Gen::aud_music mMusicDspInfo;
    float mDelayMaxSeconds;
    float mDelayTime;
    float mDelayFeedback;
    float mPeakingIirFrequency;
    float mPeakingIirGain;
    float mPeakingIirQFactor;
    float mHighPassIirFrequency;
    float mLowPassIirFrequency;
    float mSendGain;
    bool mDelayTimeChanged;
    bool mDelayFeedbackChanged;
    bool mPeakingIirFrequencyChanged;
    bool mPeakingIirGainChanged;
    bool mPeakingIirQFactorChanged;
    bool mHighPassIirFrequencyChanged;
    bool mLowPassIirFrequencyChanged;
    bool mSendGainChanged;

public:
    MusicDspVoice();

    ~MusicDspVoice();

    void Update(MusicSystem::UpdateRequirement updateRequired);

    void MustUpdate();

    rw::audio::core::PlugIn *CreateDspSubMix(int outputChannels, rw::audio::core::PlugIn *destinationSubMix);

    void SetDspInfoKey(unsigned __int64 dspInfoKey);

    void EnableDelay(bool allow, float maxtime);

    void EnablePeakingIir2(bool allow);

    void EnableHighPass(bool allow);

    void EnableLowPass(bool allow);

    void DelayTime(float f);

    void DelayFeedback(float f);

    void PeakingIirFrequency(float f);

    void PeakingIirGain(float f);

    void PeakingIirQFactor(float f);

    void HighPassIirFrequency(float f);

    void LowPassIirFrequency(float f);

    void SendGain(float f);

    void SetPathTrackID(int trackID);

    void SetReverbChannelSet(int channelset);

    void SetReverbChannelSetGain(float f);

    void EnableGameSpeedFX(bool);

    void CheckGameSpeed();

    void MonoReverbGain(float f);

    void GameSpeed(float f);

    void TimeStretch(float f);

    void PitchMult(float f);

private:
    bool SomethingChanged();

    void CheckAttribulator();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_MUSIC_MUSICDSPVOICE_H

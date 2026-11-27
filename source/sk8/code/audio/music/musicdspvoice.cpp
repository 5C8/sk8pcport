// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::MusicDspVoice: the DSP voice of the music (sub-mix, delay, filters, send) and its parameters.
#include "musicdspvoice.h"

#include "path/ipathtoreal.h"
#include "presentation/presentation.h"
#include "rw/audio/core/voice.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/plugins/highpassiir2.h"
#include "rw/audio/core/plugins/lowpassiir2.h"
#include "rw/audio/core/plugins/peakingiir2.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/submix.h"

#include <string.h>

/// Key of the aud_music collection "dsp_info" (Attrib::StringToKey("dsp_info")): the DSP settings a voice starts with.
#define MUSIC_DSP_INFO_KEY 0x0805BEC9C8BADDF4ull
/// Console percentages (kTest*, k*Scalar) as factors.
#define PERCENT_TO_SCALE 0.01f
/// PATH channel-set volumes run from 0 to 127.
#define PATH_MAX_VOLUME 127.0f
/// PATH pitch multipliers are 4.12 fixed point.
#define PATH_PITCH_ONE 4096.0f

namespace Sk8 {
namespace Audio {

/// kGameSpeedEffect: what slowing the game down does to the music (values 1 to 4 in the binary's switch, in the
/// order of the console variable's labels).
enum
{
    kGameSpeedLowPass = 1,
    kGameSpeedPitchDown = 2,
    kGameSpeedSlowDown = 3,
    kGameSpeedSlowDownLowPass = 4
};

/// Voice::CreateInstance processing stage of the music DSP voices.
enum { kMusicDspStage = 2 };

#line 45
static cVarIntRef kTestTimeStretch("Audio_Music_DSPfx", "kTestTimeStretch", "Test timestretch", 100, 0, 200, NULL);
static cVarIntRef kTestPitchMult("Audio_Music_DSPfx", "kTestPitchMult", "Test pitchmult", 100, 0, 200, NULL);
static cVarIntRef kTestLowPass("Audio_Music_DSPfx", "kTestLowPass", "Test low pass", 100, 0, 100, NULL);
static cVarIntRef kTestHighPass("Audio_Music_DSPfx", "kTestHighPass", "Test high pass", 100, 100, 100, NULL);
static cVarIntRef kTestMaxVolChange("Audio_Music_DSPfx", "kTestMaxVolChange", "Test max volume change", 1, 0, 100, NULL);
static cVarIntRef kTestMaxPitchChange("Audio_Music_DSPfx", "kTestMaxPitchChange", "Test max pitch change", 1, 0, 100, NULL);
static cVarIntRef kTestMaxStretchChange("Audio_Music_DSPfx", "kTestMaxStretchChange", "Test max stretch change", 1, 0, 100, NULL);
static cVarEnumRef kGameSpeedEffect("Audio_Music_DSPfx", "kGameSpeedEffect", "Game speed effect", 1, "Low pass, Pitch down, Slow down, Slow down + low pass", NULL);
static cVarIntRef kTestGameSpeedEffect("Audio_Music_DSPfx", "kTestGameSpeedEffect", "Test game speed", 100, 0, 200, NULL);
static cVarIntRef kGameSpeedLowPassScalar("Audio_Music_DSPfx", "kGameSpeedLowPassScalar", "Game speed low-pass multiplier", 100, 0, 200, NULL);
static cVarIntRef kGameSpeedTimeStretchScalar("Audio_Music_DSPfx", "kGameSpeedTimeStretchScalar", "Game speed time-stretch multiplier", 100, 0, 200, NULL);
static cVarIntRef kGameSpeedPitchMultScalar("Audio_Music_DSPfx", "kGameSpeedPitchMultScalar", "Game speed pitch-mult multiplier", 100, 0, 200, NULL);

typedef SingletonHolder<MusicSystem, DynamicMemorySingletonTypeTraits<MusicSystem> > MusicSystemSingleton;

/**
  \brief Builds a voice with no DSP voice yet: unity gains and rates, all filters but the delay enabled, every
         parameter flagged as changed, and the DSP settings of the "dsp_info" collection.
*/
// 0x828D0F68
#line 115
MusicDspVoice::MusicDspVoice()
: mMonoReverbGainChanged(true), mEnableGameSpeedDSPChanged(true), mGameSpeedChanged(true), mTimeStretchChanged(true), mPitchMultChanged(true),
  mPathTrackID(0), mReverbChannelSet(-1), mReverbChannelSetGain(1.0f), mMonoReverbGain(0.0f), mEnableGameSpeedDSP(false), mGameSpeed(1.0f), mTimeStretch(1.0f), mPitchMult(1.0f),
  mpDspVoice(NULL), mpDspPlugInPtrs(NULL), mNumPlugins(0), mEnableDelay(false), mEnablePeakingIir2(true), mEnableHighPass(true), mEnableLowPass(true),
  mPluginIndex_Submix(-1), mPluginIndex_Delay(-1), mPluginIndex_PeakingIir2(-1), mPluginIndex_HighPassIir2(-1), mPluginIndex_LowPassIir2(-1), mPluginIndex_Send(-1),
  mMustUpdate(false), mForceUpdate(true), mMusicDspInfo(),
  mDelayTime(0.0f), mDelayFeedback(0.0f), mPeakingIirFrequency(0.0f), mPeakingIirGain(1.0f), mPeakingIirQFactor(3.0f), mHighPassIirFrequency(0.0f), mLowPassIirFrequency(24000.0f), mSendGain(1.0f),
  mDelayTimeChanged(true), mDelayFeedbackChanged(true), mPeakingIirFrequencyChanged(true), mPeakingIirGainChanged(true), mPeakingIirQFactorChanged(true),
  mHighPassIirFrequencyChanged(true), mLowPassIirFrequencyChanged(true), mSendGainChanged(true)
{
    memset(mPluginsConfig, 0, sizeof(mPluginsConfig));
    mMusicDspInfo.Change(MUSIC_DSP_INFO_KEY);
}

/**
  \brief Releases the DSP voice.
*/
// 0x828C66C0
#line 121
MusicDspVoice::~MusicDspVoice()
{
    if (mpDspVoice != NULL)
        mpDspVoice->Release();
}

/**
  \brief Whether CreateDspSubMix adds a delay, and its longest delay.
  \param allow    Add the delay plug-in.
  \param maxtime  Longest delay in seconds (the delay's constructor parameter).
*/
// 0x828C6710
#line 127
void MusicDspVoice::EnableDelay(bool allow, float maxtime)
{
    mDelayMaxSeconds = maxtime;
    mEnableDelay = allow;
}

// 0x828C6720
#line 132
void MusicDspVoice::EnablePeakingIir2(bool allow)
{
    mEnablePeakingIir2 = allow;
}

// 0x828C6730
#line 136
void MusicDspVoice::EnableHighPass(bool allow)
{
    mEnableHighPass = allow;
}

// 0x828C6740
#line 140
void MusicDspVoice::EnableLowPass(bool allow)
{
    mEnableLowPass = allow;
}

// 0x828C6750
#line 145
void MusicDspVoice::SetPathTrackID(int trackID)
{
    mPathTrackID = trackID;
}

// 0x828C6760
#line 149
void MusicDspVoice::SetReverbChannelSet(int channelset)
{
    mReverbChannelSet = channelset;
}

/**
  \brief Sets the gain of the reverb channel set when it moved by more than 0.01; flags the mono reverb gain as
         changed, which shares the channel-set volume (Update).
  \param f  The gain.
*/
// 0x828C6770
#line 155
void MusicDspVoice::SetReverbChannelSetGain(float f)
{
    float delta = mReverbChannelSetGain - f;
    if (delta < 0.0f)
        delta = -delta;
    const bool changed = delta > 0.01;

    // A change waiting for Update is kept, the new value dropped.
    if (changed && !mMonoReverbGainChanged)
    {
        mReverbChannelSetGain = f;
        mMonoReverbGainChanged = true;
    }
}

// 0x828C67E8
#line 168
void MusicDspVoice::MustUpdate()
{
    mMustUpdate = true;
}

/**
  \brief Selects the aud_music collection the DSP settings come from (CheckAttribulator); a new one forces the next
         Update.
  \param dspInfoKey  Key of the collection.
*/
// 0x828D1128
#line 173
void MusicDspVoice::SetDspInfoKey(unsigned __int64 dspInfoKey)
{
    if (dspInfoKey != mMusicDspInfo.GetBase().GetCollection())
    {
        mMusicDspInfo.Change(dspInfoKey);
        mForceUpdate = true;
    }
}

// The parameter setters below store a new value only while no change of that parameter is waiting for Update: a
// pending value wins until Update has sent it.

// 0x828C67F8
#line 185
void MusicDspVoice::MonoReverbGain(float f)
{
    const bool changed = mMonoReverbGain != f;
    if (changed && !mMonoReverbGainChanged)
    {
        mMonoReverbGain = f;
        mMonoReverbGainChanged = true;
    }
}

// 0x828C6848
#line 194
void MusicDspVoice::GameSpeed(float f)
{
    const bool changed = mGameSpeed != f;
    if (changed && !mGameSpeedChanged)
    {
        mGameSpeed = f;
        mGameSpeedChanged = true;
    }
}

// 0x828C6898
#line 203
void MusicDspVoice::TimeStretch(float f)
{
    const bool changed = mTimeStretch != f;
    if (changed && !mTimeStretchChanged)
    {
        mTimeStretch = f;
        mTimeStretchChanged = true;
    }
}

// 0x828C68E8
#line 212
void MusicDspVoice::PitchMult(float f)
{
    const bool changed = mPitchMult != f;
    if (changed && !mPitchMultChanged)
    {
        mPitchMult = f;
        mPitchMultChanged = true;
    }
}

// 0x828C6938
#line 221
void MusicDspVoice::DelayTime(float f)
{
    const bool changed = mDelayTime != f;
    if (changed && !mDelayTimeChanged)
    {
        mDelayTime = f;
        mDelayTimeChanged = true;
    }
}

// 0x828C6988
#line 230
void MusicDspVoice::DelayFeedback(float f)
{
    const bool changed = mDelayFeedback != f;
    if (changed && !mDelayFeedbackChanged)
    {
        mDelayFeedback = f;
        mDelayFeedbackChanged = true;
    }
}

// 0x828C69D8
#line 239
void MusicDspVoice::PeakingIirFrequency(float f)
{
    const bool changed = mPeakingIirFrequency != f;
    if (changed && !mPeakingIirFrequencyChanged)
    {
        mPeakingIirFrequency = f;
        mPeakingIirFrequencyChanged = true;
    }
}

// 0x828C6A28
#line 248
void MusicDspVoice::PeakingIirGain(float f)
{
    const bool changed = mPeakingIirGain != f;
    if (changed && !mPeakingIirGainChanged)
    {
        mPeakingIirGain = f;
        mPeakingIirGainChanged = true;
    }
}

// 0x828C6A78
#line 257
void MusicDspVoice::PeakingIirQFactor(float f)
{
    const bool changed = mPeakingIirQFactor != f;
    if (changed && !mPeakingIirQFactorChanged)
    {
        mPeakingIirQFactor = f;
        mPeakingIirQFactorChanged = true;
    }
}

// 0x828C6AC8
#line 266
void MusicDspVoice::HighPassIirFrequency(float f)
{
    const bool changed = mHighPassIirFrequency != f;
    if (changed && !mHighPassIirFrequencyChanged)
    {
        mHighPassIirFrequency = f;
        mHighPassIirFrequencyChanged = true;
    }
}

// 0x828C6B18
#line 275
void MusicDspVoice::LowPassIirFrequency(float f)
{
    const bool changed = mLowPassIirFrequency != f;
    if (changed && !mLowPassIirFrequencyChanged)
    {
        mLowPassIirFrequency = f;
        mLowPassIirFrequencyChanged = true;
    }
}

// 0x828C6B68
#line 284
void MusicDspVoice::SendGain(float f)
{
    const bool changed = mSendGain != f;
    if (changed && !mSendGainChanged)
    {
        mSendGain = f;
        mSendGainChanged = true;
    }
}

/**
  \brief Whether Update has something to send: sets mMustUpdate when a parameter changed (it stays set).
  \return  mMustUpdate.
*/
// 0x828C6BB8
#line 306
bool MusicDspVoice::SomethingChanged()
{
    // The binary tests the delay feedback value itself (not mDelayFeedbackChanged) and ignores
    // mEnableGameSpeedDSPChanged.
    if (mMonoReverbGainChanged || mGameSpeedChanged || mTimeStretchChanged || mPitchMultChanged || mDelayTimeChanged
        || mDelayFeedback != 0.0f || mPeakingIirFrequencyChanged || mPeakingIirGainChanged || mPeakingIirQFactorChanged
        || mHighPassIirFrequencyChanged || mLowPassIirFrequencyChanged || mSendGainChanged)
    {
        mMustUpdate = true;
    }

    return mMustUpdate;
}

/**
  \brief Takes the DSP settings of the selected aud_music collection (each with its default where the collection
         lacks it); the low-pass frequency is limited by the Nicotine low-pass of the music system and scaled by
         the kGameSpeedLowPassScalar and kTestLowPass percentages.
*/
// 0x828DDA20
#line 316
void MusicDspVoice::CheckAttribulator()
{
    float reverbGain = 0.0f;
    mMusicDspInfo.reverbGain(reverbGain);
    MonoReverbGain(reverbGain);

    float timeStretch = 1.0f;
    mMusicDspInfo.timeStretch(timeStretch);
    TimeStretch(timeStretch);

    float pitchScalar = 1.0f;
    mMusicDspInfo.pitchScalar(pitchScalar);
    PitchMult(pitchScalar);

    float peakingIirFrequency = 0.0f;
    mMusicDspInfo.peakingIirFrequency(peakingIirFrequency);
    PeakingIirFrequency(peakingIirFrequency);

    float peakingIirGain = 1.0f;
    mMusicDspInfo.peakingIirGain(peakingIirGain);
    PeakingIirGain(peakingIirGain);

    float peakingIirQFactor = 3.0f;
    mMusicDspInfo.peakingIirQFactor(peakingIirQFactor);
    PeakingIirQFactor(peakingIirQFactor);

    float lowPassIirFrequency = 24000.0f;
    mMusicDspInfo.lowPassIirFrequency(lowPassIirFrequency);
    const float nicotineLPF = MusicSystemSingleton::Get().GetNicotineLPF();
    if (lowPassIirFrequency > nicotineLPF)
        lowPassIirFrequency = nicotineLPF;
    LowPassIirFrequency((kGameSpeedLowPassScalar * PERCENT_TO_SCALE) * (kTestLowPass * PERCENT_TO_SCALE) * lowPassIirFrequency);

    float highPassIirFrequency = 0.0f;
    mMusicDspInfo.highPassIirFrequency(highPassIirFrequency);
    HighPassIirFrequency(highPassIirFrequency);

    float sendGain = 1.0f;
    mMusicDspInfo.sendGain(sendGain);
    SendGain(sendGain);

    float delayTime = 0.0f;
    mMusicDspInfo.delayTime(delayTime);
    DelayTime(delayTime);

    float delayFeedback = 0.0f;
    mMusicDspInfo.delayFeedback(delayFeedback);
    DelayFeedback(delayFeedback);
}

/**
  \brief With the game speed effect on, follows the presentation's game speed (scaled by the kTestGameSpeedEffect
         percentage): when it changes, the kGameSpeedEffect effect sets the kTestLowPass, kTestPitchMult or
         kTestTimeStretch console percentages from how far the game is slowed down.
*/
// 0x828D11A0
#line 400
void MusicDspVoice::CheckGameSpeed()
{
    if (!mEnableGameSpeedDSP)
        return;

    float presentationSpeed = 1.0f;
    if (Presentation::Get() != NULL)
        presentationSpeed = Presentation::Get()->GetAudioPresentation().GetGameSpeed();

    const float gameSpeed = (kTestGameSpeedEffect * PERCENT_TO_SCALE) * presentationSpeed;
    if (mGameSpeed == gameSpeed)
        return;
    mGameSpeed = gameSpeed;

    // Percentages to set; -1 leaves a console variable as it is.
    int lowpasspct = -1;
    int pitchmult = -1;
    int timestretch = -1;

    switch (kGameSpeedEffect)
    {
        case kGameSpeedLowPass:
            lowpasspct = (int)(kGameSpeedLowPassScalar * (1.0f - gameSpeed));
            break;
        case kGameSpeedPitchDown:
            pitchmult = (int)(kGameSpeedPitchMultScalar * (1.0f - gameSpeed));
            break;
        case kGameSpeedSlowDown:
            timestretch = (int)(kGameSpeedTimeStretchScalar * (1.0f - gameSpeed));
            break;
        case kGameSpeedSlowDownLowPass:
            timestretch = (int)(kGameSpeedTimeStretchScalar * (1.0f - gameSpeed));
            lowpasspct = (int)(kGameSpeedLowPassScalar * (1.0f - gameSpeed));
            break;
    }

    if (lowpasspct >= 0)
        kTestLowPass.Set(lowpasspct);
    if (pitchmult >= 0)
        kTestPitchMult.Set(pitchmult);
    if (timestretch >= 0)
        kTestTimeStretch.Set(timestretch);
}

/**
  \brief Sends the changed parameters to the music: the mono reverb gain (times the reverb channel-set gain) as the
         PATH volume of the reverb channel set and the pitch multiplier to every PATH track, then the delay, filter
         and send attributes to the DSP plug-ins. ENSURE_UPDATE, or a pending SetDspInfoKey, sends everything.
  \param updateRequired  LAZY_UPDATE to send only what changed.
*/
// 0x828DE0B0
#line 450
void MusicDspVoice::Update(MusicSystem::UpdateRequirement updateRequired)
{
    if (mpDspVoice == NULL)
        return;

    CheckAttribulator();
    SomethingChanged();

    if (mForceUpdate)
        updateRequired = MusicSystem::ENSURE_UPDATE;
    mForceUpdate = false;

    if (!SomethingChanged() && updateRequired == MusicSystem::LAZY_UPDATE)
        return;

    rw::audio::core::System *pSystem = rw::audio::core::System::GetInstance();
    pSystem->Lock();

    // ENSURE_UPDATE sends every parameter, LAZY_UPDATE only the changed ones.
    if (updateRequired != MusicSystem::LAZY_UPDATE || mMonoReverbGainChanged || mTimeStretchChanged || mPitchMultChanged)
    {
        if (PATH_lock("MusicDspVoice::Update", 0) != 0)
        {
            if (updateRequired != MusicSystem::LAZY_UPDATE || mMonoReverbGainChanged)
            {
                if (mReverbChannelSet >= 0 && mPathTrackID != 0)
                    PATH_channelsvolume(mPathTrackID, (short)mReverbChannelSet, (int)(mMonoReverbGain * mReverbChannelSetGain * PATH_MAX_VOLUME));
                mMonoReverbGainChanged = false;
            }

            // The time stretch is not sent anywhere: only its flag is cleared.
            if (updateRequired != MusicSystem::LAZY_UPDATE || mTimeStretchChanged)
                mTimeStretchChanged = false;

            if (updateRequired != MusicSystem::LAZY_UPDATE || mPitchMultChanged)
            {
                PATH_pitchmult(-1, (int)(mPitchMult * PATH_PITCH_ONE));
                mPitchMultChanged = false;
            }

            PATH_unlock();
        }
    }

    if (mPluginIndex_Delay >= 0)
    {
        if (updateRequired != MusicSystem::LAZY_UPDATE || mDelayTimeChanged)
        {
            mpDspPlugInPtrs[mPluginIndex_Delay]->SetAttribute(rw::audio::core::Delay::ATTRIBUTE_SETDELAYTIME, mDelayTime);
            mDelayTimeChanged = false;
        }
        if (updateRequired != MusicSystem::LAZY_UPDATE || mDelayFeedbackChanged)
        {
            mpDspPlugInPtrs[mPluginIndex_Delay]->SetAttribute(rw::audio::core::Delay::ATTRIBUTE_SETFEEDBACK, mDelayFeedback);
            mDelayFeedbackChanged = false;
        }
    }

    if (mPluginIndex_PeakingIir2 >= 0)
    {
        if (updateRequired != MusicSystem::LAZY_UPDATE || mPeakingIirGainChanged)
        {
            mpDspPlugInPtrs[mPluginIndex_PeakingIir2]->SetAttribute(rw::audio::core::PeakingIir2::ATTRIBUTE_SETGAIN, mPeakingIirGain);
            mPeakingIirGainChanged = false;
        }
        if (updateRequired != MusicSystem::LAZY_UPDATE || mPeakingIirFrequencyChanged)
        {
            mpDspPlugInPtrs[mPluginIndex_PeakingIir2]->SetAttribute(rw::audio::core::PeakingIir2::ATTRIBUTE_SETFREQUENCY, mPeakingIirFrequency);
            mPeakingIirFrequencyChanged = false;
        }
        if (updateRequired != MusicSystem::LAZY_UPDATE || mPeakingIirQFactorChanged)
        {
            mpDspPlugInPtrs[mPluginIndex_PeakingIir2]->SetAttribute(rw::audio::core::PeakingIir2::ATTRIBUTE_SETQ, mPeakingIirQFactor);
            mPeakingIirQFactorChanged = false;
        }
    }

    if (mPluginIndex_HighPassIir2 >= 0 && (updateRequired != MusicSystem::LAZY_UPDATE || mHighPassIirFrequencyChanged))
    {
        mpDspPlugInPtrs[mPluginIndex_HighPassIir2]->SetAttribute(rw::audio::core::HighPassIir2::ATTRIBUTE_SETFREQUENCY, mHighPassIirFrequency);
        mHighPassIirFrequencyChanged = false;
    }

    if (mPluginIndex_LowPassIir2 >= 0 && (updateRequired != MusicSystem::LAZY_UPDATE || mLowPassIirFrequencyChanged))
    {
        mpDspPlugInPtrs[mPluginIndex_LowPassIir2]->SetAttribute(rw::audio::core::LowPassIir2::ATTRIBUTE_SETFREQUENCY, mLowPassIirFrequency);
        mLowPassIirFrequencyChanged = false;
    }

    if (mPluginIndex_Send >= 0 && (updateRequired != MusicSystem::LAZY_UPDATE || mSendGainChanged))
    {
        mpDspPlugInPtrs[mPluginIndex_Send]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, mSendGain);
        mSendGainChanged = false;
    }

    pSystem->Unlock();
}

/**
  \brief Builds the DSP voice: a sub-mix, the enabled delay, peaking, high-pass and low-pass plug-ins and a send
         to the destination sub-mix, all with the given channel count.
  \param outputChannels     Channels of every plug-in.
  \param destinationSubMix  Where the send mixes the music; NULL for the mastering sub-mix.
  \return                   The voice's sub-mix (the music's input).
*/
// 0x828C6C90
#line 622
rw::audio::core::PlugIn *MusicDspVoice::CreateDspSubMix(int outputChannels, rw::audio::core::PlugIn *destinationSubMix)
{
    rw::audio::core::System *pSystem = rw::audio::core::System::GetInstance();
    pSystem->Lock();
    rw::audio::core::PlugInRegistry *pRegistry = pSystem->GetPlugInRegistry();

    memset(mPluginsConfig, 0, sizeof(mPluginsConfig));
    mNumPlugins = 0;

    {
        rw::audio::core::PlugInConfig submixConfig;
        submixConfig.pConstructorParams = NULL;
        submixConfig.plugInHandle = pRegistry->GetPlugInHandle(rw::audio::core::SubMix::GUID);
        submixConfig.outputChannels = (unsigned char)outputChannels;
        mPluginIndex_Submix = mNumPlugins++;
        mPluginsConfig[mPluginIndex_Submix] = submixConfig;
    }

    rw::audio::core::Delay::ConstructorParams delayParams;
    delayParams.maxDelaySeconds = mDelayMaxSeconds;
    if (mEnableDelay)
    {
        rw::audio::core::PlugInConfig delayConfig;
        delayConfig.pConstructorParams = &delayParams;
        delayConfig.plugInHandle = pRegistry->GetPlugInHandle(rw::audio::core::Delay::GUID);
        delayConfig.outputChannels = (unsigned char)outputChannels;
        mPluginIndex_Delay = mNumPlugins++;
        mPluginsConfig[mPluginIndex_Delay] = delayConfig;
    }

    if (mEnablePeakingIir2)
    {
        rw::audio::core::PlugInConfig peakingIir2Config;
        peakingIir2Config.pConstructorParams = NULL;
        peakingIir2Config.plugInHandle = pRegistry->GetPlugInHandle(rw::audio::core::PeakingIir2::GUID);
        peakingIir2Config.outputChannels = (unsigned char)outputChannels;
        mPluginIndex_PeakingIir2 = mNumPlugins++;
        mPluginsConfig[mPluginIndex_PeakingIir2] = peakingIir2Config;
    }

    if (mEnableHighPass)
    {
        rw::audio::core::PlugInConfig highPassIir2Config;
        highPassIir2Config.pConstructorParams = NULL;
        highPassIir2Config.plugInHandle = pRegistry->GetPlugInHandle(rw::audio::core::HighPassIir2::GUID);
        highPassIir2Config.outputChannels = (unsigned char)outputChannels;
        mPluginIndex_HighPassIir2 = mNumPlugins++;
        mPluginsConfig[mPluginIndex_HighPassIir2] = highPassIir2Config;
    }

    if (mEnableLowPass)
    {
        rw::audio::core::PlugInConfig lowPassIir2Config;
        lowPassIir2Config.pConstructorParams = NULL;
        lowPassIir2Config.plugInHandle = pRegistry->GetPlugInHandle(rw::audio::core::LowPassIir2::GUID);
        lowPassIir2Config.outputChannels = (unsigned char)outputChannels;
        mPluginIndex_LowPassIir2 = mNumPlugins++;
        mPluginsConfig[mPluginIndex_LowPassIir2] = lowPassIir2Config;
    }

    {
        rw::audio::core::PlugInConfig sendConfig;
        sendConfig.pConstructorParams = NULL;
        sendConfig.plugInHandle = pRegistry->GetPlugInHandle(rw::audio::core::Send::GUID);
        sendConfig.outputChannels = (unsigned char)outputChannels;
        mPluginIndex_Send = mNumPlugins++;
        mPluginsConfig[mPluginIndex_Send] = sendConfig;
    }

    mpDspVoice = rw::audio::core::Voice::CreateInstance(kMusicDspStage, mNumPlugins, mPluginsConfig, &mpDspPlugInPtrs, rw::audio::core::System::GetInstance());

    rw::audio::core::Send::ConnectByPointerParams connectByPointerParams;
    connectByPointerParams.pSubMix = destinationSubMix;
    if (destinationSubMix == NULL)
        connectByPointerParams.pSubMix = pSystem->GetMasteringSubMix();
    mpDspPlugInPtrs[mPluginIndex_Send]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);

    pSystem->Unlock();
    return mpDspPlugInPtrs[mPluginIndex_Submix];
}

} // namespace Audio
} // namespace Sk8

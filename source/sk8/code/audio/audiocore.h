// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game's RenderWare audio core: system and plug-ins, mastering, reverb and flange voices,
/// sample capture, the audio allocators, and the task that runs the plug-in LFOs.

#ifndef AUDIO_AUDIOCORE_H
#define AUDIO_AUDIOCORE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "audioallocator.h"
#include "rw/audio/core/system.h"
#include "audio/music/musictasks.h"

#include <stdio.h>

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

namespace rw {
namespace movie {

class AudioSamples;

} // namespace movie
} // namespace rw

class SpliceManager;

namespace Sk8 {
namespace Audio {

/// An audio core task that runs the low frequency oscillators (mLFOParms, one per PLUGINLFOTYPES)
/// on each audio core timer call (RwAudioCoreTimer).
class RWAudioLFOTask : public rw::audio::core::ITask
{
    float lastTimerCall;
    float timeOfThisCall;
    LFOParms mLFOParms[14];

public:
    // 0x828CB1B0
    RWAudioLFOTask()
      : lastTimerCall(0.0f),
        timeOfThisCall(0.0f)
    {
    }

    void SetLFO(PLUGINLFOTYPES type, LFOParms *plfoparms);

    void EditLFO(PLUGINLFOTYPES type, float freqHz, float base, float depth);

    LFOParms *GetLFO(PLUGINLFOTYPES);

private:
    virtual void RwAudioCoreTimer(float timeToNextCall);
};

/// The game's RenderWare audio core: the system, plug-in registry and mastering voice, the
/// environment reverb and flange sub-mix voices, sample capture, and the audio allocators.
class AudioCore
{
public:
    /// The environment reverb parameters that can change while it runs (UpdateReverb); the full
    /// preset is tEnvRvrbPresetParms (SetupReverb).
    struct tEnvRvrbRuntimeParms
    {
        int inst;
        float fxlevel;
        float notch_freq;
        float notch_freqlfodepth;
        float notch_freqlfofreq;
        float left_gain;
        float left_panazimuth;
        float right_gain;
        float right_panazimuth;
        float delay_0_time;
        float delay_0_panazimuth;
        float delay_0_timelfodepth;
        float delay_0_timelfofreq;
        float delay_0_panlfodepth;
        float delay_0_panlfofreq;
        float delay_1_time;
        float delay_1_panazimuth;
        float delay_1_timelfodepth;
        float delay_1_timelfofreq;
        float delay_1_panlfodepth;
        float delay_1_panlfofreq;
    };

    struct tEnvRvrbPresetParms
    {
        int inst;
        float fxlevel;
        float fxgain;
        float notch_freq;
        float notch_gain;
        float notch_Q;
        float notch_freq_lfodepth;
        float notch_freq_lfofreq;
        float send_reverb;
        float send_delay_0;
        float send_delay_1;
        float predelay_time;
        float predelay_fbgain;
        float reverb_time;
        float reverb_size;
        float reverb_brightness;
        float reverb_gain;
        float left_lpf_freq;
        float left_hpf_freq;
        float left_gain;
        float left_panazimuth;
        float left_panradius;
        float left_lfe_level;
        float right_lpf_freq;
        float right_hpf_freq;
        float right_gain;
        float right_panazimuth;
        float right_panradius;
        float right_lfe_level;
        float delay_0_time;
        float delay_0_fbgain;
        float delay_0_time_lfodepth;
        float delay_0_time_lfofreq;
        float delay_0_lpf_freq;
        float delay_0_hpf_freq;
        float delay_0_gain;
        float delay_0_panazimuth;
        float delay_0_panradius;
        float delay_0_lfe_level;
        float delay_0_pan_lfodepth;
        float delay_0_pan_lfofreq;
        float delay_1_time;
        float delay_1_fbgain;
        float delay_1_time_lfodepth;
        float delay_1_time_lfofreq;
        float delay_1_lpf_freq;
        float delay_1_hpf_freq;
        float delay_1_gain;
        float delay_1_panazimuth;
        float delay_1_panradius;
        float delay_1_lfe_level;
        float delay_1_pan_lfodepth;
        float delay_1_pan_lfofreq;
    };

private:
    rw::audio::core::System *mpRWAudioCore;
    rw::audio::core::PlugInRegistry *mpPlugInRegistry;
    rw::audio::core::Voice *mpMasteringVoice;
    rw::audio::core::PlugIn **mpMasterPlugInPtrs;
    rw::audio::core::PlugInDescRunTime *mSubMixHandle;
    rw::audio::core::PlugInDescRunTime *mSampleCaptureHandle;
    rw::audio::core::PlugInDescRunTime *mDacHandle;
    SpliceManager *mpSpliceManager;
    double mTargetCaptureTime;
    double mCurrentCaptureTime;
    bool mbSampleCapture;
    rw::movie::AudioSamples *mSamplesBuffer;
    rw::audio::core::Voice *mpEnvSendSubVoice;
    rw::audio::core::Voice *mpEnvSubVoice[2];
    rw::audio::core::Voice *mpRvrbVoice[2];
    rw::audio::core::Voice *mpRvrbFiltVoice[4];
    rw::audio::core::Voice *mpRvrbDelayVoice[4];
    rw::audio::core::PlugIn **mpEnvSendSubPlugInPtrs;
    rw::audio::core::PlugIn **mpEnvSubPlugInPtrs[2];
    rw::audio::core::PlugIn **mpReverbPlugInPtrs[2];
    rw::audio::core::PlugIn **mpRvrbFiltPluginPtrs[4];
    rw::audio::core::PlugIn **mpRvrbDelayPluginPtrs[4];
    rw::audio::core::Voice *mpFlangeSubMix[2];
    rw::audio::core::PlugIn **mpFlangeSubPluginPtrs[2];
    tFlangeRuntimeParms mFlangeRuntimeParms[2];
    tFlangePresetParms mFlangePresetParms[2];
    RWAudioLFOTask pLFOTaskObject;
    AudioAllocator mAudioAllocator;
    AudioAllocator mAudioTempAllocator;
    float mGlobalReverbVolume;

public:
    AudioCore();

    ~AudioCore();

    void InitializeAudioCore();

    void ShutDownAudioCore();

    void DisableAudio();

    // 0x828B74B8
    rw::audio::core::System *GetSystemPointer()
    {
        return mpRWAudioCore;
    }

    rw::audio::core::PlugIn *GetMasterSubMix();

    // 0x828B74C8
    rw::audio::core::PlugInRegistry *GetPlugInRegistry()
    {
        return mpPlugInRegistry;
    }

    double GetSystemTime();

    void StartSampleCapture(rw::movie::AudioSamples *samplesBuffer, unsigned int numSamples, _iobuf *captureFile);

    void StopSampleCapture();

    void SampleCapturePumpDac(double deltaTime);

    void RecorderCallback(char *bytes, unsigned int byteCount, void *userData);

    // 0x828B74D8
    bool IsInSampleCapture()
    {
        return mbSampleCapture;
    }

    rw::audio::core::PlugIn *GetReverbSubMix();

    void SetReverbTime(float reverbTime);

    void SetReverbGain(float gain);

    void SetupReverb(AudioCore::tEnvRvrbPresetParms *pparms);

    void UpdateReverb(AudioCore::tEnvRvrbRuntimeParms *pparms);

    void SetGlobalReverbVolume(float volume);

    void ZeroReverbSend(int idx);

    rw::audio::core::PlugIn *GetFlangeSubMix(unsigned int patchID);

    void SetFlangeParms(unsigned int patchID, tFlangePresetParms *pparms);

    void UpdateFlange(tFlangeRuntimeParms *pparms);

    void SetFlangeAzimuth(unsigned int patchID, float pan);

    void SetFlangeWet(unsigned int patchID, float wet);

    void SetFlangeDry(unsigned int patchID, float dry);

    EA::Allocator::ICoreAllocator *GetAudioAllocator();

    EA::Allocator::ICoreAllocator *GetAudioTempAllocator();

private:
    void InitRWAudioCore();

    void GetPluginHandles();

    void CreateMasteringVoice();

    void StartMasteringVoice();

    void DestroyMasteringVoice();

    void ShutDownRWAudioCore();

    void CreateReverbVoice();

    void DestroyReverbVoice();

    void CreateFlangeVoice();

    void DestroyFlangeVoice();

    void CreateLFOs();

    void DestroyLFOs();

    static bool AudioAssertHandler(const char *message);
};

void RecorderCallbackFunc(void *bytes, unsigned int byteCount, void *userData);

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_AUDIOCORE_H

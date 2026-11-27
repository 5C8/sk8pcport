// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::AudioCore: the game's RenderWare audio core: system start-up and shut-down, the
/// mastering voice, sample capture, the environment reverb and flange voices and the plug-in LFOs
/// (RWAudioLFOTask). Compiled first in the audio bulk unit (audio_lib); ShutDownAudioCore resets the
/// AEMS plug-in registration through gSkateSamplePlayerFactory.Release(), which the unit inlines.
#include "audiocore.h"

#include <math.h>
#include <string.h>

#include "sk8_aems_foley.h"
#include "sk8sampleplayerfactory.h"
#include "audio/splicer/splicemanager.h"
#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"
#include "rw/audio/core/plugins/dac.h"
#include "rw/audio/core/plugins/gain.h"
#include "rw/audio/core/plugins/gainfader.h"
#include "rw/audio/core/plugins/highpassiir2.h"
#include "rw/audio/core/plugins/highshelfiir2.h"
#include "rw/audio/core/plugins/lowpassiir2.h"
#include "rw/audio/core/plugins/packetplayer.h"
#include "rw/audio/core/plugins/pan2d.h"
#include "rw/audio/core/plugins/pan2d1.h"
#include "rw/audio/core/plugins/peakingiir2.h"
#include "rw/audio/core/plugins/reverbmodel1.h"
#include "rw/audio/core/plugins/route.h"
#include "rw/audio/core/plugins/samplecapture.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/submix.h"
#include "rw/audio/core/plugins/usermusicarbiter.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/scalar.h"
#include "rwmovie/renderable.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "snd/sndo.h"
#include "xcore/impl/print.h"
#include "xcore/impl/xallocator.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioCore, DynamicMemorySingletonTypeTraits<AudioCore> > AudioCoreSingleton;
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > XAllocatorSingleton;

/// The patch id of the second flange (tFlangePresetParms::patchid; any other id is the first).
enum { kFlangePatch1 = 0x4000 };

/// Processing stages (Voice::CreateInstance) of the voices: the mastering voice runs last, after the
/// reverb filter stage, the reverb delay and reverb stages, the environment sub-mixes, the
/// environment send sub-mix and the flanges.
enum
{
    kMasteringStage = 255,
    kReverbFilterStage = 202,
    kReverbStage = 201,
    kEnvSubStage = 200,
    kEnvSendSubStage = 199,
    kFlangeStage = 150
};

/// The command buffer of the RenderWare audio core system (System::CreateInstance).
enum { kCommandBufferSize = 512 * 1024 };

// 0x841372F0: dynamic initializer
static cVarBoolRef kEnableReverb("Audio_Debug", "kEnableReverb", "Enable Reverb", true, NULL);

/**
  \brief Builds the audio core with nothing created yet; both audio allocators allocate from the
         audio memory category.
*/
// 0x828D5BB0
#line 112
AudioCore::AudioCore()
: mpRWAudioCore(NULL),
  mpPlugInRegistry(NULL),
  mpMasteringVoice(NULL),
  mpMasterPlugInPtrs(NULL),
  mSubMixHandle(NULL),
  mSampleCaptureHandle(NULL),
  mDacHandle(NULL),
  mpSpliceManager(NULL),
  mbSampleCapture(false),
  mAudioAllocator(XAllocatorSingleton::Get().GetCoreAllocator(kMemCategory_Audio), 0, 0, 0),
  mAudioTempAllocator(XAllocatorSingleton::Get().GetCoreAllocator(kMemCategory_Audio), 0, 0, 0),
  mGlobalReverbVolume(1.0f)
{
    mFlangeRuntimeParms[FLANGE_SUB_0].pPanPlugin = NULL;
    mFlangeRuntimeParms[FLANGE_SUB_0].pWetSendPlugin = NULL;
    mFlangeRuntimeParms[FLANGE_SUB_0].pDrySendPlugin = NULL;
    mFlangeRuntimeParms[FLANGE_SUB_1].pPanPlugin = NULL;
    mFlangeRuntimeParms[FLANGE_SUB_1].pWetSendPlugin = NULL;
    mFlangeRuntimeParms[FLANGE_SUB_1].pDrySendPlugin = NULL;
}

/**
  \brief Destroys the audio core (ShutDownAudioCore releases what it created).
*/
// 0x828CB1F0
#line 145
AudioCore::~AudioCore()
{
}

/**
  \brief The allocator of the audio libraries' permanent memory.
*/
// 0x828B76A0
#line 186
EA::Allocator::ICoreAllocator *AudioCore::GetAudioAllocator()
{
    return &mAudioAllocator;
}

/**
  \brief The allocator the RenderWare audio core and Csis allocate from.
*/
// 0x828B76B0
#line 191
EA::Allocator::ICoreAllocator *AudioCore::GetAudioTempAllocator()
{
    return &mAudioTempAllocator;
}

/**
  \brief Starts the audio: the RenderWare audio core, its mastering, reverb and flange voices and the
         LFOs, then the DAC, Snd9 (AEMS) and the splice manager.
*/
// 0x828E8780
#line 196
void AudioCore::InitializeAudioCore()
{
    InitRWAudioCore();
    GetPluginHandles();
    CreateMasteringVoice();
    CreateReverbVoice();
    CreateFlangeVoice();
    CreateLFOs();
    StartMasteringVoice();
    Snd9::System::Init(NULL);
    mpSpliceManager = new (kMemCategory_Audio, "SpliceManager", EA::Allocator::MEM_PERM) SpliceManager;
    Snd9::Aems::SetSamplePlayerFactory(&gSkateSamplePlayerFactory);
}

/**
  \brief Stops the audio: Snd9, the flange, LFO, reverb and mastering voices, the RenderWare audio
         core and Csis, and deletes the splice manager.
*/
// 0x828D5D28
#line 214
void AudioCore::ShutDownAudioCore()
{
    Snd9::System::Restore();
    // The game's voices go before the RenderWare audio core that owns them.
    DestroyFlangeVoice();
    DestroyLFOs();
    DestroyReverbVoice();
    DestroyMasteringVoice();
    ShutDownRWAudioCore();

    // ~SpliceManager clears g_pSpliceManager.
    delete mpSpliceManager;
    mpSpliceManager = NULL;

    // The next start-up registers the sample players' plug-ins again (the unit inlines Release).
    gSkateSamplePlayerFactory.Release();
}

/**
  \brief Releases the mastering voice (all output stops), as far as it was created.
*/
// 0x828B7720
void AudioCore::DisableAudio()
{
    if (mpRWAudioCore != NULL)
    {
        mpRWAudioCore->Lock();
    }

    if (mpMasteringVoice != NULL)
    {
        mpMasteringVoice->Release();
    }

    if (mpRWAudioCore != NULL)
    {
        mpRWAudioCore->Unlock();
    }
}

/**
  \brief The mastering sub-mix plug-in every voice ends in.
*/
// 0x828B7790
#line 251
rw::audio::core::PlugIn *AudioCore::GetMasterSubMix()
{
    return mpRWAudioCore->GetMasteringSubMix();
}

/**
  \brief Starts Csis and the RenderWare audio core on the temporary audio allocator and registers
         the plug-ins and decoders the game uses.
*/
// 0x828D5E18
#line 262
void AudioCore::InitRWAudioCore()
{
    Csis::System::SetAllocator(AudioCoreSingleton::Get().GetAudioTempAllocator());
    Csis::System::Init();

    mpRWAudioCore = rw::audio::core::System::CreateInstance(AudioCoreSingleton::Get().GetAudioTempAllocator(), kCommandBufferSize);
    mpRWAudioCore->VectorToCsisMutex();
    mpRWAudioCore->Lock();
    mpRWAudioCore->SetCpuLoadLimit(100.0f);
    XAudioSetDebugPrintLevel(3);
    mpRWAudioCore->RegisterStandardRunTime();

    mpPlugInRegistry = mpRWAudioCore->GetPlugInRegistry();
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::GainFader::GetPlugInDescRunTime());
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::Pan2D1::GetPlugInDescRunTime());
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::SampleCapture::GetPlugInDescRunTime());
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::PeakingIir2::GetPlugInDescRunTime());
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::HighPassIir2::GetPlugInDescRunTime());
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::LowPassIir2::GetPlugInDescRunTime());
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::Delay::GetPlugInDescRunTime());
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::HighShelfIir2::GetPlugInDescRunTime());
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::UserMusicArbiter::GetPlugInDescRunTime());
    mpRWAudioCore->GetDecoderRegistry()->RegisterAllDecoders();

    mpRWAudioCore->SetAssertHandler(AudioCore::AudioAssertHandler);
    mpRWAudioCore->Unlock();
}

/**
  \brief Looks up the plug-in handles of the mastering voice: sub-mix, sample capture and DAC.
*/
// 0x828B77A0
#line 331
void AudioCore::GetPluginHandles()
{
    mpRWAudioCore->Lock();
    mSubMixHandle = mpPlugInRegistry->GetPlugInHandle(rw::audio::core::SubMix::GUID);
    mSampleCaptureHandle = mpPlugInRegistry->GetPlugInHandle(rw::audio::core::SampleCapture::GUID);
    mDacHandle = mpPlugInRegistry->GetPlugInHandle(rw::audio::core::Dac::GUID);
    mpRWAudioCore->Unlock();
}

/**
  \brief Creates the mastering voice (sub-mix, sample capture, DAC; 6 channels), makes its sub-mix
         the system's mastering sub-mix and sets the DAC to 48 kHz.
*/
// 0x828CB218
#line 342
void AudioCore::CreateMasteringVoice()
{
    XCORE_PRINT("Audio", "Audio: Creating mastering voice\n");
    mpRWAudioCore->Lock();

    rw::audio::core::SubMix::ConstructorParams subMixConstructorParams;
    subMixConstructorParams.pName = "Master";

    rw::audio::core::PlugInConfig masterPlugInConfig[MASTER_MAX_INDEX];
    masterPlugInConfig[MASTER_SUBMIX_INDEX].pConstructorParams = &subMixConstructorParams;
    masterPlugInConfig[MASTER_SUBMIX_INDEX].plugInHandle = mSubMixHandle;
    masterPlugInConfig[MASTER_SUBMIX_INDEX].outputChannels = 6;
    masterPlugInConfig[MASTER_SAMPLECAPTURE_INDEX].pConstructorParams = NULL;
    masterPlugInConfig[MASTER_SAMPLECAPTURE_INDEX].plugInHandle = mSampleCaptureHandle;
    masterPlugInConfig[MASTER_SAMPLECAPTURE_INDEX].outputChannels = 6;
    masterPlugInConfig[MASTER_DAC_INDEX].pConstructorParams = NULL;
    masterPlugInConfig[MASTER_DAC_INDEX].plugInHandle = mDacHandle;
    masterPlugInConfig[MASTER_DAC_INDEX].outputChannels = 0;

    mpMasteringVoice = rw::audio::core::Voice::CreateInstance(kMasteringStage, MASTER_MAX_INDEX, masterPlugInConfig, &mpMasterPlugInPtrs, rw::audio::core::System::GetInstance());
    mpRWAudioCore->SetMasteringSubMix(mpMasterPlugInPtrs[MASTER_SUBMIX_INDEX]);

    rw::audio::core::Dac::SetSampleRateParams params;
    params.sampleRate = 48000.0f;
    mpMasterPlugInPtrs[MASTER_DAC_INDEX]->Event(rw::audio::core::Dac::EVENT_SETSAMPLERATE, &params);
    mpRWAudioCore->Unlock();
}

/**
  \brief Starts the DAC of the mastering voice.
*/
// 0x828B7840
#line 370
void AudioCore::StartMasteringVoice()
{
    mpRWAudioCore->Lock();
    mpMasterPlugInPtrs[MASTER_DAC_INDEX]->Event(rw::audio::core::Dac::EVENT_START, NULL);
    mpRWAudioCore->Unlock();
}

/**
  \brief The sample capture plug-in's recording callback: hands the samples to the audio core.
*/
// 0x828D5FF8
void RecorderCallbackFunc(void *bytes, unsigned int byteCount, void *userData)
{
    AudioCoreSingleton::Get().RecorderCallback(static_cast<char *>(bytes), byteCount, userData);
}

/**
  \brief Appends captured 16-bit samples to the sample capture buffer.
  \param bytes      The samples.
  \param byteCount  Their size in bytes.
*/
// 0x828B78A0
#line 386
void AudioCore::RecorderCallback(char *bytes, unsigned int byteCount, void *userData)
{
    memcpy(&mSamplesBuffer->samples[mSamplesBuffer->numSamples * mSamplesBuffer->numChannels], bytes, byteCount);
    mSamplesBuffer->numSamples += byteCount / (mSamplesBuffer->numChannels * sizeof(short));
}

/**
  \brief Starts capturing the mixed output into a buffer (movie recording): the DAC mixes offline
         (SampleCapturePumpDac) and the sample capture plug-in records at the buffer's rate and
         channel count.
  \param samplesBuffer  Where the samples go.
*/
// 0x828D60B8
#line 402
void AudioCore::StartSampleCapture(rw::movie::AudioSamples *samplesBuffer, unsigned int numSamples, _iobuf *captureFile)
{
    mbSampleCapture = true;
    static_cast<rw::audio::core::Dac *>(mpMasterPlugInPtrs[MASTER_DAC_INDEX])->SetProcessingMode(rw::audio::core::Dac::PROCESSINGMODE_OFFLINE);
    mSamplesBuffer = samplesBuffer;

    rw::audio::core::SampleCapture::StartParams recordParams;
    recordParams.samplingRate = static_cast<float>(samplesBuffer->samplesPerSecond);
    recordParams.numChannels = static_cast<float>(samplesBuffer->numChannels);
    recordParams.samplingFormat = 0.0f;
    recordParams.callback = RecorderCallbackFunc;
    recordParams.userData = NULL;

    mpRWAudioCore->Lock();
    mpMasterPlugInPtrs[MASTER_SAMPLECAPTURE_INDEX]->Event(rw::audio::core::SampleCapture::EVENT_START, &recordParams);
    mpRWAudioCore->Unlock();

    mpRWAudioCore->Lock();
    mTargetCaptureTime = mCurrentCaptureTime = mpRWAudioCore->GetTime();
    mpRWAudioCore->Unlock();
}

/**
  \brief Stops the sample capture; the DAC mixes in real time again.
*/
// 0x828B7938
#line 431
void AudioCore::StopSampleCapture()
{
    mpRWAudioCore->Lock();
    mpMasterPlugInPtrs[MASTER_SAMPLECAPTURE_INDEX]->Event(rw::audio::core::SampleCapture::EVENT_STOP, NULL);
    mpRWAudioCore->Unlock();

    static_cast<rw::audio::core::Dac *>(mpMasterPlugInPtrs[MASTER_DAC_INDEX])->SetProcessingMode(rw::audio::core::Dac::PROCESSINGMODE_REALTIME);
    mbSampleCapture = false;
}

/**
  \brief While capturing, mixes offline frames until the audio time has caught up with the capture
         time.
  \param deltaTime  The time the capture advances by, in seconds.
*/
// 0x828CB360
#line 442
void AudioCore::SampleCapturePumpDac(double deltaTime)
{
    if (mbSampleCapture)
    {
        mTargetCaptureTime += deltaTime;
        while (mCurrentCaptureTime <= mTargetCaptureTime)
        {
            static_cast<rw::audio::core::Dac *>(mpMasterPlugInPtrs[MASTER_DAC_INDEX])->OfflineModeMixFrame();
            mpRWAudioCore->Lock();
            mCurrentCaptureTime = mpRWAudioCore->GetTime();
            mpRWAudioCore->Unlock();
        }
    }
}

/**
  \brief Releases the mastering voice.
*/
// 0x828B79B8
#line 465
void AudioCore::DestroyMasteringVoice()
{
    mpRWAudioCore->Lock();
    mpMasteringVoice->Release();
    mpRWAudioCore->Unlock();
}

/**
  \brief Releases the RenderWare audio core and stops Csis.
*/
// 0x828B7A08
#line 474
void AudioCore::ShutDownRWAudioCore()
{
    mpRWAudioCore->Release();
    Csis::System::Restore();
}

/**
  \brief The RenderWare audio core's assert handler: prints the failed expression.
  \return true.
*/
// 0x828CB400
#line 481
bool AudioCore::AudioAssertHandler(const char *message)
{
    XCORE_PRINT("RwASSERT", "\nAssert expr = %s\n", message);
    return true;
}

/**
  \brief The RenderWare audio core's time.
  \return The time in seconds.
*/
// 0x828CB460
#line 487
double AudioCore::GetSystemTime()
{
    mpRWAudioCore->Lock();
    const double time = mpRWAudioCore->GetTime();
    mpRWAudioCore->Unlock();
    return time;
}

/**
  \brief Changes the run-time parameters of an environment reverb: send level, notch frequency, and
         the gains and pans of its filter and delay stages.
  \param pparms  The parameters; pparms->inst is the reverb (0 or 1).
*/
// 0x828B7A40
#line 526
void AudioCore::UpdateReverb(AudioCore::tEnvRvrbRuntimeParms *pparms)
{
    mpRWAudioCore->Lock();

    const int inst = pparms->inst;
    if (inst == 0)
    {
        mpEnvSendSubPlugInPtrs[ENVSENDSUB_SEND1]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, pparms->fxlevel);
    }
    else
    {
        mpEnvSendSubPlugInPtrs[ENVSENDSUB_SEND2]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, pparms->fxlevel);
    }
    mpEnvSubPlugInPtrs[inst][ENVSUB_PEAKIIR_INDEX]->SetAttribute(rw::audio::core::PeakingIir2::ATTRIBUTE_SETFREQUENCY, pparms->notch_freq);

    // Each reverb has two filter stages (left, right) and two delay stages, from inst * 2.
    const int stage = inst * 2;
    mpRvrbFiltPluginPtrs[stage][RVRBFILT_PAN2D_INDEX]->SetAttribute(rw::audio::core::Pan2D::ATTRIBUTE_SETAZIMUTH, pparms->left_panazimuth);
    mpRvrbFiltPluginPtrs[stage][RVRBFILT_GAIN_INDEX]->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, pparms->left_gain);

    mpRvrbFiltPluginPtrs[stage + 1][RVRBFILT_PAN2D_INDEX]->SetAttribute(rw::audio::core::Pan2D::ATTRIBUTE_SETAZIMUTH, pparms->right_panazimuth);
    mpRvrbFiltPluginPtrs[stage + 1][RVRBFILT_GAIN_INDEX]->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, pparms->right_gain);

    mpRvrbDelayPluginPtrs[stage][RVRBDELAY_DELAY_INDEX]->SetAttribute(rw::audio::core::Delay::ATTRIBUTE_SETDELAYTIME, pparms->delay_0_time);
    mpRvrbDelayPluginPtrs[stage][RVRBDELAY_2DPAN_INDEX]->SetAttribute(rw::audio::core::Pan2D::ATTRIBUTE_SETAZIMUTH, pparms->delay_0_panazimuth);

    mpRvrbDelayPluginPtrs[stage + 1][RVRBDELAY_DELAY_INDEX]->SetAttribute(rw::audio::core::Delay::ATTRIBUTE_SETDELAYTIME, pparms->delay_1_time);
    mpRvrbDelayPluginPtrs[stage + 1][RVRBDELAY_2DPAN_INDEX]->SetAttribute(rw::audio::core::Pan2D::ATTRIBUTE_SETAZIMUTH, pparms->delay_1_panazimuth);

    mpRWAudioCore->Unlock();
}

/**
  \brief Silences the send into an environment reverb.
  \param idx  The reverb (0 or 1).
*/
// 0x828B7BD0
#line 560
void AudioCore::ZeroReverbSend(int idx)
{
    mpRWAudioCore->Lock();
    if (idx == 0)
    {
        mpEnvSendSubPlugInPtrs[ENVSENDSUB_SEND1]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, 0.0f);
    }
    else
    {
        mpEnvSendSubPlugInPtrs[ENVSENDSUB_SEND2]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, 0.0f);
    }
    mpRWAudioCore->Unlock();
}

/**
  \brief Sets up an environment reverb from a preset: the environment sub-mix (gain, notch filter
         and its LFO, the sends into the reverb and delay stages, scaled by the global reverb
         volume and off without kEnableReverb), the reverb (pre-delay, model, gain), the left and
         right filter stages, and the two delay stages with their time and pan LFOs.
  \param pparms  The preset; pparms->inst is the reverb (0 or 1).
*/
// 0x828CB4C0
#line 578
void AudioCore::SetupReverb(AudioCore::tEnvRvrbPresetParms *pparms)
{
    mpRWAudioCore->Lock();

    const int inst = pparms->inst;
    if (inst == 0)
    {
        mpEnvSendSubPlugInPtrs[ENVSENDSUB_SEND1]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, pparms->fxlevel);
    }
    else
    {
        mpEnvSendSubPlugInPtrs[ENVSENDSUB_SEND2]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, pparms->fxlevel);
    }

    mpEnvSubPlugInPtrs[inst][ENVSUB_GAIN_INDEX]->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, pparms->fxgain);
    mpEnvSubPlugInPtrs[inst][ENVSUB_PEAKIIR_INDEX]->SetAttribute(rw::audio::core::PeakingIir2::ATTRIBUTE_SETFREQUENCY, pparms->notch_freq);
    // Notch gain and Q outside 0.1..20 (Q: 0.2..20) fall back to the lower limit.
    float notchGain = pparms->notch_gain;
    if (notchGain < 0.1f || notchGain > 20.0f)
    {
        notchGain = 0.1f;
    }
    mpEnvSubPlugInPtrs[inst][ENVSUB_PEAKIIR_INDEX]->SetAttribute(rw::audio::core::PeakingIir2::ATTRIBUTE_SETGAIN, notchGain);
    mpEnvSubPlugInPtrs[inst][ENVSUB_PEAKIIR_INDEX]->SetAttribute(rw::audio::core::PeakingIir2::ATTRIBUTE_SETQ,
                                                (pparms->notch_Q < 0.2f || pparms->notch_Q > 20.0f) ? 0.2f : pparms->notch_Q);

    // The LFOs of this reverb follow LFO_RVRB0_* (reverb 0) or LFO_RVRB1_* (reverb 1). An LFO
    // frequency under the lower limit gives a 10 second cycle.
    const int lfoBase = inst * (LFO_RVRB1_NOTCH - LFO_RVRB0_NOTCH);
    LFOParms lfoparms;
    lfoparms.curtime = 0.0f;
    lfoparms.cycletime = (pparms->notch_freq_lfofreq >= 0.1f) ? 1.0f / pparms->notch_freq_lfofreq : 10.0f;
    lfoparms.depth = pparms->notch_freq_lfodepth;
    lfoparms.base = pparms->notch_freq;
    lfoparms.maxrange = pparms->notch_freq;
    lfoparms.pPlugIn = mpEnvSubPlugInPtrs[inst][ENVSUB_PEAKIIR_INDEX];
    lfoparms.attribute = rw::audio::core::PeakingIir2::ATTRIBUTE_SETFREQUENCY;
    pLFOTaskObject.SetLFO(static_cast<PLUGINLFOTYPES>(lfoBase + LFO_RVRB0_NOTCH), &lfoparms);

    if (kEnableReverb)
    {
        mpEnvSubPlugInPtrs[inst][ENVSUB_SENDRVRB_INDEX]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, pparms->send_reverb * mGlobalReverbVolume);
        mpEnvSubPlugInPtrs[inst][ENVSUB_SENDDELAY1_INDEX]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, pparms->send_delay_0 * mGlobalReverbVolume);
        mpEnvSubPlugInPtrs[inst][ENVSUB_SENDDELAY2_INDEX]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, pparms->send_delay_1 * mGlobalReverbVolume);
    }
    else
    {
        mpEnvSubPlugInPtrs[inst][ENVSUB_SENDRVRB_INDEX]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, 0.0f);
        mpEnvSubPlugInPtrs[inst][ENVSUB_SENDDELAY1_INDEX]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, 0.0f);
        mpEnvSubPlugInPtrs[inst][ENVSUB_SENDDELAY2_INDEX]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, 0.0f);
    }

    mpReverbPlugInPtrs[inst][REVERB_DELAY_INDEX]->SetAttribute(rw::audio::core::Delay::ATTRIBUTE_SETDELAYTIME, pparms->predelay_time);
    mpReverbPlugInPtrs[inst][REVERB_DELAY_INDEX]->SetAttribute(rw::audio::core::Delay::ATTRIBUTE_SETFEEDBACK, pparms->predelay_fbgain);
    mpReverbPlugInPtrs[inst][REVERB_MODEL1_INDEX]->SetAttribute(rw::audio::core::ReverbModel1::ATTRIBUTE_SETREVERBTIME, pparms->reverb_time);
    mpReverbPlugInPtrs[inst][REVERB_MODEL1_INDEX]->SetAttribute(rw::audio::core::ReverbModel1::ATTRIBUTE_SETSPACESIZE, pparms->reverb_size);
    mpReverbPlugInPtrs[inst][REVERB_MODEL1_INDEX]->SetAttribute(rw::audio::core::ReverbModel1::ATTRIBUTE_SETBRIGHTNESS, pparms->reverb_brightness);
    mpReverbPlugInPtrs[inst][REVERB_GAIN_INDEX]->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, pparms->reverb_gain);

    // Each reverb has two filter stages (left, right) and two delay stages, from inst * 2.
    const int stage = inst * 2;
    mpRvrbFiltPluginPtrs[stage][RVRBFILT_HPF_INDEX]->SetAttribute(rw::audio::core::HighPassIir2::ATTRIBUTE_SETFREQUENCY, pparms->left_hpf_freq);
    mpRvrbFiltPluginPtrs[stage][RVRBFILT_LPF_INDEX]->SetAttribute(rw::audio::core::LowPassIir2::ATTRIBUTE_SETFREQUENCY, pparms->left_lpf_freq);
    mpRvrbFiltPluginPtrs[stage][RVRBFILT_GAIN_INDEX]->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, pparms->left_gain);
    mpRvrbFiltPluginPtrs[stage][RVRBFILT_PAN2D_INDEX]->SetAttribute(rw::audio::core::Pan2D::ATTRIBUTE_SETAZIMUTH, pparms->left_panazimuth);
    mpRvrbFiltPluginPtrs[stage][RVRBFILT_PAN2D_INDEX]->SetAttribute(rw::audio::core::Pan2D::ATTRIBUTE_SETRADIUS, pparms->left_panradius);
    mpRvrbFiltPluginPtrs[stage][RVRBFILT_PAN2D_INDEX]->SetAttribute(rw::audio::core::Pan2D::ATTRIBUTE_SETLFELEVEL, pparms->left_lfe_level);

    mpRvrbFiltPluginPtrs[stage + 1][RVRBFILT_HPF_INDEX]->SetAttribute(rw::audio::core::HighPassIir2::ATTRIBUTE_SETFREQUENCY, pparms->right_hpf_freq);
    mpRvrbFiltPluginPtrs[stage + 1][RVRBFILT_LPF_INDEX]->SetAttribute(rw::audio::core::LowPassIir2::ATTRIBUTE_SETFREQUENCY, pparms->right_lpf_freq);
    mpRvrbFiltPluginPtrs[stage + 1][RVRBFILT_GAIN_INDEX]->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, pparms->right_gain);
    mpRvrbFiltPluginPtrs[stage + 1][RVRBFILT_PAN2D_INDEX]->SetAttribute(rw::audio::core::Pan2D::ATTRIBUTE_SETAZIMUTH, pparms->right_panazimuth);
    mpRvrbFiltPluginPtrs[stage + 1][RVRBFILT_PAN2D_INDEX]->SetAttribute(rw::audio::core::Pan2D::ATTRIBUTE_SETRADIUS, pparms->right_panradius);
    mpRvrbFiltPluginPtrs[stage + 1][RVRBFILT_PAN2D_INDEX]->SetAttribute(rw::audio::core::Pan2D::ATTRIBUTE_SETLFELEVEL, pparms->right_lfe_level);

    mpRvrbDelayPluginPtrs[stage][RVRBDELAY_DELAY_INDEX]->SetAttribute(rw::audio::core::Delay::ATTRIBUTE_SETDELAYTIME, pparms->delay_0_time);
    mpRvrbDelayPluginPtrs[stage][RVRBDELAY_DELAY_INDEX]->SetAttribute(rw::audio::core::Delay::ATTRIBUTE_SETFEEDBACK, pparms->delay_0_fbgain);
    mpRvrbDelayPluginPtrs[stage][RVRBDELAY_HPF_INDEX]->SetAttribute(rw::audio::core::HighPassIir2::ATTRIBUTE_SETFREQUENCY, pparms->delay_0_hpf_freq);
    mpRvrbDelayPluginPtrs[stage][RVRBDELAY_LPF_INDEX]->SetAttribute(rw::audio::core::LowPassIir2::ATTRIBUTE_SETFREQUENCY, pparms->delay_0_lpf_freq);
    mpRvrbDelayPluginPtrs[stage][RVRBDELAY_GAIN_INDEX]->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, pparms->delay_0_gain);
    mpRvrbDelayPluginPtrs[stage][RVRBDELAY_2DPAN_INDEX]->SetAttribute(rw::audio::core::Pan2D::ATTRIBUTE_SETAZIMUTH, pparms->delay_0_panazimuth);
    mpRvrbDelayPluginPtrs[stage][RVRBDELAY_2DPAN_INDEX]->SetAttribute(rw::audio::core::Pan2D::ATTRIBUTE_SETRADIUS, pparms->delay_0_panradius);
    mpRvrbDelayPluginPtrs[stage][RVRBDELAY_2DPAN_INDEX]->SetAttribute(rw::audio::core::Pan2D::ATTRIBUTE_SETLFELEVEL, pparms->delay_0_lfe_level);

    lfoparms.cycletime = (pparms->delay_0_time_lfofreq >= 0.01f) ? 1.0f / pparms->delay_0_time_lfofreq : 10.0f;
    lfoparms.depth = pparms->delay_0_time_lfodepth;
    lfoparms.base = pparms->delay_0_time;
    lfoparms.maxrange = pparms->delay_0_time;
    lfoparms.pPlugIn = mpRvrbDelayPluginPtrs[stage][RVRBDELAY_DELAY_INDEX];
    lfoparms.attribute = rw::audio::core::Delay::ATTRIBUTE_SETDELAYTIME;
    pLFOTaskObject.SetLFO(static_cast<PLUGINLFOTYPES>(lfoBase + LFO_RVRB0_DELAY0), &lfoparms);

    // The pan LFOs swing the delay stages' azimuth around 270 degrees (left) and 90 (right); the
    // right one starts half a cycle on.
    lfoparms.cycletime = (pparms->delay_0_pan_lfofreq >= 0.01f) ? 1.0f / pparms->delay_0_pan_lfofreq : 10.0f;
    lfoparms.curtime = 0.0f;
    lfoparms.depth = pparms->delay_0_pan_lfodepth;
    lfoparms.base = 270.0f;
    lfoparms.maxrange = 90.0f;
    lfoparms.pPlugIn = mpRvrbDelayPluginPtrs[stage][RVRBDELAY_2DPAN_INDEX];
    lfoparms.attribute = rw::audio::core::Pan2D::ATTRIBUTE_SETAZIMUTH;
    pLFOTaskObject.SetLFO(static_cast<PLUGINLFOTYPES>(lfoBase + LFO_RVRB0_PANLEFT), &lfoparms);

    mpRvrbDelayPluginPtrs[stage + 1][RVRBDELAY_DELAY_INDEX]->SetAttribute(rw::audio::core::Delay::ATTRIBUTE_SETDELAYTIME, pparms->delay_1_time);
    mpRvrbDelayPluginPtrs[stage + 1][RVRBDELAY_DELAY_INDEX]->SetAttribute(rw::audio::core::Delay::ATTRIBUTE_SETFEEDBACK, pparms->delay_1_fbgain);
    mpRvrbDelayPluginPtrs[stage + 1][RVRBDELAY_HPF_INDEX]->SetAttribute(rw::audio::core::HighPassIir2::ATTRIBUTE_SETFREQUENCY, pparms->delay_1_hpf_freq);
    mpRvrbDelayPluginPtrs[stage + 1][RVRBDELAY_LPF_INDEX]->SetAttribute(rw::audio::core::LowPassIir2::ATTRIBUTE_SETFREQUENCY, pparms->delay_1_lpf_freq);
    mpRvrbDelayPluginPtrs[stage + 1][RVRBDELAY_GAIN_INDEX]->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, pparms->delay_1_gain);
    mpRvrbDelayPluginPtrs[stage + 1][RVRBDELAY_2DPAN_INDEX]->SetAttribute(rw::audio::core::Pan2D::ATTRIBUTE_SETAZIMUTH, pparms->delay_1_panazimuth);
    mpRvrbDelayPluginPtrs[stage + 1][RVRBDELAY_2DPAN_INDEX]->SetAttribute(rw::audio::core::Pan2D::ATTRIBUTE_SETRADIUS, pparms->delay_1_panradius);
    mpRvrbDelayPluginPtrs[stage + 1][RVRBDELAY_2DPAN_INDEX]->SetAttribute(rw::audio::core::Pan2D::ATTRIBUTE_SETLFELEVEL, pparms->delay_1_lfe_level);

    lfoparms.cycletime = (pparms->delay_1_time_lfofreq >= 0.01f) ? 1.0f / pparms->delay_1_time_lfofreq : 10.0f;
    lfoparms.depth = pparms->delay_1_time_lfodepth;
    lfoparms.base = pparms->delay_1_time;
    lfoparms.maxrange = pparms->delay_1_time;
    lfoparms.pPlugIn = mpRvrbDelayPluginPtrs[stage + 1][RVRBDELAY_DELAY_INDEX];
    lfoparms.attribute = rw::audio::core::Delay::ATTRIBUTE_SETDELAYTIME;
    pLFOTaskObject.SetLFO(static_cast<PLUGINLFOTYPES>(lfoBase + LFO_RVRB0_DELAY1), &lfoparms);

    lfoparms.cycletime = (pparms->delay_1_pan_lfofreq >= 0.01f) ? 1.0f / pparms->delay_1_pan_lfofreq : 10.0f;
    lfoparms.curtime = lfoparms.cycletime * 0.5f;
    lfoparms.depth = pparms->delay_1_pan_lfodepth;
    lfoparms.base = 90.0f;
    lfoparms.maxrange = 90.0f;
    lfoparms.pPlugIn = mpRvrbDelayPluginPtrs[stage + 1][RVRBDELAY_2DPAN_INDEX];
    lfoparms.attribute = rw::audio::core::Pan2D::ATTRIBUTE_SETAZIMUTH;
    pLFOTaskObject.SetLFO(static_cast<PLUGINLFOTYPES>(lfoBase + LFO_RVRB0_PANRIGHT), &lfoparms);

    mpRWAudioCore->Unlock();
}

/**
  \brief Sets the factor SetupReverb scales the reverb and delay sends by.
*/
// 0x828B7C58
#line 728
void AudioCore::SetGlobalReverbVolume(float volume)
{
    mGlobalReverbVolume = volume;
}

/**
  \brief Creates the voices of the two environment reverbs and wires them up: the environment send
         sub-mix sends into one environment sub-mix per reverb, which sends into its reverb and its
         two delay stages; each reverb routes into a left and a right filter stage; the filter and
         delay stages send into the mastering sub-mix.
*/
// 0x828D61D8
#line 733
void AudioCore::CreateReverbVoice()
{
    mpRWAudioCore->Lock();
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::ReverbModel1::GetPlugInDescRunTime());
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::PeakingIir2::GetPlugInDescRunTime());
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::Delay::GetPlugInDescRunTime());
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::HighPassIir2::GetPlugInDescRunTime());
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::LowPassIir2::GetPlugInDescRunTime());
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::GainFader::GetPlugInDescRunTime());
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::Route::GetPlugInDescRunTime());
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::Gain::GetPlugInDescRunTime());
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::Pan2D::GetPlugInDescRunTime());

    // The environment send sub-mix and the environment sub-mixes.
    rw::audio::core::PlugInDescRunTime *subMixHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::SubMix::GUID);
    rw::audio::core::PlugInDescRunTime *peakingHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::PeakingIir2::GUID);
    rw::audio::core::PlugInDescRunTime *sendHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Send::GUID);
    rw::audio::core::PlugInDescRunTime *gainHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Gain::GUID);

    rw::audio::core::SubMix::ConstructorParams subMixConstructorParams;
    subMixConstructorParams.pName = "EnvSendSub";
    rw::audio::core::PlugInConfig EnvSendSubVoiceConfig[ENVSENDSUB_MAX_INDEXES];
    EnvSendSubVoiceConfig[ENVSEND_SUBMIX_INDEX].pConstructorParams = &subMixConstructorParams;
    EnvSendSubVoiceConfig[ENVSEND_SUBMIX_INDEX].plugInHandle = subMixHandle;
    EnvSendSubVoiceConfig[ENVSEND_SUBMIX_INDEX].outputChannels = 1;
    EnvSendSubVoiceConfig[ENVSENDSUB_SEND1].pConstructorParams = NULL;
    EnvSendSubVoiceConfig[ENVSENDSUB_SEND1].plugInHandle = sendHandle;
    EnvSendSubVoiceConfig[ENVSENDSUB_SEND1].outputChannels = 1;
    EnvSendSubVoiceConfig[ENVSENDSUB_SEND2].pConstructorParams = NULL;
    EnvSendSubVoiceConfig[ENVSENDSUB_SEND2].plugInHandle = sendHandle;
    EnvSendSubVoiceConfig[ENVSENDSUB_SEND2].outputChannels = 1;
    mpEnvSendSubVoice = rw::audio::core::Voice::CreateInstance(kEnvSendSubStage, ENVSENDSUB_MAX_INDEXES, EnvSendSubVoiceConfig, &mpEnvSendSubPlugInPtrs, rw::audio::core::System::GetInstance());

    subMixConstructorParams.pName = "EnvSub";
    rw::audio::core::PlugInConfig EnvSubVoiceConfig[ENVSUB_MAX_INDEX];
    EnvSubVoiceConfig[ENVSUB_SUBMIX_INDEX].pConstructorParams = &subMixConstructorParams;
    EnvSubVoiceConfig[ENVSUB_SUBMIX_INDEX].plugInHandle = subMixHandle;
    EnvSubVoiceConfig[ENVSUB_SUBMIX_INDEX].outputChannels = 1;
    EnvSubVoiceConfig[ENVSUB_GAIN_INDEX].pConstructorParams = NULL;
    EnvSubVoiceConfig[ENVSUB_GAIN_INDEX].plugInHandle = gainHandle;
    EnvSubVoiceConfig[ENVSUB_GAIN_INDEX].outputChannels = 1;
    EnvSubVoiceConfig[ENVSUB_PEAKIIR_INDEX].pConstructorParams = NULL;
    EnvSubVoiceConfig[ENVSUB_PEAKIIR_INDEX].plugInHandle = peakingHandle;
    EnvSubVoiceConfig[ENVSUB_PEAKIIR_INDEX].outputChannels = 1;
    EnvSubVoiceConfig[ENVSUB_SENDRVRB_INDEX].pConstructorParams = NULL;
    EnvSubVoiceConfig[ENVSUB_SENDRVRB_INDEX].plugInHandle = sendHandle;
    EnvSubVoiceConfig[ENVSUB_SENDRVRB_INDEX].outputChannels = 1;
    EnvSubVoiceConfig[ENVSUB_SENDDELAY1_INDEX].pConstructorParams = NULL;
    EnvSubVoiceConfig[ENVSUB_SENDDELAY1_INDEX].plugInHandle = sendHandle;
    EnvSubVoiceConfig[ENVSUB_SENDDELAY1_INDEX].outputChannels = 1;
    EnvSubVoiceConfig[ENVSUB_SENDDELAY2_INDEX].pConstructorParams = NULL;
    EnvSubVoiceConfig[ENVSUB_SENDDELAY2_INDEX].plugInHandle = sendHandle;
    EnvSubVoiceConfig[ENVSUB_SENDDELAY2_INDEX].outputChannels = 1;
    mpEnvSubVoice[0] = rw::audio::core::Voice::CreateInstance(kEnvSubStage, ENVSUB_MAX_INDEX, EnvSubVoiceConfig, &mpEnvSubPlugInPtrs[0], rw::audio::core::System::GetInstance());
    mpEnvSubVoice[1] = rw::audio::core::Voice::CreateInstance(kEnvSubStage, ENVSUB_MAX_INDEX, EnvSubVoiceConfig, &mpEnvSubPlugInPtrs[1], rw::audio::core::System::GetInstance());

    // The reverbs: pre-delay, reverb model and gain, routed into their filter stages.
    subMixHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::SubMix::GUID);
    rw::audio::core::PlugInDescRunTime *delayHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Delay::GUID);
    rw::audio::core::PlugInDescRunTime *reverbHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::ReverbModel1::GUID);

    rw::audio::core::SubMix::ConstructorParams rvrbsubMixConstructorParams;
    rvrbsubMixConstructorParams.pName = "RvrbSub";
    rw::audio::core::Delay::ConstructorParams delayconstparms;
    delayconstparms.maxDelaySeconds = 0.16f;
    rw::audio::core::PlugInConfig RvrbSubVoiceConfig[REVERB_MAX_INDEX];
    RvrbSubVoiceConfig[REVERB_SUBMIX_INDEX].pConstructorParams = &rvrbsubMixConstructorParams;
    RvrbSubVoiceConfig[REVERB_SUBMIX_INDEX].plugInHandle = subMixHandle;
    RvrbSubVoiceConfig[REVERB_SUBMIX_INDEX].outputChannels = 1;
    RvrbSubVoiceConfig[REVERB_DELAY_INDEX].pConstructorParams = &delayconstparms;
    RvrbSubVoiceConfig[REVERB_DELAY_INDEX].plugInHandle = delayHandle;
    RvrbSubVoiceConfig[REVERB_DELAY_INDEX].outputChannels = 1;
    RvrbSubVoiceConfig[REVERB_MODEL1_INDEX].pConstructorParams = NULL;
    RvrbSubVoiceConfig[REVERB_MODEL1_INDEX].plugInHandle = reverbHandle;
    RvrbSubVoiceConfig[REVERB_MODEL1_INDEX].outputChannels = 1;
    RvrbSubVoiceConfig[REVERB_GAIN_INDEX].pConstructorParams = NULL;
    RvrbSubVoiceConfig[REVERB_GAIN_INDEX].plugInHandle = gainHandle;
    RvrbSubVoiceConfig[REVERB_GAIN_INDEX].outputChannels = 1;
    RvrbSubVoiceConfig[REVERB_ROUTELEFT_INDEX].pConstructorParams = NULL;
    RvrbSubVoiceConfig[REVERB_ROUTELEFT_INDEX].plugInHandle = sendHandle;
    RvrbSubVoiceConfig[REVERB_ROUTELEFT_INDEX].outputChannels = 1;
    RvrbSubVoiceConfig[REVERB_ROUTERIGHT_INDEX].pConstructorParams = NULL;
    RvrbSubVoiceConfig[REVERB_ROUTERIGHT_INDEX].plugInHandle = sendHandle;
    RvrbSubVoiceConfig[REVERB_ROUTERIGHT_INDEX].outputChannels = 1;
    mpRvrbVoice[0] = rw::audio::core::Voice::CreateInstance(kReverbStage, REVERB_MAX_INDEX, RvrbSubVoiceConfig, &mpReverbPlugInPtrs[0], rw::audio::core::System::GetInstance());
    mpRvrbVoice[1] = rw::audio::core::Voice::CreateInstance(kReverbStage, REVERB_MAX_INDEX, RvrbSubVoiceConfig, &mpReverbPlugInPtrs[1], rw::audio::core::System::GetInstance());

    // The filter stages (two per reverb): high pass, low pass, gain and pan into 6 channels.
    subMixHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::SubMix::GUID);
    rw::audio::core::PlugInDescRunTime *highPassHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::HighPassIir2::GUID);
    rw::audio::core::PlugInDescRunTime *lowPassHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::LowPassIir2::GUID);
    rw::audio::core::PlugInDescRunTime *panHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Pan2D::GUID);

    rw::audio::core::SubMix::ConstructorParams rvrbfiltsubMixConstParams;
    rvrbfiltsubMixConstParams.pName = "rvrbfiltsub";
    rw::audio::core::PlugInConfig RvrbFiltSubVoiceConfig[RVRBFILT_MAX_INDEX];
    RvrbFiltSubVoiceConfig[RVRBFILT_SUBMIX_INDEX].pConstructorParams = &rvrbfiltsubMixConstParams;
    RvrbFiltSubVoiceConfig[RVRBFILT_SUBMIX_INDEX].plugInHandle = subMixHandle;
    RvrbFiltSubVoiceConfig[RVRBFILT_SUBMIX_INDEX].outputChannels = 1;
    RvrbFiltSubVoiceConfig[RVRBFILT_HPF_INDEX].pConstructorParams = NULL;
    RvrbFiltSubVoiceConfig[RVRBFILT_HPF_INDEX].plugInHandle = highPassHandle;
    RvrbFiltSubVoiceConfig[RVRBFILT_HPF_INDEX].outputChannels = 1;
    RvrbFiltSubVoiceConfig[RVRBFILT_LPF_INDEX].pConstructorParams = NULL;
    RvrbFiltSubVoiceConfig[RVRBFILT_LPF_INDEX].plugInHandle = lowPassHandle;
    RvrbFiltSubVoiceConfig[RVRBFILT_LPF_INDEX].outputChannels = 1;
    RvrbFiltSubVoiceConfig[RVRBFILT_GAIN_INDEX].pConstructorParams = NULL;
    RvrbFiltSubVoiceConfig[RVRBFILT_GAIN_INDEX].plugInHandle = gainHandle;
    RvrbFiltSubVoiceConfig[RVRBFILT_GAIN_INDEX].outputChannels = 1;
    RvrbFiltSubVoiceConfig[RVRBFILT_PAN2D_INDEX].pConstructorParams = NULL;
    RvrbFiltSubVoiceConfig[RVRBFILT_PAN2D_INDEX].plugInHandle = panHandle;
    RvrbFiltSubVoiceConfig[RVRBFILT_PAN2D_INDEX].outputChannels = 6;
    RvrbFiltSubVoiceConfig[RVRBFILT_SEND_INDEX].pConstructorParams = NULL;
    RvrbFiltSubVoiceConfig[RVRBFILT_SEND_INDEX].plugInHandle = sendHandle;
    RvrbFiltSubVoiceConfig[RVRBFILT_SEND_INDEX].outputChannels = 6;
    for (int stage = 0; stage < 4; ++stage)
    {
        mpRvrbFiltVoice[stage] = rw::audio::core::Voice::CreateInstance(kReverbFilterStage, RVRBFILT_MAX_INDEX, RvrbFiltSubVoiceConfig, &mpRvrbFiltPluginPtrs[stage], rw::audio::core::System::GetInstance());
    }

    // The delay stages (two per reverb): delay, high pass, low pass, gain and pan into 6 channels.
    subMixHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::SubMix::GUID);

    rw::audio::core::SubMix::ConstructorParams rvrbdelaysubMixConstParams;
    rvrbdelaysubMixConstParams.pName = "rvrbdelaysub";
    delayconstparms.maxDelaySeconds = 0.46f;
    rw::audio::core::PlugInConfig RvrbDelaySubVoiceConfig[RVRBDELAY_MAX_INDEX];
    RvrbDelaySubVoiceConfig[RVRBDELAY_SUBMIX_INDEX].pConstructorParams = &rvrbdelaysubMixConstParams;
    RvrbDelaySubVoiceConfig[RVRBDELAY_SUBMIX_INDEX].plugInHandle = subMixHandle;
    RvrbDelaySubVoiceConfig[RVRBDELAY_SUBMIX_INDEX].outputChannels = 1;
    RvrbDelaySubVoiceConfig[RVRBDELAY_DELAY_INDEX].pConstructorParams = &delayconstparms;
    RvrbDelaySubVoiceConfig[RVRBDELAY_DELAY_INDEX].plugInHandle = delayHandle;
    RvrbDelaySubVoiceConfig[RVRBDELAY_DELAY_INDEX].outputChannels = 1;
    RvrbDelaySubVoiceConfig[RVRBDELAY_HPF_INDEX].pConstructorParams = NULL;
    RvrbDelaySubVoiceConfig[RVRBDELAY_HPF_INDEX].plugInHandle = highPassHandle;
    RvrbDelaySubVoiceConfig[RVRBDELAY_HPF_INDEX].outputChannels = 1;
    RvrbDelaySubVoiceConfig[RVRBDELAY_LPF_INDEX].pConstructorParams = NULL;
    RvrbDelaySubVoiceConfig[RVRBDELAY_LPF_INDEX].plugInHandle = lowPassHandle;
    RvrbDelaySubVoiceConfig[RVRBDELAY_LPF_INDEX].outputChannels = 1;
    RvrbDelaySubVoiceConfig[RVRBDELAY_GAIN_INDEX].pConstructorParams = NULL;
    RvrbDelaySubVoiceConfig[RVRBDELAY_GAIN_INDEX].plugInHandle = gainHandle;
    RvrbDelaySubVoiceConfig[RVRBDELAY_GAIN_INDEX].outputChannels = 1;
    RvrbDelaySubVoiceConfig[RVRBDELAY_2DPAN_INDEX].pConstructorParams = NULL;
    RvrbDelaySubVoiceConfig[RVRBDELAY_2DPAN_INDEX].plugInHandle = panHandle;
    RvrbDelaySubVoiceConfig[RVRBDELAY_2DPAN_INDEX].outputChannels = 6;
    RvrbDelaySubVoiceConfig[RVRBDELAY_SEND_INDEX].pConstructorParams = NULL;
    RvrbDelaySubVoiceConfig[RVRBDELAY_SEND_INDEX].plugInHandle = sendHandle;
    RvrbDelaySubVoiceConfig[RVRBDELAY_SEND_INDEX].outputChannels = 6;
    for (int stage = 0; stage < 4; ++stage)
    {
        mpRvrbDelayVoice[stage] = rw::audio::core::Voice::CreateInstance(kReverbStage, RVRBDELAY_MAX_INDEX, RvrbDelaySubVoiceConfig, &mpRvrbDelayPluginPtrs[stage], rw::audio::core::System::GetInstance());
    }

    // Reverb 0: the environment send sub-mix feeds environment sub-mix 0, which feeds reverb 0 and
    // delay stages 0 and 1; reverb 0 feeds filter stages 0 and 1.
    rw::audio::core::Send::ConnectByPointerParams connectByPointerParams;
    connectByPointerParams.pSubMix = mpEnvSubPlugInPtrs[0][ENVSUB_SUBMIX_INDEX];
    mpEnvSendSubPlugInPtrs[ENVSENDSUB_SEND1]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    connectByPointerParams.pSubMix = mpEnvSubPlugInPtrs[1][ENVSUB_SUBMIX_INDEX];
    mpEnvSendSubPlugInPtrs[ENVSENDSUB_SEND2]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    connectByPointerParams.pSubMix = mpReverbPlugInPtrs[0][REVERB_SUBMIX_INDEX];
    mpEnvSubPlugInPtrs[0][ENVSUB_SENDRVRB_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    connectByPointerParams.pSubMix = mpRvrbDelayPluginPtrs[0][RVRBDELAY_SUBMIX_INDEX];
    mpEnvSubPlugInPtrs[0][ENVSUB_SENDDELAY1_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    connectByPointerParams.pSubMix = mpRvrbDelayPluginPtrs[1][RVRBDELAY_SUBMIX_INDEX];
    mpEnvSubPlugInPtrs[0][ENVSUB_SENDDELAY2_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    connectByPointerParams.pSubMix = mpRvrbFiltPluginPtrs[0][RVRBFILT_SUBMIX_INDEX];
    mpReverbPlugInPtrs[0][REVERB_ROUTELEFT_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    connectByPointerParams.pSubMix = mpRvrbFiltPluginPtrs[1][RVRBFILT_SUBMIX_INDEX];
    mpReverbPlugInPtrs[0][REVERB_ROUTERIGHT_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);

    connectByPointerParams.pSubMix = AudioCoreSingleton::Get().GetMasterSubMix();
    mpRvrbFiltPluginPtrs[0][RVRBFILT_SEND_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    mpRvrbFiltPluginPtrs[1][RVRBFILT_SEND_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    connectByPointerParams.pSubMix = AudioCoreSingleton::Get().GetMasterSubMix();
    mpRvrbDelayPluginPtrs[0][RVRBDELAY_SEND_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    mpRvrbDelayPluginPtrs[1][RVRBDELAY_SEND_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);

    // Reverb 1: environment sub-mix 1 feeds reverb 1 and delay stages 2 and 3; reverb 1 feeds
    // filter stages 2 and 3.
    connectByPointerParams.pSubMix = mpReverbPlugInPtrs[1][REVERB_SUBMIX_INDEX];
    mpEnvSubPlugInPtrs[1][ENVSUB_SENDRVRB_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    connectByPointerParams.pSubMix = mpRvrbDelayPluginPtrs[2][RVRBDELAY_SUBMIX_INDEX];
    mpEnvSubPlugInPtrs[1][ENVSUB_SENDDELAY1_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    connectByPointerParams.pSubMix = mpRvrbDelayPluginPtrs[3][RVRBDELAY_SUBMIX_INDEX];
    mpEnvSubPlugInPtrs[1][ENVSUB_SENDDELAY2_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    connectByPointerParams.pSubMix = mpRvrbFiltPluginPtrs[2][RVRBFILT_SUBMIX_INDEX];
    mpReverbPlugInPtrs[1][REVERB_ROUTELEFT_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    connectByPointerParams.pSubMix = mpRvrbFiltPluginPtrs[3][RVRBFILT_SUBMIX_INDEX];
    mpReverbPlugInPtrs[1][REVERB_ROUTERIGHT_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);

    connectByPointerParams.pSubMix = AudioCoreSingleton::Get().GetMasterSubMix();
    mpRvrbFiltPluginPtrs[2][RVRBFILT_SEND_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    mpRvrbFiltPluginPtrs[3][RVRBFILT_SEND_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    mpRvrbDelayPluginPtrs[2][RVRBDELAY_SEND_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    mpRvrbDelayPluginPtrs[3][RVRBDELAY_SEND_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);

    mpRWAudioCore->Unlock();
}

/**
  \brief Releases the voices of the environment reverbs.
*/
// 0x828B7C68
#line 938
void AudioCore::DestroyReverbVoice()
{
    mpRWAudioCore->Lock();
    mpEnvSendSubVoice->Release();
    mpEnvSubVoice[0]->Release();
    mpEnvSubVoice[1]->Release();
    mpRvrbVoice[0]->Release();
    mpRvrbVoice[1]->Release();
    mpRvrbFiltVoice[0]->Release();
    mpRvrbFiltVoice[1]->Release();
    mpRvrbFiltVoice[2]->Release();
    mpRvrbFiltVoice[3]->Release();
    mpRvrbDelayVoice[0]->Release();
    mpRvrbDelayVoice[1]->Release();
    mpRvrbDelayVoice[2]->Release();
    mpRvrbDelayVoice[3]->Release();
    mpRWAudioCore->Unlock();
}

/**
  \brief Does nothing (locks and unlocks the audio core): the reverb time comes from the presets.
*/
// 0x828B7D30
#line 958
void AudioCore::SetReverbTime(float reverbTime)
{
    mpRWAudioCore->Lock();
    mpRWAudioCore->Unlock();
}

/**
  \brief Does nothing (locks and unlocks the audio core): the reverb gain comes from the presets.
*/
// 0x828B7D78
#line 965
void AudioCore::SetReverbGain(float gain)
{
    mpRWAudioCore->Lock();
    mpRWAudioCore->Unlock();
}

/**
  \brief The sub-mix of the environment send voice, which feeds the environment reverbs.
*/
// 0x828B7DC0
#line 972
rw::audio::core::PlugIn *AudioCore::GetReverbSubMix()
{
    return mpEnvSendSubPlugInPtrs[ENVSEND_SUBMIX_INDEX];
}

/**
  \brief The sub-mix of a flange voice.
  \param patchID  kFlangePatch1 for the second flange, else the first.
*/
// 0x828B7DD0
#line 989
rw::audio::core::PlugIn *AudioCore::GetFlangeSubMix(unsigned int patchID)
{
    unsigned int flange = FLANGE_SUB_0;
    if (patchID == kFlangePatch1)
    {
        flange = FLANGE_SUB_1;
    }
    return mpFlangeSubPluginPtrs[flange][FLANGE_SUBMIX_IDX];
}

/**
  \brief Takes a flange preset (pparms->patchid picks the flange): its delay and notch parameters
         and its delay and notch LFOs, which restart (curtime 0) on the flange's plug-ins.
  \param patchID  Unused: the preset names its flange.
*/
// 0x828CBCA0
#line 998
void AudioCore::SetFlangeParms(unsigned int patchID, tFlangePresetParms *pparms)
{
    unsigned int flange = FLANGE_SUB_0;
    if (pparms->patchid == kFlangePatch1)
    {
        flange = FLANGE_SUB_1;
    }

    mFlangePresetParms[flange].delaytime = pparms->delaytime;
    mFlangePresetParms[flange].delayfeedback = pparms->delayfeedback;
    mFlangePresetParms[flange].notchfreq = pparms->notchfreq;
    mFlangePresetParms[flange].notchgain = pparms->notchgain;
    mFlangePresetParms[flange].notchQ = pparms->notchQ;
    mFlangePresetParms[flange].wetdepth = pparms->wetdepth;
    mFlangePresetParms[flange].drydepth = pparms->drydepth;

    mFlangePresetParms[flange].delaylfo.cycletime = pparms->delaylfo.cycletime;
    mFlangePresetParms[flange].delaylfo.curtime = 0.0f;
    mFlangePresetParms[flange].delaylfo.depth = pparms->delaylfo.depth;
    mFlangePresetParms[flange].delaylfo.base = pparms->delaylfo.base;
    mFlangePresetParms[flange].delaylfo.maxrange = pparms->delaylfo.maxrange;
    mFlangePresetParms[flange].delaylfo.out = 0.0f;

    mFlangePresetParms[flange].notchlfo.cycletime = pparms->notchlfo.cycletime;
    mFlangePresetParms[flange].notchlfo.curtime = 0.0f;
    mFlangePresetParms[flange].notchlfo.depth = pparms->notchlfo.depth;
    mFlangePresetParms[flange].notchlfo.base = pparms->notchlfo.base;
    mFlangePresetParms[flange].notchlfo.maxrange = pparms->notchlfo.maxrange;
    mFlangePresetParms[flange].notchlfo.out = 0.0f;

    if (flange == FLANGE_SUB_0)
    {
        mFlangePresetParms[FLANGE_SUB_0].delaylfo.pPlugIn = mpFlangeSubPluginPtrs[FLANGE_SUB_0][FLANGE_DELAY_IDX];
        mFlangePresetParms[FLANGE_SUB_0].notchlfo.pPlugIn = mpFlangeSubPluginPtrs[FLANGE_SUB_0][FLANGE_NOTCH_IDX];
        pLFOTaskObject.SetLFO(LFO_FLNG0_DELAY, &mFlangePresetParms[FLANGE_SUB_0].delaylfo);
        pLFOTaskObject.SetLFO(LFO_FLNG0_NOTCH, &mFlangePresetParms[FLANGE_SUB_0].notchlfo);
    }
    else
    {
        mFlangePresetParms[flange].delaylfo.pPlugIn = mpFlangeSubPluginPtrs[flange][FLANGE_DELAY_IDX];
        mFlangePresetParms[flange].notchlfo.pPlugIn = mpFlangeSubPluginPtrs[flange][FLANGE_NOTCH_IDX];
        pLFOTaskObject.SetLFO(LFO_FLNG1_DELAY, &mFlangePresetParms[flange].delaylfo);
        pLFOTaskObject.SetLFO(LFO_FLNG1_NOTCH, &mFlangePresetParms[flange].notchlfo);
    }
}

/**
  \brief Sets the pan of both flanges (UpdateFlange applies it).
  \param patchID  Unused: both flanges pan alike.
*/
// 0x828B7E00
#line 1064
void AudioCore::SetFlangeAzimuth(unsigned int patchID, float pan)
{
    mFlangeRuntimeParms[FLANGE_SUB_0].pan = pan;
    mFlangeRuntimeParms[FLANGE_SUB_1].pan = pan;
}

/**
  \brief Sets the wet (flanged) level of a flange (UpdateFlange applies it).
*/
// 0x828B7E10
#line 1072
void AudioCore::SetFlangeWet(unsigned int patchID, float wet)
{
    if (patchID == kFlangePatch1)
    {
        mFlangeRuntimeParms[FLANGE_SUB_1].wetdepth = wet;
    }
    else
    {
        mFlangeRuntimeParms[FLANGE_SUB_0].wetdepth = wet;
    }
}

/**
  \brief Sets the dry level of a flange (UpdateFlange applies it).
*/
// 0x828B7E30
#line 1081
void AudioCore::SetFlangeDry(unsigned int patchID, float dry)
{
    if (patchID == kFlangePatch1)
    {
        mFlangeRuntimeParms[FLANGE_SUB_1].drydepth = dry;
    }
    else
    {
        mFlangeRuntimeParms[FLANGE_SUB_0].drydepth = dry;
    }
}

/**
  \brief Applies the run-time parameters of both flanges (pan, wet and dry levels) to their
         plug-ins.
  \param pparms  Unused: the parameters are mFlangeRuntimeParms.
*/
// 0x828B7E50
#line 1090
void AudioCore::UpdateFlange(tFlangeRuntimeParms *pparms)
{
    mpRWAudioCore->Lock();
    if (mFlangeRuntimeParms[FLANGE_SUB_0].pPanPlugin != NULL)
    {
        mFlangeRuntimeParms[FLANGE_SUB_0].pPanPlugin->SetAttribute(mFlangeRuntimeParms[FLANGE_SUB_0].setpan_attribute, mFlangeRuntimeParms[FLANGE_SUB_0].pan);
        mFlangeRuntimeParms[FLANGE_SUB_0].pWetSendPlugin->SetAttribute(mFlangeRuntimeParms[FLANGE_SUB_0].setwetdepth_attribute, mFlangeRuntimeParms[FLANGE_SUB_0].wetdepth);
        mFlangeRuntimeParms[FLANGE_SUB_0].pDrySendPlugin->SetAttribute(mFlangeRuntimeParms[FLANGE_SUB_0].setdrydepth_attribute, mFlangeRuntimeParms[FLANGE_SUB_0].drydepth);
    }

    if (mFlangeRuntimeParms[FLANGE_SUB_1].pPanPlugin != NULL)
    {
        mFlangeRuntimeParms[FLANGE_SUB_1].pPanPlugin->SetAttribute(mFlangeRuntimeParms[FLANGE_SUB_1].setpan_attribute, mFlangeRuntimeParms[FLANGE_SUB_1].pan);
        mFlangeRuntimeParms[FLANGE_SUB_1].pWetSendPlugin->SetAttribute(mFlangeRuntimeParms[FLANGE_SUB_1].setwetdepth_attribute, mFlangeRuntimeParms[FLANGE_SUB_1].wetdepth);
        mFlangeRuntimeParms[FLANGE_SUB_1].pDrySendPlugin->SetAttribute(mFlangeRuntimeParms[FLANGE_SUB_1].setdrydepth_attribute, mFlangeRuntimeParms[FLANGE_SUB_1].drydepth);
    }
    mpRWAudioCore->Unlock();
}

/**
  \brief Creates the two flange voices (delay, notch filter, wet send into the reverb, dry gain, pan
         and send into the mastering sub-mix) and keeps the plug-ins UpdateFlange drives.
*/
// 0x828D6E18
#line 1107
void AudioCore::CreateFlangeVoice()
{
    mpRWAudioCore->Lock();
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::PeakingIir2::GetPlugInDescRunTime());
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::Delay::GetPlugInDescRunTime());
    mpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::Send::GetPlugInDescRunTime());

    rw::audio::core::PlugInDescRunTime *subMixHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::SubMix::GUID);
    rw::audio::core::PlugInDescRunTime *peakingHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::PeakingIir2::GUID);
    rw::audio::core::PlugInDescRunTime *delayHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Delay::GUID);
    rw::audio::core::PlugInDescRunTime *sendHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Send::GUID);
    rw::audio::core::PlugInDescRunTime *gainHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Gain::GUID);
    rw::audio::core::PlugInDescRunTime *panHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Pan2D::GUID);

    rw::audio::core::SubMix::ConstructorParams flangeSubMixConstructorParams;
    flangeSubMixConstructorParams.pName = "FlangeSub";
    rw::audio::core::Delay::ConstructorParams delayconstparms;
    delayconstparms.maxDelaySeconds = 0.015f;
    rw::audio::core::PlugInConfig FlangeSubVoiceConfig[FLANGE_MAX_IDX];
    FlangeSubVoiceConfig[FLANGE_SUBMIX_IDX].pConstructorParams = &flangeSubMixConstructorParams;
    FlangeSubVoiceConfig[FLANGE_SUBMIX_IDX].plugInHandle = subMixHandle;
    FlangeSubVoiceConfig[FLANGE_SUBMIX_IDX].outputChannels = 1;
    FlangeSubVoiceConfig[FLANGE_DELAY_IDX].pConstructorParams = &delayconstparms;
    FlangeSubVoiceConfig[FLANGE_DELAY_IDX].plugInHandle = delayHandle;
    FlangeSubVoiceConfig[FLANGE_DELAY_IDX].outputChannels = 1;
    FlangeSubVoiceConfig[FLANGE_NOTCH_IDX].pConstructorParams = NULL;
    FlangeSubVoiceConfig[FLANGE_NOTCH_IDX].plugInHandle = peakingHandle;
    FlangeSubVoiceConfig[FLANGE_NOTCH_IDX].outputChannels = 1;
    FlangeSubVoiceConfig[FLANGE_RVRBSEND_IDX].pConstructorParams = NULL;
    FlangeSubVoiceConfig[FLANGE_RVRBSEND_IDX].plugInHandle = sendHandle;
    FlangeSubVoiceConfig[FLANGE_RVRBSEND_IDX].outputChannels = 1;
    FlangeSubVoiceConfig[FLANGE_DRYGAIN_IDX].pConstructorParams = NULL;
    FlangeSubVoiceConfig[FLANGE_DRYGAIN_IDX].plugInHandle = gainHandle;
    FlangeSubVoiceConfig[FLANGE_DRYGAIN_IDX].outputChannels = 1;
    FlangeSubVoiceConfig[FLANGE_PAN2D_IDX].pConstructorParams = NULL;
    FlangeSubVoiceConfig[FLANGE_PAN2D_IDX].plugInHandle = panHandle;
    FlangeSubVoiceConfig[FLANGE_PAN2D_IDX].outputChannels = 6;
    FlangeSubVoiceConfig[FLANGE_MASTERSEND_IDX].pConstructorParams = NULL;
    FlangeSubVoiceConfig[FLANGE_MASTERSEND_IDX].plugInHandle = sendHandle;
    FlangeSubVoiceConfig[FLANGE_MASTERSEND_IDX].outputChannels = 6;
    mpFlangeSubMix[FLANGE_SUB_0] = rw::audio::core::Voice::CreateInstance(kFlangeStage, FLANGE_MAX_IDX, FlangeSubVoiceConfig, &mpFlangeSubPluginPtrs[FLANGE_SUB_0], rw::audio::core::System::GetInstance());
    mpFlangeSubMix[FLANGE_SUB_1] = rw::audio::core::Voice::CreateInstance(kFlangeStage, FLANGE_MAX_IDX, FlangeSubVoiceConfig, &mpFlangeSubPluginPtrs[FLANGE_SUB_1], rw::audio::core::System::GetInstance());

    // The wet signal goes into the reverbs' environment send sub-mix, the rest to the master.
    rw::audio::core::Send::ConnectByPointerParams connectByPointerParams;
    connectByPointerParams.pSubMix = AudioCoreSingleton::Get().GetReverbSubMix();
    mpFlangeSubPluginPtrs[FLANGE_SUB_0][FLANGE_RVRBSEND_IDX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    mpFlangeSubPluginPtrs[FLANGE_SUB_1][FLANGE_RVRBSEND_IDX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    connectByPointerParams.pSubMix = AudioCoreSingleton::Get().GetMasterSubMix();
    mpFlangeSubPluginPtrs[FLANGE_SUB_0][FLANGE_MASTERSEND_IDX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    mpFlangeSubPluginPtrs[FLANGE_SUB_1][FLANGE_MASTERSEND_IDX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    mpRWAudioCore->Unlock();

    rw::audio::core::PlugIn **pFlange0 = mpFlangeSubPluginPtrs[FLANGE_SUB_0];
    rw::audio::core::PlugIn **pFlange1 = mpFlangeSubPluginPtrs[FLANGE_SUB_1];
    mFlangeRuntimeParms[FLANGE_SUB_0].pPanPlugin = pFlange0[FLANGE_PAN2D_IDX];
    mFlangeRuntimeParms[FLANGE_SUB_0].pWetSendPlugin = pFlange0[FLANGE_RVRBSEND_IDX];
    mFlangeRuntimeParms[FLANGE_SUB_0].pDrySendPlugin = pFlange0[FLANGE_DRYGAIN_IDX];
    mFlangeRuntimeParms[FLANGE_SUB_1].pPanPlugin = pFlange1[FLANGE_PAN2D_IDX];
    mFlangeRuntimeParms[FLANGE_SUB_1].pWetSendPlugin = pFlange1[FLANGE_RVRBSEND_IDX];
    mFlangeRuntimeParms[FLANGE_SUB_1].pDrySendPlugin = pFlange1[FLANGE_DRYGAIN_IDX];
}

/**
  \brief Releases the flange voices.
*/
// 0x828B7F28
#line 1181
void AudioCore::DestroyFlangeVoice()
{
    mpRWAudioCore->Lock();
    mpFlangeSubMix[FLANGE_SUB_0]->Release();
    mpFlangeSubMix[FLANGE_SUB_1]->Release();
    mpRWAudioCore->Unlock();
}

/**
  \brief Puts every LFO on its plug-in with default settings (SetupReverb and SetFlangeParms tune
         them) and starts the LFO task on the audio core's timer.
*/
// 0x828CBF90
#line 1188
void AudioCore::CreateLFOs()
{
    LFOParms parms;
    parms.cycletime = 1.0f;
    parms.curtime = 0.0f;
    parms.depth = 0.5f;
    parms.base = 1.0f;
    parms.maxrange = 1.0f;
    parms.out = 0.0f;

    // Reverb 0: notch frequency, delay times and delay pans.
    parms.pPlugIn = mpEnvSubPlugInPtrs[0][ENVSUB_PEAKIIR_INDEX];
    parms.attribute = rw::audio::core::PeakingIir2::ATTRIBUTE_SETFREQUENCY;
    pLFOTaskObject.SetLFO(LFO_RVRB0_NOTCH, &parms);

    parms.base = 0.3f;
    parms.maxrange = 0.3f;
    parms.pPlugIn = mpRvrbDelayPluginPtrs[0][RVRBDELAY_DELAY_INDEX];
    parms.attribute = rw::audio::core::Delay::ATTRIBUTE_SETDELAYTIME;
    pLFOTaskObject.SetLFO(LFO_RVRB0_DELAY0, &parms);

    parms.pPlugIn = mpRvrbDelayPluginPtrs[1][RVRBDELAY_DELAY_INDEX];
    parms.attribute = rw::audio::core::Delay::ATTRIBUTE_SETDELAYTIME;
    pLFOTaskObject.SetLFO(LFO_RVRB0_DELAY1, &parms);

    parms.pPlugIn = mpRvrbDelayPluginPtrs[0][RVRBDELAY_2DPAN_INDEX];
    parms.attribute = rw::audio::core::Pan2D::ATTRIBUTE_SETAZIMUTH;
    pLFOTaskObject.SetLFO(LFO_RVRB0_PANLEFT, &parms);

    parms.pPlugIn = mpRvrbDelayPluginPtrs[1][RVRBDELAY_2DPAN_INDEX];
    parms.attribute = rw::audio::core::Pan2D::ATTRIBUTE_SETAZIMUTH;
    pLFOTaskObject.SetLFO(LFO_RVRB0_PANRIGHT, &parms);

    // Reverb 1 (its notch keeps base 0.3).
    parms.pPlugIn = mpEnvSubPlugInPtrs[1][ENVSUB_PEAKIIR_INDEX];
    parms.attribute = rw::audio::core::PeakingIir2::ATTRIBUTE_SETFREQUENCY;
    pLFOTaskObject.SetLFO(LFO_RVRB1_NOTCH, &parms);

    parms.pPlugIn = mpRvrbDelayPluginPtrs[2][RVRBDELAY_DELAY_INDEX];
    parms.attribute = rw::audio::core::Delay::ATTRIBUTE_SETDELAYTIME;
    pLFOTaskObject.SetLFO(LFO_RVRB1_DELAY0, &parms);

    parms.pPlugIn = mpRvrbDelayPluginPtrs[3][RVRBDELAY_DELAY_INDEX];
    parms.attribute = rw::audio::core::Delay::ATTRIBUTE_SETDELAYTIME;
    pLFOTaskObject.SetLFO(LFO_RVRB1_DELAY1, &parms);

    parms.pPlugIn = mpRvrbDelayPluginPtrs[2][RVRBDELAY_2DPAN_INDEX];
    parms.attribute = rw::audio::core::Pan2D::ATTRIBUTE_SETAZIMUTH;
    pLFOTaskObject.SetLFO(LFO_RVRB1_PANLEFT, &parms);

    parms.pPlugIn = mpRvrbDelayPluginPtrs[3][RVRBDELAY_2DPAN_INDEX];
    parms.attribute = rw::audio::core::Pan2D::ATTRIBUTE_SETAZIMUTH;
    pLFOTaskObject.SetLFO(LFO_RVRB1_PANRIGHT, &parms);

    // The flanges: delay time and notch frequency.
    parms.base = 0.006f;
    parms.maxrange = 0.006f;
    parms.pPlugIn = mpFlangeSubPluginPtrs[FLANGE_SUB_0][FLANGE_DELAY_IDX];
    parms.attribute = rw::audio::core::Delay::ATTRIBUTE_SETDELAYTIME;
    pLFOTaskObject.SetLFO(LFO_FLNG0_DELAY, &parms);

    parms.base = 1.0f;
    parms.maxrange = 1.0f;
    parms.pPlugIn = mpFlangeSubPluginPtrs[FLANGE_SUB_0][FLANGE_NOTCH_IDX];
    parms.attribute = rw::audio::core::PeakingIir2::ATTRIBUTE_SETFREQUENCY;
    pLFOTaskObject.SetLFO(LFO_FLNG0_NOTCH, &parms);

    parms.base = 0.006f;
    parms.maxrange = 0.006f;
    parms.pPlugIn = mpFlangeSubPluginPtrs[FLANGE_SUB_1][FLANGE_DELAY_IDX];
    parms.attribute = rw::audio::core::Delay::ATTRIBUTE_SETDELAYTIME;
    pLFOTaskObject.SetLFO(LFO_FLNG1_DELAY, &parms);

    parms.base = 1.0f;
    parms.maxrange = 1.0f;
    parms.pPlugIn = mpFlangeSubPluginPtrs[FLANGE_SUB_1][FLANGE_NOTCH_IDX];
    parms.attribute = rw::audio::core::PeakingIir2::ATTRIBUTE_SETFREQUENCY;
    pLFOTaskObject.SetLFO(LFO_FLNG1_NOTCH, &parms);

    mpRWAudioCore->Lock();
    mpRWAudioCore->AddTimer(&pLFOTaskObject);
    mpRWAudioCore->Unlock();
}

/**
  \brief Stops the LFO task.
*/
// 0x828B7F88
#line 1269
void AudioCore::DestroyLFOs()
{
    mpRWAudioCore->Lock();
    mpRWAudioCore->RemoveTimer(&pLFOTaskObject);
    mpRWAudioCore->Unlock();
}

/**
  \brief Sets an LFO. With a new cycle time it takes all of plfoparms; with the same cycle time it
         keeps running (its phase) and takes only the new depth and base, and as range the base
         (the left pan LFOs: 90 degrees).
  \param type       The LFO.
  \param plfoparms  The settings.
*/
// 0x828B7FE0
#line 1277
void RWAudioLFOTask::SetLFO(PLUGINLFOTYPES type, LFOParms *plfoparms)
{
    if (mLFOParms[type].cycletime != plfoparms->cycletime)
    {
        mLFOParms[type] = *plfoparms;
        return;
    }

    mLFOParms[type].depth = plfoparms->depth;
    mLFOParms[type].base = plfoparms->base;
    if (type == LFO_RVRB0_PANLEFT || type == LFO_RVRB1_PANLEFT)
    {
        mLFOParms[type].maxrange = 90.0f;
    }
    else
    {
        mLFOParms[type].maxrange = plfoparms->base;
    }
}

/**
  \brief Changes an LFO's frequency, base and depth.
  \param freqHz  The frequency in Hz (the cycle time is its inverse).
*/
// 0x828B8080
#line 1301
void RWAudioLFOTask::EditLFO(PLUGINLFOTYPES type, float freqHz, float base, float depth)
{
    LFOParms &lfo = mLFOParms[type];
    lfo.base = base;
    lfo.cycletime = 1.0f / freqHz;
    lfo.depth = depth;
}

/**
  \brief The audio core's timer call: advances every LFO and sets its plug-in attribute to
         base + depth * range * sin(phase).
  \param timeToNextCall  The time since the last call, in seconds.
*/
// 0x828CC600
#line 1308
void RWAudioLFOTask::RwAudioCoreTimer(float timeToNextCall)
{
    LFOParms *pLFO = mLFOParms;
    for (int type = 0; type < LFO_MAX; ++type, ++pLFO)
    {
        pLFO->curtime = rw::math::vpu::Modulo(rw::math::vpu::VecFloat(pLFO->curtime + timeToNextCall), rw::math::vpu::VecFloat(pLFO->cycletime));
        const float phase = pLFO->curtime / pLFO->cycletime;
        pLFO->out = pLFO->maxrange * pLFO->depth * static_cast<float>(sin(phase * rw::math::fpu::TWO_PI)) + pLFO->base;
        pLFO->pPlugIn->SetAttribute(pLFO->attribute, pLFO->out);
    }
}

} // namespace Audio
} // namespace Sk8

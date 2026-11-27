// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::movie::AudioRenderer_RWAudio: movie audio played through the Snd9 sound stream of an AudioDecoder_Snd9.

#include "audiorenderer_rwaudio.h"

#include "eathread/eathread.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/plugins/dac.h"
#include "rw/audio/core/plugins/submix.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourceallocatorregistry.h"
#include "rwmovie/decoders/audiodecoder_snd9.h"
#include "snd/sndo.h"

namespace rw {
namespace movie {

using namespace rw::audio::core;

/// SNDREQUESTSTATUS::state of the request that is playing (rwaudiocore sstrstat.cpp kRequestStatePlaying).
enum
{
    kSndRequestStatePlaying = 2
};

/// SNDSTRM_pitchmult multipliers (4096 = 1.0).
enum
{
    kPitchMultStopped = 0,
    kPitchMultNormal = 4096
};





















// 0x83820180
/**
  \brief Creates the audio core System on the default allocator with its mastering voice (a "Master" sub mix into
         the DAC, 5.1), waits until the mixer runs, then links the EA layer 3 decoder and starts Snd9.
  \return  1.
*/
unsigned int AudioRenderer_RWAudio::Start(rw::audio::core::System *&pRwAudioCoreSystem, rw::audio::core::Voice *&pMasteringVoice, rw::audio::core::PlugIn *&pDac)
{

    rw::IResourceAllocator *pAllocator = &rw::GetDefaultAllocator();


    pRwAudioCoreSystem = System::CreateInstance(pAllocator, 0x20000);
    pRwAudioCoreSystem->Lock();








    PlugInRegistry *pPlugInRegistry = pRwAudioCoreSystem->GetPlugInRegistry();


    pRwAudioCoreSystem->RegisterStandardRunTime();






















    // Mastering voice: a sub mix named "Master" feeding the DAC.
    PlugInDescRunTime *subMixHandle = pPlugInRegistry->GetPlugInHandle(SubMix::GUID);

    PlugInDescRunTime *dacHandle = pPlugInRegistry->GetPlugInHandle(Dac::GUID);
    SubMix::ConstructorParams subMixConstructorParams;
    subMixConstructorParams.pName = "Master";


    PlugInConfig masterPlugInConfig[2] =
    {
        { &subMixConstructorParams, subMixHandle, 6 },
        { NULL, dacHandle, 0 }
    };


    PlugIn **masterPlugInPtrs;
    pMasteringVoice = Voice::CreateInstance(255, 2, masterPlugInConfig, &masterPlugInPtrs, System::GetInstance());


    pDac = masterPlugInPtrs[1];


    Dac::SetModeParams setModeParams;
    setModeParams.mode = Dac::MODE_5POINT1;

    pDac->Event(Dac::EVENT_SETMODE, &setModeParams);


    pRwAudioCoreSystem->SetMasteringSubMix(masterPlugInPtrs[0]);


    pDac->Event(Dac::EVENT_START, NULL);
    // Wait until the mixer has run once (its time moves on).
    double startTime = pRwAudioCoreSystem->GetTime();


    while (pRwAudioCoreSystem->GetTime() == startTime)
    {
        pRwAudioCoreSystem->Unlock();
        EA::Thread::ThreadSleep(100);
        pRwAudioCoreSystem->Lock();
    }

    pRwAudioCoreSystem->Unlock();


    SNDSYS_linkealayer3();
    Snd9::System::Init(NULL);

    return 1;

}

// 0x83820340
/// \brief Shuts Snd9 down, then releases the mastering voice and the audio core System made by Start.


void AudioRenderer_RWAudio::Stop(rw::audio::core::System *pRwAudioCoreSystem, rw::audio::core::Voice *pMasteringVoice)
{

    Snd9::System::Restore();

    pRwAudioCoreSystem->Lock();

    pMasteringVoice->Release();


    pRwAudioCoreSystem->Unlock();


    pRwAudioCoreSystem->Release();
}
// 0x83820388
/// \brief The memory a renderer needs (Initialize).
rw::ResourceDescriptor AudioRenderer_RWAudio::GetResourceDescriptor()
{

    unsigned int alignment = 4;
    unsigned int size = rw::SizeAlign(sizeof(AudioRenderer_RWAudio), alignment);
    return rw::ResourceDescriptor(size, alignment);
}
// 0x838203D8
/// \brief Constructs a renderer in the resource's memory (GetResourceDescriptor).
AudioRenderer_RWAudio *AudioRenderer_RWAudio::Initialize(rw::Resource &resource)
{

    AudioRenderer_RWAudio *vrenderer = new (resource.GetMemoryResource()) AudioRenderer_RWAudio;
    return vrenderer;
}

// 0x83820440


AudioRenderer_RWAudio::AudioRenderer_RWAudio()
{
    rwCMESSAGE("RwMovie", ("  AudioRenderer_RWAudio::AudioRenderer_RWAudio\n"));

    mAllocator = NULL;
    mSndStrmHandle = -1;
    mSndRequestHandle = -1;
    mAudioDecodeCallbackFunc = NULL;
    mAudioDecodeCallbackFuncContext = NULL;
    mAudioFinishedCallbackFunc = NULL;
    mAudioFinishedCallbackFuncContext = NULL;
    mVolume = 1.0f;
}

// 0x83820518
AudioRenderer_RWAudio::~AudioRenderer_RWAudio()
{

}

// 0x83820550

void AudioRenderer_RWAudio::Init(rw::IResourceAllocator *allocator)
{
    mAllocator = allocator;
}

// 0x83820568
/// \brief Does nothing (this renderer takes its allocator through Init(rw::IResourceAllocator *)).
void AudioRenderer_RWAudio::Init(EA::Allocator::ICoreAllocator *allocator)
{

}
// 0x83820578
#line 230
void AudioRenderer_RWAudio::Init(EA::Allocator::ICoreAllocator *, unsigned int, unsigned int)
{

}

// 0x83820590


float AudioRenderer_RWAudio::GetRenderingDelay()
{

    return 0.0f;
}

// 0x838205A8
/// \brief The play time of the stream's current request; -1 when it is not playing.


float AudioRenderer_RWAudio::GetRenderingPosition()
{

    SNDSTREAMSTATUS sndStrmsStatus;
    SNDREQUESTSTATUS status;
    SNDSYS_entercritical();
    SNDSTRM_status(mSndStrmHandle, &sndStrmsStatus);
    SNDSTRM_requeststatus(sndStrmsStatus.currentrequest, &status);
    SNDSYS_leavecritical();

    if (status.state == kSndRequestStatePlaying)
    {
        return static_cast<float>(status.currenttime);
    }
    else
    {
        return -1.0f;
    }
}

// 0x83820628

void AudioRenderer_RWAudio::SetAudioDecodeCallback(void (*audioDecodeCallbackFunc)(AudioRenderable **, IAudioDecoder *), IAudioDecoder *pContext)
{
    mAudioDecodeCallbackFunc = audioDecodeCallbackFunc;
    mAudioDecodeCallbackFuncContext = pContext;

}

// 0x83820650



void AudioRenderer_RWAudio::SetAudioFinishedCallback(void (*audioFinishedCallbackFunc)(void *), void *pContext)
{
    mAudioFinishedCallbackFunc = audioFinishedCallbackFunc;
    mAudioFinishedCallbackFuncContext = pContext;
}

// 0x83820678
/// \brief Sets the volume (0 to 1) of the sound stream.
void AudioRenderer_RWAudio::SetVolume(float volume)
{
    rwCMESSAGE("RwMovie", ("  AudioRenderer_RWAudio::SetVolume: \n"));
    rwASSERTM(volume>=0.0f, ("AudioRenderer_RWAudio::SetVolume: Volume must be >= 0.0\n"));
    rwASSERTM(volume<=1.0f, ("AudioRenderer_RWAudio::SetVolume: Volume must be <= 1.0\n"));

    mVolume = volume;
    SNDSYS_entercritical();
    SNDSTRM_setvol(mSndStrmHandle, Snd9::CHANNEL_ALL, mVolume);
    SNDSYS_leavecritical();
}

// 0x838207E0

float AudioRenderer_RWAudio::GetVolume()
{
    rwCMESSAGE("RwMovie", ("  AudioRenderer_RWAudio::GetVolume: \n"));
    return mVolume;
}

// 0x83820840
/// \brief Takes the stream handles from the decoder on the first call, then releases the hold on the request.
void AudioRenderer_RWAudio::Begin()
{
    rwCMESSAGE("RwMovie", ("  AudioRenderer_RWAudio::Begin: \n"));



    if (mSndStrmHandle < 0)
    {
        SetSndHandles();
    }
    SNDSYS_entercritical();
    SNDSTRM_modifyhold(mSndRequestHandle, 0);
    SNDSYS_leavecritical();
}

// 0x838208C8
/// \brief Takes the sound stream and request handles from the AudioDecoder_Snd9 that is the decode callback's context.




void AudioRenderer_RWAudio::SetSndHandles()
{
    AudioDecoder_Snd9 *that = static_cast<AudioDecoder_Snd9 *>(mAudioDecodeCallbackFuncContext);
    mSndStrmHandle = that->GetSndStrmHandle();
    mSndRequestHandle = that->GetSndRequestHandle();
}

// 0x83820918

void AudioRenderer_RWAudio::Pause()
{
    rwCMESSAGE("RwMovie", ("  AudioRenderer_RWAudio::Pause: \n"));
    SNDSYS_entercritical();
    SNDSTRM_pitchmult(mSndStrmHandle, kPitchMultStopped);
    SNDSYS_leavecritical();
}

// 0x83820988

void AudioRenderer_RWAudio::UnPause()
{
    rwCMESSAGE("RwMovie", ("  AudioRenderer_RWAudio::UnPause: \n"));

    SNDSYS_entercritical();
    SNDSTRM_pitchmult(mSndStrmHandle, kPitchMultNormal);
    SNDSYS_leavecritical();
}

// 0x838209F8
/// \brief Only prints (the stream stops with its decoder).
void AudioRenderer_RWAudio::Stop()
{
    rwCMESSAGE("RwMovie", ("  AudioRenderer_RWAudio::Stop: \n"));

}

} // namespace movie
} // namespace rw

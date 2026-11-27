// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_PlugInTest: a debug sound object that tests the audio core plug-ins. While the
/// aud_plugintest "start_test" switch is on it plays the test sound through a voice of every filter,
/// shelf, peaking and limiter plug-in, with sends to a test reverb and a delay voice, all tuned live from
/// the aud_plugintest attributes.

#include "sfxobj_plugintest.hpp"

#include <new>
#include <stdio.h>

#include "audio/audioassetmanager.h"
#include "audio/audiocore.h"
#include "audio/SFXCTL/sfxctl.hpp"
#include "coreallocator/icoreallocator.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/streampool.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"
#include "rw/audio/core/plugins/bandpassfir64.h"
#include "rw/audio/core/plugins/bandpassiir2.h"
#include "rw/audio/core/plugins/delay.h"
#include "rw/audio/core/plugins/gain.h"
#include "rw/audio/core/plugins/highpassfir64.h"
#include "rw/audio/core/plugins/highpassiir2.h"
#include "rw/audio/core/plugins/highshelfiir2.h"
#include "rw/audio/core/plugins/limiter1.h"
#include "rw/audio/core/plugins/lowpassfir64.h"
#include "rw/audio/core/plugins/lowpassiir2.h"
#include "rw/audio/core/plugins/lowshelfiir2.h"
#include "rw/audio/core/plugins/peakingiir2.h"
#include "rw/audio/core/plugins/rechannel.h"
#include "rw/audio/core/plugins/resample.h"
#include "rw/audio/core/plugins/reverbmodel1.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/sndplayer1.h"
#include "rw/audio/core/plugins/submix.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioCore, DynamicMemorySingletonTypeTraits<AudioCore> > AudioCoreSingleton;
typedef SingletonHolder<AudioAssetManager, DynamicMemorySingletonTypeTraits<AudioAssetManager> > AudioAssetManagerSingleton;

/// Collection key of the aud_plugintest collection "default" (Attrib::StringToKey("default")).
#define PLUGINTEST_DEFAULT_KEY 0xD7EDBD362D7D2152ull
/// GUID of the test sound's stream pool ('Plug').
#define PLUGINTEST_STREAMPOOL_GUID 0x506C7567

enum
{
    // Plug-ins of the test voice: the player chain, sends to the test reverb and delay voices and to
    // the master submix, and one of each tested filter in between.
    kPlugInTestSndPlayer = 0,
    kPlugInTestRechannel = 1,
    kPlugInTestResample = 2,
    kPlugInTestGain = 3,
    kPlugInTestReverbSend = 4,
    kPlugInTestHighPassFir64 = 5,
    kPlugInTestHighPassIir2 = 6,
    kPlugInTestLowPassFir64 = 7,
    kPlugInTestLowPassIir2 = 8,
    kPlugInTestBandPassFir64 = 9,
    kPlugInTestBandPassIir2 = 10,
    kPlugInTestLowShelfIir2 = 11,
    kPlugInTestHighShelfIir2 = 12,
    kPlugInTestPeakingIir2 = 13,
    kPlugInTestLimiter = 14,
    kPlugInTestDelaySend = 15,
    kPlugInTestMasterSend = 16,
    kPlugInTestNumPlugIns = 17,

    // Plug-ins of the reverb and delay effect voices: a named submix the test voice sends to, the
    // effect, its wet level and the send to the master submix.
    kPlugInTestEffectSubMix = 0,
    kPlugInTestEffect = 1,
    kPlugInTestEffectGain = 2,
    kPlugInTestEffectSend = 3,
    kPlugInTestEffectNumPlugIns = 4,

    kPlugInTestChannels = 2,
    kPlugInTestVoiceStage = 0,          ///< processing stage of the test voice
    kPlugInTestEffectStage = 2,         ///< processing stage of the effect voices (after the test voice)

    kPlugInTestDataBank = 1,            ///< eBankID_Main slot of the test data
    kPlugInTestStreams = 1,
    kPlugInTestStreamBufferBytes = 0x40000,
    kPlugInTestStreamRequests = 1,

    kPlugInTestMixInPlaying = 0         ///< mixer input: raised on the first frame and while the test runs
};

#line 17
SndBase::TypeInfo SFXObj_PlugInTest::s_TypeInfo = { 0, "SFXObj_PlugInTest", &SndBase::s_TypeInfo, SFXObj_PlugInTest::CreateObject };

// 0x8291A230
#line 17
SndBase::TypeInfo *SFXObj_PlugInTest::GetTypeInfo() const
{
    return &SFXObj_PlugInTest::s_TypeInfo;
}

// 0x8291A240
#line 17
const char *SFXObj_PlugInTest::GetTypeName() const
{
    return SFXObj_PlugInTest::s_TypeInfo.typeName;
}

/**
  \brief Creates a plug-in test sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x829561E8
#line 17
SndBase *SFXObj_PlugInTest::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_PlugInTest *object = new (kMemCategory_Audio, "SFXObj_PlugInTest", EA::Allocator::MEM_PERM) SFXObj_PlugInTest;
        if (object != NULL)
            return object;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_PlugInTest), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_PlugInTest;
    }

    return NULL;
}

/**
  \brief Creates the test sound's stream pool and loads the test sound data named by aud_plugintest.
*/
// 0x82950E60
#line 20
SFXObj_PlugInTest::SFXObj_PlugInTest()
{
    mbInit = 0;
    pTestVoice = NULL;
    pReverbVoice = NULL;
    pDelayVoice = NULL;
    mpStreamPool = NULL;

    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    mpStreamPool = rw::audio::core::StreamPool::CreateInstance(PLUGINTEST_STREAMPOOL_GUID, kPlugInTestStreams, kPlugInTestStreamBufferBytes, kPlugInTestStreamRequests, rw::audio::core::System::GetInstance(), NULL, 0);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    mPlugInTestAttrib.Change(PLUGINTEST_DEFAULT_KEY);

    char path[256];
    sprintf(path, "%s%s", "data\\", mPlugInTestAttrib.test_sound());
    mpTestData = AudioAssetManagerSingleton::Instance().SyncLoad(path, kPlugInTestDataBank, 0, eAssetType_Data, 0);
}

/**
  \brief Unloads the test data and releases the stream pool.
*/
// 0x82938DE0
#line 42
SFXObj_PlugInTest::~SFXObj_PlugInTest()
{
    AudioAssetManagerSingleton::Get().UnLoad(kPlugInTestDataBank, 0);
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    mpStreamPool->Release();
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
}

// 0x8291A258
#line 51
int SFXObj_PlugInTest::GetController(int Index)
{
    return -1;
}

// 0x8291A268
#line 56
void SFXObj_PlugInTest::AttachController(SFXCTL *psfxctl)
{
}

// 0x8291A270
#line 61
void SFXObj_PlugInTest::InitSFX()
{
    SndBase::InitSFX();
}

/**
  \brief Raises the mixer input on the first frame and drops it on the second; then plays and tunes the
         test while aud_plugintest start_test is set, and releases the voices when it is not.
  \param t  Frame time (unused).
*/
// 0x829510B0
#line 66
void SFXObj_PlugInTest::UpdateParams(float t)
{
    if (mbInit == 0)
    {
        Set3DMix_Input(kPlugInTestMixInPlaying, kDMixInputMax);
        ++mbInit;
    }
    else if (mbInit == 1)
    {
        Set3DMix_Input(kPlugInTestMixInPlaying, 0);
        ++mbInit;
    }
    else if (mPlugInTestAttrib.start_test())
    {
        Set3DMix_Input(kPlugInTestMixInPlaying, kDMixInputMax);
        PlayTestSample();
        UpdateTestSample();
    }
    else
    {
        Set3DMix_Input(kPlugInTestMixInPlaying, 0);
        ReleaseVoice();
    }
}

/**
  \brief Registers the tested plug-ins and creates the test voice and the test reverb and delay voices,
         connecting the test voice's sends to them by name.
*/
// 0x82938F08
#line 137
void SFXObj_PlugInTest::CreateVoice()
{
    AudioCoreSingleton::Get().GetPlugInRegistry()->RegisterPlugInRunTime(rw::audio::core::HighPassFir64::GetPlugInDescRunTime());
    AudioCoreSingleton::Get().GetPlugInRegistry()->RegisterPlugInRunTime(rw::audio::core::HighPassIir2::GetPlugInDescRunTime());
    AudioCoreSingleton::Get().GetPlugInRegistry()->RegisterPlugInRunTime(rw::audio::core::LowPassFir64::GetPlugInDescRunTime());
    AudioCoreSingleton::Get().GetPlugInRegistry()->RegisterPlugInRunTime(rw::audio::core::LowPassIir2::GetPlugInDescRunTime());
    AudioCoreSingleton::Get().GetPlugInRegistry()->RegisterPlugInRunTime(rw::audio::core::BandPassFir64::GetPlugInDescRunTime());
    AudioCoreSingleton::Get().GetPlugInRegistry()->RegisterPlugInRunTime(rw::audio::core::BandPassIir2::GetPlugInDescRunTime());
    AudioCoreSingleton::Get().GetPlugInRegistry()->RegisterPlugInRunTime(rw::audio::core::LowShelfIir2::GetPlugInDescRunTime());
    AudioCoreSingleton::Get().GetPlugInRegistry()->RegisterPlugInRunTime(rw::audio::core::HighShelfIir2::GetPlugInDescRunTime());
    AudioCoreSingleton::Get().GetPlugInRegistry()->RegisterPlugInRunTime(rw::audio::core::PeakingIir2::GetPlugInDescRunTime());
    AudioCoreSingleton::Get().GetPlugInRegistry()->RegisterPlugInRunTime(rw::audio::core::Limiter1::GetPlugInDescRunTime());

    rw::audio::core::PlugInDescRunTime *sndPlayerHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::SndPlayer1::GUID);
    rw::audio::core::PlugInDescRunTime *rechannelHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Rechannel::GUID);
    rw::audio::core::PlugInDescRunTime *resampleHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Resample::GUID);
    rw::audio::core::PlugInDescRunTime *gainHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Gain::GUID);
    rw::audio::core::PlugInDescRunTime *sendHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Send::GUID);
    rw::audio::core::PlugInDescRunTime *highPassFir64Handle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::HighPassFir64::GUID);
    rw::audio::core::PlugInDescRunTime *highPassIir2Handle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::HighPassIir2::GUID);
    rw::audio::core::PlugInDescRunTime *lowPassFir64Handle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::LowPassFir64::GUID);
    rw::audio::core::PlugInDescRunTime *lowPassIir2Handle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::LowPassIir2::GUID);
    rw::audio::core::PlugInDescRunTime *bandPassFir64Handle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::BandPassFir64::GUID);
    rw::audio::core::PlugInDescRunTime *bandPassIir2Handle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::BandPassIir2::GUID);
    rw::audio::core::PlugInDescRunTime *lowShelfIir2Handle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::LowShelfIir2::GUID);
    rw::audio::core::PlugInDescRunTime *highShelfIir2Handle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::HighShelfIir2::GUID);
    rw::audio::core::PlugInDescRunTime *peakingIir2Handle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::PeakingIir2::GUID);
    rw::audio::core::PlugInDescRunTime *limiterHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Limiter1::GUID);

    rw::audio::core::PlugInConfig testConfig[kPlugInTestNumPlugIns];
    testConfig[kPlugInTestSndPlayer].pConstructorParams = NULL;
    testConfig[kPlugInTestSndPlayer].plugInHandle = sndPlayerHandle;
    testConfig[kPlugInTestSndPlayer].outputChannels = kPlugInTestChannels;
    testConfig[kPlugInTestRechannel].pConstructorParams = NULL;
    testConfig[kPlugInTestRechannel].plugInHandle = rechannelHandle;
    testConfig[kPlugInTestRechannel].outputChannels = kPlugInTestChannels;
    testConfig[kPlugInTestResample].pConstructorParams = NULL;
    testConfig[kPlugInTestResample].plugInHandle = resampleHandle;
    testConfig[kPlugInTestResample].outputChannels = kPlugInTestChannels;
    testConfig[kPlugInTestGain].pConstructorParams = NULL;
    testConfig[kPlugInTestGain].plugInHandle = gainHandle;
    testConfig[kPlugInTestGain].outputChannels = kPlugInTestChannels;
    testConfig[kPlugInTestReverbSend].pConstructorParams = NULL;
    testConfig[kPlugInTestReverbSend].plugInHandle = sendHandle;
    testConfig[kPlugInTestReverbSend].outputChannels = kPlugInTestChannels;
    testConfig[kPlugInTestHighPassFir64].pConstructorParams = NULL;
    testConfig[kPlugInTestHighPassFir64].plugInHandle = highPassFir64Handle;
    testConfig[kPlugInTestHighPassFir64].outputChannels = kPlugInTestChannels;
    testConfig[kPlugInTestHighPassIir2].pConstructorParams = NULL;
    testConfig[kPlugInTestHighPassIir2].plugInHandle = highPassIir2Handle;
    testConfig[kPlugInTestHighPassIir2].outputChannels = kPlugInTestChannels;
    testConfig[kPlugInTestLowPassFir64].pConstructorParams = NULL;
    testConfig[kPlugInTestLowPassFir64].plugInHandle = lowPassFir64Handle;
    testConfig[kPlugInTestLowPassFir64].outputChannels = kPlugInTestChannels;
    testConfig[kPlugInTestLowPassIir2].pConstructorParams = NULL;
    testConfig[kPlugInTestLowPassIir2].plugInHandle = lowPassIir2Handle;
    testConfig[kPlugInTestLowPassIir2].outputChannels = kPlugInTestChannels;
    testConfig[kPlugInTestBandPassFir64].pConstructorParams = NULL;
    testConfig[kPlugInTestBandPassFir64].plugInHandle = bandPassFir64Handle;
    testConfig[kPlugInTestBandPassFir64].outputChannels = kPlugInTestChannels;
    testConfig[kPlugInTestBandPassIir2].pConstructorParams = NULL;
    testConfig[kPlugInTestBandPassIir2].plugInHandle = bandPassIir2Handle;
    testConfig[kPlugInTestBandPassIir2].outputChannels = kPlugInTestChannels;
    testConfig[kPlugInTestLowShelfIir2].pConstructorParams = NULL;
    testConfig[kPlugInTestLowShelfIir2].plugInHandle = lowShelfIir2Handle;
    testConfig[kPlugInTestLowShelfIir2].outputChannels = kPlugInTestChannels;
    testConfig[kPlugInTestHighShelfIir2].pConstructorParams = NULL;
    testConfig[kPlugInTestHighShelfIir2].plugInHandle = highShelfIir2Handle;
    testConfig[kPlugInTestHighShelfIir2].outputChannels = kPlugInTestChannels;
    testConfig[kPlugInTestPeakingIir2].pConstructorParams = NULL;
    testConfig[kPlugInTestPeakingIir2].plugInHandle = peakingIir2Handle;
    testConfig[kPlugInTestPeakingIir2].outputChannels = kPlugInTestChannels;
    testConfig[kPlugInTestLimiter].pConstructorParams = NULL;
    testConfig[kPlugInTestLimiter].plugInHandle = limiterHandle;
    testConfig[kPlugInTestLimiter].outputChannels = kPlugInTestChannels;
    testConfig[kPlugInTestDelaySend].pConstructorParams = NULL;
    testConfig[kPlugInTestDelaySend].plugInHandle = sendHandle;
    testConfig[kPlugInTestDelaySend].outputChannels = kPlugInTestChannels;
    testConfig[kPlugInTestMasterSend].pConstructorParams = NULL;
    testConfig[kPlugInTestMasterSend].plugInHandle = sendHandle;
    testConfig[kPlugInTestMasterSend].outputChannels = kPlugInTestChannels;
    pTestVoice = rw::audio::core::Voice::CreateInstance(kPlugInTestVoiceStage, kPlugInTestNumPlugIns, testConfig, &testVoicePlugInPtrs, rw::audio::core::System::GetInstance());

    // The test reverb voice: a submix named "TestReverb" the test voice's reverb send feeds.
    AudioCoreSingleton::Get().GetPlugInRegistry()->RegisterPlugInRunTime(rw::audio::core::ReverbModel1::GetPlugInDescRunTime());
    rw::audio::core::PlugInDescRunTime *subMixHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::SubMix::GUID);
    rw::audio::core::PlugInDescRunTime *reverbHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::ReverbModel1::GUID);

    rw::audio::core::SubMix::ConstructorParams reverbSubMixParams;
    reverbSubMixParams.pName = "TestReverb";
    rw::audio::core::PlugInConfig reverbConfig[kPlugInTestEffectNumPlugIns];
    reverbConfig[kPlugInTestEffectSubMix].pConstructorParams = &reverbSubMixParams;
    reverbConfig[kPlugInTestEffectSubMix].plugInHandle = subMixHandle;
    reverbConfig[kPlugInTestEffectSubMix].outputChannels = kPlugInTestChannels;
    reverbConfig[kPlugInTestEffect].pConstructorParams = NULL;
    reverbConfig[kPlugInTestEffect].plugInHandle = reverbHandle;
    reverbConfig[kPlugInTestEffect].outputChannels = kPlugInTestChannels;
    reverbConfig[kPlugInTestEffectGain].pConstructorParams = NULL;
    reverbConfig[kPlugInTestEffectGain].plugInHandle = gainHandle;
    reverbConfig[kPlugInTestEffectGain].outputChannels = kPlugInTestChannels;
    reverbConfig[kPlugInTestEffectSend].pConstructorParams = NULL;
    reverbConfig[kPlugInTestEffectSend].plugInHandle = sendHandle;
    reverbConfig[kPlugInTestEffectSend].outputChannels = kPlugInTestChannels;
    pReverbVoice = rw::audio::core::Voice::CreateInstance(kPlugInTestEffectStage, kPlugInTestEffectNumPlugIns, reverbConfig, &reverbVoicePlugInPtrs, rw::audio::core::System::GetInstance());

    rw::audio::core::Send::ConnectByNameParams connectToReverb;
    connectToReverb.pName = "TestReverb";
    testVoicePlugInPtrs[kPlugInTestReverbSend]->Event(rw::audio::core::Send::EVENT_CONNECTBYNAME, &connectToReverb);

    // The delay voice: a submix named "Delay" the test voice's delay send feeds.
    AudioCoreSingleton::Get().GetPlugInRegistry()->RegisterPlugInRunTime(rw::audio::core::Delay::GetPlugInDescRunTime());
    rw::audio::core::PlugInDescRunTime *delayHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Delay::GUID);

    rw::audio::core::SubMix::ConstructorParams delaySubMixParams;
    delaySubMixParams.pName = "Delay";
    rw::audio::core::PlugInConfig delayConfig[kPlugInTestEffectNumPlugIns];
    delayConfig[kPlugInTestEffectSubMix].pConstructorParams = &delaySubMixParams;
    delayConfig[kPlugInTestEffectSubMix].plugInHandle = subMixHandle;
    delayConfig[kPlugInTestEffectSubMix].outputChannels = kPlugInTestChannels;
    delayConfig[kPlugInTestEffect].pConstructorParams = NULL;
    delayConfig[kPlugInTestEffect].plugInHandle = delayHandle;
    delayConfig[kPlugInTestEffect].outputChannels = kPlugInTestChannels;
    delayConfig[kPlugInTestEffectGain].pConstructorParams = NULL;
    delayConfig[kPlugInTestEffectGain].plugInHandle = gainHandle;
    delayConfig[kPlugInTestEffectGain].outputChannels = kPlugInTestChannels;
    delayConfig[kPlugInTestEffectSend].pConstructorParams = NULL;
    delayConfig[kPlugInTestEffectSend].plugInHandle = sendHandle;
    delayConfig[kPlugInTestEffectSend].outputChannels = kPlugInTestChannels;
    pDelayVoice = rw::audio::core::Voice::CreateInstance(kPlugInTestEffectStage, kPlugInTestEffectNumPlugIns, delayConfig, &delayVoicePlugInPtrs, rw::audio::core::System::GetInstance());

    rw::audio::core::Send::ConnectByNameParams connectToDelay;
    connectToDelay.pName = "Delay";
    testVoicePlugInPtrs[kPlugInTestDelaySend]->Event(rw::audio::core::Send::EVENT_CONNECTBYNAME, &connectToDelay);
}

/**
  \brief Creates the voices if needed and starts the test sound (the aud_plugintest test_sound_sns
         stream), connecting the test voice and both effect voices to the master submix.
*/
// 0x829399D0
#line 241
void SFXObj_PlugInTest::PlayTestSample()
{
    if (pTestVoice == NULL)
    {
        CreateVoice();

        rw::audio::core::SndPlayer1::PlayParams playParams;
        playParams.pRamData = mpTestData;
        playParams.startTime = 0.0;
        playParams.streamFileOffset = 0.0;
        playParams.expelMode = (float)rw::audio::core::SndPlayer1::EXPELMODE_DIE;

        char path[256];
        sprintf(path, "%s%s", "data\\", mPlugInTestAttrib.test_sound_sns());
        playParams.pStreamFilePath = path;
        playParams.streamPoolGuid = PLUGINTEST_STREAMPOOL_GUID;
        testVoicePlugInPtrs[kPlugInTestSndPlayer]->Event(rw::audio::core::SndPlayer1::EVENT_PLAY, &playParams);

        rw::audio::core::Send::ConnectByPointerParams connectByPointerParams;
        connectByPointerParams.pSubMix = AudioCoreSingleton::Get().GetMasterSubMix();
        testVoicePlugInPtrs[kPlugInTestMasterSend]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
        reverbVoicePlugInPtrs[kPlugInTestEffectSend]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
        delayVoicePlugInPtrs[kPlugInTestEffectSend]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    }
}

/**
  \brief Sends the aud_plugintest tuning to the plug-ins of the test, reverb and delay voices.
*/
// 0x8291A2A0
#line 271
void SFXObj_PlugInTest::UpdateTestSample()
{
    testVoicePlugInPtrs[kPlugInTestGain]->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, mPlugInTestAttrib.gain_setgain());
    testVoicePlugInPtrs[kPlugInTestResample]->SetAttribute(rw::audio::core::Resample::ATTRIBUTE_SETPITCH, mPlugInTestAttrib.resample_setpitch());

    // The reverb's space size and brightness are set to the reverb time as well (binary bug, kept;
    // reverb_setspacesize and reverb_setbrightness are never read).
    const float reverbWetLevel = mPlugInTestAttrib.reverb_wetlevel();
    const float reverbTime = mPlugInTestAttrib.reverb_setreverbtime();
    reverbVoicePlugInPtrs[kPlugInTestEffectGain]->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, reverbWetLevel);
    reverbVoicePlugInPtrs[kPlugInTestEffect]->SetAttribute(rw::audio::core::ReverbModel1::ATTRIBUTE_SETREVERBTIME, reverbTime);
    reverbVoicePlugInPtrs[kPlugInTestEffect]->SetAttribute(rw::audio::core::ReverbModel1::ATTRIBUTE_SETSPACESIZE, reverbTime);
    reverbVoicePlugInPtrs[kPlugInTestEffect]->SetAttribute(rw::audio::core::ReverbModel1::ATTRIBUTE_SETBRIGHTNESS, reverbTime);

    const float highPassFir64Frequency = mPlugInTestAttrib.highpassfir64_setfrequency();
    const float highPassIir2Frequency = mPlugInTestAttrib.highpasslir2_setfrequency();
    const float lowPassFir64Frequency = mPlugInTestAttrib.lowpassfir64_setfrequency();
    const float lowPassIir2Frequency = mPlugInTestAttrib.lowpasslir2_setfrequency();
    testVoicePlugInPtrs[kPlugInTestHighPassFir64]->SetAttribute(rw::audio::core::HighPassFir64::ATTRIBUTE_SETFREQUENCY, highPassFir64Frequency);
    testVoicePlugInPtrs[kPlugInTestHighPassIir2]->SetAttribute(rw::audio::core::HighPassIir2::ATTRIBUTE_SETFREQUENCY, highPassIir2Frequency);
    testVoicePlugInPtrs[kPlugInTestLowPassFir64]->SetAttribute(rw::audio::core::LowPassFir64::ATTRIBUTE_SETFREQUENCY, lowPassFir64Frequency);
    testVoicePlugInPtrs[kPlugInTestLowPassIir2]->SetAttribute(rw::audio::core::LowPassIir2::ATTRIBUTE_SETFREQUENCY, lowPassIir2Frequency);

    const float bandPassFir64Frequency = mPlugInTestAttrib.bandpassfir64_setfrequency();
    const float bandPassFir64Bandwidth = mPlugInTestAttrib.bandpassfir64_setbandwidth();
    const float bandPassIir2Frequency = mPlugInTestAttrib.bandpasslir2_setfrequency();
    const float bandPassIir2Bandwidth = mPlugInTestAttrib.bandpasslir2_setbandwidth();
    testVoicePlugInPtrs[kPlugInTestBandPassFir64]->SetAttribute(rw::audio::core::BandPassFir64::ATTRIBUTE_SETFREQUENCY, bandPassFir64Frequency);
    testVoicePlugInPtrs[kPlugInTestBandPassFir64]->SetAttribute(rw::audio::core::BandPassFir64::ATTRIBUTE_SETBANDWIDTH, bandPassFir64Bandwidth);
    testVoicePlugInPtrs[kPlugInTestBandPassIir2]->SetAttribute(rw::audio::core::BandPassIir2::ATTRIBUTE_SETFREQUENCY, bandPassIir2Frequency);
    testVoicePlugInPtrs[kPlugInTestBandPassIir2]->SetAttribute(rw::audio::core::BandPassIir2::ATTRIBUTE_SETBANDWIDTH, bandPassIir2Bandwidth);

    const float lowShelfFrequency = mPlugInTestAttrib.lowshelflir2_setfrequency();
    const float lowShelfGain = mPlugInTestAttrib.lowshelflir2_setgain();
    const float highShelfFrequency = mPlugInTestAttrib.highshelflir2_setfrequency();
    const float highShelfGain = mPlugInTestAttrib.highshelflir2_setgain();
    const float peakingFrequency = mPlugInTestAttrib.peakinglir2_setfrequency();
    const float peakingGain = mPlugInTestAttrib.peakinglir2_setgain();
    const float peakingQ = mPlugInTestAttrib.peakinglir2_setq();
    testVoicePlugInPtrs[kPlugInTestLowShelfIir2]->SetAttribute(rw::audio::core::LowShelfIir2::ATTRIBUTE_SETFREQUENCY, lowShelfFrequency);
    testVoicePlugInPtrs[kPlugInTestLowShelfIir2]->SetAttribute(rw::audio::core::LowShelfIir2::ATTRIBUTE_SETGAIN, lowShelfGain);
    testVoicePlugInPtrs[kPlugInTestHighShelfIir2]->SetAttribute(rw::audio::core::HighShelfIir2::ATTRIBUTE_SETFREQUENCY, highShelfFrequency);
    testVoicePlugInPtrs[kPlugInTestHighShelfIir2]->SetAttribute(rw::audio::core::HighShelfIir2::ATTRIBUTE_SETGAIN, highShelfGain);
    testVoicePlugInPtrs[kPlugInTestPeakingIir2]->SetAttribute(rw::audio::core::PeakingIir2::ATTRIBUTE_SETFREQUENCY, peakingFrequency);
    testVoicePlugInPtrs[kPlugInTestPeakingIir2]->SetAttribute(rw::audio::core::PeakingIir2::ATTRIBUTE_SETGAIN, peakingGain);
    testVoicePlugInPtrs[kPlugInTestPeakingIir2]->SetAttribute(rw::audio::core::PeakingIir2::ATTRIBUTE_SETQ, peakingQ);

    const float limiterThreshold = mPlugInTestAttrib.limiter_setthreshold();
    const float limiterReleaseTime = mPlugInTestAttrib.limiter_setreleasetime();
    testVoicePlugInPtrs[kPlugInTestLimiter]->SetAttribute(rw::audio::core::Limiter1::ATTRIBUTE_SETTHRESHOLD, limiterThreshold);
    testVoicePlugInPtrs[kPlugInTestLimiter]->SetAttribute(rw::audio::core::Limiter1::ATTRIBUTE_SETRELEASETIME, limiterReleaseTime);

    const float delayWetLevel = mPlugInTestAttrib.delay_wetlevel();
    const float delayTime = mPlugInTestAttrib.delay_setdelaytime();
    const float delayFeedback = mPlugInTestAttrib.delay_setfeedback();
    delayVoicePlugInPtrs[kPlugInTestEffectGain]->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, delayWetLevel);
    delayVoicePlugInPtrs[kPlugInTestEffect]->SetAttribute(rw::audio::core::Delay::ATTRIBUTE_SETDELAYTIME, delayTime);
    delayVoicePlugInPtrs[kPlugInTestEffect]->SetAttribute(rw::audio::core::Delay::ATTRIBUTE_SETFEEDBACK, delayFeedback);
}

/**
  \brief Releases the test, reverb and delay voices.
*/
// 0x82939B70
#line 360
void SFXObj_PlugInTest::ReleaseVoice()
{
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();

    if (pTestVoice != NULL)
    {
        pTestVoice->Release();
        pTestVoice = NULL;
    }

    if (pReverbVoice != NULL)
    {
        pReverbVoice->Release();
        pReverbVoice = NULL;
    }

    if (pDelayVoice != NULL)
    {
        pDelayVoice->Release();
        pDelayVoice = NULL;
    }

    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
}

} // namespace Audio
} // namespace Sk8

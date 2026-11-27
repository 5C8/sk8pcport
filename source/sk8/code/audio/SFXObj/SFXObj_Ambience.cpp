// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_Ambience: the world ambience sound object. It streams the ambience loop of the
/// area the world painter (or the aud_wp_ambience_test switch) names, and fades and crossfades between
/// ambiences when the area changes.

#include "sfxobj_ambience.hpp"

#include <new>
#include <stdlib.h>
#include <string.h>

#include "audio/audioassetmanager.h"
#include "audio/audiocore.h"
#include "audio/audiosystem.h"
#include "audio/SFXCTL/sfxctl.hpp"
#include "audio/sk8_emitters_project.h"
#include "coreallocator/icoreallocator.h"
#include "generated/attribsys/classes/aud_wp_ambience_test.h"
#include "generated/attribsys/classes/aud_wp_ambiences.h"
#include "juice/juicehookmanager.h"
#include "presentation/presentation.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/streampool.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"
#include "rw/audio/core/plugins/gain.h"
#include "rw/audio/core/plugins/lowpassiir2.h"
#include "rw/audio/core/plugins/rechannel.h"
#include "rw/audio/core/plugins/resample.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/sndplayer1.h"
#include "rw/core/bigfile/handler.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/memory.h"
#include "xcore/impl/print.h"

// The functions sit on their PDB lines (#line before each signature) so the asserts and the print
// report the original lines.

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<AudioCore, DynamicMemorySingletonTypeTraits<AudioCore> > AudioCoreSingleton;
typedef SingletonHolder<AudioAssetManager, DynamicMemorySingletonTypeTraits<AudioAssetManager> > AudioAssetManagerSingleton;
typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > FileLoaderSingleton;
typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > GlobalAttributesSingleton;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;

enum
{
    // Plug-ins of the ambience voice (ambiencePlugInPtrs), in processing order.
    kAmbienceSndPlayer = 0,
    kAmbienceRechannel = 1,
    kAmbienceResample = 2,
    kAmbienceGain = 3,
    kAmbienceLowPass = 4,
    kAmbienceSend = 5,
    kAmbienceNumPlugIns = 6,
    kAmbienceChannels = 4,          ///< the ambience streams are 4-channel

    // Outputs of this object's mixer preset (ProcessUpdate).
    kAmbienceMixOutVolume = 0,
    kAmbienceMixOutCrossFadeVolume = 1,
    kAmbienceMixOutPitch = 2,
    kAmbienceMixOutLowPass = 3,

    // Input of this object's mixer preset: the fade position (0 playing, full when silent).
    kAmbienceMixInFade = 0,

    // Crossfade Csis sound parameters.
    kCrossFadeDryLevel = 0x7FFF,
    kCrossFadeWetLevel = 0x7FFF,
    kCrossFadePitch = 0x1000,       ///< unit pitch
    kCrossFadeLowPass = 25000       ///< open filter (Hz)
};

/// Stream pool the ambience streams play from ('Amb0').
#define SFXOBJ_AMBIENCE_STREAMPOOL_GUID 0x416D6230u

/// Mixer output (0..32767) to a gain (0..1).
#define SFXOBJ_AMBIENCE_MIX_TO_GAIN 3.0518509e-05f

/// Mixer pitch output (4096 = unit pitch) to a pitch ratio.
#define SFXOBJ_AMBIENCE_MIX_TO_PITCH 0.000244140625f

#line 29
SndBase::TypeInfo SFXObj_Ambience::s_TypeInfo = { 131072, "SFXObj_Ambience", &SndBase::s_TypeInfo, SFXObj_Ambience::CreateObject };

// 0x8291B338
#line 29
SndBase::TypeInfo *SFXObj_Ambience::GetTypeInfo() const
{
    return &SFXObj_Ambience::s_TypeInfo;
}

// 0x8291B348
#line 29
const char *SFXObj_Ambience::GetTypeName() const
{
    return SFXObj_Ambience::s_TypeInfo.typeName;
}

/**
  \brief Creates an ambience sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x829562D0
#line 29
SndBase *SFXObj_Ambience::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_Ambience *object = new (kMemCategory_Audio, "SFXObj_Ambience", EA::Allocator::MEM_PERM) SFXObj_Ambience;
        if (object != NULL)
            return object;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_Ambience), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_Ambience;
    }

    return NULL;
}

/// Ambience collection names of aud_wp_ambiences, by aud_wp_ambience_test test_ambience number.
const char *pAmbienceNames[27] = {
    "art_gallery",
    "finance_downtown",
    "finance_downtown_alt",
    "finance_riverbay",
    "finance_riverbay_alt",
    "finance_waterfront",
    "finance_waterfront_alt",
    "oldtown_industrial",
    "oldtown_industrial_alt",
    "oldtown_waterfront",
    "oldtown_waterfront_alt",
    "outskirts_1",
    "outskirts_1_alt",
    "outskirts_2",
    "outskirts_2_alt",
    "suburbs_1",
    "suburbs_1_alt",
    "suburbs_2",
    "suburbs_2_alt",
    "urbres_main",
    "urbres_main_alt",
    "urbres_skids",
    "urbres_skids_alt",
    "warehouse_clean",
    "warehouse_clean_alt",
    "warehouse_ratty",
    "warehouse_ratty_alt"
};

/**
  \brief Loads the ambience table, creates the ambience stream pool and loads the crossfade bank.
*/
// 0x82951378
#line 85
SFXObj_Ambience::SFXObj_Ambience()
{
    mFadeOutTime = 0.0f;
    mFadeInTime = 0.0f;
    mpResidentData = NULL;
    mNumAmbiences = 0;
    mpAmbienceInfo = NULL;
    mAmbienceKey = 0;
    pAmbience = NULL;
    mAmbienceState = eAmbienceState_None;
    mpCrossFade = NULL;
    LoadResidentData();

    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    mpAmbienceStreamPool = rw::audio::core::StreamPool::CreateInstance(SFXOBJ_AMBIENCE_STREAMPOOL_GUID, 1, 0x40000, 10, rw::audio::core::System::GetInstance(), NULL, 0);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    AudioAssetManagerSingleton::Get().SyncLoad("Main_Ambience_Crossfade.abk", eBankID_Ambience, 0, eAssetType_AEMSBank, 0);
}

/**
  \brief Releases the ambience voice, the crossfade bank, the stream pool and the ambience table.
*/
// 0x8293B1B0
#line 97
SFXObj_Ambience::~SFXObj_Ambience()
{
    if (pAmbience != NULL)
    {
        AudioCoreSingleton::Get().GetSystemPointer()->Lock();
        pAmbience->Release();
        AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
        pAmbience = NULL;
    }

    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Ambience, 0);

    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    mpAmbienceStreamPool->Release();
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    PurgeResidentData();
    mAmbienceState = eAmbienceState_None;
}

// 0x8291B360
#line 117
int SFXObj_Ambience::GetController(int Index)
{
    return -1;
}

// 0x8291B370
#line 122
void SFXObj_Ambience::AttachController(SFXCTL *psfxctl)
{
}

// 0x8291B378
#line 127
void SFXObj_Ambience::InitSFX()
{
    SndBase::InitSFX();
}

/**
  \brief Starts the ambience stream of an ambience: a 4-channel voice (stream player, rechannel,
         resample, gain, low pass, send to the master sub-mix) playing the ambience's stream.
  \param id  The ambience id (aud_wp_ambiences id).
*/
// 0x8293B388
#line 132
void SFXObj_Ambience::PlayAmbience(int id)
{
    AmbienceInfo *pInfo = GetAmbienceInfo(id);
    XCORE_ASSERT(pInfo);
    mCurrentAmbience = id;

    AudioCoreSingleton::Get().GetSystemPointer()->Lock();

    rw::audio::core::PlugInDescRunTime *sndPlayerHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::SndPlayer1::GUID);
    rw::audio::core::PlugInDescRunTime *rechannelHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Rechannel::GUID);
    rw::audio::core::PlugInDescRunTime *resampleHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Resample::GUID);
    rw::audio::core::PlugInDescRunTime *gainHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Gain::GUID);
    rw::audio::core::PlugInDescRunTime *lowPassHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::LowPassIir2::GUID);
    rw::audio::core::PlugInDescRunTime *sendHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Send::GUID);

    rw::audio::core::PlugInConfig voiceConfig[kAmbienceNumPlugIns];
    voiceConfig[kAmbienceSndPlayer].pConstructorParams = NULL;
    voiceConfig[kAmbienceSndPlayer].plugInHandle = sndPlayerHandle;
    voiceConfig[kAmbienceSndPlayer].outputChannels = kAmbienceChannels;
    voiceConfig[kAmbienceRechannel].pConstructorParams = NULL;
    voiceConfig[kAmbienceRechannel].plugInHandle = rechannelHandle;
    voiceConfig[kAmbienceRechannel].outputChannels = kAmbienceChannels;
    voiceConfig[kAmbienceResample].pConstructorParams = NULL;
    voiceConfig[kAmbienceResample].plugInHandle = resampleHandle;
    voiceConfig[kAmbienceResample].outputChannels = kAmbienceChannels;
    voiceConfig[kAmbienceGain].pConstructorParams = NULL;
    voiceConfig[kAmbienceGain].plugInHandle = gainHandle;
    voiceConfig[kAmbienceGain].outputChannels = kAmbienceChannels;
    voiceConfig[kAmbienceLowPass].pConstructorParams = NULL;
    voiceConfig[kAmbienceLowPass].plugInHandle = lowPassHandle;
    voiceConfig[kAmbienceLowPass].outputChannels = kAmbienceChannels;
    voiceConfig[kAmbienceSend].pConstructorParams = NULL;
    voiceConfig[kAmbienceSend].plugInHandle = sendHandle;
    voiceConfig[kAmbienceSend].outputChannels = kAmbienceChannels;

    pAmbience = rw::audio::core::Voice::CreateInstance(0, kAmbienceNumPlugIns, voiceConfig, &ambiencePlugInPtrs, rw::audio::core::System::GetInstance());

    // The stream is the ambience's stream file; requestHandle is left unset, as in the binary.
    rw::audio::core::SndPlayer1::PlayParams playParams;
    playParams.pRamData = pInfo->pSnr;
    playParams.startTime = 0.0;
    playParams.streamFileOffset = 0.0;
    playParams.expelMode = (float)rw::audio::core::SndPlayer1::EXPELMODE_DIE;
    playParams.pStreamFilePath = pInfo->filename;
    playParams.streamPoolGuid = SFXOBJ_AMBIENCE_STREAMPOOL_GUID;
    ambiencePlugInPtrs[kAmbienceSndPlayer]->Event(rw::audio::core::SndPlayer1::EVENT_PLAY, &playParams);

    rw::audio::core::Send::ConnectByPointerParams connectByPointerParams;
    connectByPointerParams.pSubMix = AudioCoreSingleton::Get().GetMasterSubMix();
    ambiencePlugInPtrs[kAmbienceSend]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);

    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    char name[128];
    rw::core::stdc::Snprintf(name, sizeof(name), "New Ambience Started: %d", id);
    JuiceHookManagerSingleton::Get().SfxLogging(name);
}

/**
  \brief The table entry of an ambience.
  \param id  The ambience id.
  \return    Its entry, or NULL when the table has none.
*/
// 0x8291B3A8
#line 183
AmbienceInfo *SFXObj_Ambience::GetAmbienceInfo(int id)
{
    for (int i = 0; i < mNumAmbiences; ++i)
    {
        if (mpAmbienceInfo[i].id == id)
            return &mpAmbienceInfo[i];
    }

    return NULL;
}

/**
  \brief Stops and releases the ambience voice.
*/
// 0x8293B800
#line 194
void SFXObj_Ambience::StopAmbience()
{
    if (pAmbience != NULL)
    {
        AudioCoreSingleton::Get().GetSystemPointer()->Lock();
        ambiencePlugInPtrs[kAmbienceSndPlayer]->Event(rw::audio::core::SndPlayer1::EVENT_STOP, NULL);
        AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

        AudioCoreSingleton::Get().GetSystemPointer()->Lock();
        pAmbience->Release();
        AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
        pAmbience = NULL;
    }
}

/**
  \brief Follows the current ambience key (changing or advancing the fades) and gives the mixer the
         fade position.
  \param t  Frame time.
*/
// 0x82951570
#line 209
void SFXObj_Ambience::UpdateParams(float t)
{
    const unsigned __int64 ambienceKey = GetAmbienceKey();
    if (ambienceKey != mAmbienceKey)
        ChangeAmbience(ambienceKey, t);
    else
        UpdateAmbience(t);

    if (mAmbienceState == eAmbienceState_FadeOut)
    {
        Attrib::Gen::aud_wp_ambiences attrib(mAmbienceKey, 0);
        SetDMIX_Input(kAmbienceMixInFade, (int)(mFadeOutTime / attrib.fade_out_time() * 32767.0f));
    }
    else if (mAmbienceState == eAmbienceState_FadeIn)
    {
        Attrib::Gen::aud_wp_ambiences attrib(mAmbienceKey, 0);
        SetDMIX_Input(kAmbienceMixInFade, kDMixInputMax - (int)(mFadeInTime / attrib.fade_in_time() * 32767.0f));
    }
    else if (mAmbienceState == eAmbienceState_Playing)
    {
        SetDMIX_Input(kAmbienceMixInFade, 0);
    }
    else
    {
        SetDMIX_Input(kAmbienceMixInFade, kDMixInputMax);
    }

    if (AudioSystemSingleton::Get().GetAmbienceDebugOutput())
    {
#line 245
        XCORE_PRINT("AudioSFX", "[SFX] - Ambience = %d\n", mCurrentAmbience);
    }
}

/**
  \brief The collection key of the ambience to play: the world painter's, unless aud_wp_ambience_test
         selects one of pAmbienceNames.
*/
// 0x8293B950
#line 250
unsigned __int64 SFXObj_Ambience::GetAmbienceKey()
{
    unsigned __int64 ambienceKey = 0;
    const AudioPresentation::GlobalData *globalData = Presentation::Get()->GetAudioPresentation().GetGlobalData();
    if (globalData != NULL)
        ambienceKey = globalData->ambienceKey;

    const int testAmbience = GlobalAttributesSingleton::Get().aud_wp_ambience_test_default->test_ambience();
    if (testAmbience != -1)
        return Attrib::StringToKey(pAmbienceNames[testAmbience]);

    return ambienceKey;
}

/**
  \brief Moves the ambience state machine on when the ambience key changes: a playing ambience fades
         out (starting the crossfade sound towards the new one), a faded-out one stops, and with
         nothing playing the new ambience starts fading in.
  \param key  The new ambience collection key (0: none).
  \param t    Frame time.
*/
// 0x8293BA68
#line 275
void SFXObj_Ambience::ChangeAmbience(unsigned __int64 key, float t)
{
    if (mAmbienceState == eAmbienceState_Playing)
    {
        if (mAmbienceKey != 0)
        {
            mFadeOutTime = 0.0f;
            mAmbienceState = eAmbienceState_FadeOut;
            if (key != 0)
            {
                Attrib::Gen::aud_wp_ambiences attrib(key, 0);
                const int toAmbience = attrib.id();
                mpCrossFade = new Csis::C_main_ambience_crossfade(0, kCrossFadeDryLevel, kCrossFadeWetLevel, 0, kCrossFadePitch, kCrossFadeLowPass, 0, 0, 0, toAmbience, mCurrentAmbience);
                JuiceHookManagerSingleton::Get().SfxLogging("Ambience Crossfade Started");
            }
        }
        else
        {
            mAmbienceState = eAmbienceState_None;
        }
    }
    else if (mAmbienceState == eAmbienceState_FadeOut)
    {
        mFadeOutTime += t;
        Attrib::Gen::aud_wp_ambiences attrib(mAmbienceKey, 0);
        if (mFadeOutTime > attrib.fade_out_time())
        {
            StopAmbience();
            mAmbienceState = eAmbienceState_None;
        }
    }
    else if (mAmbienceState == eAmbienceState_None)
    {
        if (key != 0)
        {
            mFadeInTime = 0.0f;
            mAmbienceState = eAmbienceState_FadeIn;
            Attrib::Gen::aud_wp_ambiences attrib(key, 0);
            PlayAmbience(attrib.id());
        }

        mAmbienceKey = key;
    }
    else if (mAmbienceState == eAmbienceState_FadeIn)
    {
        UpdateAmbience(t);
    }
}

/**
  \brief Advances the fade in (ending the crossfade sound when it is complete), or turns a fade out
         back into a fade in from the same level.
  \param t  Frame time.
*/
// 0x829276B8
#line 359
void SFXObj_Ambience::UpdateAmbience(float t)
{
    if (mAmbienceState == eAmbienceState_FadeIn)
    {
        mFadeInTime += t;
        Attrib::Gen::aud_wp_ambiences attrib(mAmbienceKey, 0);
        if (mFadeInTime > attrib.fade_in_time())
        {
            delete mpCrossFade;
            mpCrossFade = NULL;
            mAmbienceState = eAmbienceState_Playing;
        }
    }
    else if (mAmbienceState == eAmbienceState_FadeOut)
    {
        // The key went back to the fading ambience: fade in again from the level the fade out reached.
        Attrib::Gen::aud_wp_ambiences attrib(mAmbienceKey, 0);
        const float fadedOut = mFadeOutTime / attrib.fade_out_time();
        const float fadeInTime = attrib.fade_in_time();
        mFadeInTime = fadeInTime - fadeInTime * fadedOut;
        mAmbienceState = eAmbienceState_FadeIn;
    }
}

/**
  \brief Applies the mixer outputs to the ambience voice (gain scaled by the ambience volume, pitch,
         low pass) and, during a fade, to the crossfade sound.
*/
// 0x8293BD80
#line 389
void SFXObj_Ambience::ProcessUpdate()
{
    if (mAmbienceState == eAmbienceState_None)
        return;

    float volume = (float)GetDMixOutput(kAmbienceMixOutVolume, Nicotine::DMixIO::DMX_VOL) * SFXOBJ_AMBIENCE_MIX_TO_GAIN;
    Attrib::Gen::aud_wp_ambiences attrib(mAmbienceKey, 0);
    volume = attrib.volume() * volume;

    if ((mAmbienceState == eAmbienceState_FadeIn || mAmbienceState == eAmbienceState_FadeOut) && mpCrossFade != NULL)
    {
        const int crossFadeVolume = GetDMixOutput(kAmbienceMixOutCrossFadeVolume, Nicotine::DMixIO::DMX_VOL);
        mpCrossFade->SetCommon_parms_volume(crossFadeVolume);
        mpCrossFade->SetRear_Amb_Vol(crossFadeVolume);
        mpCrossFade->CommitMemberData();
    }

    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    ambiencePlugInPtrs[kAmbienceGain]->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, volume);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    ambiencePlugInPtrs[kAmbienceResample]->SetAttribute(rw::audio::core::Resample::ATTRIBUTE_SETPITCH, (float)GetDMixOutput(kAmbienceMixOutPitch, Nicotine::DMixIO::DMX_PITCH) * SFXOBJ_AMBIENCE_MIX_TO_PITCH);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    ambiencePlugInPtrs[kAmbienceLowPass]->SetAttribute(rw::audio::core::LowPassIir2::ATTRIBUTE_SETFREQUENCY, (float)GetDMixOutput(kAmbienceMixOutLowPass, Nicotine::DMixIO::DMX_FREQ));
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
}

/**
  \brief Loads data\audio/ambienceresident.big and builds the ambience table from it: each entry's
         stream data, its stream file name (the entry name ending in 's') and its id (the first two
         characters of the name).
*/
// 0x8293C150
#line 437
void SFXObj_Ambience::LoadResidentData()
{
    AudioCore &audioCore = AudioCoreSingleton::Get();
    mpResidentData = (char *)FileLoaderSingleton::Get().SyncLoad("data\\audio/ambienceresident.big", NULL, EA::Allocator::MEM_PERM, 16, audioCore.GetAudioAllocator());
#line 440
    XCORE_ASSERT(mpResidentData != 0);

    rw::core::Big residentBig(mpResidentData, NULL);
    mNumAmbiences = residentBig.GetCount();
    mpAmbienceInfo = new (kMemCategory_Audio, "AmbienceInfo", EA::Allocator::MEM_PERM) AmbienceInfo[mNumAmbiences];

    for (int dataIndex = 0; dataIndex < mNumAmbiences; ++dataIndex)
    {
        unsigned __int64 entryOffset = 0;
        unsigned __int64 entrySize = 0;
        void *dataPtr = NULL;
        int tocIndex = 0;
        residentBig.LocateEntry(NULL, dataIndex, &entryOffset, &entrySize, &dataPtr, &tocIndex);
        mpAmbienceInfo[dataIndex].pSnr = mpResidentData + entryOffset;

        char temp[256];
        residentBig.GetName(dataIndex, temp);
        const int length = (int)strlen(temp);
#line 460
        XCORE_ASSERT(length < 32);

        // The entry is the stream header (.snr); the stream file has the same name ending in 's' (.sns).
        strcpy(&temp[length - 1], "s");
        strcpy(mpAmbienceInfo[dataIndex].filename, temp);

        // The name starts with the two-digit ambience id.
        temp[2] = 0;
        mpAmbienceInfo[dataIndex].id = atoi(temp);
    }
}

/**
  \brief Frees the resident data and the ambience table.
*/
// 0x8291B488
#line 471
void SFXObj_Ambience::PurgeResidentData()
{
    delete[] mpResidentData;
    mpResidentData = NULL;
    delete[] mpAmbienceInfo;
    mpAmbienceInfo = NULL;
    mNumAmbiences = 0;
}

} // namespace Audio
} // namespace Sk8

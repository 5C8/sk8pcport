// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_Wheels: the free-spinning wheels of the player's board in the air and in
/// manuals: a granular player (AudBoard) per case plays the wheel spin-down grain file, through one
/// rwaudiocore voice with a notch filter and a high shelf that follow the wheels' occlusion.

#include "sfxobj_wheels.hpp"

#include <stdio.h>
#include <new>

#include "EASTL/algorithm.h"
#include "audio/audioassetmanager.h"
#include "audio/audiocore.h"
#include "audio/SFXCTL/sfxctl_physics.hpp"
#include "audio/States/state_player.hpp"
#include "grainplayer/audboard.h"
#include "juice/juicehookmanager.h"
#include "rw/audio/core/plugins/highshelfiir2.h"
#include "rw/audio/core/plugins/pan2d1.h"
#include "rw/audio/core/plugins/peakingiir2.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/submix.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/voice.h"
#include "scaffold/core/memory/memcategories.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioCore, DynamicMemorySingletonTypeTraits<AudioCore> > AudioCoreSingleton;
typedef SingletonHolder<AudioAssetManager, DynamicMemorySingletonTypeTraits<AudioAssetManager> > AudioAssetManagerSingleton;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;

enum
{
    // Mixer outputs of the wheels preset.
    kWheelsMixOutAzimuth = 0,
    kWheelsMixOutVolume = 1,
    kWheelsMixOutPitch = 2,
    kWheelsMixOutReverbVolume = 3,
    kWheelsMixOutFlangeVolume = 4,      ///< flange send level (local skater only)

    // AudioAssetManager slots of the two grain files (bank eBankID_Wheels).
    kWheelsAssetAir = 0,
    kWheelsAssetManual = 1,

    // Plug-ins of the wheels voice.
    kWheelsVoiceSubMix = 0,             ///< the AudBoard grain players mix into it
    kWheelsVoiceNotch = 1,              ///< PeakingIir2
    kWheelsVoiceShelf = 2,              ///< HighShelfIir2
    kWheelsVoiceFlangeSend = 3,
    kWheelsVoiceReverbSend = 4,
    kWheelsVoicePan = 5,
    kWheelsVoiceMasterSend = 6,
    kWheelsVoiceNumPlugIns = 7,
    kWheelsVoiceChannels = 2
};

/// The default collection of aud_wheels.
#define SFXOBJ_WHEELS_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

SndBase::TypeInfo SFXObj_Wheels::s_TypeInfo = { 65568, "SFXObj_Wheels", &SndBase::s_TypeInfo, SFXObj_Wheels::CreateObject };

// 0x82919CE0
SndBase::TypeInfo *SFXObj_Wheels::GetTypeInfo() const
{
    return &SFXObj_Wheels::s_TypeInfo;
}

// 0x82919CF0
const char *SFXObj_Wheels::GetTypeName() const
{
    return SFXObj_Wheels::s_TypeInfo.typeName;
}

/**
  \brief Creates a wheels sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x82955FF8
SndBase *SFXObj_Wheels::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_Wheels *wheels = new (kMemCategory_Audio, "SFXObj_Wheels", EA::Allocator::MEM_PERM) SFXObj_Wheels;
        if (wheels != NULL)
            return wheels;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_Wheels), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_Wheels;
    }

    return NULL;
}

/**
  \brief Loads the in-air and in-manual grain files named by the wheel attributes and creates the
         wheels voice.
*/
// 0x82950AC0
SFXObj_Wheels::SFXObj_Wheels()
    : mpPlayerState(NULL),
      mpAirWheelsData(NULL),
      mpManualWheelsData(NULL),
      mpAirWheelsGrainPlayer(NULL),
      mpManualWheelsGrainPlayer(NULL),
      mbPlayingAirWheels(false),
      mAirWheelsIntensity(0.0f),
      mbPlayingManualWheels(false),
      mManualWheelsIntensity(0.0f),
      voicePlugInPtrs(NULL),
      pWheelsVoice(NULL)
{
    char fileName[256];

    mWheelsAttrib.Change(SFXOBJ_WHEELS_COLLECTION_DEFAULT);

    sprintf(fileName, "%s", mWheelsAttrib.GrainFile_Wheels_In_Air());
    mpAirWheelsData = AudioAssetManagerSingleton::Get().SyncLoad(fileName, eBankID_Wheels, kWheelsAssetAir, eAssetType_Data, 0);

    sprintf(fileName, "%s", mWheelsAttrib.GrainFile_Wheels_In_Manual());
    mpManualWheelsData = AudioAssetManagerSingleton::Get().SyncLoad(fileName, eBankID_Wheels, kWheelsAssetManual, eAssetType_Data, 0);

    CreateWheelsVoice();
}

/**
  \brief Releases the wheels voice and unloads the grain files.
*/
// 0x82950D18
SFXObj_Wheels::~SFXObj_Wheels()
{
    FreeWheelsVoice();
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Wheels, kWheelsAssetAir);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Wheels, kWheelsAssetManual);
}

/**
  \brief Frees both grain players.
*/
// 0x82919D08
void SFXObj_Wheels::Destroy()
{
    if (mpAirWheelsGrainPlayer != NULL)
    {
        delete mpAirWheelsGrainPlayer;
        mpAirWheelsGrainPlayer = NULL;
    }

    if (mpManualWheelsGrainPlayer != NULL)
    {
        delete mpManualWheelsGrainPlayer;
        mpManualWheelsGrainPlayer = NULL;
    }
}

// 0x82919DA8
void SFXObj_Wheels::Detach()
{
    Destroy();
}

// 0x82919DC0
int SFXObj_Wheels::GetController(int Index)
{
    return (Index == 0) ? 0 : -1;
}

/**
  \brief Takes psfxctl as the player physics controller when it is controller 0.
*/
// 0x82919DD0
void SFXObj_Wheels::AttachController(SFXCTL *psfxctl)
{
    if (psfxctl->GetSFX_ID() == 0)
        mpPhysicsCtrl = static_cast<SFXCTL_PlayerPhysics *>(psfxctl);
}

/**
  \brief Switches the mixer output on; the next wheel spin plays the in-air grain file.
*/
// 0x82919DF0
void SFXObj_Wheels::InitSFX()
{
    SndBase::InitSFX();
    mbPlayData1 = true;
}

// 0x82919E38
void SFXObj_Wheels::SetupSFX(CSTATE_Base *StateBase)
{
    SndBase::SetupSFX(StateBase);
    mpPlayerState = static_cast<CSTATE_Player *>(m_pStateBase);
}

/**
  \brief The mixer's azimuth output enumval, or 0 (straight ahead) when the player state does not use
         the mixer values.
*/
// 0x82919E80
int SFXObj_Wheels::GetAzimuthFromMixer(int enumval)
{
    if (mpPlayerState != NULL && mpPlayerState->UseMixerValues())
        return GetDMixOutput(enumval, Nicotine::DMixIO::DMX_AZIM);
    else
        return 0;
}

/**
  \brief The mixer's pitch output enumval; unit pitch when the player state does not use the mixer
         values, 0 without a player state.
*/
// 0x82919F08
int SFXObj_Wheels::GetPitchFromMixer(int enumval)
{
    if (mpPlayerState == NULL)
        return 0;

    if (mpPlayerState->UseMixerValues())
        return GetDMixOutput(enumval, Nicotine::DMixIO::DMX_PITCH);

    return 4096;
}

// 0x82919F98
void SFXObj_Wheels::UpdateParams(float t)
{
}

/**
  \brief Runs the in-air and in-manual wheel spins and updates the voice.
*/
// 0x82956148
void SFXObj_Wheels::ProcessUpdate()
{
    ProcessAir();
    ProcessManual();
    UpdateVoices();
}

// 0x82950E00
void SFXObj_Wheels::ProcessAir()
{
    ProcessWheels(mpPhysicsCtrl->GetInAir(), mpAirWheelsData, mpManualWheelsData, mbPlayingAirWheels, mAirWheelsIntensity, mAirWheelsDuration,
                  mpAirWheelsGrainPlayer);
}

// 0x82950E30
void SFXObj_Wheels::ProcessManual()
{
    ProcessWheels(mpPhysicsCtrl->IsManual(), mpAirWheelsData, mpManualWheelsData, mbPlayingManualWheels, mManualWheelsIntensity,
                  mManualWheelsDuration, mpManualWheelsGrainPlayer);
}

/**
  \brief Runs one wheel spin: starts a grain player when play turns on (its intensity from the board
         speed, its length from the grain file), updates it until it has played out, and frees it
         when play turns off.
  \param play         Whether the wheels spin freely (in the air, in a manual).
  \param pData        Grain file played on even spins.
  \param pData2       Grain file played on odd spins.
  \param playing      Whether this spin is running.
  \param intensity    Grain intensity of this spin.
  \param duration     Time this spin has played.
  \param grainPlayer  Grain player of this spin.
*/
// 0x82937DE8
void SFXObj_Wheels::ProcessWheels(bool play, char *pData, char *pData2, bool &playing, float &intensity, float &duration, AudBoard *&grainPlayer)
{
    if (!playing)
    {
        if (!play)
            return;

        playing = true;
        // Board speed (m/s) against the attribute's maximum (km/h).
        intensity = eastl::min_alt(1.0f, eastl::max_alt(0.0f, mpPhysicsCtrl->GetBoardSpeed() / mWheelsAttrib.MaxSpeed() * 3.6f));
        duration = 0.0f;

        // The grain player is used without a null check (binary behaviour, kept).
        grainPlayer = new (kMemCategory_Audio, "AudBoard", EA::Allocator::MEM_PERM) AudBoard;
        grainPlayer->Initialze(*voicePlugInPtrs, mbPlayData1 ? pData : pData2);
        mbPlayData1 = !mbPlayData1;

        // Faster spins play longer: the grain sustains for intensity times the file length.
        grainPlayer->mGrainParams.Reset();
        grainPlayer->mGrainParams.SustainTime = grainPlayer->FileLength * intensity - (grainPlayer->mGrainParams.FadeInTime + grainPlayer->mGrainParams.FadeOutTime);
        grainPlayer->mGrainParams.WindowSize = 0.0f;

        AudBoard::UpdateParams lParams;
        intensity = 1.0f - intensity;
        lParams.Intensity = intensity;
        lParams.Volume = (float)GetDMixOutput(kWheelsMixOutVolume, Nicotine::DMixIO::DMX_VOL) * (1.0f / 32767.0f);
        lParams.Pitch = (float)GetPitchFromMixer(kWheelsMixOutPitch) * (1.0f / 4096.0f);
        grainPlayer->Update(lParams, 0.0f);
        grainPlayer->Start();

        if (static_cast<const CSTATE_Player *>(m_pStateBase)->IsLocalSkater())
        {
            float flangeVolume = (float)GetDMixOutput(kWheelsMixOutFlangeVolume, Nicotine::DMixIO::DMX_VOL) * (1.0f / 32767.0f);
            AudioCoreSingleton::Get().GetSystemPointer()->Lock();
            voicePlugInPtrs[kWheelsVoiceFlangeSend]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, flangeVolume);
            AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
        }

        JuiceHookManagerSingleton::Get().SfxLogging("Wheels In Air");
        return;
    }

    if (!play)
    {
        if (grainPlayer != NULL)
        {
            delete grainPlayer;
            grainPlayer = NULL;
        }

        playing = false;
        return;
    }

    if (grainPlayer == NULL)
        return;

    duration += m_pStateBase->GetDeltaTime();
    if (duration >= grainPlayer->mGrainParams.SustainTime)
    {
        // Played out.
        delete grainPlayer;
        grainPlayer = NULL;
        return;
    }

    AudBoard::UpdateParams lParams;
    lParams.Intensity = intensity;
    lParams.Volume = (float)GetDMixOutput(kWheelsMixOutVolume, Nicotine::DMixIO::DMX_VOL) * (1.0f / 32767.0f);
    lParams.Pitch = (float)GetPitchFromMixer(kWheelsMixOutPitch) * (1.0f / 4096.0f);
    grainPlayer->Update(lParams, m_pStateBase->GetDeltaTime());
}

/**
  \brief Creates the wheels voice (sub mix, notch, high shelf, flange/reverb sends, panner, master
         send) and connects its sends; the flange send starts silent.
*/
// 0x82938350
void SFXObj_Wheels::CreateWheelsVoice()
{
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    rw::audio::core::PlugInDescRunTime *subMixHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::SubMix::GUID);
    rw::audio::core::PlugInDescRunTime *notchHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::PeakingIir2::GUID);
    rw::audio::core::PlugInDescRunTime *shelfHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::HighShelfIir2::GUID);
    rw::audio::core::PlugInDescRunTime *panHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Pan2D1::GUID);
    rw::audio::core::PlugInDescRunTime *sendHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Send::GUID);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    rw::audio::core::PlugInConfig voiceConfig[kWheelsVoiceNumPlugIns];
    voiceConfig[kWheelsVoiceSubMix].pConstructorParams = NULL;
    voiceConfig[kWheelsVoiceSubMix].plugInHandle = subMixHandle;
    voiceConfig[kWheelsVoiceSubMix].outputChannels = 1;
    voiceConfig[kWheelsVoiceNotch].pConstructorParams = NULL;
    voiceConfig[kWheelsVoiceNotch].plugInHandle = notchHandle;
    voiceConfig[kWheelsVoiceNotch].outputChannels = 1;
    voiceConfig[kWheelsVoiceShelf].pConstructorParams = NULL;
    voiceConfig[kWheelsVoiceShelf].plugInHandle = shelfHandle;
    voiceConfig[kWheelsVoiceShelf].outputChannels = 1;
    voiceConfig[kWheelsVoiceFlangeSend].pConstructorParams = NULL;
    voiceConfig[kWheelsVoiceFlangeSend].plugInHandle = sendHandle;
    voiceConfig[kWheelsVoiceFlangeSend].outputChannels = 1;
    voiceConfig[kWheelsVoiceReverbSend].pConstructorParams = NULL;
    voiceConfig[kWheelsVoiceReverbSend].plugInHandle = sendHandle;
    voiceConfig[kWheelsVoiceReverbSend].outputChannels = 1;
    voiceConfig[kWheelsVoicePan].pConstructorParams = NULL;
    voiceConfig[kWheelsVoicePan].plugInHandle = panHandle;
    voiceConfig[kWheelsVoicePan].outputChannels = 6;
    voiceConfig[kWheelsVoiceMasterSend].pConstructorParams = NULL;
    voiceConfig[kWheelsVoiceMasterSend].plugInHandle = sendHandle;
    voiceConfig[kWheelsVoiceMasterSend].outputChannels = 6;

    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    pWheelsVoice = rw::audio::core::Voice::CreateInstance(kWheelsVoiceChannels, kWheelsVoiceNumPlugIns, voiceConfig, &voicePlugInPtrs,
                                                          rw::audio::core::System::GetInstance());
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    rw::audio::core::Send::ConnectByPointerParams connectByPointerParams;

    connectByPointerParams.pSubMix = AudioCoreSingleton::Get().GetMasterSubMix();
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    voicePlugInPtrs[kWheelsVoiceMasterSend]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    connectByPointerParams.pSubMix = AudioCoreSingleton::Get().GetReverbSubMix();
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    voicePlugInPtrs[kWheelsVoiceReverbSend]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    connectByPointerParams.pSubMix = AudioCoreSingleton::Get().GetFlangeSubMix(0x2000);
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    voicePlugInPtrs[kWheelsVoiceFlangeSend]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    voicePlugInPtrs[kWheelsVoiceFlangeSend]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, 0.0f);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
}

/**
  \brief Releases the wheels voice.
*/
// 0x829388C8
void SFXObj_Wheels::FreeWheelsVoice()
{
    if (pWheelsVoice != NULL)
    {
        AudioCoreSingleton::Get().GetSystemPointer()->Lock();
        pWheelsVoice->Release();
        AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
        pWheelsVoice = NULL;
    }
}

/**
  \brief While a grain player runs: pans the voice by the mixer azimuth, and for the local skater sets
         the notch and shelf filters (frequency scaled by the game speed, between the wheels-toward and
         wheels-away settings by the wheels' occlusion) and the flange send; sets the reverb send.
*/
// 0x82938990
void SFXObj_Wheels::UpdateVoices()
{
    if (pWheelsVoice == NULL || (mpAirWheelsGrainPlayer == NULL && mpManualWheelsGrainPlayer == NULL))
        return;

    // Mixer azimuth (0..65536) to degrees.
    float panAngle = (float)GetAzimuthFromMixer(kWheelsMixOutAzimuth) * (360.0f / 65536.0f);
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    voicePlugInPtrs[kWheelsVoicePan]->SetAttribute(rw::audio::core::Pan2D1::ATTRIBUTE_SETPANANGLE, panAngle);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    if (static_cast<const CSTATE_Player *>(m_pStateBase)->IsLocalSkater())
    {
        float notchAway = (float)mWheelsAttrib.Notch_Frequency_Wheels_Away();
        float notchToward = (float)mWheelsAttrib.Notch_Frequency_Wheels_Toward();
        float notchGain = mWheelsAttrib.Notch_Gain();
        float notchQ = mWheelsAttrib.Notch_Q();
        float shelfFrequency = (float)mWheelsAttrib.Shelf_Frequency();
        float shelfAway = mWheelsAttrib.Shelf_Gain_Wheels_Away();
        float shelfToward = mWheelsAttrib.Shelf_Gain_Wheels_Toward();

        float gameSpeed = mpPhysicsCtrl->GetGameSpeed();
        if (gameSpeed > 1.0f)
            gameSpeed = 1.0f;
        float occlusion = mpPhysicsCtrl->GetWheelOcclusion();

        AudioCoreSingleton::Get().GetSystemPointer()->Lock();
        voicePlugInPtrs[kWheelsVoiceNotch]->SetAttribute(rw::audio::core::PeakingIir2::ATTRIBUTE_SETFREQUENCY,
                                                         (gameSpeed * notchAway - gameSpeed * notchToward) * occlusion + gameSpeed * notchToward);
        voicePlugInPtrs[kWheelsVoiceNotch]->SetAttribute(rw::audio::core::PeakingIir2::ATTRIBUTE_SETGAIN, notchGain);
        voicePlugInPtrs[kWheelsVoiceNotch]->SetAttribute(rw::audio::core::PeakingIir2::ATTRIBUTE_SETQ, notchQ);
        AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

        float flangeVolume = (float)GetDMixOutput(kWheelsMixOutFlangeVolume, Nicotine::DMixIO::DMX_VOL) * (1.0f / 32767.0f);
        AudioCoreSingleton::Get().GetSystemPointer()->Lock();
        voicePlugInPtrs[kWheelsVoiceShelf]->SetAttribute(rw::audio::core::HighShelfIir2::ATTRIBUTE_SETFREQUENCY, gameSpeed * shelfFrequency);
        voicePlugInPtrs[kWheelsVoiceShelf]->SetAttribute(rw::audio::core::HighShelfIir2::ATTRIBUTE_SETGAIN, (shelfAway - shelfToward) * occlusion + shelfToward);
        voicePlugInPtrs[kWheelsVoiceFlangeSend]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, flangeVolume);
        AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
    }

    float reverbVolume = (float)GetDMixOutput(kWheelsMixOutReverbVolume, Nicotine::DMixIO::DMX_VOL) * (1.0f / 32767.0f);
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    voicePlugInPtrs[kWheelsVoiceReverbSend]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, reverbVolume);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
}

} // namespace Audio
} // namespace Sk8

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_Master: the master mix: feeds the mixer the profile's music, effects and speech
/// volumes, midnight mode, game speed (slow and fast motion), replays, the music mode (chase and
/// challenge) and speech, and reads back the pause menu, HUD and front-end volumes.

#include "sfxobj_master.hpp"

#include <new>

#include "audio/audiosystem.h"
#include "audio/music/musicsystem.h"
#include "audio/SFXCTL/sfxctl.hpp"
#include "audio/sk8speechsystem.h"
#include "EASTL/algorithm.h"
#include "be/be.h"
#include "be/be_profile.h"
#include "presentation/presentation.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<MusicSystem, DynamicMemorySingletonTypeTraits<MusicSystem> > MusicSystemSingleton;
typedef SingletonHolder<Sk8SpeechSystem, DynamicMemorySingletonTypeTraits<Sk8SpeechSystem> > Sk8SpeechSystemSingleton;

enum
{
    kMasterSFXObjectType = 3,       ///< AudioSystem::SetSFXObject type of the master object (kMainSFXObject_Master)

    // Inputs of this object's mixer preset.
    kMasterMixInReplay = 0,             ///< full in a replay
    kMasterMixInMusicVolume = 1,        ///< the profile's volumes (0..1) scaled to the mixer range
    kMasterMixInSFXVolume = 2,
    kMasterMixInSpeechVolume = 3,
    kMasterMixInSlowMotion = 4,         ///< game speed (at least 100, at most full)
    kMasterMixInFastMotion = 5,         ///< game speed above 1, a quarter of the range per unit
    kMasterMixInMidnightMode = 6,
    kMasterMixInReplayPaused = 7,       ///< full in a replay at game speed 0
    kMasterMixInChaseMusic = 8,
    kMasterMixInChaseLevel = 9,         ///< chase music level (0, 25 or 50 percent)
    kMasterMixInChallengeMusic = 10,
    kMasterMixInMainCastSpeech = 11,
    kMasterMixInLivingWorldSpeech = 12,
    kMasterMixInBelowNormalSpeed = 13,

    // Outputs of the mixer preset (ProcessUpdate).
    kMasterMixOutHudVol = 0,
    kMasterMixOutPauseMenuVol = 1,
    kMasterMixOutFESFXVol = 2,
    kMasterMixOutPauseSpeechSliderVol = 3,
    kMasterMixOutPauseMusicSliderVol = 4,

    // Chase music levels in percent: normal, in the cool-down, in glue mode.
    kMasterChaseLevelNormal = 25,
    kMasterChaseLevelCooldown = 0,
    kMasterChaseLevelGlue = 50,

    kMasterMinSlowMotion = 100      ///< lowest slow-motion input
};

SndBase::TypeInfo SFXObj_Master::s_TypeInfo = { 48, "SFXObj_Master", &SndBase::s_TypeInfo, SFXObj_Master::CreateObject };

// 0x8291B4F0
SndBase::TypeInfo *SFXObj_Master::GetTypeInfo() const
{
    return &SFXObj_Master::s_TypeInfo;
}

// 0x8291B500
const char *SFXObj_Master::GetTypeName() const
{
    return SFXObj_Master::s_TypeInfo.typeName;
}

/**
  \brief Creates a master sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x829278B8
SndBase *SFXObj_Master::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_Master *master = new (kMemCategory_Audio, "SFXObj_Master", EA::Allocator::MEM_PERM) SFXObj_Master;
        if (master != NULL)
            return master;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_Master), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_Master;
    }

    return NULL;
}

// 0x8291B518
SFXObj_Master::SFXObj_Master()
    : mInit(0)
    , mMasterMusicVol(-1)
    , mMasterSFXVol(-1)
    , mMasterSpeechVol(-1)
    , mPauseSpeechSliderVol(0)
    , mPauseMusicSliderVol(0)
{
}

// 0x8293C408
SFXObj_Master::~SFXObj_Master()
{
    AudioSystemSingleton::Get().SetSFXObject(NULL, eMM_MAIN, kMasterSFXObjectType);
}

/**
  \brief The master object has no controllers.
*/
// 0x8291B590
int SFXObj_Master::GetController(int Index)
{
    return -1;
}

// 0x8291B5A0
void SFXObj_Master::AttachController(SFXCTL *psfxctl)
{
}

/**
  \brief Switches the mixer output on and registers the object with the audio system.
*/
// 0x8293C4C0
void SFXObj_Master::InitSFX()
{
    SndBase::InitSFX();
    AudioSystemSingleton::Get().SetSFXObject(this, eMM_MAIN, kMasterSFXObjectType);
}

/**
  \brief Feeds the mixer the master inputs (see the kMasterMixIn* enumerators).
  \param t  Time since the last update (unused).
*/
// 0x8293C578
void SFXObj_Master::UpdateParams(float t)
{
    if (Sk8::Presentation::Get() != NULL && Sk8::Presentation::Get()->IsInReplay())
        Set3DMix_Input(kMasterMixInReplay, kDMixInputMax);
    else
        Set3DMix_Input(kMasterMixInReplay, 0);

    // The options volumes (0..1) of the profile.
    Sk8::BE::ProfileBackEnd *profile = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));

    mMasterMusicVol = (int)(profile->GetMusicVolume() * 32767.0f);
    SetDMIX_Input(kMasterMixInMusicVolume, mMasterMusicVol);

    mMasterSFXVol = (int)(profile->GetSFXVolume() * 32767.0f);
    SetDMIX_Input(kMasterMixInSFXVolume, mMasterSFXVol);

    mMasterSpeechVol = (int)(profile->GetDialogueVolume() * 32767.0f);
    SetDMIX_Input(kMasterMixInSpeechVolume, mMasterSpeechVol);

    mMidnightMode = profile->GetVolumeMode() == Sk8::BE::eVolumeMode_Midnight;
    if (mMidnightMode)
        Set3DMix_Input(kMasterMixInMidnightMode, kDMixInputMax);
    else
        Set3DMix_Input(kMasterMixInMidnightMode, 0);

    float gameSpeed = 1.0f;
    if (Sk8::Presentation::Get() != NULL)
        gameSpeed = Sk8::Presentation::Get()->GetAudioPresentation().GetGameSpeed();

    int slowMotionInput = (int)eastl::min_alt(32767.0f, eastl::max_alt((float)kMasterMinSlowMotion, gameSpeed * 32767.0f));

    int fastMotionInput = 0;
    if (gameSpeed > 1.0f)
    {
        fastMotionInput = (int)eastl::min_alt(32767.0f, eastl::max_alt(0.0f, (gameSpeed - 1.0f) * 8191.75f));
    }

    SetDMIX_Input(kMasterMixInSlowMotion, slowMotionInput);
    SetDMIX_Input(kMasterMixInFastMotion, fastMotionInput);

    if (gameSpeed < 1.0f)
        Set3DMix_Input(kMasterMixInBelowNormalSpeed, kDMixInputMax);
    else
        Set3DMix_Input(kMasterMixInBelowNormalSpeed, 0);

    if (Sk8::Presentation::Get() != NULL && Sk8::Presentation::Get()->IsInReplay() && gameSpeed == 0.0f)
        Set3DMix_Input(kMasterMixInReplayPaused, kDMixInputMax);
    else
        Set3DMix_Input(kMasterMixInReplayPaused, 0);

    MusicSystem::MusicState musicState = MusicSystemSingleton::Get().GetCurrentState();
    if (musicState.mMode == MusicSystem::MUSIC_CHASE)
    {
        Set3DMix_Input(kMasterMixInChaseMusic, kDMixInputMax);

        int chaseLevel = kMasterChaseLevelNormal;
        if (musicState.mStateData.chase.cooldown)
            chaseLevel = kMasterChaseLevelCooldown;
        if (musicState.mStateData.chase.gluemode)
            chaseLevel = kMasterChaseLevelGlue;
        float chaseVolume = (float)chaseLevel * 0.02f;     // percent to 0..1
        SetDMIX_Input(kMasterMixInChaseLevel, (int)(chaseVolume * 32767.0f));
    }
    else
    {
        Set3DMix_Input(kMasterMixInChaseMusic, 0);
        Set3DMix_Input(kMasterMixInChaseLevel, 0);
    }

    if (musicState.mMode == MusicSystem::MUSIC_CHALLENGE)
        Set3DMix_Input(kMasterMixInChallengeMusic, kDMixInputMax);
    else
        Set3DMix_Input(kMasterMixInChallengeMusic, 0);

    if (Sk8SpeechSystemSingleton::Get().IsPlayingSpeechOnChannel(eSpeechChannel_Living_World))
        Set3DMix_Input(kMasterMixInLivingWorldSpeech, kDMixInputMax);
    else
        Set3DMix_Input(kMasterMixInLivingWorldSpeech, 0);

    if (Sk8SpeechSystemSingleton::Get().IsPlayingSpeechOnChannel(eSpeechChannel_Main_Cast))
        Set3DMix_Input(kMasterMixInMainCastSpeech, kDMixInputMax);
    else
        Set3DMix_Input(kMasterMixInMainCastSpeech, 0);
}

/**
  \brief Reads the pause menu, HUD, front-end and pause-menu slider volumes from the mixer.
*/
// 0x8291B5A8
void SFXObj_Master::ProcessUpdate()
{
    mPauseMenuVol = GetDMixOutput(kMasterMixOutPauseMenuVol, Nicotine::DMixIO::DMX_VOL);
    mHudVol = GetDMixOutput(kMasterMixOutHudVol, Nicotine::DMixIO::DMX_VOL);
    mFESFXVol = GetDMixOutput(kMasterMixOutFESFXVol, Nicotine::DMixIO::DMX_VOL);
    mPauseSpeechSliderVol = GetDMixOutput(kMasterMixOutPauseSpeechSliderVol, Nicotine::DMixIO::DMX_VOL);
    mPauseMusicSliderVol = GetDMixOutput(kMasterMixOutPauseMusicSliderVol, Nicotine::DMixIO::DMX_VOL);
}

} // namespace Audio
} // namespace Sk8

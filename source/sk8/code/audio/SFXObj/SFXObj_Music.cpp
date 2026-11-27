// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_Music: the music's sound object. It feeds the music mixer preset (music volume
/// zones, fun meter, music state, film replay) and keeps the volumes, filters and 3D values the
/// music system plays with.

#include "SFXObj_Music.hpp"

#include <new>

#include "audio/audiosystem.h"
#include "audio/emittersystem.h"
#include "audio/music/musicsystem.h"
#include "audio/SFXCTL/sfxctl_musicpos.hpp"
#include "coreallocator/icoreallocator.h"
#include "presentation/presentation.h"
#include "presentation/visualdirector/vdpresentationstate.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<MusicSystem, DynamicMemorySingletonTypeTraits<MusicSystem> > MusicSystemSingleton;

enum
{
    kMusicSFXObjectType = 2,            ///< AudioSystem::SetSFXObject type of the music (kMainSFXObject_Music)

    // Inputs of the music mixer preset.
    kMusicMixInVolumeDistance = 0,      ///< distance into the current music volume (0..1 scaled to 0..kDMixInputMax)
    kMusicMixInInInnerSphere = 1,       ///< at distance 0 of the current music volume
    kMusicMixInWasInInnerSphere = 2,    ///< has reached the inner sphere since entering music volumes
    kMusicMixInRockStar = 3,            ///< fun meter above kMusicRockStarFunMeter
    kMusicMixInGameMusicDisabled = 4,
    kMusicMixInMusicPlaying = 5,
    kMusicMixInRockStarLevel = 6,       ///< fun meter from kMusicFunMeterLow to kMusicFunMeterHigh scaled to 0..kDMixInputMax
    kMusicMixInFilmReplayChallenge = 7,

    // Outputs of the music mixer preset: per eMusicVolType a volume and a low-pass filter, and the azimuth.
    kMusicMixOutAzimuth = 0,
    kMusicMixOutVolChase = 1,
    kMusicMixOutVolRace = 2,
    kMusicMixOutVolContest = 3,
    kMusicMixOutVolDJ = 4,
    kMusicMixOutVolSkatePark = 5,
    kMusicMixOutVolGarageBand = 6,
    kMusicMixOutVolFrontEnd = 7,
    kMusicMixOutVolMusicPlayer = 8,
    kMusicMixOutLPFChase = 9,
    kMusicMixOutLPFRace = 10,
    kMusicMixOutLPFContest = 11,
    kMusicMixOutLPFDJ = 12,
    kMusicMixOutLPFSkatePark = 13,
    kMusicMixOutLPFGarageBand = 14,
    kMusicMixOutLPFFrontEnd = 15,
    kMusicMixOutLPFMusicPlayer = 16,
    kMusicMixOutVolSkateShop = 17,
    kMusicMixOutLPFSkateShop = 18,
    kMusicMixOutVolFilmReplay = 19,
    kMusicMixOutLPFFilmReplay = 20,

    // Inputs of the music position controller (SFXCTL_3DObjPos) read back for the music system.
    kMusicPosMixInCameraDistance = 1,
    kMusicPosMixInTwist = 10
};

/// Fun meter range mapped onto the rock star level input (kMusicMixInRockStarLevel).
#define MUSIC_FUN_METER_LOW 0.3f
#define MUSIC_FUN_METER_HIGH 0.92f
/// kDMixInputMax / (MUSIC_FUN_METER_HIGH - MUSIC_FUN_METER_LOW), rounded.
#define MUSIC_ROCK_STAR_LEVEL_SCALE 52850.0f

#line 24
SndBase::TypeInfo SFXObj_Music::s_TypeInfo = { 32, "SFXObj_Music", &SndBase::s_TypeInfo, SFXObj_Music::CreateObject };

// 0x8291A908
#line 24
SndBase::TypeInfo *SFXObj_Music::GetTypeInfo() const
{
    return &SFXObj_Music::s_TypeInfo;
}

// 0x8291A918
#line 24
const char *SFXObj_Music::GetTypeName() const
{
    return SFXObj_Music::s_TypeInfo.typeName;
}

/**
  \brief Creates a music sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x829273D0
#line 24
SndBase *SFXObj_Music::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_Music *object = new (kMemCategory_Audio, "SFXObj_Music", EA::Allocator::MEM_PERM) SFXObj_Music;
        if (object != NULL)
            return object;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_Music), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_Music;
    }

    return NULL;
}

// 0x8291A930
#line 31
SFXObj_Music::SFXObj_Music() : mAzi(0), mTwist(0), mDist(0), mpMusicPosition(NULL), mbWasInInnerSphere(false)
{
    for (int i = 0; i < eMusicVolType_Max; ++i)
    {
        mVol[i] = 0;
        mLPF[i] = 0;
    }
}

/**
  \brief Unregisters the music object from the audio system.
*/
// 0x8293A238
#line 40
SFXObj_Music::~SFXObj_Music()
{
    AudioSystemSingleton::Get().SetSFXObject(NULL, eMM_MAIN, kMusicSFXObjectType);
}

/**
  \brief The SFX id of controller Index: controller 0 is the music position.
*/
// 0x8291A9C8
#line 45
int SFXObj_Music::GetController(int Index)
{
    return (Index == 0) ? 0 : -1;
}

/**
  \brief Takes psfxctl as the music position controller when it is controller 0.
*/
// 0x8291A9D8
#line 55
void SFXObj_Music::AttachController(SFXCTL *psfxctl)
{
    if (psfxctl->GetSFX_ID() == 0)
        mpMusicPosition = static_cast<SFXCTL_MusicPos *>(psfxctl);
}

/**
  \brief Switches the mixer output on and registers the music object with the audio system.
*/
// 0x8293A2F0
#line 66
void SFXObj_Music::InitSFX()
{
    SndBase::InitSFX();
    AudioSystemSingleton::Get().SetSFXObject(this, eMM_MAIN, kMusicSFXObjectType);
}

/**
  \brief Passes the direction the music plays from to the position controller.
*/
// 0x8291A9F8
#line 74
void SFXObj_Music::AssignDirectionVector(const rw::math::vpu::Vector3 *pV3ObjDir)
{
    if (mpMusicPosition != NULL)
        mpMusicPosition->AssignDirectionVector(pV3ObjDir);
}

/**
  \brief Passes the position the music plays from to the position controller.
*/
// 0x8291AA28
#line 81
void SFXObj_Music::AssignPositionVector(rw::math::vpu::Vector3 *pV3ObjDir)
{
    if (mpMusicPosition != NULL)
        mpMusicPosition->AssignPositionVector(pV3ObjDir);
}

/**
  \brief Sets the music mixer inputs: where the listener is in the current music volume, the fun
         meter (rock star), whether game music is disabled or playing, and the film replay challenge.
  \param t  Frame time (unused).
*/
// 0x8293A3A8
#line 87
void SFXObj_Music::UpdateParams(float t)
{
    EmitterSystem *emitterSystem = AudioSystemSingleton::Get().GetEmitterSystem();
    bool inMusicVolume = false;
    if (emitterSystem != NULL)
    {
        tMusicVolumeInfo *musicVolume = emitterSystem->GetCurrentMusicVolume();
        if (musicVolume != NULL)
        {
            inMusicVolume = true;
            SetDMIX_Input(kMusicMixInVolumeDistance, (int)(musicVolume->distance * 32767.0f));

            // Distance 0 is the inner sphere; once reached it stays set until the music volumes are left.
            if (musicVolume->distance == 0.0f)
            {
                Set3DMix_Input(kMusicMixInInInnerSphere, kDMixInputMax);
                mbWasInInnerSphere = true;
            }
            else
            {
                Set3DMix_Input(kMusicMixInInInnerSphere, 0);
            }
        }
    }

    if (!inMusicVolume)
    {
        Set3DMix_Input(kMusicMixInVolumeDistance, kDMixInputMax);
        Set3DMix_Input(kMusicMixInInInnerSphere, 0);
        mbWasInInnerSphere = false;
    }

    if (mbWasInInnerSphere)
        Set3DMix_Input(kMusicMixInWasInInnerSphere, kDMixInputMax);
    else
        Set3DMix_Input(kMusicMixInWasInInnerSphere, 0);

    // The fun meter compare is against a double constant (as in the binary).
    int rockStar = 0;
    if (Sk8::Presentation::Get() != NULL && Sk8::Presentation::Get()->GetVisualDirectorPresentation().GetPresState()->GetVDReaderData().fFunMeter > 0.92)
        rockStar = kDMixInputMax;
    SetDMIX_Input(kMusicMixInRockStar, rockStar);

    int rockStarLevel = 0;
    if (Sk8::Presentation::Get() != NULL)
    {
        float funMeter = Sk8::Presentation::Get()->GetVisualDirectorPresentation().GetPresState()->GetVDReaderData().fFunMeter;
        if (funMeter > MUSIC_FUN_METER_LOW)
        {
            if (funMeter >= MUSIC_FUN_METER_HIGH)
            {
                rockStarLevel = kDMixInputMax;
            }
            else
            {
                rockStarLevel = (int)((funMeter - MUSIC_FUN_METER_LOW) * MUSIC_ROCK_STAR_LEVEL_SCALE);
#line 158
                XCORE_ASSERT(rockStarLevel >= 0 && rockStarLevel <= 32767);
            }
        }
    }
    SetDMIX_Input(kMusicMixInRockStarLevel, rockStarLevel);

    int gameMusicDisabled = 0;
    if (MusicSystemSingleton::Get().GameMusicDisabled())
        gameMusicDisabled = kDMixInputMax;
    SetDMIX_Input(kMusicMixInGameMusicDisabled, gameMusicDisabled);

    int musicPlaying = 0;
    if (MusicSystemSingleton::Get().IsMusicPlaying())
        musicPlaying = kDMixInputMax;
    SetDMIX_Input(kMusicMixInMusicPlaying, musicPlaying);

    if (AudioSystemSingleton::Get().GetInFilmChallengeReplay())
        Set3DMix_Input(kMusicMixInFilmReplayChallenge, kDMixInputMax);
    else
        Set3DMix_Input(kMusicMixInFilmReplayChallenge, 0);
}

/**
  \brief Reads the music mix outputs (per music type volume and low-pass filter, azimuth) and the
         distance and twist of the music position controller.
*/
// 0x8291AA58
#line 179
void SFXObj_Music::ProcessUpdate()
{
    mVol[eMusicVolType_Chase] = GetDMixOutput(kMusicMixOutVolChase, Nicotine::DMixIO::DMX_VOL);
    mVol[eMusicVolType_Race] = GetDMixOutput(kMusicMixOutVolRace, Nicotine::DMixIO::DMX_VOL);
    mVol[eMusicVolType_Contest] = GetDMixOutput(kMusicMixOutVolContest, Nicotine::DMixIO::DMX_VOL);
    mVol[eMusicVolType_DJ] = GetDMixOutput(kMusicMixOutVolDJ, Nicotine::DMixIO::DMX_VOL);
    mVol[eMusicVolType_SkatePark] = GetDMixOutput(kMusicMixOutVolSkatePark, Nicotine::DMixIO::DMX_VOL);
    mVol[eMusicVolType_GarageBand] = GetDMixOutput(kMusicMixOutVolGarageBand, Nicotine::DMixIO::DMX_VOL);
    mVol[eMusicVolType_FrontEnd] = GetDMixOutput(kMusicMixOutVolFrontEnd, Nicotine::DMixIO::DMX_VOL);
    mVol[eMusicVolType_MusicPlayer] = GetDMixOutput(kMusicMixOutVolMusicPlayer, Nicotine::DMixIO::DMX_VOL);
    mVol[eMusicVolType_SkateShop] = GetDMixOutput(kMusicMixOutVolSkateShop, Nicotine::DMixIO::DMX_VOL);
    mVol[eMusicVolType_FilmReplay] = GetDMixOutput(kMusicMixOutVolFilmReplay, Nicotine::DMixIO::DMX_VOL);

    mAzi = GetDMixOutput(kMusicMixOutAzimuth, Nicotine::DMixIO::DMX_AZIM);
    mDist = mpMusicPosition->GetDMIX_InputValue(kMusicPosMixInCameraDistance);
    mTwist = mpMusicPosition->GetDMIX_InputValue(kMusicPosMixInTwist);

    mLPF[eMusicVolType_Chase] = GetDMixOutput(kMusicMixOutLPFChase, Nicotine::DMixIO::DMX_FREQ);
    mLPF[eMusicVolType_Race] = GetDMixOutput(kMusicMixOutLPFRace, Nicotine::DMixIO::DMX_FREQ);
    mLPF[eMusicVolType_Contest] = GetDMixOutput(kMusicMixOutLPFContest, Nicotine::DMixIO::DMX_FREQ);
    mLPF[eMusicVolType_DJ] = GetDMixOutput(kMusicMixOutLPFDJ, Nicotine::DMixIO::DMX_FREQ);
    mLPF[eMusicVolType_SkatePark] = GetDMixOutput(kMusicMixOutLPFSkatePark, Nicotine::DMixIO::DMX_FREQ);
    mLPF[eMusicVolType_GarageBand] = GetDMixOutput(kMusicMixOutLPFGarageBand, Nicotine::DMixIO::DMX_FREQ);
    mLPF[eMusicVolType_FrontEnd] = GetDMixOutput(kMusicMixOutLPFFrontEnd, Nicotine::DMixIO::DMX_FREQ);
    mLPF[eMusicVolType_MusicPlayer] = GetDMixOutput(kMusicMixOutLPFMusicPlayer, Nicotine::DMixIO::DMX_FREQ);
    mLPF[eMusicVolType_SkateShop] = GetDMixOutput(kMusicMixOutLPFSkateShop, Nicotine::DMixIO::DMX_FREQ);
    mLPF[eMusicVolType_FilmReplay] = GetDMixOutput(kMusicMixOutLPFFilmReplay, Nicotine::DMixIO::DMX_FREQ);
}

} // namespace Audio
} // namespace Sk8

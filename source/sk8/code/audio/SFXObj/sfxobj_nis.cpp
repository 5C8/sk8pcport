// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_NIS: the NIS (non-interactive sequence) mix: tells the mixer which kind of scene
/// plays, whether a movie paused the game or a load runs, and reads back the volumes the speech and
/// music systems use during scenes.

#include "sfxobj_nis.hpp"

#include <new>

#include "audio/audiosystem.h"
#include "audio/SFXCTL/sfxctl.hpp"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;

enum
{
    kNISSFXObjectType = 7,          ///< AudioSystem::SetSFXObject type of the NIS object (kMainSFXObject_NIS)

    // Inputs of this object's mixer preset: full while that kind of scene plays (or the game state
    // holds), else 0.
    kNISMixInOtherScene = 0,
    kNISMixInPausedForMovie = 1,
    kNISMixInFlythrough = 2,
    kNISMixInTutorial = 3,
    kNISMixInProIntro = 4,
    kNISMixInSpotIntro = 5,
    kNISMixInSpotOutro = 6,
    kNISMixInLoading = 7,

    // Outputs of the mixer preset (ProcessUpdate).
    kNISMixOutScriptedSpeechVol = 0,
    kNISMixOutOtherNISVol = 1,
    kNISMixOutFlythroughVol = 2,
    kNISMixOutTutorialVol = 3,
    kNISMixOutProIntroVol = 4,
    kNISMixOutSpotIntroVol = 5,
    kNISMixOutSpotOutroVol = 6,
    kNISMixOutPhotographerVol = 7,
    kNISMixOutCellPhoneVol = 8,
    kNISMixOutProVol = 9,
    kNISMixOutScriptedSpeechPitch = 10
};

SndBase::TypeInfo SFXObj_NIS::s_TypeInfo = { 112, "SFXObj_NIS", &SndBase::s_TypeInfo, SFXObj_NIS::CreateObject };

// 0x82921C28
SndBase::TypeInfo *SFXObj_NIS::GetTypeInfo() const
{
    return &SFXObj_NIS::s_TypeInfo;
}

// 0x82921C38
const char *SFXObj_NIS::GetTypeName() const
{
    return SFXObj_NIS::s_TypeInfo.typeName;
}

/**
  \brief Creates a NIS sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x82928C98
SndBase *SFXObj_NIS::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_NIS *nis = new (kMemCategory_Audio, "SFXObj_NIS", EA::Allocator::MEM_PERM) SFXObj_NIS;
        if (nis != NULL)
            return nis;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_NIS), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_NIS;
    }

    return NULL;
}

// 0x82921C50
SFXObj_NIS::SFXObj_NIS()
{
}

// 0x82947C20
SFXObj_NIS::~SFXObj_NIS()
{
    AudioSystemSingleton::Get().SetSFXObject(NULL, eMM_MAIN, kNISSFXObjectType);
}

/**
  \brief The NIS object has no controllers.
*/
// 0x82921CA0
int SFXObj_NIS::GetController(int Index)
{
    return -1;
}

// 0x82921CB0
void SFXObj_NIS::AttachController(SFXCTL *psfxctl)
{
}

/**
  \brief Switches the mixer output on and registers the object with the audio system.
*/
// 0x82947CD8
void SFXObj_NIS::InitSFX()
{
    SndBase::InitSFX();
    AudioSystemSingleton::Get().SetSFXObject(this, eMM_MAIN, kNISSFXObjectType);
}

/**
  \brief Sets the mixer's scene input of the scene that plays (all others 0), and the movie pause and
         loading inputs.
  \param t  Time since the last update (unused).
*/
// 0x82947D90
void SFXObj_NIS::UpdateParams(float t)
{
    Set3DMix_Input(kNISMixInOtherScene, 0);
    Set3DMix_Input(kNISMixInFlythrough, 0);
    Set3DMix_Input(kNISMixInTutorial, 0);
    Set3DMix_Input(kNISMixInProIntro, 0);
    Set3DMix_Input(kNISMixInSpotIntro, 0);
    Set3DMix_Input(kNISMixInSpotOutro, 0);

    Sk8::Scene::eSceneType sceneType = AudioSystemSingleton::Get().GetCurrentSceneType();
    if (sceneType != Sk8::Scene::SCENE_TYPE_NONE)
    {
        switch (sceneType)
        {
            case Sk8::Scene::SCENE_TYPE_FLYTHROUGH:
                Set3DMix_Input(kNISMixInFlythrough, kDMixInputMax);
                break;

            case Sk8::Scene::SCENE_TYPE_SPOT_INTRO:
                Set3DMix_Input(kNISMixInSpotIntro, kDMixInputMax);
                break;

            case Sk8::Scene::SCENE_TYPE_SPOT_OUTRO:
                Set3DMix_Input(kNISMixInSpotOutro, kDMixInputMax);
                break;

            case Sk8::Scene::SCENE_TYPE_PRO_INTRO:
                Set3DMix_Input(kNISMixInProIntro, kDMixInputMax);
                break;

            case Sk8::Scene::SCENE_TYPE_TUTORIAL_INTRO:
            case Sk8::Scene::SCENE_TYPE_TUTORIAL_OUTRO_SUCCESS:
            case Sk8::Scene::SCENE_TYPE_TUTORIAL_OUTRO_FAILURE:
                Set3DMix_Input(kNISMixInTutorial, kDMixInputMax);
                break;

            default:
                Set3DMix_Input(kNISMixInOtherScene, kDMixInputMax);
                break;
        }
    }

    SetDMIX_Input(kNISMixInPausedForMovie, AudioSystemSingleton::Get().IsPausedForMovie() ? kDMixInputMax : 0);
    SetDMIX_Input(kNISMixInLoading, AudioSystemSingleton::Get().IsLoading() ? kDMixInputMax : 0);
}

/**
  \brief Reads the scene volumes and the scripted speech pitch from the mixer.
*/
// 0x82921CB8
void SFXObj_NIS::ProcessUpdate()
{
    mScriptedSpeechVol = GetDMixOutput(kNISMixOutScriptedSpeechVol, Nicotine::DMixIO::DMX_VOL);
    mScriptedSpeechPitch = GetPitchFromMixer(kNISMixOutScriptedSpeechPitch);
    mOtherNISVol = GetDMixOutput(kNISMixOutOtherNISVol, Nicotine::DMixIO::DMX_VOL);
    mFlythroughVol = GetDMixOutput(kNISMixOutFlythroughVol, Nicotine::DMixIO::DMX_VOL);
    mTutorialVol = GetDMixOutput(kNISMixOutTutorialVol, Nicotine::DMixIO::DMX_VOL);
    mProIntroVol = GetDMixOutput(kNISMixOutProIntroVol, Nicotine::DMixIO::DMX_VOL);
    mNisSpotIntro = GetDMixOutput(kNISMixOutSpotIntroVol, Nicotine::DMixIO::DMX_VOL);
    mNisSpotOutro = GetDMixOutput(kNISMixOutSpotOutroVol, Nicotine::DMixIO::DMX_VOL);
    mNisPhotographerVol = GetDMixOutput(kNISMixOutPhotographerVol, Nicotine::DMixIO::DMX_VOL);
    mCellPhoneVol = GetDMixOutput(kNISMixOutCellPhoneVol, Nicotine::DMixIO::DMX_VOL);
    mNISProVol = GetDMixOutput(kNISMixOutProVol, Nicotine::DMixIO::DMX_VOL);
}

/**
  \brief The volume of the scene that plays (the other-NIS volume outside one or for other scenes).
*/
// 0x82948188
int SFXObj_NIS::GetNISVol()
{
    int volume = mOtherNISVol;

    Sk8::Scene::eSceneType sceneType = AudioSystemSingleton::Get().GetCurrentSceneType();
    if (sceneType != Sk8::Scene::SCENE_TYPE_NONE)
    {
        switch (sceneType)
        {
            case Sk8::Scene::SCENE_TYPE_FLYTHROUGH:
                volume = mFlythroughVol;
                break;

            case Sk8::Scene::SCENE_TYPE_SPOT_INTRO:
                volume = mNisSpotIntro;
                break;

            case Sk8::Scene::SCENE_TYPE_SPOT_OUTRO:
                volume = mNisSpotOutro;
                break;

            case Sk8::Scene::SCENE_TYPE_PRO_INTRO:
                volume = mProIntroVol;
                break;

            case Sk8::Scene::SCENE_TYPE_TUTORIAL_INTRO:
            case Sk8::Scene::SCENE_TYPE_TUTORIAL_OUTRO_SUCCESS:
            case Sk8::Scene::SCENE_TYPE_TUTORIAL_OUTRO_FAILURE:
                volume = mTutorialVol;
                break;

            default:
                break;
        }
    }

    return volume;
}

} // namespace Audio
} // namespace Sk8

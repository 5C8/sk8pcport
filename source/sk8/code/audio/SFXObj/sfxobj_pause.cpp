// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_Pause: drives the mixer's pause inputs: which menu is up while the simulation
/// is paused (pause menu, backpack or another menu), so the mixer can duck and filter game audio.

#include "sfxobj_pause.hpp"

#include <new>

#include "audio/audiocore.h"
#include "audio/audiosystem.h"
#include "audio/emittersystem.h"
#include "audio/SFXCTL/sfxctl.hpp"
#include "main/pauseman.h"
#include "presentation/presentation.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<AudioCore, DynamicMemorySingletonTypeTraits<AudioCore> > AudioCoreSingleton;
typedef SingletonHolder<Sk8::PauseMan, DynamicMemorySingletonTypeTraits<Sk8::PauseMan> > PauseManSingleton;

enum
{
    kPauseSFXObjectType = 8,        ///< AudioSystem::SetSFXObject type of the pause object (kMainSFXObject_Pause)

    // Inputs of this object's mixer preset: full while that menu is up in a pause, else 0.
    kPauseMixInPauseMenu = 0,
    kPauseMixInBackpack = 1,
    kPauseMixInOtherMenu = 2
};

SndBase::TypeInfo SFXObj_Pause::s_TypeInfo = { 128, "SFXObj_Pause", &SndBase::s_TypeInfo, SFXObj_Pause::CreateObject };

// 0x82921E38
SndBase::TypeInfo *SFXObj_Pause::GetTypeInfo() const
{
    return &SFXObj_Pause::s_TypeInfo;
}

// 0x82921E48
const char *SFXObj_Pause::GetTypeName() const
{
    return SFXObj_Pause::s_TypeInfo.typeName;
}

/**
  \brief Creates a pause sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x82928DB0
SndBase *SFXObj_Pause::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_Pause *pause = new (kMemCategory_Audio, "SFXObj_Pause", EA::Allocator::MEM_PERM) SFXObj_Pause;
        if (pause != NULL)
            return pause;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_Pause), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_Pause;
    }

    return NULL;
}

// 0x82921E60
SFXObj_Pause::SFXObj_Pause()
    : mbIgnoreFirstOther(true)
    , mFilmReplayFinished(false)
{
}

// 0x829482D0
SFXObj_Pause::~SFXObj_Pause()
{
    AudioSystemSingleton::Get().SetSFXObject(NULL, eMM_MAIN, kPauseSFXObjectType);
}

/**
  \brief The pause object has no controllers.
*/
// 0x82921EC0
int SFXObj_Pause::GetController(int Index)
{
    return -1;
}

// 0x82921ED0
void SFXObj_Pause::AttachController(SFXCTL *psfxctl)
{
}

/**
  \brief Switches the mixer output on and registers the object with the audio system.
*/
// 0x82948388
void SFXObj_Pause::InitSFX()
{
    SndBase::InitSFX();
    AudioSystemSingleton::Get().SetSFXObject(this, eMM_MAIN, kPauseSFXObjectType);
}

/**
  \brief Sets the mixer's pause inputs. The game counts as paused while the simulation is paused
         outside a NIS, a load and a sample capture (in a replay only once the film replay finished);
         then the input of the menu that is up goes full. Without a pause, or in dynamic emitter
         mode, all are 0. The first other menu after a pause is ignored.
  \param t  Time since the last update (unused).
*/
// 0x82948440
void SFXObj_Pause::UpdateParams(float t)
{
    Sk8::Scene::eSceneType sceneType = AudioSystemSingleton::Get().GetCurrentSceneType();
    int paused = 0;
    int pauseMenu = 0;
    int backpack = 0;
    int otherMenu = 0;

    if (PauseManSingleton::IsValid() && Sk8::Presentation::Get() != NULL)
    {
        if (!Sk8::Presentation::Get()->IsInReplay())
            mFilmReplayFinished = false;

        bool replayFinished = mFilmReplayFinished && !AudioSystemSingleton::Get().InReplayMode();

        if (PauseManSingleton::Get().IsPaused(kPAUSE_FLAG_SIM) &&
            (!Sk8::Presentation::Get()->IsInReplay() || replayFinished) &&
            !AudioCoreSingleton::Get().IsInSampleCapture() &&
            sceneType == Sk8::Scene::SCENE_TYPE_NONE &&
            !AudioSystemSingleton::Get().IsLoading())
        {
            paused = kDMixInputMax;
        }
    }

    AudioSystem &audioSystem = AudioSystemSingleton::Get();
    EmitterSystem *emitterSystem = audioSystem.GetEmitterSystem();
    if ((emitterSystem != NULL && emitterSystem->InDynamicMode()) || paused == 0)
    {
        mbIgnoreFirstOther = true;
    }
    else if (audioSystem.GetCurrentMenu() == eCurrentMenu_Pause)
    {
        pauseMenu = kDMixInputMax;
    }
    else if (audioSystem.GetCurrentMenu() == eCurrentMenu_Backpack)
    {
        backpack = kDMixInputMax;
    }
    else if (mbIgnoreFirstOther)
    {
        mbIgnoreFirstOther = false;
    }
    else
    {
        otherMenu = kDMixInputMax;
    }

    SetDMIX_Input(kPauseMixInPauseMenu, pauseMenu);
    SetDMIX_Input(kPauseMixInBackpack, backpack);
    SetDMIX_Input(kPauseMixInOtherMenu, otherMenu);
}

// 0x82921ED8
void SFXObj_Pause::ProcessUpdate()
{
}

/**
  \brief Called when a film replay finished playing: a pause in the replay counts again.
*/
// 0x82921EE0
void SFXObj_Pause::FilmReplayFinished()
{
    mFilmReplayFinished = true;
}

} // namespace Audio
} // namespace Sk8

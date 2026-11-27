// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_Speech: tells the mixer which kinds of speech play (photographer, security,
/// scripted speech, pro voice-over, living-world pros, shop talk), so it can duck the other sounds.

#include "sfxobj_speech.hpp"

#include <new>

#include "audio/SFXCTL/sfxctl.hpp"
#include "audio/sk8speechsystem.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<Sk8SpeechSystem, DynamicMemorySingletonTypeTraits<Sk8SpeechSystem> > Sk8SpeechSystemSingleton;

enum
{
    // Inputs of this object's mixer preset: full while that speech plays, else 0.
    kSpeechMixInPhotographer = 0,
    kSpeechMixInSecurity = 1,
    kSpeechMixInScripted = 2,
    kSpeechMixInProVo = 3,
    kSpeechMixInLivingWorldPro = 4,
    kSpeechMixInShopTalk = 5
};

SndBase::TypeInfo SFXObj_Speech::s_TypeInfo = { 144, "SFXObj_Speech", &SndBase::s_TypeInfo, SFXObj_Speech::CreateObject };

// 0x82921EF0
SndBase::TypeInfo *SFXObj_Speech::GetTypeInfo() const
{
    return &SFXObj_Speech::s_TypeInfo;
}

// 0x82921F00
const char *SFXObj_Speech::GetTypeName() const
{
    return SFXObj_Speech::s_TypeInfo.typeName;
}

/**
  \brief Creates a speech sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x82928EF0
SndBase *SFXObj_Speech::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_Speech *speech = new (kMemCategory_Audio, "SFXObj_Speech", EA::Allocator::MEM_PERM) SFXObj_Speech;
        if (speech != NULL)
            return speech;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_Speech), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_Speech;
    }

    return NULL;
}

// 0x82921F18
SFXObj_Speech::SFXObj_Speech()
{
}

// 0x82921F68
SFXObj_Speech::~SFXObj_Speech()
{
}

/**
  \brief The speech object has no controllers.
*/
// 0x82921F80
int SFXObj_Speech::GetController(int Index)
{
    return -1;
}

// 0x82921F90
void SFXObj_Speech::AttachController(SFXCTL *psfxctl)
{
}

// 0x82921F98
void SFXObj_Speech::InitSFX()
{
    SndBase::InitSFX();
}

/**
  \brief Clears the mixer's speech inputs, then sets the input of each kind of speech that plays.
  \param t  Time since the last update (unused).
*/
// 0x82948790
void SFXObj_Speech::UpdateParams(float t)
{
    Set3DMix_Input(kSpeechMixInPhotographer, 0);
    Set3DMix_Input(kSpeechMixInSecurity, 0);
    Set3DMix_Input(kSpeechMixInScripted, 0);
    Set3DMix_Input(kSpeechMixInProVo, 0);
    Set3DMix_Input(kSpeechMixInLivingWorldPro, 0);
    Set3DMix_Input(kSpeechMixInShopTalk, 0);

    if (Sk8SpeechSystemSingleton::Get().PhotographerSpeaking())
        Set3DMix_Input(kSpeechMixInPhotographer, kDMixInputMax);

    if (Sk8SpeechSystemSingleton::Get().SecuritySpeaking())
        Set3DMix_Input(kSpeechMixInSecurity, kDMixInputMax);

    if (Sk8SpeechSystemSingleton::Get().ScriptedSpeechPlaying())
        Set3DMix_Input(kSpeechMixInScripted, kDMixInputMax);

    if (Sk8SpeechSystemSingleton::Get().IsProVoPlaying())
        Set3DMix_Input(kSpeechMixInProVo, kDMixInputMax);

    if (Sk8SpeechSystemSingleton::Get().LWProSpeaking())
        Set3DMix_Input(kSpeechMixInLivingWorldPro, kDMixInputMax);

    if (Sk8SpeechSystemSingleton::Get().IsShopTalkSpeech())
        Set3DMix_Input(kSpeechMixInShopTalk, kDMixInputMax);
}

// 0x82921FC8
void SFXObj_Speech::ProcessUpdate()
{
}

} // namespace Audio
} // namespace Sk8

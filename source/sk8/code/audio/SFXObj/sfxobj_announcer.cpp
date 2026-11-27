// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_Announcer: the announcer sound object: it tells the mixer when the announcer speaks and
/// keeps the announcer mix outputs (volume, azimuth, pitch, filters, wet volume; X Games variants).

#include "sfxobj_announcer.hpp"

#include <new>

#include "audio/audiosystem.h"
#include "audio/SFXCTL/sfxctl.hpp"
#include "audio/sk8speechsystem.h"
#include "coreallocator/icoreallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/memory.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<Sk8SpeechSystem, DynamicMemorySingletonTypeTraits<Sk8SpeechSystem> > Sk8SpeechSystemSingleton;

enum
{
    kAnnouncerSFXObjectType = 1,    ///< AudioSystem::SetSFXObject type of the announcer (kMainSFXObject_Announcer)

    // Mixer input and outputs of the announcer preset.
    kAnnouncerMixInSpeaking = 0,
    kAnnouncerMixOutAzimuth = 0,
    kAnnouncerMixOutPitch = 1,
    kAnnouncerMixOutVol = 2,
    kAnnouncerMixOutLowPass = 3,
    kAnnouncerMixOutHighPass = 4,
    kAnnouncerMixOutWetVol = 5,
    kAnnouncerMixOutXGamesVol = 6,
    kAnnouncerMixOutXGamesWetVol = 7
};

#line 17
SndBase::TypeInfo SFXObj_Announcer::s_TypeInfo = { 16, "SFXObj_Announcer", &SndBase::s_TypeInfo, SFXObj_Announcer::CreateObject };

// 0x8291A5E8
#line 17
SndBase::TypeInfo *SFXObj_Announcer::GetTypeInfo() const
{
    return &SFXObj_Announcer::s_TypeInfo;
}

// 0x8291A5F8
#line 17
const char *SFXObj_Announcer::GetTypeName() const
{
    return SFXObj_Announcer::s_TypeInfo.typeName;
}

/**
  \brief Creates an announcer sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x82927188
#line 17
SndBase *SFXObj_Announcer::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_Announcer *object = new (kMemCategory_Audio, "SFXObj_Announcer", EA::Allocator::MEM_PERM) SFXObj_Announcer;
        if (object != NULL)
            return object;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_Announcer), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_Announcer;
    }

    return NULL;
}

// 0x8291A610
#line 19
SFXObj_Announcer::SFXObj_Announcer()
{
}

/**
  \brief Unregisters the object from the audio system.
*/
// 0x82939C68
#line 23
SFXObj_Announcer::~SFXObj_Announcer()
{
    AudioSystemSingleton::Get().SetSFXObject(NULL, eMM_MAIN, kAnnouncerSFXObjectType);
}

// 0x8291A660
#line 28
int SFXObj_Announcer::GetController(int Index)
{
    return -1;
}

// 0x8291A670
#line 33
void SFXObj_Announcer::AttachController(SFXCTL *psfxctl)
{
}

/**
  \brief Switches the mixer output on and registers the object with the audio system.
*/
// 0x82939D20
#line 38
void SFXObj_Announcer::InitSFX()
{
    SndBase::InitSFX();
    AudioSystemSingleton::Get().SetSFXObject(this, eMM_MAIN, kAnnouncerSFXObjectType);
}

/**
  \brief Tells the mixer whether the announcer is speaking.
  \param t  Frame time (unused).
*/
// 0x82939DD8
#line 45
void SFXObj_Announcer::UpdateParams(float t)
{
    if (Sk8SpeechSystemSingleton::Get().IsPlayingSpeechOnChannel(eSpeechChannel_Announcer))
        SetDMIX_Input(kAnnouncerMixInSpeaking, kDMixInputMax);
    else
        SetDMIX_Input(kAnnouncerMixInSpeaking, 0);
}

/**
  \brief Reads the announcer mix outputs.
*/
// 0x8291A678
#line 58
void SFXObj_Announcer::ProcessUpdate()
{
    mAzimuth = GetDMixOutput(kAnnouncerMixOutAzimuth, Nicotine::DMixIO::DMX_AZIM);
    mPitch = GetDMixOutput(kAnnouncerMixOutPitch, Nicotine::DMixIO::DMX_PITCH);
    mVol = GetDMixOutput(kAnnouncerMixOutVol, Nicotine::DMixIO::DMX_VOL);
    mHighPass = GetDMixOutput(kAnnouncerMixOutHighPass, Nicotine::DMixIO::DMX_FREQ);
    mLowPass = GetDMixOutput(kAnnouncerMixOutLowPass, Nicotine::DMixIO::DMX_FREQ);
    mWetVol = GetDMixOutput(kAnnouncerMixOutWetVol, Nicotine::DMixIO::DMX_VOL);
    mXGamesVol = GetDMixOutput(kAnnouncerMixOutXGamesVol, Nicotine::DMixIO::DMX_VOL);
    mXGamesWetVol = GetDMixOutput(kAnnouncerMixOutXGamesWetVol, Nicotine::DMixIO::DMX_VOL);
}

/**
  \brief The announcer volume: the X Games one during X Games events.
*/
// 0x82939EB0
#line 71
int SFXObj_Announcer::GetVol()
{
    if (AudioSystemSingleton::Get().IsInXGames())
        return mXGamesVol;
    else
        return mVol;
}

/**
  \brief The announcer wet (reverb) volume: the X Games one during X Games events.
*/
// 0x82939F50
#line 79
int SFXObj_Announcer::GetWetVol()
{
    if (AudioSystemSingleton::Get().IsInXGames())
        return mXGamesWetVol;
    else
        return mWetVol;
}

} // namespace Audio
} // namespace Sk8

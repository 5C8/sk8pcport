// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_CameraMan: the camera man (filmer) sound object: it tells the mixer when the filmer
/// speaks and keeps the filmer mix outputs (volume, azimuth, pitch, filters, wet volume).

#include "sfxobj_cameraman.hpp"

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
    kCameraManSFXObjectType = 4,    ///< AudioSystem::SetSFXObject type of the camera man (kMainSFXObject_CameraMan)

    // Mixer input and outputs of the camera man preset.
    kCameraManMixInSpeaking = 0,
    kCameraManMixOutAzimuth = 0,
    kCameraManMixOutPitch = 1,
    kCameraManMixOutVol = 2,
    kCameraManMixOutLowPass = 3,
    kCameraManMixOutHighPass = 4,
    kCameraManMixOutWetVol = 5
};

#line 20
SndBase::TypeInfo SFXObj_CameraMan::s_TypeInfo = { 64, "SFXObj_CameraMan", &SndBase::s_TypeInfo, SFXObj_CameraMan::CreateObject };

// 0x8291A790
#line 20
SndBase::TypeInfo *SFXObj_CameraMan::GetTypeInfo() const
{
    return &SFXObj_CameraMan::s_TypeInfo;
}

// 0x8291A7A0
#line 20
const char *SFXObj_CameraMan::GetTypeName() const
{
    return SFXObj_CameraMan::s_TypeInfo.typeName;
}

/**
  \brief Creates a camera man sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x829272A0
#line 20
SndBase *SFXObj_CameraMan::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_CameraMan *object = new (kMemCategory_Audio, "SFXObj_CameraMan", EA::Allocator::MEM_PERM) SFXObj_CameraMan;
        if (object != NULL)
            return object;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_CameraMan), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_CameraMan;
    }

    return NULL;
}

// 0x8291A7B8
#line 23
SFXObj_CameraMan::SFXObj_CameraMan()
    : mInit(0)
{
}

/**
  \brief Unregisters the object from the audio system.
*/
// 0x82939FF0
#line 27
SFXObj_CameraMan::~SFXObj_CameraMan()
{
    AudioSystemSingleton::Get().SetSFXObject(NULL, eMM_MAIN, kCameraManSFXObjectType);
}

// 0x8291A810
#line 32
int SFXObj_CameraMan::GetController(int Index)
{
    return -1;
}

// 0x8291A820
#line 37
void SFXObj_CameraMan::AttachController(SFXCTL *psfxctl)
{
}

/**
  \brief Switches the mixer output on and registers the object with the audio system.
*/
// 0x8293A0A8
#line 42
void SFXObj_CameraMan::InitSFX()
{
    SndBase::InitSFX();
    AudioSystemSingleton::Get().SetSFXObject(this, eMM_MAIN, kCameraManSFXObjectType);
}

/**
  \brief Tells the mixer whether the camera man is speaking.
  \param t  Frame time (unused).
*/
// 0x8293A160
#line 49
void SFXObj_CameraMan::UpdateParams(float t)
{
    if (Sk8SpeechSystemSingleton::Get().IsPlayingSpeechOnChannel(eSpeechChannel_CameraMan))
        SetDMIX_Input(kCameraManMixInSpeaking, kDMixInputMax);
    else
        SetDMIX_Input(kCameraManMixInSpeaking, 0);
}

/**
  \brief Reads the camera man mix outputs.
*/
// 0x8291A828
#line 62
void SFXObj_CameraMan::ProcessUpdate()
{
    mAzimuth = GetDMixOutput(kCameraManMixOutAzimuth, Nicotine::DMixIO::DMX_AZIM);
    mPitch = GetDMixOutput(kCameraManMixOutPitch, Nicotine::DMixIO::DMX_PITCH);
    mVol = GetDMixOutput(kCameraManMixOutVol, Nicotine::DMixIO::DMX_VOL);
    mHighPass = GetDMixOutput(kCameraManMixOutHighPass, Nicotine::DMixIO::DMX_FREQ);
    mLowPass = GetDMixOutput(kCameraManMixOutLowPass, Nicotine::DMixIO::DMX_FREQ);
    mWetVol = GetDMixOutput(kCameraManMixOutWetVol, Nicotine::DMixIO::DMX_VOL);
}

} // namespace Audio
} // namespace Sk8

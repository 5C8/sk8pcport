// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_Collision: plays a collision as up to two spliced impact sounds, one for each of
/// the colliding materials, and feeds the collision's severity to the mixer.

#include "sfxobj_collision.hpp"

#include <new>

#include "audio/audiocore.h"
#include "audio/audiosystem.h"
#include "audio/SFXCTL/sfxctl_collision.hpp"
#include "audio/splicer/spliceobjects.h"
#include "audio/States/state_collision.hpp"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<AudioCore, DynamicMemorySingletonTypeTraits<AudioCore> > AudioCoreSingleton;

enum
{
    // Inputs of this object's mixer preset (UpdateParams).
    kMixInCollisionPlaying = 0,     ///< full while a splice plays, else 0
    kMixInCollisionSeverity = 1,    ///< by the collision's highest severity

    // Outputs of the mixer preset (StartCollision, ProcessUpdate).
    kMixOutAzimuth = 0,
    kMixOutPitch = 1,
    kMixOutImpactorVolume = 2,          ///< volume of the first material's sound
    kMixOutSpliceVolume = 3,            ///< level a splice is created with
    kMixOutImpactorVolumeBoard = 4,     ///< ... when one of the materials is the board
    kMixOutImpactorVolumeTruck = 5,     ///< ... when one of the materials is a truck
    kMixOutImpactedVolume = 6,          ///< volume of the second material's sound
    kMixOutImpactedVolumeBoard = 7,
    kMixOutImpactedVolumeTruck = 8,

    kPitchUnity = 0x1000            ///< mPitch1/mPitch2 value that leaves the pitch unchanged
};

SndBase::TypeInfo SFXObj_Collision::s_TypeInfo = { 196608, "SFXObj_Collision", &SndBase::s_TypeInfo, SFXObj_Collision::CreateObject };

// 0x8291AD88
SndBase::TypeInfo *SFXObj_Collision::GetTypeInfo() const
{
    return &SFXObj_Collision::s_TypeInfo;
}

// 0x8291AD98
const char *SFXObj_Collision::GetTypeName() const
{
    return SFXObj_Collision::s_TypeInfo.typeName;
}

/**
  \brief Creates a collision sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x829274B8
SndBase *SFXObj_Collision::CreateObject(unsigned int allocator)
{
    if (allocator != 0)
    {
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_Collision), s_TypeInfo.typeName, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_Collision;
    }
    else
    {
        SFXObj_Collision *collision = new (kMemCategory_Audio, "SFXObj_Collision", EA::Allocator::MEM_PERM) SFXObj_Collision;
        if (collision != NULL)
            return collision;
    }

    return NULL;
}

// 0x8291ADB0
SFXObj_Collision::SFXObj_Collision()
    : mpCollisionState(NULL)
    , mpCollisionInfo(NULL)
    , mpSplice1(NULL)
    , mpSplice2(NULL)
    , mPitch1(kPitchUnity)
    , mPitch2(kPitchUnity)
{
}

// 0x829275A0
SFXObj_Collision::~SFXObj_Collision()
{
    Destroy();
}

/**
  \brief Forgets the collision and deletes both splices.
*/
// 0x8291AE28
void SFXObj_Collision::Destroy()
{
    mpCollisionInfo = NULL;

    if (mpSplice1 != NULL)
    {
        delete mpSplice1;
        mpSplice1 = NULL;
    }

    if (mpSplice2 != NULL)
    {
        delete mpSplice2;
        mpSplice2 = NULL;
    }
}

/**
  \brief The controller slot for Index: the one position controller is slot 0.
*/
// 0x8291AEA0
int SFXObj_Collision::GetController(int Index)
{
    return (Index == 0) ? 0 : -1;
}

/**
  \brief Takes psfxctl as the position controller when it is controller 0.
*/
// 0x8291AEB0
void SFXObj_Collision::AttachController(SFXCTL *psfxctl)
{
    if (psfxctl->GetSFX_ID() == 0)
        mpSFXCTLPosition = static_cast<SFXCTL_3DColPos *>(psfxctl);
}

// 0x8291AED0
void SFXObj_Collision::SetupSFX(CSTATE_Base *StateBase)
{
    SndBase::SetupSFX(StateBase);
    mpCollisionState = static_cast<CSTATE_Collision *>(m_pStateBase);
}

/**
  \brief Switches the mixer output on and places the sound at the collision.
*/
// 0x8291AF18
void SFXObj_Collision::InitSFX()
{
    SndBase::InitSFX();

    mpCollisionInfo = mpCollisionState->GetCollisionInfo();
    mpSFXCTLPosition->AssignPositionVector(&mpCollisionInfo->position);
}

/**
  \brief Feeds the mixer whether a splice plays and how severe the collision is.
  \param t  Time since the last update (unused).
*/
// 0x8291AF78
void SFXObj_Collision::UpdateParams(float t)
{
    Set3DMix_Input(kMixInCollisionPlaying, 0);
    Set3DMix_Input(kMixInCollisionSeverity, 0);

    if (mpCollisionState->IsAttached() && (mpSplice1 != NULL || mpSplice2 != NULL))
    {
        Set3DMix_Input(kMixInCollisionPlaying, kDMixInputMax);

        eCollisionLevel severity = mpCollisionInfo->severity1;
        if (mpCollisionInfo->severity2 > severity)
            severity = mpCollisionInfo->severity2;

        int level = 10000;
        if (severity == eCollisionLevel_L3)
            level = 20000;
        else if (severity == eCollisionLevel_L4)
            level = kDMixInputMax;
        SetDMIX_Input(kMixInCollisionSeverity, level);
    }
}

/**
  \brief Creates and starts the splice of each colliding material that has a splicer sound (and whose
         debug switch is on).
*/
// 0x8293A998
void SFXObj_Collision::StartCollision()
{
    SPLICE_TYPE splice = SPLICE_TYPE_UNKNOWN;
    int index = 0;

    if (mpCollisionInfo->material1 != eAudioMaterialType_Max)
    {
        AudioSystemSingleton::Get().GetSplicerInfo(mpCollisionInfo->material1, mpCollisionInfo->material2, mpCollisionInfo->severity1,
                                                   splice, index, mPitch1, mVol1);
        if (index != -1 && kPlayImpactorCollision)
        {
            float volume = (float)GetDMixOutput(kMixOutSpliceVolume, Nicotine::DMixIO::DMX_VOL) * (1.0f / kDMixInputMax);
            mpSplice1 = new (kMemCategory_Audio, "Collision Splice", 0)
                Splice(splice, index, AudioCoreSingleton::Get().GetMasterSubMix(), AudioCoreSingleton::Get().GetReverbSubMix(), volume);
            mpSplice1->Play(0, 0, 0, 0.0f);
        }
    }

    if (mpCollisionInfo->material2 != eAudioMaterialType_Max)
    {
        AudioSystemSingleton::Get().GetSplicerInfo(mpCollisionInfo->material2, mpCollisionInfo->material1, mpCollisionInfo->severity2,
                                                   splice, index, mPitch2, mVol2);
        if (index != -1 && kPlayImpactedCollision)
        {
            float volume = (float)GetDMixOutput(kMixOutSpliceVolume, Nicotine::DMixIO::DMX_VOL) * (1.0f / kDMixInputMax);
            mpSplice2 = new (kMemCategory_Audio, "Collision Splice", 0)
                Splice(splice, index, AudioCoreSingleton::Get().GetMasterSubMix(), AudioCoreSingleton::Get().GetReverbSubMix(), volume);
            mpSplice2->Play(0, 0, 0, 0.0f);
        }
    }
}

/**
  \brief Starts the collision's splices on the first update, then updates their volume, pitch and
         azimuth from the mixer; deletes each splice that finished and detaches the state when both have.
*/
// 0x8293ACD8
void SFXObj_Collision::ProcessUpdate()
{
    if (!mpCollisionState->IsAttached())
        return;

    if (mpSplice1 == NULL && mpSplice2 == NULL)
    {
        StartCollision();
        return;
    }

    // The mixer has separate volume curves for collisions with the board and with a truck.
    int mixVolume1;
    int mixVolume2;
    if (mpCollisionInfo->material1 == eAudioMaterialType_Board || mpCollisionInfo->material2 == eAudioMaterialType_Board)
    {
        mixVolume1 = GetDMixOutput(kMixOutImpactorVolumeBoard, Nicotine::DMixIO::DMX_VOL);
        mixVolume2 = GetDMixOutput(kMixOutImpactedVolumeBoard, Nicotine::DMixIO::DMX_VOL);
    }
    else if (mpCollisionInfo->material1 == eAudioMaterialType_Truck || mpCollisionInfo->material2 == eAudioMaterialType_Truck)
    {
        mixVolume1 = GetDMixOutput(kMixOutImpactorVolumeTruck, Nicotine::DMixIO::DMX_VOL);
        mixVolume2 = GetDMixOutput(kMixOutImpactedVolumeTruck, Nicotine::DMixIO::DMX_VOL);
    }
    else
    {
        mixVolume1 = GetDMixOutput(kMixOutImpactorVolume, Nicotine::DMixIO::DMX_VOL);
        mixVolume2 = GetDMixOutput(kMixOutImpactedVolume, Nicotine::DMixIO::DMX_VOL);
    }

    if (mpSplice1 != NULL)
    {
        if (!mpSplice1->IsPlaying())
        {
            delete mpSplice1;
            mpSplice1 = NULL;
        }
        else
        {
            // Volumes are 0..kDMixInputMax; mPitch1 and mPitch2 are in 1/kPitchUnity steps.
            int vol = (int)((float)mixVolume1 * ((float)mpCollisionInfo->volume1 * (1.0f / kDMixInputMax)));
            vol = (int)((float)vol * ((float)mVol1 * (1.0f / kDMixInputMax)));
            int azimuth = GetDMixOutput(kMixOutAzimuth, Nicotine::DMixIO::DMX_AZIM);
            int pitch = (int)((float)GetDMixOutput(kMixOutPitch, Nicotine::DMixIO::DMX_PITCH) * ((float)mPitch1 * (1.0f / kPitchUnity)));
            mpSplice1->Update(vol, pitch, azimuth, mpCollisionState->GetDeltaTime(), 0.0f);
        }
    }

    if (mpSplice2 != NULL)
    {
        if (!mpSplice2->IsPlaying())
        {
            delete mpSplice2;
            mpSplice2 = NULL;
        }
        else
        {
            int vol = (int)((float)mixVolume2 * ((float)mpCollisionInfo->volume2 * (1.0f / kDMixInputMax)));
            vol = (int)((float)vol * ((float)mVol2 * (1.0f / kDMixInputMax)));
            int azimuth = GetDMixOutput(kMixOutAzimuth, Nicotine::DMixIO::DMX_AZIM);
            int pitch = (int)((float)GetDMixOutput(kMixOutPitch, Nicotine::DMixIO::DMX_PITCH) * ((float)mPitch2 * (1.0f / kPitchUnity)));
            mpSplice2->Update(vol, pitch, azimuth, mpCollisionState->GetDeltaTime(), 0.0f);
        }
    }

    if (mpSplice1 == NULL && mpSplice2 == NULL)
        mpCollisionState->Detach();
}

// 0x8291B118
void SFXObj_Collision::Detach()
{
    Destroy();
}

} // namespace Audio
} // namespace Sk8

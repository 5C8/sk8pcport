// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_PedestrianSFX: the pedestrian sound object. It plays a pedestrian's footsteps
/// (Csis c_foot, one per foot) when a foot touches down, keeps its cell phone sound mixed, and plays a
/// whoosh-by splice when the skater passes close and fast.

#include "sfxobj_pedestrianfootsteps.hpp"

#include <new>

#include "audio/audioassetmanager.h"
#include "audio/audiocore.h"
#include "audio/audiosystem.h"
#include "audio/SFXCTL/sfxctl_pedestrianphysics.hpp"
#include "audio/sk8_aems_foley.h"
#include "audio/sk8_emitters_project.h"
#include "audio/StateManager/statemgr_pedestrian.hpp"
#include "audio/States/state_pedestrian.hpp"
#include "coreallocator/icoreallocator.h"
#include "presentation/presentation.h"
#include "rw/math/vpu.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<AudioCore, DynamicMemorySingletonTypeTraits<AudioCore> > AudioCoreSingleton;
typedef SingletonHolder<AudioAssetManager, DynamicMemorySingletonTypeTraits<AudioAssetManager> > AudioAssetManagerSingleton;

enum
{
    // Banks of the pedestrian (eBankID_Pedestrian slots).
    kPedestrianBankFootsteps = 0,
    kPedestrianBankCellphones = 1,

    // Outputs of the pedestrian mixer preset. Security guards use their own dry and cloth volumes.
    kPedestrianMixOutAzimuth = 0,
    kPedestrianMixOutDryVol = 1,
    kPedestrianMixOutGuardDryVol = 2,
    kPedestrianMixOutPitch = 3,
    kPedestrianMixOutClothVol = 4,
    kPedestrianMixOutGuardClothVol = 5,
    kPedestrianMixOutWhooshVol = 6,
    kPedestrianMixOutCellPhoneVol = 7,
    kPedestrianMixOutLowPass = 8,
    kPedestrianMixOutHighPass = 9,
    kPedestrianMixOutWetVol = 10,

    // Start values of the c_foot parameters.
    kPedestrianFootStartSpeed = 500,
    kPedestrianFootStartLowPass = 25000,
    kPedestrianFootStartDryFX = 0x7FFF,
    kPedestrianFootVolume = 0x7FFF
};

/// Collection key of the aud_whooshby collection "default" (Attrib::StringToKey("default")).
#define PEDESTRIAN_WHOOSHBY_DEFAULT_KEY 0xD7EDBD362D7D2152ull

#line 29
static cVarBoolRef kEnableFootSteps("Audio_Pedestrian", "kEnableFootSteps", "Enable Foot Steps", true, NULL);
#line 30
static cVarIntRef kUseSurface("Audio_Pedestrian", "kUseSurface", "Force Surface Index", 0, 0, 82, NULL);
#line 31
static cVarIntRef kUseFootSound("Audio_Pedestrian", "kUseFootSound", "Force Step Type", -1, -1, 3, NULL);
#line 33
static cVarIntRef kShoeType("Audio_Pedestrian", "kShoeType", "Force Shoe Type", -1, -1, 5, NULL);
#line 34
static cVarIntRef kClothType("Audio_Pedestrian", "kClothType", "Force Cloth Type", -1, -1, 3, NULL);
#line 37
static cVarBoolRef kShowFootStepSurface("Audio_Debug", "kShowFootStepSurface", "Show Pedestrian Foot Step Mapping", false, NULL);

#line 41
SndBase::TypeInfo SFXObj_PedestrianSFX::s_TypeInfo = { 327696, "SFXObj_PedestrianSFX", &SndBase::s_TypeInfo, SFXObj_PedestrianSFX::CreateObject };

// 0x8291E4A0
#line 41
SndBase::TypeInfo *SFXObj_PedestrianSFX::GetTypeInfo() const
{
    return &SFXObj_PedestrianSFX::s_TypeInfo;
}

// 0x8291E4B0
#line 41
const char *SFXObj_PedestrianSFX::GetTypeName() const
{
    return SFXObj_PedestrianSFX::s_TypeInfo.typeName;
}

/**
  \brief Creates a pedestrian sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x82952208
#line 41
SndBase *SFXObj_PedestrianSFX::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_PedestrianSFX *object = new (kMemCategory_Audio, "SFXObj_PedestrianSFX", EA::Allocator::MEM_PERM) SFXObj_PedestrianSFX;
        if (object != NULL)
            return object;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_PedestrianSFX), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_PedestrianSFX;
    }

    return NULL;
}

/**
  \brief Loads the footstep and cell phone banks and the default whoosh-by tuning.
*/
// 0x8293F440
#line 52
SFXObj_PedestrianSFX::SFXObj_PedestrianSFX() : mpPhysicsCtrl(NULL), mpPedestrianState(NULL), mWasLeftFootDown(false), mWasRightFootDown(false), mpFootStepRight(NULL), mpFootStepLeft(NULL), mTimeLeft(0.0f), mTimeRight(0.0f), mpCellPhone(NULL)
{
    AudioAssetManagerSingleton::Get().SyncLoad("Footsteps.abk", eBankID_Pedestrian, kPedestrianBankFootsteps, eAssetType_AEMSBank, 0);
    AudioAssetManagerSingleton::Get().SyncLoad("NPC_Cellphones.abk", eBankID_Pedestrian, kPedestrianBankCellphones, eAssetType_AEMSBank, 0);
    mWooshBy.Init();
    mWhooshAttrib.Change(PEDESTRIAN_WHOOSHBY_DEFAULT_KEY);
    mPlayedWhoosh = false;
}

// 0x8291E4C8
#line 62
void SFXObj_PedestrianSFX::Detach()
{
    Destroy();
}

/**
  \brief Releases both footstep sounds and the whoosh splice.
*/
// 0x82927E38
#line 67
void SFXObj_PedestrianSFX::Destroy()
{
    if (mpFootStepRight != NULL)
    {
        delete mpFootStepRight;
        mpFootStepRight = NULL;
    }

    if (mpFootStepLeft != NULL)
    {
        delete mpFootStepLeft;
        mpFootStepLeft = NULL;
    }

    mWooshBy.SafeDestroy();
}

/**
  \brief Releases the sounds and unloads the pedestrian banks.
*/
// 0x8293F5F8
#line 84
SFXObj_PedestrianSFX::~SFXObj_PedestrianSFX()
{
    Destroy();
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Pedestrian, kPedestrianBankFootsteps);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Pedestrian, kPedestrianBankCellphones);
}

/**
  \brief The SFX id of controller Index: controller 0 is the pedestrian physics.
*/
// 0x8291E558
#line 91
int SFXObj_PedestrianSFX::GetController(int Index)
{
    return (Index == 0) ? 0 : -1;
}

/**
  \brief Takes psfxctl as the pedestrian physics controller when it is controller 0.
*/
// 0x8291E568
#line 101
void SFXObj_PedestrianSFX::AttachController(SFXCTL *psfxctl)
{
    if (psfxctl->GetSFX_ID() == 0)
        mpPhysicsCtrl = static_cast<SFXCTL_PedestrianPhysics *>(psfxctl);
}

// 0x8291E588
#line 114
void SFXObj_PedestrianSFX::InitSFX()
{
    SndBase::InitSFX();
}

// 0x8291E5B8
#line 120
void SFXObj_PedestrianSFX::SetupSFX(CSTATE_Base *StateBase)
{
    SndBase::SetupSFX(StateBase);
    mpPedestrianState = static_cast<CSTATE_Pedestrian *>(m_pStateBase);
}

// 0x829563D8
#line 126
void SFXObj_PedestrianSFX::UpdateParams(float t)
{
    CheckForFootSteps(t);
    CheckForWhooshes(t);
}

// 0x82956430
#line 136
void SFXObj_PedestrianSFX::ProcessUpdate()
{
    ProcessFootSteps();
    UpdateCellPhone();
    ProcessWooshes();
}

/**
  \brief Starts a footstep sound for each foot that has just touched down.
  \param t  Frame time (unused).
*/
// 0x8293F6E0
#line 145
void SFXObj_PedestrianSFX::CheckForFootSteps(float t)
{
    if (!m_pStateBase->IsAttached())
        return;
    if (!mpPedestrianState->GetAllowedToPlaySFX() || !kEnableFootSteps)
        return;

    const bool rightFootTouching = mpPedestrianState->GetIsRightFootTouching();
    const bool rightFootDown = rightFootTouching && !mWasRightFootDown;
    const bool leftFootTouching = mpPedestrianState->GetIsLeftFootTouching();
    const bool leftFootDown = leftFootTouching && !mWasLeftFootDown;

    // The surface is always the kUseSurface console value (default 0), not the ground under the
    // pedestrian (binary behaviour, kept).
    const eAudioMaterialTypes forcedSurface = (eAudioMaterialTypes)(int)kUseSurface;
    const eFootStepSurface surface = AudioSystemSingleton::Get().GetFootStepMaterial(forcedSurface);

    // The console variables override the pedestrian's cloth, shoe and step type when set (> -1).
    const int clothType = (kClothType > -1) ? (int)kClothType : (int)mpPedestrianState->GetClothingType();
    const int shoeType = (kShoeType > -1) ? (int)kShoeType : (int)mpPedestrianState->GetShoeType();
    const int stepType = (kUseFootSound > -1) ? (int)kUseFootSound : (mpPedestrianState->GetIsJogging() ? 1 : 0);

    if (leftFootDown)
    {
        if (mpFootStepLeft != NULL)
        {
            delete mpFootStepLeft;
            mpFootStepLeft = NULL;
        }
        mpFootStepLeft = new Csis::C_foot(0, 0, 0, kPedestrianFootStartSpeed, kPedestrianFootStartLowPass, 0, 0, kPedestrianFootStartDryFX, surface, shoeType, clothType, 0, stepType);
    }

    if (rightFootDown)
    {
        if (mpFootStepRight != NULL)
        {
            delete mpFootStepRight;
            mpFootStepRight = NULL;
        }
        mpFootStepRight = new Csis::C_foot(0, 0, 0, kPedestrianFootStartSpeed, kPedestrianFootStartLowPass, 0, 0, kPedestrianFootStartDryFX, surface, shoeType, clothType, 0, stepType);
    }

    mWasLeftFootDown = leftFootTouching;
    mWasRightFootDown = rightFootTouching;
}

/**
  \brief The whoosh-by of a relative speed: the first of fast, medium and slow whose aud_whooshby
         minimum speed it reaches.
  \param value  Speed of the skater relative to the pedestrian.
  \return       The whoosh, or eWhooshBy_NumWhooshes when too slow for any.
*/
// 0x8291E600
#line 265
SFXObj_PedestrianSFX::eWhooshBy SFXObj_PedestrianSFX::GetWhooshIndex(float value)
{
    eWhooshBy whoosh = eWhooshBy_NumWhooshes;
    if (value >= mWhooshAttrib.Whoosh_Speed_Pedestrian(eWhooshBy_Fast))
        whoosh = eWhooshBy_Fast;
    else if (value >= mWhooshAttrib.Whoosh_Speed_Pedestrian(eWhooshBy_Medium))
        whoosh = eWhooshBy_Medium;
    else if (value >= mWhooshAttrib.Whoosh_Speed_Pedestrian(eWhooshBy_Slow))
        whoosh = eWhooshBy_Slow;
    return whoosh;
}

/**
  \brief Plays a delayed whoosh once its delay has run out, or picks a whoosh (and its splice and
         delay) when the skater comes within the whoosh distance fast enough. A pedestrian whooshes
         once until the skater has left the whoosh distance again.
  \param t  Frame time.
*/
// 0x82952358
#line 284
void SFXObj_PedestrianSFX::CheckForWhooshes(float t)
{
    const AudioPresentation::SkaterData *localSkater = Sk8::Presentation::Get()->GetAudioPresentation().GetLocalSkater();
    if (localSkater == NULL)
        return;

    const float relativeSpeed = Magnitude(localSkater->skaterVel - mpPhysicsCtrl->GetPedestrianVelocity()).GetFloat();
    const float distance = Magnitude(localSkater->skaterPos - mpPhysicsCtrl->GetPedestrianPosition()).GetFloat();

    if (mWooshBy.toBePlayed)
    {
        mWooshBy.delay -= t;
        if (mWooshBy.delay > 0.0f)
            return;

        // Play is called without a null check on the new splice (binary behaviour, kept; also below).
        mWooshBy.mpSplice = new (kMemCategory_Audio, "Whoosh Splice", EA::Allocator::MEM_TEMP) Splice(SPLICE_TYPE_WHOOSHES, mWooshBy.index, AudioCoreSingleton::Get().GetMasterSubMix(), AudioCoreSingleton::Get().GetReverbSubMix(), 0.0f);
        mWooshBy.mpSplice->Play(0, 0, 0, 0.0f);
        WhooshPlayed();
        mWooshBy.toBePlayed = false;
        return;
    }

    if (mWooshBy.mpSplice != NULL || !CanPlayWhoosh())
        return;

    const float whooshDistance = mWhooshAttrib.Whoosh_Distance_Pedestrian();
    if (mPlayedWhoosh)
    {
        // Wait until the skater has left the whoosh distance before whooshing again.
        mPlayedWhoosh = distance < whooshDistance;
        return;
    }

    if (distance > whooshDistance)
        return;

    const eWhooshBy whoosh = GetWhooshIndex(relativeSpeed);
    if (whoosh == eWhooshBy_NumWhooshes)
        return;

    mWooshBy.whoosh = whoosh;
    mWooshBy.delay = mWhooshAttrib.Whoosh_Delay_Pedestrian(whoosh);
    const unsigned int randomOffset = rw::math::Random() % mWhooshAttrib.Whoosh_Num_Randoms(whoosh);
    mWooshBy.index = mWhooshAttrib.Whoosh_Index(whoosh) + randomOffset;

    if (mWooshBy.delay <= 0.0f)
    {
        mWooshBy.mpSplice = new (kMemCategory_Audio, "Whoosh Splice", EA::Allocator::MEM_TEMP) Splice(SPLICE_TYPE_WHOOSHES, mWooshBy.index, AudioCoreSingleton::Get().GetMasterSubMix(), AudioCoreSingleton::Get().GetReverbSubMix(), 0.0f);
        mWooshBy.mpSplice->Play(0, 0, 0, 0.0f);
        WhooshPlayed();
        mWooshBy.toBePlayed = false;
    }
    else
    {
        mWooshBy.toBePlayed = true;
    }
}

/**
  \brief Updates the playing whoosh splice from the mix, or frees it once it has finished.
*/
// 0x829527E0
#line 349
void SFXObj_PedestrianSFX::ProcessWooshes()
{
    if (mWooshBy.mpSplice == NULL)
        return;

    if (!mWooshBy.mpSplice->IsPlaying())
    {
        delete mWooshBy.mpSplice;
        mWooshBy.mpSplice = NULL;
        mWooshBy.whoosh = eWhooshBy_NumWhooshes;
        WhooshDestroyed();
        return;
    }

#line 362
    XCORE_ASSERT(mWooshBy.whoosh != eWhooshBy_NumWhooshes);
    const int volume = GetDMixOutput(kPedestrianMixOutWhooshVol, Nicotine::DMixIO::DMX_VOL);
    const int pitch = GetPitchFromMixer(kPedestrianMixOutPitch);
    mWooshBy.mpSplice->Update(volume, pitch, GetAzimuthFromMixer(kPedestrianMixOutAzimuth), m_pStateBase->GetDeltaTime(), 0.0f);
}

/**
  \brief Sends the mix (dry, wet and cloth volumes, filters, pitch, azimuth) and the surface to the
         footstep sounds, or releases everything when the pedestrian may not play sounds.
*/
// 0x8293FBD8
#line 372
void SFXObj_PedestrianSFX::ProcessFootSteps()
{
    if (mpPedestrianState->GetAllowedToPlaySFX())
    {
        const eAudioMaterialTypes forcedSurface = (eAudioMaterialTypes)(int)kUseSurface;
        const eFootStepSurface surface = AudioSystemSingleton::Get().GetFootStepMaterial(forcedSurface);

        if (kShowFootStepSurface)
        {
            switch (surface)
            {
            case eFootStepSurface_SmoothConcrete:
#line 385
                XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to eFootStepSurface_SmoothConcrete\n", forcedSurface);
                break;
            case eFootStepSurface_Wood:
#line 388
                XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to eFootStepSurface_Wood\n", forcedSurface);
                break;
            case eFootStepSurface_RoughConcrete:
#line 391
                XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to eFootStepSurface_RoughConcrete\n", forcedSurface);
                break;
            case eFootStepSurface_Dirt:
#line 394
                XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to eFootDragSurface_Dirt\n", forcedSurface);
                break;
            default:
                break;
            }
        }

        if (mpFootStepRight != NULL)
        {
            const int pitch = GetDMixOutput(kPedestrianMixOutPitch, Nicotine::DMixIO::DMX_PITCH);
            int clothVolume;
            int dryVolume;
            if (mpPedestrianState->GetPedestrianType() == kSPCHLW_CharType_Context_SecurityGuard)
            {
                clothVolume = GetDMixOutput(kPedestrianMixOutGuardClothVol, Nicotine::DMixIO::DMX_VOL);
                dryVolume = GetDMixOutput(kPedestrianMixOutGuardDryVol, Nicotine::DMixIO::DMX_VOL);
            }
            else
            {
                clothVolume = GetDMixOutput(kPedestrianMixOutClothVol, Nicotine::DMixIO::DMX_VOL);
                dryVolume = GetDMixOutput(kPedestrianMixOutDryVol, Nicotine::DMixIO::DMX_VOL);
            }

            mpFootStepRight->SetCommon_parms_Volume(kPedestrianFootVolume);
            mpFootStepRight->SetCommon_parms_DryFX(dryVolume);
            mpFootStepRight->SetCommon_parms_WetFX(GetDMixOutput(kPedestrianMixOutWetVol, Nicotine::DMixIO::DMX_VOL));
            const int lowPass = GetDMixOutput(kPedestrianMixOutLowPass, Nicotine::DMixIO::DMX_FREQ);
            const int highPass = GetDMixOutput(kPedestrianMixOutHighPass, Nicotine::DMixIO::DMX_FREQ);
            mpFootStepRight->SetCommon_parms_LowPass(lowPass);
            mpFootStepRight->SetCommon_parms_HighPass(highPass);
            mpFootStepRight->SetCloth_Volume(clothVolume);
            mpFootStepRight->SetCommon_parms_Pitch(pitch);
            mpFootStepRight->SetCommon_parms_Azimuth(GetDMixOutput(kPedestrianMixOutAzimuth, Nicotine::DMixIO::DMX_AZIM));
            mpFootStepRight->SetSurface_type(surface);
            if (kClothType > -1)
                mpFootStepRight->SetCloth_Type(kClothType);
            if (kShoeType > -1)
                mpFootStepRight->SetShoe_type(kShoeType);
            if (kUseFootSound > -1)
                mpFootStepRight->SetStep_type(kUseFootSound);
            mpFootStepRight->CommitMemberData();
        }

        if (mpFootStepLeft != NULL)
        {
            const int pitch = GetDMixOutput(kPedestrianMixOutPitch, Nicotine::DMixIO::DMX_PITCH);
            int clothVolume;
            int dryVolume;
            if (mpPedestrianState->GetPedestrianType() == kSPCHLW_CharType_Context_SecurityGuard)
            {
                clothVolume = GetDMixOutput(kPedestrianMixOutGuardClothVol, Nicotine::DMixIO::DMX_VOL);
                dryVolume = GetDMixOutput(kPedestrianMixOutGuardDryVol, Nicotine::DMixIO::DMX_VOL);
            }
            else
            {
                clothVolume = GetDMixOutput(kPedestrianMixOutClothVol, Nicotine::DMixIO::DMX_VOL);
                dryVolume = GetDMixOutput(kPedestrianMixOutDryVol, Nicotine::DMixIO::DMX_VOL);
            }

            mpFootStepLeft->SetCommon_parms_Volume(kPedestrianFootVolume);
            mpFootStepLeft->SetCommon_parms_DryFX(dryVolume);
            mpFootStepLeft->SetCommon_parms_WetFX(GetDMixOutput(kPedestrianMixOutWetVol, Nicotine::DMixIO::DMX_VOL));
            const int lowPass = GetDMixOutput(kPedestrianMixOutLowPass, Nicotine::DMixIO::DMX_FREQ);
            const int highPass = GetDMixOutput(kPedestrianMixOutHighPass, Nicotine::DMixIO::DMX_FREQ);
            mpFootStepLeft->SetCommon_parms_LowPass(lowPass);
            mpFootStepLeft->SetCommon_parms_HighPass(highPass);
            mpFootStepLeft->SetCloth_Volume(clothVolume);
            mpFootStepLeft->SetCommon_parms_Pitch(pitch);
            mpFootStepLeft->SetCommon_parms_Azimuth(GetDMixOutput(kPedestrianMixOutAzimuth, Nicotine::DMixIO::DMX_AZIM));
            mpFootStepLeft->SetSurface_type(surface);
            if (kClothType > -1)
                mpFootStepLeft->SetCloth_Type(kClothType);
            if (kShoeType > -1)
                mpFootStepLeft->SetShoe_type(kShoeType);
            if (kUseFootSound > -1)
                mpFootStepLeft->SetStep_type(kUseFootSound);
            mpFootStepLeft->CommitMemberData();
        }
    }
    else
    {
        Destroy();
    }
}

/**
  \brief Whether another pedestrian whoosh may start (the pedestrian state manager limits them).
*/
// 0x82940480
#line 538
bool SFXObj_PedestrianSFX::CanPlayWhoosh()
{
    return static_cast<CSTATEMGR_Pedestrian *>(AudioSystemSingleton::Get().GetStateManager(eMM_PEDESTRIAN))->CanPlayWhoosh();
}

/**
  \brief Marks this pedestrian as whooshed and counts the whoosh with the state manager.
*/
// 0x82940510
#line 544
void SFXObj_PedestrianSFX::WhooshPlayed()
{
    mPlayedWhoosh = true;
    static_cast<CSTATEMGR_Pedestrian *>(AudioSystemSingleton::Get().GetStateManager(eMM_PEDESTRIAN))->WhooshPlayed();
}

/**
  \brief Tells the state manager that a whoosh has finished.
*/
// 0x82940598
#line 551
void SFXObj_PedestrianSFX::WhooshDestroyed()
{
    static_cast<CSTATEMGR_Pedestrian *>(AudioSystemSingleton::Get().GetStateManager(eMM_PEDESTRIAN))->WhooshDestroyed();
}

// 0x8291E750
#line 564
void SFXObj_PedestrianSFX::CheckForCellPhone()
{
}

/**
  \brief Sends the mix (volume, azimuth, pitch) to the cell phone sound when one plays.
*/
// 0x8291E758
#line 580
void SFXObj_PedestrianSFX::UpdateCellPhone()
{
    if (mpCellPhone == NULL)
        return;

    const int volume = GetDMixOutput(kPedestrianMixOutCellPhoneVol, Nicotine::DMixIO::DMX_VOL);
    const int azimuth = GetAzimuthFromMixer(kPedestrianMixOutAzimuth);
    const int pitch = GetDMixOutput(kPedestrianMixOutPitch, Nicotine::DMixIO::DMX_PITCH);
    mpCellPhone->SetCommon_parms_volume(volume);
    mpCellPhone->SetCommon_parms_azimuth(azimuth);
    mpCellPhone->SetCommon_parms_Pitch(pitch);
    mpCellPhone->CommitMemberData();
}

} // namespace Audio
} // namespace Sk8

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_Treatments: the audio "treatments" of the local skater: one Csis Class_Treatment
/// sound fed with game events (bail, out of bounds, personal bests, own the spot, tutorial), the
/// skater's air time, jump height and speed, the fun meter and the treatment volumes; it also tells
/// the mixer when a personal best is about to break.

#include "sfxobj_treatments.hpp"

#include <new>

#include "EASTL/algorithm.h"
#include "audio/audioassetmanager.h"
#include "audio/audiosystem.h"
#include "audio/SFXCTL/sfxctl_physics.hpp"
#include "audio/sk8_aems_skateboard.h"
#include "audio/States/state_player.hpp"
#include "challenge/challengestatus.h"
#include "generated/attribsys/classes/aud_treatments.h"
#include "presentation/presentation.h"
#include "presentation/visualdirector/vdpresentationstate.h"
#include "scaffold/core/memory/memcategories.h"
#include "util/globalattributecollection.h"

/// The Csis PB_Type of each visual director personal best (VDReaderData::bPersonalBest index); -1: no
/// treatment for that personal best.
static const int kPBAemsIndex[11] = { 2, 3, 4, 5, -1, 7, 8, 9, 10, 11, 14 };

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<AudioAssetManager, DynamicMemorySingletonTypeTraits<AudioAssetManager> > AudioAssetManagerSingleton;
typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > GlobalAttributesSingleton;

enum
{
    // Mixer inputs and output of the treatments preset.
    kTreatmentsMixInPersonalBest = 0,           ///< a personal best is about to break
    kTreatmentsMixInPersonalBestProgress = 1,   ///< how close (0..32767)
    kTreatmentsMixOutAzimuth = 0,
    kTreatmentsMixOutPitch = 1,
    kTreatmentsMixOutVolume = 2,

    // Csis Class_Treatment parameters.
    kTreatmentsPitchUnity = 0x1000,
    kTreatmentsLowPassOpen = 25000,             ///< open low-pass filter (Hz)
    kTreatmentsFullLevel = 0x7FFF,
    kTreatmentsGameSpeedNormal = 500,           ///< game speed parameter at normal speed

    // Event_Type values.
    kTreatmentsEventNone = 0,
    kTreatmentsEventOutOfBounds = 1,
    kTreatmentsEventPersonalBest = 2,
    kTreatmentsEventOwnTheSpot = 4,
    kTreatmentsEventBail = 5,

    kTreatmentsNumPersonalBests = 11            ///< entries of VDReaderData::bPersonalBest
};

static cVarBoolRef kEnableTreatments("Audio_Debug", "kEnableTreatments", "Enable Treaments", true, NULL);

SndBase::TypeInfo SFXObj_Treatments::s_TypeInfo = { 65664, "SFXObj_Treatments", &SndBase::s_TypeInfo, SFXObj_Treatments::CreateObject };

// 0x82920250
SndBase::TypeInfo *SFXObj_Treatments::GetTypeInfo() const
{
    return &SFXObj_Treatments::s_TypeInfo;
}

// 0x82920260
const char *SFXObj_Treatments::GetTypeName() const
{
    return SFXObj_Treatments::s_TypeInfo.typeName;
}

/**
  \brief Creates a treatments sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x82953930
SndBase *SFXObj_Treatments::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_Treatments *treatments = new (kMemCategory_Audio, "SFXObj_Treatments", EA::Allocator::MEM_PERM) SFXObj_Treatments;
        if (treatments != NULL)
            return treatments;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_Treatments), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_Treatments;
    }

    return NULL;
}

/**
  \brief Loads the treatments bank.
*/
// 0x82942C30
SFXObj_Treatments::SFXObj_Treatments()
    : mpTreatments(NULL),
      mbCheckForFirstFourWheels(false)
{
    AudioAssetManagerSingleton::Get().SyncLoad("Treatments.abk", eBankID_Treatments, 0, eAssetType_AEMSBank, 0);
}

/**
  \brief Stops the sound and unloads the treatments bank.
*/
// 0x82942CF8
SFXObj_Treatments::~SFXObj_Treatments()
{
    Destroy();
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Treatments, 0);
}

/**
  \brief Stops and frees the treatments sound.
*/
// 0x82928480
void SFXObj_Treatments::Destroy()
{
    if (mpTreatments != NULL)
    {
        delete mpTreatments;
        mpTreatments = NULL;
    }
}

// 0x829202F0
void SFXObj_Treatments::Detach()
{
    Destroy();
}

// 0x82920308
int SFXObj_Treatments::GetController(int Index)
{
    return (Index == 0) ? 0 : -1;
}

/**
  \brief Takes psfxctl as the player physics controller when it is controller 0.
*/
// 0x82920318
void SFXObj_Treatments::AttachController(SFXCTL *psfxctl)
{
    if (psfxctl->GetSFX_ID() == 0)
        mpPhysicsCtrl = static_cast<SFXCTL_PlayerPhysics *>(psfxctl);
}

// 0x82920338
void SFXObj_Treatments::InitSFX()
{
    SndBase::InitSFX();
}

// 0x82920368
void SFXObj_Treatments::SetupSFX(CSTATE_Base *StateBase)
{
    SndBase::SetupSFX(StateBase);
    mpPlayerState = static_cast<CSTATE_Player *>(m_pStateBase);
}

// 0x829203B0
int SFXObj_Treatments::GetAzimuthFromMixer(int enumval)
{
    return GetDMixOutput(enumval, Nicotine::DMixIO::DMX_AZIM);
}

// 0x829203C0
int SFXObj_Treatments::GetPitchFromMixer(int enumval)
{
    return GetDMixOutput(enumval, Nicotine::DMixIO::DMX_PITCH);
}

/**
  \brief For the local skater: starts the treatments sound with the treatment volumes, and tells the
         mixer whether a personal best is about to break (its progress is 1).
  \param t  Time since the last update (unused).
*/
// 0x82942DE0
void SFXObj_Treatments::UpdateParams(float t)
{
    if (!mpPlayerState->IsLocalSkater())
        return;

    if (mpTreatments == NULL)
    {
        mpTreatments = new Csis::Class_Treatment(0, 0, 0, 0, kTreatmentsPitchUnity, kTreatmentsLowPassOpen, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                                 kTreatmentsGameSpeedNormal, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                                 GlobalAttributesSingleton::Get().aud_treatments_default->volume_PB(),
                                                 GlobalAttributesSingleton::Get().aud_treatments_default->volume_newtrick(),
                                                 GlobalAttributesSingleton::Get().aud_treatments_default->volume_prelandwhoosh(),
                                                 GlobalAttributesSingleton::Get().aud_treatments_default->volume_bigvrb(),
                                                 GlobalAttributesSingleton::Get().aud_treatments_default->volume_outofbound(),
                                                 GlobalAttributesSingleton::Get().aud_treatments_default->volume_wind(),
                                                 GlobalAttributesSingleton::Get().aud_treatments_default->volume_bail(),
                                                 GlobalAttributesSingleton::Get().aud_treatments_default->volume_ownspot(),
                                                 GlobalAttributesSingleton::Get().aud_treatments_default->volume_rumble());
    }

    bool personalBestBreaking = false;
    const VisualDirector::VDReaderData &readerData = Sk8::Presentation::Get()->GetVisualDirectorPresentation().GetPresState()->GetVDReaderData();

    if (!Sk8::Presentation::Get()->IsInReplay())
    {
        for (int i = 0; !personalBestBreaking && i < kTreatmentsNumPersonalBests; ++i)
        {
            if (readerData.bPersonalBest[i] && readerData.sPersonalBestInfo[i].mNormalizedUntilBroken == 1.0f)
            {
                SetDMIX_Input(kTreatmentsMixInPersonalBest, kDMixInputMax);
                SetDMIX_Input(kTreatmentsMixInPersonalBestProgress, (int)(readerData.sPersonalBestInfo[i].mNormalizedUntilBroken * 32767.0f));
                personalBestBreaking = true;
            }
        }
    }

    if (!personalBestBreaking)
    {
        SetDMIX_Input(kTreatmentsMixInPersonalBest, 0);
        SetDMIX_Input(kTreatmentsMixInPersonalBestProgress, 0);
    }
}

/**
  \brief Sends the treatments sound's parameters: levels and mixer azimuth/pitch, the skater's game
         speed, rewind, air time, jump height and speed, the current event (bail, out of bounds,
         personal best, own the spot, tutorial new trick), the fun meter and the treatment volumes.
*/
// 0x829431D8
void SFXObj_Treatments::ProcessUpdate()
{
    if (mpTreatments == NULL)
        return;

    if (kEnableTreatments)
        mpTreatments->SetVolume(GetDMixOutput(kTreatmentsMixOutVolume, Nicotine::DMixIO::DMX_VOL));
    else
        mpTreatments->SetVolume(0);

    mpTreatments->SetDry_Level(kTreatmentsFullLevel);
    mpTreatments->SetWet_Level(0);
    mpTreatments->SetAzimuth(GetAzimuthFromMixer(kTreatmentsMixOutAzimuth));
    mpTreatments->SetPitch(GetPitchFromMixer(kTreatmentsMixOutPitch));
    mpTreatments->SetLow_Pass(kTreatmentsLowPassOpen);
    mpTreatments->SetHi_Pass(0);
    mpTreatments->SetGame_Speed((int)(mpPhysicsCtrl->GetGameSpeed() * 500.0f));
    mpTreatments->SetReplay_Forward(!mpPhysicsCtrl->IsRewinding());
    mpTreatments->SetTime_In_Air((int)(mpPhysicsCtrl->GetTimeInAir() * 1000.0f));
    mpTreatments->SetTime_in_Air_Remaining((int)(mpPhysicsCtrl->GetTimeToLand() * 1000.0f));
    // Jump height: 0..6 m to 0..1000.
    mpTreatments->SetJump_Height((int)eastl::min_alt(1000.0f, eastl::max_alt(0.0f, mpPhysicsCtrl->GetJumpHeight() * (1000.0f / 6.0f))));

    int speed = (int)(eastl::min_alt(1.0f, eastl::max_alt(0.0f, mpPhysicsCtrl->GetBoardSpeed() * 0.08f)) * 10000.0f);
    mpTreatments->SetSpeed(speed);
    mpTreatments->SetLanding_Velocity(speed);

    const VisualDirector::VDReaderData &readerData = Sk8::Presentation::Get()->GetVisualDirectorPresentation().GetPresState()->GetVDReaderData();

    mpTreatments->SetEvent_Type(kTreatmentsEventNone);
    mpTreatments->SetPB(0);
    mpTreatments->SetPB_Anticipation(0);
    mpTreatments->SetNew_Trick(0);
    mpTreatments->SetOut_Of_Bound(0);
    mpTreatments->SetOwn_The_Spot(0);
    mpTreatments->SetCelebration(0);

    // The tutorial plays the new trick treatment throughout.
    const AudioPresentation::GlobalData *globalData = Sk8::Presentation::Get()->GetAudioPresentation().GetGlobalData();
    if (globalData != NULL && globalData->challengeType == Challenge::eChallengeTypes_Tutorial)
        mpTreatments->SetNew_Trick(1);

    if (readerData.bBail)
    {
        mpTreatments->SetEvent_Type(kTreatmentsEventBail);
        mpTreatments->SetBail_Meter((int)(readerData.fBailSeverity * 1000.0f));
    }

    if (readerData.bOutOfBounds)
    {
        mpTreatments->SetEvent_Type(kTreatmentsEventOutOfBounds);
        mpTreatments->SetOut_Of_Bound(1);
        mpTreatments->SetOut_Of_Bound_Proximity((int)(readerData.fOutOfBoundsAmount * 10000.0f));
    }

    bool inPersonalBest = false;
    if (Sk8::Presentation::Get() != NULL && !Sk8::Presentation::Get()->IsInReplay())
    {
        for (int i = 0; i < kTreatmentsNumPersonalBests; ++i)
        {
            if (!readerData.bPersonalBest[i] || kPBAemsIndex[i] == -1)
                continue;

            mpTreatments->SetEvent_Type(kTreatmentsEventPersonalBest);
            mpTreatments->SetPB(1);
            mpTreatments->SetPB_Anticipation((int)(readerData.sPersonalBestInfo[i].mNormalizedUntilBroken * 100.0f));
            mpTreatments->SetPB_Break(readerData.sPersonalBestInfo[i].mNormalizedUntilBroken == 1.0f);
            mpTreatments->SetPB_Type(kPBAemsIndex[i]);

            // Personal bests 5, 9 and 10 celebrate once when all four wheels are first back on the
            // ground.
            if ((i == 5 || i == 9 || i == 10) && mbCheckForFirstFourWheels && mpPhysicsCtrl->GetNumWheelsOnGround() == 4)
            {
                mpTreatments->SetCelebration(1);
                mbCheckForFirstFourWheels = false;
            }

            inPersonalBest = true;
        }
    }

    if (!inPersonalBest)
        mbCheckForFirstFourWheels = true;

    mpTreatments->SetFun_Meter((int)(readerData.fFunMeter * 1000.0f));

    if (AudioSystemSingleton::Get().InOwnTheSpot())
    {
        mpTreatments->SetEvent_Type(kTreatmentsEventOwnTheSpot);
        mpTreatments->SetOwn_The_Spot(1);
    }

    mpTreatments->SetVolume_PB(GlobalAttributesSingleton::Get().aud_treatments_default->volume_PB());
    mpTreatments->SetVolume_New_Trick(GlobalAttributesSingleton::Get().aud_treatments_default->volume_newtrick());
    mpTreatments->SetVolume_Pre_Land_Whsh(GlobalAttributesSingleton::Get().aud_treatments_default->volume_prelandwhoosh());
    mpTreatments->SetVolume_Big_Vrb(GlobalAttributesSingleton::Get().aud_treatments_default->volume_bigvrb());
    mpTreatments->SetVolume_Out_of_Bound(GlobalAttributesSingleton::Get().aud_treatments_default->volume_outofbound());
    mpTreatments->SetVolume_Wind(GlobalAttributesSingleton::Get().aud_treatments_default->volume_wind());
    mpTreatments->CommitMemberData();
}

} // namespace Audio
} // namespace Sk8

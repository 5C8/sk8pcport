// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_Tricks: the flip trick sounds of the local skater: a Csis board flip sound
/// (Class_Flips) driven by the deck's angular speed while a flip trick is in the air, and the clothing
/// foley of the trick (C_pc_foley).

#include "sfxobj_tricks.hpp"

#include <math.h>
#include <new>

#include "audio/audioassetmanager.h"
#include "audio/audiosystem.h"
#include "audio/SFXCTL/sfxctl_physics.hpp"
#include "audio/sk8_aems_foley.h"
#include "audio/sk8_aems_skateboard.h"
#include "audio/States/state_player.hpp"
#include "challenge/challengestatus.h"
#include "generated/attribsys/classes/aud_clothing.h"
#include "juice/juicehookmanager.h"
#include "presentation/presentation.h"
#include "presentation/visualdirector/vdpresentationstate.h"
#include "presentation/visualdirector/vdreader.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/memory/memcategories.h"
#include "util/globalattributecollection.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<AudioAssetManager, DynamicMemorySingletonTypeTraits<AudioAssetManager> > AudioAssetManagerSingleton;
typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > GlobalAttributesSingleton;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;

enum
{
    // Mixer outputs of the tricks preset.
    kTricksMixOutAzimuth = 0,
    kTricksMixOutFlipVolume = 1,
    kTricksMixOutFlipPitch = 2,
    kTricksMixOutFlipLowPass = 3,
    kTricksMixOutFoleyVolume = 4,
    kTricksMixOutFoleyPitch = 5,
    kTricksMixOutFlangeWet = 6,         ///< flange effect level (local skater only)
    kTricksMixOutTrickOTTVolume = 7,
    kTricksMixOutXYZOTTVolume = 8,

    // Csis sound parameters.
    kTricksPitchUnity = 0x1000,
    kTricksLowPassOpen = 25000,         ///< open low-pass filter (Hz)
    kTricksFullLevel = 0x7FFF,
    kTricksAngularScale = 1000,         ///< the axis speed parameters run 0..1000

    kTricksNumPersonalBests = 11,       ///< entries of VDReaderData::bPersonalBest
    kTricksDefaultClothing = 1          ///< cloth type when kClothingType is -1
};

/// The default collection of aud_tricks.
#define SFXOBJ_TRICKS_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

static cVarIntRef kClothingType("Audio_PCFoley", "kClothingType", "Force Clothing Type", 1, -1, 4, NULL);

SndBase::TypeInfo SFXObj_Tricks::s_TypeInfo = { 65616, "SFXObj_Tricks", &SndBase::s_TypeInfo, SFXObj_Tricks::CreateObject };

// 0x829195A0
SndBase::TypeInfo *SFXObj_Tricks::GetTypeInfo() const
{
    return &SFXObj_Tricks::s_TypeInfo;
}

// 0x829195B0
const char *SFXObj_Tricks::GetTypeName() const
{
    return SFXObj_Tricks::s_TypeInfo.typeName;
}

/**
  \brief Creates a tricks sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x829508B0
SndBase *SFXObj_Tricks::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_Tricks *tricks = new (kMemCategory_Audio, "SFXObj_Tricks", EA::Allocator::MEM_PERM) SFXObj_Tricks;
        if (tricks != NULL)
            return tricks;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_Tricks), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_Tricks;
    }

    return NULL;
}

/**
  \brief Selects the default trick attributes and loads the flip tricks bank.
*/
// 0x829371E8
SFXObj_Tricks::SFXObj_Tricks()
    : mpPlayerState(NULL),
      mpBoardFlip(NULL),
      mpPCTricksFoley(NULL)
{
    mTricksAttrib.Change(SFXOBJ_TRICKS_COLLECTION_DEFAULT);
    AudioAssetManagerSingleton::Get().SyncLoad("Sk8_Air_Flip_Tricks.abk", eBankID_Tricks, 0, eAssetType_AEMSBank, 0);
}

/**
  \brief Stops the sounds and unloads the flip tricks bank.
*/
// 0x82937308
SFXObj_Tricks::~SFXObj_Tricks()
{
    Destroy();
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Tricks, 0);
}

/**
  \brief Stops and frees the board flip and the trick foley sound.
*/
// 0x82926950
void SFXObj_Tricks::Destroy()
{
    if (mpBoardFlip != NULL)
    {
        delete mpBoardFlip;
        mpBoardFlip = NULL;
    }

    if (mpPCTricksFoley != NULL)
    {
        delete mpPCTricksFoley;
        mpPCTricksFoley = NULL;
    }
}

// 0x829196B8
void SFXObj_Tricks::Detach()
{
    Destroy();
}

// 0x829196D0
int SFXObj_Tricks::GetController(int Index)
{
    return (Index == 0) ? 0 : -1;
}

/**
  \brief Takes psfxctl as the player physics controller when it is controller 0.
*/
// 0x829196E0
void SFXObj_Tricks::AttachController(SFXCTL *psfxctl)
{
    if (psfxctl->GetSFX_ID() == 0)
        mpPhysicsCtrl = static_cast<SFXCTL_PlayerPhysics *>(psfxctl);
}

/**
  \brief Switches the mixer output on and selects the second collection of the flange attributes.
*/
// 0x829269D8
void SFXObj_Tricks::InitSFX()
{
    SndBase::InitSFX();
    mFlangeClass = Attrib::Database::Get().GetClass(Attrib::Gen::aud_flange::ClassKey());
    mFlangeKey = mFlangeClass->GetNextCollection(mFlangeClass->GetFirstCollection());
    mFlangeAttrib.Change(mFlangeKey);
}

// 0x82919700
void SFXObj_Tricks::SetupSFX(CSTATE_Base *StateBase)
{
    SndBase::SetupSFX(StateBase);
    mpPlayerState = static_cast<CSTATE_Player *>(m_pStateBase);
}

/**
  \brief The mixer's azimuth output enumval, or 0 (straight ahead) when the player state does not use
         the mixer values.
*/
// 0x82919748
int SFXObj_Tricks::GetAzimuthFromMixer(int enumval)
{
    if (mpPlayerState != NULL && mpPlayerState->UseMixerValues())
        return GetDMixOutput(enumval, Nicotine::DMixIO::DMX_AZIM);
    else
        return 0;
}

/**
  \brief The mixer's pitch output enumval; unit pitch when the player state does not use the mixer
         values, 0 without a player state.
*/
// 0x829197D0
int SFXObj_Tricks::GetPitchFromMixer(int enumval)
{
    if (mpPlayerState == NULL)
        return 0;

    if (mpPlayerState->UseMixerValues())
        return GetDMixOutput(enumval, Nicotine::DMixIO::DMX_PITCH);

    return kTricksPitchUnity;
}

/**
  \brief Starts the trick sounds of the local skater.
  \param t  Time since the last update.
*/
// 0x82950A00
void SFXObj_Tricks::UpdateParams(float t)
{
    if (mpPlayerState->IsLocalSkater())
    {
        CheckForBoardFlips();
        CheckForTricks(t);
    }
}

// 0x82950A78
void SFXObj_Tricks::ProcessUpdate()
{
    UpdateBoardFlips();
    UpdateTricks();
}

/**
  \brief Starts the board flip sound when the skater performs a flip trick in the air: axis speeds
         from the deck's angular speed, the game state (personal best, tutorial, own the spot, fun
         meter) and the trick volumes.
*/
// 0x82937418
void SFXObj_Tricks::CheckForBoardFlips()
{
    if (!mTricksAttrib.PlayBoardFlip())
        return;

    if (!mpPhysicsCtrl->GetInAir() || !mpPhysicsCtrl->IsPerformingTrick() || mpBoardFlip != NULL)
        return;

    mCurTrick = mpPhysicsCtrl->TrickType();
    if (mCurTrick == -1)
        return;

    const rw::math::vpu::Vector3 angular = mpPhysicsCtrl->GetDeckLocalXYZAngularSpeed();
    const int xSpeed = GetAngularValue(angular.GetX(), mTricksAttrib.MaxValueX(), mTricksAttrib.MinInputX());
    const int ySpeed = GetAngularValue(angular.GetY(), mTricksAttrib.MaxValueY(), mTricksAttrib.MinInputY());
    const int zSpeed = GetAngularValue(angular.GetZ(), mTricksAttrib.MaxValueZ(), mTricksAttrib.MinInputZ());
    const int xVolume = mTricksAttrib.BoardFlipsVolX();
    const int yVolume = mTricksAttrib.BoardFlipsVolY();
    const int zVolume = mTricksAttrib.BoardFlipsVolZ();
    const int trickVolume = mTricksAttrib.TrickVol();

    const VisualDirector::VDReaderData &readerData = Sk8::Presentation::Get()->GetVisualDirectorPresentation().GetPresState()->GetVDReaderData();
    const int gameSpeed = (int)(mpPhysicsCtrl->GetGameSpeed() * 500.0f);
    const int jumpHeight = (int)(mpPhysicsCtrl->GetJumpFraction() * 10000.0f);
    const int funMeter = (int)(readerData.fFunMeter * 1000.0f);

    bool inPersonalBest = false;
    if (!Sk8::Presentation::Get()->IsInReplay())
    {
        for (int i = 0; i < kTricksNumPersonalBests && !inPersonalBest; ++i)
        {
            if (readerData.bPersonalBest[i])
                inPersonalBest = true;
        }
    }

    bool inTutorial = false;
    const AudioPresentation::GlobalData *globalData = Sk8::Presentation::Get()->GetAudioPresentation().GetGlobalData();
    if (globalData != NULL && globalData->challengeType == Challenge::eChallengeTypes_Tutorial)
        inTutorial = true;

    bool inOwnTheSpot = false;
    if (AudioSystemSingleton::Get().InOwnTheSpot())
        inOwnTheSpot = true;

    int localSkater = 0;
    int flangeWet = 0;
    if (static_cast<const CSTATE_Player *>(m_pStateBase)->IsLocalSkater())
    {
        localSkater = 1;
        flangeWet = GetDMixOutput(kTricksMixOutFlangeWet, Nicotine::DMixIO::DMX_VOL);
    }

    mpBoardFlip = new Csis::Class_Flips(0, kTricksFullLevel, 0, 0, kTricksPitchUnity, kTricksLowPassOpen, 0, zSpeed, ySpeed, xSpeed, gameSpeed,
                                        mCurTrick, jumpHeight, funMeter, inPersonalBest, inTutorial, 0, inOwnTheSpot,
                                        !mpPhysicsCtrl->IsRewinding(), zVolume, yVolume, xVolume, 0, trickVolume, 0, localSkater, flangeWet);
    char name[128];
    rw::core::stdc::Snprintf(name, sizeof(name), "Board Flip. trick = %d", mCurTrick);
    JuiceHookManagerSingleton::Get().SfxLogging(name);
}

/**
  \brief An axis speed parameter: |value| against max on a 0..1000 scale, 0 below lowvalue.
  \param value     Angular speed about the axis.
  \param max       Angular speed that gives 1000.
  \param lowvalue  Smallest parameter value that counts (smaller ones give 0).
*/
// 0x82919860
int SFXObj_Tricks::GetAngularValue(float value, float max, int lowvalue)
{
    int result = (int)(fabsf(value) / max * 1000.0f);
    if (result > kTricksAngularScale)
        result = kTricksAngularScale;
    if (result < lowvalue)
        result = 0;
    return result;
}

/**
  \brief Starts the clothing foley of a trick (cloth type from kClothingType) when the skater
         performs a trick in the air.
  \param t  Time since the last update (unused).
*/
// 0x82937938
void SFXObj_Tricks::CheckForTricks(float t)
{
    if (!GlobalAttributesSingleton::Get().aud_clothing_default->Tricks_Foley_Enabled())
        return;

    if (!mpPhysicsCtrl->GetInAir() || !mpPhysicsCtrl->IsPerformingTrick() || mpPCTricksFoley != NULL)
        return;

    const int trick = mpPhysicsCtrl->TrickType();
    if (trick == -1)
        return;

    int clothType = kClothingType;
    if (clothType == -1)
        clothType = kTricksDefaultClothing;

    mpPCTricksFoley = new Csis::C_pc_foley(0, 0, kTricksPitchUnity, 0, kTricksLowPassOpen, 0, 0, kTricksFullLevel, clothType, trick);
    char name[128];
    rw::core::stdc::Snprintf(name, sizeof(name), "Board Trick Foley. trick = %d", trick);
    JuiceHookManagerSingleton::Get().SfxLogging(name);
}

/**
  \brief Stops the board flip when the skater lands or the trick changes; otherwise sends its axis
         speeds, game speed and mixer levels, pitch, azimuth and filter.
*/
// 0x82926AB0
void SFXObj_Tricks::UpdateBoardFlips()
{
    if (!mTricksAttrib.PlayBoardFlip())
        return;

    if ((!mpPhysicsCtrl->GetInAir() || mpPhysicsCtrl->TrickType() != mCurTrick) && mpBoardFlip != NULL)
    {
        delete mpBoardFlip;
        mpBoardFlip = NULL;
        return;
    }

    if (!mpPhysicsCtrl->GetInAir() || mpBoardFlip == NULL)
        return;

    const rw::math::vpu::Vector3 angular = mpPhysicsCtrl->GetDeckLocalXYZAngularSpeed();
    const int xSpeed = GetAngularValue(angular.GetX(), mTricksAttrib.MaxValueX(), mTricksAttrib.MinInputX());
    const int ySpeed = GetAngularValue(angular.GetY(), mTricksAttrib.MaxValueY(), mTricksAttrib.MinInputY());
    const int zSpeed = GetAngularValue(angular.GetZ(), mTricksAttrib.MaxValueZ(), mTricksAttrib.MinInputZ());

    mpBoardFlip->SetX_axis_speed(xSpeed);
    mpBoardFlip->SetY_axis_speed(ySpeed);
    mpBoardFlip->SetZ_axis_speed(zSpeed);
    mpBoardFlip->SetGame_Speed((int)(mpPhysicsCtrl->GetGameSpeed() * 500.0f));
    mpBoardFlip->SetPitch(GetPitchFromMixer(kTricksMixOutFlipPitch));
    mpBoardFlip->SetVolume(GetDMixOutput(kTricksMixOutFlipVolume, Nicotine::DMixIO::DMX_VOL));
    mpBoardFlip->SetAzimuth(GetAzimuthFromMixer(kTricksMixOutAzimuth));
    mpBoardFlip->SetDry_Level(kTricksFullLevel);
    mpBoardFlip->SetWet_Level(0);
    mpBoardFlip->SetLowPass(GetDMixOutput(kTricksMixOutFlipLowPass, Nicotine::DMixIO::DMX_FREQ));
    mpBoardFlip->SetHiPass(0);
    mpBoardFlip->SetForward_Replay(!mpPhysicsCtrl->IsRewinding());

    int flangeWet = 0;
    if (static_cast<const CSTATE_Player *>(m_pStateBase)->IsLocalSkater())
        flangeWet = GetDMixOutput(kTricksMixOutFlangeWet, Nicotine::DMixIO::DMX_VOL);
    mpBoardFlip->SetFlange_Wet(flangeWet);

    mpBoardFlip->SetXYZ_OTT_Volume(GetDMixOutput(kTricksMixOutXYZOTTVolume, Nicotine::DMixIO::DMX_VOL));
    mpBoardFlip->SetTrick_OTT_Volume(GetDMixOutput(kTricksMixOutTrickOTTVolume, Nicotine::DMixIO::DMX_VOL));
    mpBoardFlip->CommitMemberData();
}

/**
  \brief Stops the trick foley when the skater lands or wipes out; otherwise sends its mixer level,
         azimuth and pitch.
*/
// 0x82937B90
void SFXObj_Tricks::UpdateTricks()
{
    if (!GlobalAttributesSingleton::Get().aud_clothing_default->Tricks_Foley_Enabled())
        return;

    if (mpPCTricksFoley == NULL)
        return;

    if (!mpPhysicsCtrl->GetInAir() || mpPhysicsCtrl->IsWipingOut())
    {
        delete mpPCTricksFoley;
        mpPCTricksFoley = NULL;
        return;
    }

    const int pitch = GetPitchFromMixer(kTricksMixOutFoleyPitch);
    mpPCTricksFoley->SetCommon_parms_Volume(GetDMixOutput(kTricksMixOutFoleyVolume, Nicotine::DMixIO::DMX_VOL));
    mpPCTricksFoley->SetCommon_parms_LowPass(kTricksLowPassOpen);
    mpPCTricksFoley->SetCommon_parms_HighPass(0);
    mpPCTricksFoley->SetCommon_parms_WetFX(0);
    mpPCTricksFoley->SetCommon_parms_DryFX(kTricksFullLevel);
    mpPCTricksFoley->SetCommon_parms_Azimuth(GetAzimuthFromMixer(kTricksMixOutAzimuth));
    mpPCTricksFoley->SetCommon_parms_Pitch(pitch);
    mpPCTricksFoley->CommitMemberData();
}

} // namespace Audio
} // namespace Sk8

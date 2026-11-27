// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_Clothing: the player's clothing foley: cloth flapping with speed, cloth falls on
/// wipe-outs, push-up/push-down while pushing and body slides along the ground.

#include "sfxobj_clothing.hpp"

#include <math.h>
#include <new>

#include "audio/audioassetmanager.h"
#include "audio/audiosystem.h"
#include "audio/music/musictasks.h"
#include "audio/SFXCTL/sfxctl_physics.hpp"
#include "audio/States/state_player.hpp"
#include "generated/attribsys/classes/aud_collisions.h"
#include "juice/juicehookmanager.h"
#include "util/globalattributecollection.h"
#include "xcore/impl/print.h"

// GetBodySlideInfo reads kSlideSurface and kShowBodySlideSurface, file statics of SFXObj_Contacts.cpp
// (PDB lines 44 and 63) that come first in the audioobjs_lib bulk build: this file compiles only in
// that unit (standalone C2065 expected).

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<AudioAssetManager, DynamicMemorySingletonTypeTraits<AudioAssetManager> > AudioAssetManagerSingleton;
typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > GlobalAttributesSingleton;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;

enum
{
    // Outputs of this object's mixer preset.
    kClothingMixOutAzimuth = 0,
    kClothingMixOutFlappingPitch = 1,
    kClothingMixOutFlappingVolume = 2,
    kClothingMixOutFlapVolume = 3,          ///< cloth flap layer of the flapping sound
    kClothingMixOutWindVolume = 4,          ///< wind layer of the flapping sound
    kClothingMixOutFallsPitch = 5,
    kClothingMixOutFallsVolume = 6,
    kClothingMixOutPushPitch = 7,
    kClothingMixOutPushVolume = 8,
    kClothingMixOutSlideDryFX = 9,
    kClothingMixOutSlidePitch = 10,

    // Csis sound parameters.
    kClothingPitchUnity = 0x1000,           ///< pitch that leaves the sample unchanged
    kClothingLowPassOpen = 25000,           ///< open low-pass filter (Hz)
    kClothingFullLevel = 0x7FFF,
    kClothingSpeedScale = 1000,             ///< Csis speed parameters run 0..1000

    // AudioAssetManager slots of the two banks (type 15, slots 0 and 1).
    kClothingBankType = 15,
    kClothingBankClothFlap = 0,
    kClothingBankBodySlide = 1
};

/// The default collection of aud_clothing.
#define SFXOBJ_CLOTHING_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

SndBase::TypeInfo SFXObj_Clothing::s_TypeInfo = { 65632, "SFXObj_Clothing", &SndBase::s_TypeInfo, SFXObj_Clothing::CreateObject };

// 0x8291EDB0
SndBase::TypeInfo *SFXObj_Clothing::GetTypeInfo() const
{
    return &SFXObj_Clothing::s_TypeInfo;
}

// 0x8291EDC0
const char *SFXObj_Clothing::GetTypeName() const
{
    return SFXObj_Clothing::s_TypeInfo.typeName;
}

/**
  \brief Creates a clothing sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x82953420
SndBase *SFXObj_Clothing::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_Clothing *clothing = new (kMemCategory_Audio, "SFXObj_Clothing", EA::Allocator::MEM_PERM) SFXObj_Clothing;
        if (clothing != NULL)
            return clothing;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_Clothing), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_Clothing;
    }

    return NULL;
}

/**
  \brief Loads the cloth flap and body slide banks and binds the default aud_clothing collection.
*/
// 0x829415A0
SFXObj_Clothing::SFXObj_Clothing()
    : mpPlayerState(NULL)
    , mpPhysicsCtrl(NULL)
    , mpFlapping(NULL)
    , mpClothFalls(NULL)
    , mbWasWipingOut(false)
    , mpPushUp(NULL)
    , mbWasGenerallyPushing(false)
    , mpPushDown(NULL)
    , mClothingAttrib()
{
    AudioAssetManagerSingleton::Get().SyncLoad("Clothflap.abk", kClothingBankType, kClothingBankClothFlap, eAssetType_AEMSBank, 0);
    mClothingAttrib.Change(SFXOBJ_CLOTHING_COLLECTION_DEFAULT);
    AudioAssetManagerSingleton::Get().SyncLoad("Bodyslide.abk", kClothingBankType, kClothingBankBodySlide, eAssetType_AEMSBank, 0);
    mTheBodySlide.Init();
}

// 0x8291EDD8
void SFXObj_Clothing::Detach()
{
    Destroy();
}

/**
  \brief Stops and deletes every clothing sound that plays.
*/
// 0x82928210
void SFXObj_Clothing::Destroy()
{
    if (mpFlapping != NULL)
    {
        delete mpFlapping;
        mpFlapping = NULL;
    }

    if (mpClothFalls != NULL)
    {
        delete mpClothFalls;
        mpClothFalls = NULL;
    }

    if (mpPushUp != NULL)
    {
        delete mpPushUp;
        mpPushUp = NULL;
    }

    if (mpPushDown != NULL)
    {
        delete mpPushDown;
        mpPushDown = NULL;
    }

    mTheBodySlide.SafeDestroy();
}

// 0x82941728
SFXObj_Clothing::~SFXObj_Clothing()
{
    Destroy();
    AudioAssetManagerSingleton::Get().UnLoad(kClothingBankType, kClothingBankClothFlap);
    AudioAssetManagerSingleton::Get().UnLoad(kClothingBankType, kClothingBankBodySlide);
}

/**
  \brief The controller slot for Index: the player physics controller is slot 0.
*/
// 0x8291EFD0
int SFXObj_Clothing::GetController(int Index)
{
    return (Index == 0) ? 0 : -1;
}

/**
  \brief Takes psfxctl as the player physics controller when it is controller 0.
*/
// 0x8291EFE0
void SFXObj_Clothing::AttachController(SFXCTL *psfxctl)
{
    if (psfxctl->GetSFX_ID() == 0)
        mpPhysicsCtrl = static_cast<SFXCTL_PlayerPhysics *>(psfxctl);
}

// 0x8291F000
void SFXObj_Clothing::InitSFX()
{
    SndBase::InitSFX();
}

// 0x8291F030
void SFXObj_Clothing::SetupSFX(CSTATE_Base *StateBase)
{
    SndBase::SetupSFX(StateBase);
    mpPlayerState = static_cast<CSTATE_Player *>(m_pStateBase);
}

/**
  \brief The mixer's azimuth output enumval, or 0 (straight ahead) when the player state does not use
         the mixer values.
*/
// 0x8291F078
int SFXObj_Clothing::GetAzimuthFromMixer(int enumval)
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
// 0x8291F100
int SFXObj_Clothing::GetPitchFromMixer(int enumval)
{
    if (mpPlayerState == NULL)
        return 0;

    if (mpPlayerState->UseMixerValues())
        return GetDMixOutput(enumval, Nicotine::DMixIO::DMX_PITCH);

    return kClothingPitchUnity;
}

/**
  \brief Starts and stops the clothing sounds from the player's physics.
  \param t  Time since the last update (unused).
*/
// 0x82956488
void SFXObj_Clothing::UpdateParams(float t)
{
    HandleFlapping();
    HandleFalls();
    HandleLegFoley();
    CheckForBodySlides();
}

/**
  \brief Leg foley while pushing: a push-up sound when the player starts pushing (until the push
         kicks off, a wipe-out or the end of pushing) and a push-down sound on every push kick.
*/
// 0x82941810
void SFXObj_Clothing::HandleLegFoley()
{
    if (!mClothingAttrib.Foley_Push_Enabled())
        return;

    bool isGenerallyPushing = mpPhysicsCtrl->IsGenerallyPushing();
    bool pushStarted = mpPhysicsCtrl->IsPushStarted();
    bool startedPushing = !mbWasGenerallyPushing && mpPhysicsCtrl->IsGenerallyPushing();

    if (mpPushUp == NULL)
    {
        if (startedPushing)
        {
            mpPushUp = new Csis::C_cloth_push_up(0, 0, kClothingPitchUnity, 0, kClothingLowPassOpen, 0, 0, 0);
            JuiceHookManagerSingleton::Get().SfxLogging("Cloth Push Up");
        }
    }
    else if (mpPhysicsCtrl->IsPushStarted() || mpPhysicsCtrl->IsWipingOut() || !mpPhysicsCtrl->IsGenerallyPushing())
    {
        delete mpPushUp;
        mpPushUp = NULL;
    }

    mbWasGenerallyPushing = isGenerallyPushing;

    if (pushStarted)
    {
        // Every push kick restarts the push-down sound.
        if (mpPushDown != NULL)
        {
            delete mpPushDown;
            mpPushDown = NULL;
        }

        mpPushDown = new Csis::C_cloth_Push_down(0, 0, kClothingPitchUnity, 0, kClothingLowPassOpen, 0, 0, 0);
        JuiceHookManagerSingleton::Get().SfxLogging("Cloth Push Down");
    }
    else if (mpPushDown != NULL && (!isGenerallyPushing || mpPhysicsCtrl->IsWipingOut()))
    {
        delete mpPushDown;
        mpPushDown = NULL;
    }
}

/**
  \brief Plays the cloth flapping sound while the player moves at least Min_Player_Speed (speed in
         thousandths of Max_Player_Speed), stops it below.
*/
// 0x82941B88
void SFXObj_Clothing::HandleFlapping()
{
    if (mClothingAttrib.Flapping_Enabled())
    {
        int adjusted = (int)((mpPhysicsCtrl->GetPlayerSpeed() / mClothingAttrib.Max_Player_Speed()) * (float)kClothingSpeedScale);
        if (adjusted >= mClothingAttrib.Min_Player_Speed())
        {
            if (mpFlapping == NULL)
            {
                mpFlapping = new Csis::C_cloth_flapping(0, 0, 0, adjusted, kClothingLowPassOpen, 0, 0, 0, 0, 0);
                JuiceHookManagerSingleton::Get().SfxLogging("Cloth Flapping");
            }
            return;
        }
    }

    if (mpFlapping != NULL)
    {
        delete mpFlapping;
        mpFlapping = NULL;
    }
}

/**
  \brief Plays the cloth falls sound when a wipe-out starts and stops it when the wipe-out is over.
*/
// 0x82941E18
void SFXObj_Clothing::HandleFalls()
{
    // The switch is read from the global default collection, the tumble speed from this object's.
    if (!GlobalAttributesSingleton::Get().aud_clothing_default->Foley_Falls_Enabled())
        return;

    bool isWipingOut = mpPhysicsCtrl->IsWipingOut();
    bool startedWipingOut = !mbWasWipingOut && mpPhysicsCtrl->IsWipingOut();
    int adjusted = (int)((mpPhysicsCtrl->GetTorsoAngularVel() / mClothingAttrib.Max_Tumble_Speed()) * (float)kClothingSpeedScale);

    if (mpClothFalls != NULL)
    {
        if (mpPhysicsCtrl->IsWipeOutOver() || !isWipingOut)
        {
            delete mpClothFalls;
            mpClothFalls = NULL;
        }
    }
    else if (startedWipingOut)
    {
        mpClothFalls = new Csis::C_cloth_falls(0, 0, 0, adjusted, kClothingLowPassOpen, 0, 0, 0);
        JuiceHookManagerSingleton::Get().SfxLogging("Cloth Falls");
    }

    mbWasWipingOut = isWipingOut;
}

/**
  \brief Starts a body slide sound when a body part slides faster than Slide_MinSpeedForSlideStart,
         stops it when the slide is at most Slide_MinSpeedForSlideStop or contact ends.
*/
// 0x82953570
void SFXObj_Clothing::CheckForBodySlides()
{
    if (!GlobalAttributesSingleton::Get().aud_collisions_default->BodySlideEnabled())
        return;

    eFootStepSurface material = eFootStepSurface_RoughConcrete;
    int speed = 0;
    bool play = false;
    GetBodySlideInfo(material, speed, play);

    if (mTheBodySlide.mpBodySlide != NULL)
    {
        if (speed <= GlobalAttributesSingleton::Get().aud_collisions_default->Slide_MinSpeedForSlideStop() || !play)
            mTheBodySlide.SafeDestroy();
    }
    else if (play)
    {
        if (speed > GlobalAttributesSingleton::Get().aud_collisions_default->Slide_MinSpeedForSlideStart())
        {
            mTheBodySlide.mpBodySlide = new Csis::C_body_slide(0, 0, 0, speed, kClothingLowPassOpen, 0, 0, 0, material,
                                                               mpPhysicsCtrl->IsWipingOut(), 0, 0);
            JuiceHookManagerSingleton::Get().SfxLogging("Body Slide");
        }
    }
}

/**
  \brief Gathers the player's body slide: whether any body part (head to legs) slides, the surface
         under it (the torso's wins) and the player's speed.
  \param material     Receives the footstep surface the slide sounds by (kSlideSurface overrides it).
  \param speed        Receives the player's speed in thousandths of Slide_MaxExpectedSpeedPlayer.
  \param incollision  Set when a body part slides; left unchanged otherwise.
*/
// 0x829420E0
void SFXObj_Clothing::GetBodySlideInfo(eFootStepSurface &material, int &speed, bool &incollision)
{
    pegasus::tAudioSurfaceType surface = pegasus::eAudioSurfaceType_Undefined;
    float playerSpeed = mpPhysicsCtrl->GetPlayerSpeed();

    // The feet are not part of a body slide.
    for (int part = Sk8::Physics::SKELETON_COLLISION_START; part < Sk8::Physics::SKELETON_COLLISION_LEFTFOOT; ++part)
    {
        if (fabs(mpPhysicsCtrl->GetSkeletonCollisionInfo().GetSlideSpeed((Sk8::Physics::SkeletonCollisionPart)part)) > 0.0)
        {
            incollision = true;

            pegasus::tAudioSurfaceType partSurface = mpPhysicsCtrl->GetSkeletonCollisionInfo().GetAudioSurfaceType((Sk8::Physics::SkeletonCollisionPart)part);
            if (partSurface != pegasus::eAudioSurfaceType_Undefined &&
                (part == Sk8::Physics::SKELETON_COLLISION_TORSO || surface == pegasus::eAudioSurfaceType_Undefined))
            {
                surface = partSurface;
            }
        }
    }

    speed = (int)((playerSpeed / GlobalAttributesSingleton::Get().aud_collisions_default->Slide_MaxExpectedSpeedPlayer()) * (float)kClothingSpeedScale);

    eAudioMaterialTypes audioMaterial = AudioSystemSingleton::Get().GetAudioMaterial(surface);
    material = eFootStepSurface_RoughConcrete;

    if (kSlideSurface != -1)
    {
        // Debug override of the slide surface.
        material = (eFootStepSurface)(int)kSlideSurface;
    }
    else if (audioMaterial != eAudioMaterialType_Max)
    {
        material = AudioSystemSingleton::Get().GetFootStepMaterial(audioMaterial);

        if (kShowBodySlideSurface)
        {
            switch (material)
            {
                case eFootStepSurface_SmoothConcrete:
#line 440
                    XCORE_PRINT("AudioSFX", "[SFX]  Surface mapped: From MaterialType: %d, to eFootStepSurface_SmoothConcrete\n", audioMaterial);
                    break;

                case eFootStepSurface_Wood:
#line 443
                    XCORE_PRINT("AudioSFX", "[SFX]  Surface mapped: From MaterialType: %d, to eFootStepSurface_Wood\n", audioMaterial);
                    break;

                case eFootStepSurface_RoughConcrete:
#line 446
                    XCORE_PRINT("AudioSFX", "[SFX]  Surface mapped: From MaterialType: %d, to eFootStepSurface_RoughConcrete\n", audioMaterial);
                    break;

                case eFootStepSurface_Dirt:
#line 449
                    XCORE_PRINT("AudioSFX", "[SFX]  Surface mapped: From MaterialType: %d, to eFootDragSurface_Dirt\n", audioMaterial);
                    break;

                default:
                    break;
            }
        }
    }
    else if (kShowBodySlideSurface)
    {
        // Untagged surface: the slide keeps the rough concrete default.
#line 460
        XCORE_PRINT("Audio", "WARNING: untagged surface mapped: From eAudioMaterialType_Max, to eFootStepSurface_RoughConcrete\n");
    }
}

/**
  \brief Updates the body slide sound: mixer azimuth, pitch and dry level, the slide's surface, speed
         and tumble speed, and the slide duration (Slide_TimeIncrement per update, up to 7000).
*/
// 0x82942588
void SFXObj_Clothing::UpdateBodySlides()
{
    if (mTheBodySlide.mpBodySlide == NULL)
        return;

    eFootStepSurface material = eFootStepSurface_RoughConcrete;
    int speed = 0;
    bool play;
    GetBodySlideInfo(material, speed, play);

    int adjusted = (int)((mpPhysicsCtrl->GetTorsoAngularVel() / GlobalAttributesSingleton::Get().aud_collisions_default->Max_Tumble_Speed_ForSlide()) * (float)kClothingSpeedScale);

    mTheBodySlide.mpBodySlide->SetCommon_parms_Volume(kClothingFullLevel);
    mTheBodySlide.mpBodySlide->SetCommon_parms_Azimuth(GetAzimuthFromMixer(kClothingMixOutAzimuth));
    mTheBodySlide.mpBodySlide->SetCommon_parms_Pitch(GetPitchFromMixer(kClothingMixOutSlidePitch));
    mTheBodySlide.mpBodySlide->SetCommon_parms_Speed(speed);
    mTheBodySlide.mpBodySlide->SetCommon_parms_DryFX(GetDMixOutput(kClothingMixOutSlideDryFX, Nicotine::DMixIO::DMX_VOL));
    mTheBodySlide.mpBodySlide->SetSurface_type(material);
    mTheBodySlide.mpBodySlide->SetTumble_speed(adjusted);
    mTheBodySlide.mpBodySlide->SetGround_slide(mpPhysicsCtrl->IsWipingOut());

    mTheBodySlide.duration += GlobalAttributesSingleton::Get().aud_collisions_default->Slide_TimeIncrement();
    mTheBodySlide.mpBodySlide->SetSlide_duration(mTheBodySlide.duration);

    mTheBodySlide.mpBodySlide->CommitMemberData();
}

/**
  \brief Updates the push-up and push-down sounds from the mixer (volume, azimuth, pitch).
*/
// 0x8291F190
void SFXObj_Clothing::UpdateLegFoley()
{
    if (mpPushUp != NULL)
    {
        mpPushUp->SetCommon_parms_Volume(GetDMixOutput(kClothingMixOutPushVolume, Nicotine::DMixIO::DMX_VOL));
        mpPushUp->SetCommon_parms_Azimuth(GetAzimuthFromMixer(kClothingMixOutAzimuth));
        mpPushUp->SetCommon_parms_Pitch(GetPitchFromMixer(kClothingMixOutPushPitch));
        mpPushUp->SetCommon_parms_LowPass(kClothingLowPassOpen);
        mpPushUp->SetCommon_parms_HighPass(0);
        mpPushUp->SetCommon_parms_WetFX(0);
        mpPushUp->SetCommon_parms_DryFX(kClothingFullLevel);
        mpPushUp->CommitMemberData();
    }

    if (mpPushDown != NULL)
    {
        mpPushDown->SetCommon_parms_Volume(GetDMixOutput(kClothingMixOutPushVolume, Nicotine::DMixIO::DMX_VOL));
        mpPushDown->SetCommon_parms_Azimuth(GetAzimuthFromMixer(kClothingMixOutAzimuth));
        mpPushDown->SetCommon_parms_Pitch(GetPitchFromMixer(kClothingMixOutPushPitch));
        mpPushDown->SetCommon_parms_LowPass(kClothingLowPassOpen);
        mpPushDown->SetCommon_parms_HighPass(0);
        mpPushDown->SetCommon_parms_WetFX(0);
        mpPushDown->SetCommon_parms_DryFX(kClothingFullLevel);
        mpPushDown->CommitMemberData();
    }
}

/**
  \brief Updates the cloth falls sound: mixer volume, azimuth and pitch, and the tumble speed in
         thousandths of Max_Tumble_Speed.
*/
// 0x8291F430
void SFXObj_Clothing::UpdateFalls()
{
    if (mpClothFalls == NULL)
        return;

    int tumbleSpeed = (int)((mpPhysicsCtrl->GetTorsoAngularVel() / mClothingAttrib.Max_Tumble_Speed()) * (float)kClothingSpeedScale);
    int volume = GetDMixOutput(kClothingMixOutFallsVolume, Nicotine::DMixIO::DMX_VOL);

    mpClothFalls->SetCommon_parms_Azimuth(GetAzimuthFromMixer(kClothingMixOutAzimuth));
    mpClothFalls->SetCommon_parms_Pitch(GetPitchFromMixer(kClothingMixOutFallsPitch));
    mpClothFalls->SetCommon_parms_Speed(tumbleSpeed);
    mpClothFalls->SetCommon_parms_Volume(volume);
    mpClothFalls->SetCommon_parms_LowPass(kClothingLowPassOpen);
    mpClothFalls->SetCommon_parms_HighPass(0);
    mpClothFalls->SetCommon_parms_WetFX(0);
    mpClothFalls->SetCommon_parms_DryFX(kClothingFullLevel);
    mpClothFalls->CommitMemberData();
}

/**
  \brief Updates the cloth flapping sound: the main, cloth flap and wind volumes (mixer outputs scaled
         by the Flapping_*_Vol attributes), azimuth, pitch and the player's speed.
*/
// 0x8291F650
void SFXObj_Clothing::UpdateFlapping()
{
    if (mpFlapping == NULL)
        return;

    int speed = (int)((mpPhysicsCtrl->GetPlayerSpeed() / mClothingAttrib.Max_Player_Speed()) * (float)kClothingSpeedScale);

    int mainVolume = GetDMixOutput(kClothingMixOutFlappingVolume, Nicotine::DMixIO::DMX_VOL);
    mpFlapping->SetCommon_parms_Volume((int)((float)mainVolume * mClothingAttrib.Flapping_Main_Vol()));
    mpFlapping->SetCommon_parms_Azimuth(GetAzimuthFromMixer(kClothingMixOutAzimuth));
    mpFlapping->SetCommon_parms_Pitch(GetPitchFromMixer(kClothingMixOutFlappingPitch));
    mpFlapping->SetCommon_parms_Speed(speed);
    mpFlapping->SetCommon_parms_LowPass(kClothingLowPassOpen);
    mpFlapping->SetCommon_parms_HighPass(0);
    mpFlapping->SetCommon_parms_WetFX(0);
    mpFlapping->SetCommon_parms_DryFX(kClothingFullLevel);

    int flapVolume = GetDMixOutput(kClothingMixOutFlapVolume, Nicotine::DMixIO::DMX_VOL);
    mpFlapping->SetCloth_flap_volume((int)((float)flapVolume * mClothingAttrib.Flapping_Flap_Vol()));

    int windVolume = GetDMixOutput(kClothingMixOutWindVolume, Nicotine::DMixIO::DMX_VOL);
    mpFlapping->SetWind_volume((int)((float)windVolume * mClothingAttrib.Flapping_Wind_Vol()));

    mpFlapping->CommitMemberData();
}

// 0x82942928
void SFXObj_Clothing::ProcessUpdate()
{
    UpdateBodySlides();
    UpdateFalls();
    UpdateFlapping();
    UpdateLegFoley();
}

} // namespace Audio
} // namespace Sk8

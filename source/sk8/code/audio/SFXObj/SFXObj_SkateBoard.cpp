// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_SkateBoard: the skateboard's own sounds: the rolling sound of each wheel pair
/// (grain players on hard surfaces, AEMS rolling patches on the others), pushes, carves and foot
/// braking, power-slide skids, deck squeaks, rattles, grit and rocks, spider cracks and the volume
/// ducking of surface patterns.

#include "sfxobj_skateboard.hpp"

#include <math.h>
#include <stdio.h>
#include <new>

#include "EASTL/algorithm.h"
#include "audio/audioassetmanager.h"
#include "audio/audiocore.h"
#include "audio/audiosystem.h"
#include "audio/SFXCTL/sfxctl_physics.hpp"
#include "audio/sk8_aems_rolling.h"
#include "audio/sk8_aems_skateboard.h"
#include "audio/States/state_player.hpp"
#include "generated/attribsys/classes/aud_rails.h"
#include "generated/attribsys/classes/aud_wheelslide.h"
#include "grainplayer/audboard.h"
#include "juice/juicehookmanager.h"
#include "presentation/presentation.h"
#include "rw/audio/core/plugins/complexringmod.h"
#include "rw/audio/core/plugins/highpassiir2.h"
#include "rw/audio/core/plugins/hilbert.h"
#include "rw/audio/core/plugins/lowpassiir2.h"
#include "rw/audio/core/plugins/pan2d1.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/submix.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/voice.h"
#include "rw/core/stdc/string.h"
#include "rw/math/random.h"
#include "rw/math/vpu.h"
#include "scaffold/core/memory/memcategories.h"
#include "util/globalattributecollection.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"
#if defined(SK8_PC)
#include "sk8pc/log.h"
#include <string.h>
#endif

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<AudioCore, DynamicMemorySingletonTypeTraits<AudioCore> > AudioCoreSingleton;
typedef SingletonHolder<AudioAssetManager, DynamicMemorySingletonTypeTraits<AudioAssetManager> > AudioAssetManagerSingleton;
typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > GlobalAttributesSingleton;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;

enum
{
    // Inputs of this object's mixer preset.
    kSkateBoardMixInSurfaceChange = 0,      ///< trigger: a wheel pair rolled onto another surface
    kSkateBoardMixInWheelSlide = 1,         ///< full while the wheels slide (power slide, revert)
    kSkateBoardMixInGForceBowl = 2,         ///< compression into a bowl (0..1 as 0..0x7FFF)
    kSkateBoardMixInGForceHill = 3,         ///< compression over a hill (0..1 as 0..0x7FFF)
    kSkateBoardMixInPushing = 4,            ///< full while the skater pushes

    // Outputs of this object's mixer preset.
    kSkateBoardMixOutAzimuth = 0,
    kSkateBoardMixOutRollingVolume = 1,     ///< rolling (grain player "load" voice, AEMS rolling dry level)
    kSkateBoardMixOutCarveVolume = 2,       ///< carve (grain player "no load" voice)
    kSkateBoardMixOutPitch = 3,
    kSkateBoardMixOutSkidVolume = 4,
    kSkateBoardMixOutSqueakVolume = 5,
    kSkateBoardMixOutRattleVolume = 6,
    kSkateBoardMixOutGritVolume = 7,
    kSkateBoardMixOutActivePitch = 8,       ///< pitch of grit, rocks and spider cracks
    kSkateBoardMixOutRocksVolume = 9,
    kSkateBoardMixOutSpiderCracksVolume = 10,
    kSkateBoardMixOutLowPass = 11,
    kSkateBoardMixOutHighPass = 12,
    kSkateBoardMixOutReverb = 13,           ///< reverb send / wet level of the rolling sounds and skids
    kSkateBoardMixOutRattleLowPass = 14,
    kSkateBoardMixOutRattleHighPass = 15,
    kSkateBoardMixOutRattleReverb = 16,
    kSkateBoardMixOutActiveLowPass = 17,    ///< low pass of grit, rocks and spider cracks
    kSkateBoardMixOutActiveHighPass = 18,
    kSkateBoardMixOutActiveReverb = 19,
    kSkateBoardMixOutSkidFlange = 20,       ///< flange wet level of the local skater's skid
    kSkateBoardMixOutFlangeLoad = 21,       ///< flange send of the local skater's "load" grain voice
    kSkateBoardMixOutFlangeNoLoad = 22,     ///< flange send of the local skater's "no load" grain voice

    // Plug-ins of a grain player voice (CreateSkateBoardVoice), in chain order.
    kSkateBoardVoiceSubMix = 0,             ///< the AudBoard grain player mixes into it
    kSkateBoardVoiceHighPass = 1,
    kSkateBoardVoiceLowPass = 2,
    kSkateBoardVoiceHilbert = 3,
    kSkateBoardVoiceRingMod = 4,            ///< frequency shift (pushes, carves, manuals, g-force)
    kSkateBoardVoiceFlangeSend = 5,
    kSkateBoardVoiceReverbSend = 6,
    kSkateBoardVoicePan = 7,
    kSkateBoardVoiceMasterSend = 8,
    kSkateBoardVoiceNumPlugIns = 9,
    kSkateBoardVoiceChannels = 2,

    // Surface parameter values of the SK8_AEMS_rolling project (Class_rolling surface), as
    // RollingSurfaceToAEMSIndex maps them; also the aud_aems_rolling MaxSpeed indices.
    kSkateBoardAEMSGrit = 0,
    kSkateBoardAEMSGrass = 1,
    kSkateBoardAEMSDirt = 2,
    kSkateBoardAEMSRocks = 3,
    kSkateBoardAEMSMetal = 4,
    kSkateBoardAEMSSpiderCracks = 5,
    kSkateBoardAEMSVehicle = 9,
    kSkateBoardAEMSManhole = 10,
    kSkateBoardAEMSGrate = 11,
    kSkateBoardAEMSDrain = 12,
    kSkateBoardRSurfaceGrind = 13,          ///< Class_rolling rSurface while grinding with no wheel on a surface
    kSkateBoardRSurfaceDefault = 3,         ///< rSurface of the grit, rocks and spider-crack sounds when created

    kSkateBoardFullLevel = 0x7FFF,          ///< full mixer input / Csis level
    kSkateBoardPitchUnity = 0x1000,         ///< Csis pitch that leaves a sample unchanged
    kSkateBoardFilterOpen = 25000,          ///< Csis low-pass frequency that lets everything through
    kSkateBoardSpeedMax = 10000,            ///< Csis speed of the top speed
    kSkateBoardSqueakSpeedMax = 1000,       ///< Class_Squeaks speed and velocity range
    kSkateBoardSqueakMinVelocity = 50,      ///< squeak velocities below this are silent
    kSkateBoardSqueakAngle = 15,
    kSkateBoardSlideAngleMax = 90,
    kSkateBoardRevertAngleMax = 45,         ///< slide angle a revert adds at most
    kSkateBoardRevertAngleStep = 5,         ///< slide angle a revert adds per update
    kSkateBoardRevertAngleDecay = 15,       ///< slide angle removed per update after a revert
    kSkateBoardLogLength = 128
};

/// Collection keys of the aud_skateboard class (Attrib hash of the collection name). Each rolling
/// surface has a hard-wheel and a soft-wheel ("...soft") collection; "default" is also the
/// default collection of aud_cracks and aud_aems_rolling.
#define SFXOBJ_SKATEBOARD_COLLECTION_DEFAULT            0xD7EDBD362D7D2152ull   // "default"
#define SFXOBJ_SKATEBOARD_COLLECTION_PLYWOOD            0xAF8EAB3B0227FD48ull   // "plywood"
#define SFXOBJ_SKATEBOARD_COLLECTION_ROUGHASPHALT       0x7EB8015B4C02405Eull   // "roughasphalt"
#define SFXOBJ_SKATEBOARD_COLLECTION_ROUGHCONCRETE      0x03721D0FA99A03C8ull   // "roughconcrete"
#define SFXOBJ_SKATEBOARD_COLLECTION_SMOOTHASPHALT      0x7C5912FC2DABF98Cull   // "smoothasphalt"
#define SFXOBJ_SKATEBOARD_COLLECTION_SMOOTHCONCRETE     0xFFB5E3E62E0B4943ull   // "smoothconcrete"
#define SFXOBJ_SKATEBOARD_COLLECTION_WOODRAMP           0x7947A259F181FDB4ull   // "woodramp"
#define SFXOBJ_SKATEBOARD_COLLECTION_AGGREGATE          0xB303AED8241530E2ull   // "aggregate"
#define SFXOBJ_SKATEBOARD_COLLECTION_PLYWOODSOFT        0x1258126B657708F0ull   // "plywoodsoft"
#define SFXOBJ_SKATEBOARD_COLLECTION_ROUGHASPHALTSOFT   0x943B1CB05BA9A6BAull   // "roughasphaltsoft"
#define SFXOBJ_SKATEBOARD_COLLECTION_ROUGHCONCRETESOFT  0xB29FADBBBC2F39C2ull   // "roughconcretesoft"
#define SFXOBJ_SKATEBOARD_COLLECTION_SMOOTHASPHALTSOFT  0xDC1009D50E327F8Full   // "smoothasphaltsoft"
#define SFXOBJ_SKATEBOARD_COLLECTION_SMOOTHCONCRETESOFT 0x607A6BC3D427DA49ull   // "smoothconcretesoft"
#define SFXOBJ_SKATEBOARD_COLLECTION_WOODRAMPSOFT       0x382B12636ED9D8DAull   // "woodrampsoft"
#define SFXOBJ_SKATEBOARD_COLLECTION_AGGREGATESOFT      0x863C58AC34BAD599ull   // "aggregatesoft"

SndBase::TypeInfo SFXObj_SkateBoard::s_TypeInfo = { 65536, "SFXObj_SkateBoard", &SndBase::s_TypeInfo, SFXObj_SkateBoard::CreateObject };
/// Names of the eAudioMaterialTypes values, for the rolling-surface debug output.
const char *gSurfaceTypes[84] = {
    "Asphalt_Smooth",
    "Asphalt_Rough",
    "Concrete_Polished",
    "Concrete_Rough",
    "Concrete_Aggregate",
    "Wood_Ramp",
    "Plywood",
    "Dirt",
    "Metal",
    "Grass",
    "Metal_Solid_Round_1",
    "Metal_Solid_Round_1_Up",
    "Metal_Solid_Round_2",
    "Metal_Solid_Square_1",
    "Metal_Solid_Square_2",
    "Metal_Hollow_Round_1",
    "Metal_Hollow_Round_1_Dead",
    "Metal_Hollow_Round_1_Dn",
    "Metal_Hollow_Round_2",
    "Metal_Hollow_Round_2_Dead",
    "Metal_Hollow_Round_2_Dn",
    "Metal_Hollow_Round_3",
    "Metal_Hollow_Round_4",
    "Metal_Hollow_Square_1",
    "Metal_Hollow_Square_2",
    "Metal_Hollow_Square_3",
    "Metal_Hollow_Square_3_Dead",
    "Metal_Hollow_Square_4",
    "Metal_Hollow_1",
    "Metal_Hollow_2",
    "Metal_Sheet",
    "Metal_Complex_1",
    "Metal_Complex_2",
    "Metal_Complex_3",
    "Metal_Complex_4",
    "Metal_Complex_5",
    "Metal_Complex_6",
    "Metal_Complex_7",
    "Metal_Complex_8",
    "Metal_Complex_Debris",
    "Wood_1",
    "Wood_1_Up",
    "Wood_2",
    "Wood_3",
    "Wood_3_Up",
    "Wood_4",
    "Plastic_1",
    "Plastic_2",
    "Plastic_3",
    "Plastic_4",
    "Glass_Thick_Large",
    "Glass_Thin_Small",
    "Concrete_Curb",
    "Concrete_Bench",
    "Leaves",
    "Bush",
    "Pottery",
    "Paper",
    "Cardboard",
    "Garbage_Bag",
    "Garbage_Spill",
    "Bottle",
    "Tile_Ceramic",
    "Marble_or_Slate",
    "Brick_Smooth",
    "Brick_Course",
    "Manhole_Metal",
    "Metal_Grate_Sewer",
    "Metal_Grate_Planter",
    "Board",
    "Truck",
    "Head",
    "Torso",
    "Leg",
    "Arm",
    "Foot",
    "Skin",
    "Denim",
    "Cotton",
    "BoneCrack",
    "BoneSnap",
    "FaceHit",
    "GroinHit",
    "nothing"
};
static cVarBoolRef kShowPowerSlideSurface("Audio_Debug", "kShowPowerSlideSurface", "Show Power Slide Surface Mapping", false, NULL);

// 0x829181D0
SndBase::TypeInfo *SFXObj_SkateBoard::GetTypeInfo() const
{
    return &SFXObj_SkateBoard::s_TypeInfo;
}

// 0x829181E0
const char *SFXObj_SkateBoard::GetTypeName() const
{
    return SFXObj_SkateBoard::s_TypeInfo.typeName;
}

/**
  \brief Creates a skateboard sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x82955668
SndBase *SFXObj_SkateBoard::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_SkateBoard *skateBoard = new (kMemCategory_Audio, "SFXObj_SkateBoard", EA::Allocator::MEM_PERM) SFXObj_SkateBoard;
        if (skateBoard != NULL)
            return skateBoard;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_SkateBoard), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_SkateBoard;
    }

    return NULL;
}

/**
  \brief Clears the sound slots, registers the voice plug-ins (InitVoices), loads the grain data
         of every hard and soft rolling surface and the AEMS banks of the skids, squeaks, rattles
         and active sounds, and selects the default rolling, crack and AEMS rolling attributes.
*/
// 0x8294F350
SFXObj_SkateBoard::SFXObj_SkateBoard()
    : mpPlayerState(NULL)
    , mFrontLeft(eRollingWheel_First)
    , mbWasInManual(false)
{
    mAddToAngle = 0;
    mGForceBowl = 0.0f;
    mGForceHill = 0.0f;
    mBoardGrainPlayer[0][eNormal] = NULL;
    mBoardGrainPlayer[0][eNoLoad] = NULL;
    mBoardGrainPlayer[1][eNormal] = NULL;
    mBoardGrainPlayer[1][eNoLoad] = NULL;
    mpWheelSkid = NULL;
    mpSqueaks = NULL;
    mPrevSign = false;
    mpRattle = NULL;
    mDefaultRollingAttrib.Change(SFXOBJ_SKATEBOARD_COLLECTION_DEFAULT);

    InitVoices();

    // Plywood (eSkateBoard_Plywood_*) is never loaded here, so pBoardData[0], [1], [14] and [15]
    // stay unset although GetSurfaceKey hands those slots out for plywood (as in the binary).
    LoadDataForSurface(SFXOBJ_SKATEBOARD_COLLECTION_ROUGHASPHALT, eSkateBoard_RoughAsphalt_Hard_Load, eSkateBoard_RoughAsphalt_Hard_NoLoad);
    LoadDataForSurface(SFXOBJ_SKATEBOARD_COLLECTION_ROUGHCONCRETE, eSkateBoard_RoughConcrete_Hard_Load, eSkateBoard_RoughConcrete_Hard_NoLoad);
    LoadDataForSurface(SFXOBJ_SKATEBOARD_COLLECTION_SMOOTHASPHALT, eSkateBoard_SmoothAsphalt_Hard_Load, eSkateBoard_SmoothAsphalt_Hard_NoLoad);
    LoadDataForSurface(SFXOBJ_SKATEBOARD_COLLECTION_SMOOTHCONCRETE, eSkateBoard_SmoothConcrete_Hard_Load, eSkateBoard_SmoothConcrete_Hard_NoLoad);
    LoadDataForSurface(SFXOBJ_SKATEBOARD_COLLECTION_WOODRAMP, eSkateBoard_WoodRamp_Hard_Load, eSkateBoard_WoodRamp_Hard_NoLoad);
    LoadDataForSurface(SFXOBJ_SKATEBOARD_COLLECTION_AGGREGATE, eSkateBoard_Aggregate_Hard_Load, eSkateBoard_Aggregate_Hard_NoLoad);
    LoadDataForSurface(SFXOBJ_SKATEBOARD_COLLECTION_ROUGHASPHALTSOFT, eSkateBoard_RoughAsphalt_Soft_Load, eSkateBoard_RoughAsphalt_Soft_NoLoad);
    LoadDataForSurface(SFXOBJ_SKATEBOARD_COLLECTION_ROUGHCONCRETESOFT, eSkateBoard_RoughConcrete_Soft_Load, eSkateBoard_RoughConcrete_Soft_NoLoad);
    LoadDataForSurface(SFXOBJ_SKATEBOARD_COLLECTION_SMOOTHASPHALTSOFT, eSkateBoard_SmoothAsphalt_Soft_Load, eSkateBoard_SmoothAsphalt_Soft_NoLoad);
    LoadDataForSurface(SFXOBJ_SKATEBOARD_COLLECTION_SMOOTHCONCRETESOFT, eSkateBoard_SmoothConcrete_Soft_Load, eSkateBoard_SmoothConcrete_Soft_NoLoad);
    LoadDataForSurface(SFXOBJ_SKATEBOARD_COLLECTION_WOODRAMPSOFT, eSkateBoard_WoodRamp_Soft_Load, eSkateBoard_WoodRamp_Soft_NoLoad);
    LoadDataForSurface(SFXOBJ_SKATEBOARD_COLLECTION_AGGREGATESOFT, eSkateBoard_Aggregate_Soft_Load, eSkateBoard_Aggregate_Soft_NoLoad);
#if defined(SK8_PC)
    // PC deviation (docs/DECISIONS.md 2026-11-21, docs/ps3_source.md): the PS3 disc has no soft-wheel grain banks
    // (*_soft.grain, named by the vault); a soft-wheel surface whose bank did not load rolls with the same surface's
    // hard-wheel bank (already loaded above). Xbox data has every soft bank and is unaffected.
    {
        static const int kSoftToHard[][2] = {
            {eSkateBoard_RoughAsphalt_Soft_Load, eSkateBoard_RoughAsphalt_Hard_Load},
            {eSkateBoard_RoughConcrete_Soft_Load, eSkateBoard_RoughConcrete_Hard_Load},
            {eSkateBoard_SmoothAsphalt_Soft_Load, eSkateBoard_SmoothAsphalt_Hard_Load},
            {eSkateBoard_SmoothConcrete_Soft_Load, eSkateBoard_SmoothConcrete_Hard_Load},
            {eSkateBoard_WoodRamp_Soft_Load, eSkateBoard_WoodRamp_Hard_Load},
            {eSkateBoard_Aggregate_Soft_Load, eSkateBoard_Aggregate_Hard_Load},
        };
        int reused = 0;
        for (const auto &m : kSoftToHard)
        {
            // the "no load" slot of each pair is the "load" slot + 1 and holds the same data (LoadDataForSurface)
            if (pBoardData[m[0]] == NULL && pBoardData[m[1]] != NULL)
            {
                pBoardData[m[0]] = pBoardData[m[1]];
                pBoardData[m[0] + 1] = pBoardData[m[1] + 1];
                ++reused;
            }
        }
        if (reused)
            sk8pc::Logf("[sk8pc] audio: %d soft-wheel grain banks missing (PS3 data): soft wheels use the hard-wheel banks\n", reused);
    }
#endif

    AudioAssetManagerSingleton::Get().SyncLoad("WHEEL_SKID_BANK.abk", eBankID_SkateBoard, eSkateBoard_Skids, eAssetType_AEMSBank, 0);
    AudioAssetManagerSingleton::Get().SyncLoad("Brd_Squeaks.abk", eBankID_SkateBoard, eSkateBoard_Squeaks, eAssetType_AEMSBank, 0);
    AudioAssetManagerSingleton::Get().SyncLoad("Rolling_Rattles.abk", eBankID_SkateBoard, eSkateBoard_Rattle, eAssetType_AEMSBank, 0);
    AudioAssetManagerSingleton::Get().SyncLoad("PatchBank_Objects.abk", eBankID_SkateBoard, eSkateBoard_Objects, eAssetType_AEMSBank, 0);
    AudioAssetManagerSingleton::Get().SyncLoad("PatchBank_RocksBounce.abk", eBankID_SkateBoard, eSkateBoard_Rocks, eAssetType_AEMSBank, 0);
    AudioAssetManagerSingleton::Get().SyncLoad("PatchBank_Rolling_Surfaces.abk", eBankID_SkateBoard, eSkateBoard_Surfaces, eAssetType_AEMSBank, 0);
    AudioAssetManagerSingleton::Get().SyncLoad("PatchBank_SpiderCracks.abk", eBankID_SkateBoard, eSkateBoard_SpiderCracks, eAssetType_AEMSBank, 0);

    mpGrit = NULL;
    mpRocks = NULL;
    for (int wheel = 0; wheel < eRollingWheel_Max; ++wheel)
    {
        mpRolling[wheel] = NULL;
        mbGrainsInitialized[wheel] = false;
        mAEMSRollingID[wheel] = 0;
        mbIsRolling[wheel] = false;
    }

    mpSpiderCracks = NULL;
    mDefaultCracksAttrib.Change(SFXOBJ_SKATEBOARD_COLLECTION_DEFAULT);
    mAEMSRollingAttrib.Change(SFXOBJ_SKATEBOARD_COLLECTION_DEFAULT);
}

/**
  \brief Stops every sound (Destroy) and unloads the object's asset slots.
*/
// 0x82955750
SFXObj_SkateBoard::~SFXObj_SkateBoard()
{
    Destroy();

    for (int slot = 0; slot < eSkateBoard_Max; ++slot)
        AudioAssetManagerSingleton::Get().UnLoad(eBankID_SkateBoard, slot);
}

/**
  \brief Stops the grain players, frees their voices and deletes them, and deletes the AEMS
         rolling, skid, squeak, rattle, grit and rocks sounds. The spider-crack sound is not
         deleted here (as in the binary).
*/
// 0x8294FA68
void SFXObj_SkateBoard::Destroy()
{
    for (int wheel = 0; wheel < eRollingWheel_Max; ++wheel)
    {
        if (mbGrainsInitialized[wheel])
        {
            if (mBoardGrainPlayer[wheel][eNormal] != NULL)
                mBoardGrainPlayer[wheel][eNormal]->Destroy();
            if (mBoardGrainPlayer[wheel][eNoLoad] != NULL)
                mBoardGrainPlayer[wheel][eNoLoad]->Destroy();
            mbGrainsInitialized[wheel] = false;
        }

        FreeSkateBoardVoice(wheel, eNormal);
        FreeSkateBoardVoice(wheel, eNoLoad);

        if (mpRolling[wheel] != NULL)
        {
            delete mpRolling[wheel];
            mpRolling[wheel] = NULL;
        }

        mbIsRolling[wheel] = false;
    }

    for (int wheel = 0; wheel < eRollingWheel_Max; ++wheel)
    {
        for (int type = 0; type < eMaxTypes; ++type)
        {
            if (mBoardGrainPlayer[wheel][type] != NULL)
            {
                delete mBoardGrainPlayer[wheel][type];
                mBoardGrainPlayer[wheel][type] = NULL;
            }
        }
    }

    if (mpSqueaks != NULL)
    {
        delete mpSqueaks;
        mpSqueaks = NULL;
    }

    if (mpWheelSkid != NULL)
    {
        delete mpWheelSkid;
        mpWheelSkid = NULL;
    }

    if (mpRattle != NULL)
    {
        delete mpRattle;
        mpRattle = NULL;
    }

    EndActiveSounds();
}

// 0x82918438
void SFXObj_SkateBoard::Detach()
{
    Destroy();
}

/**
  \brief Scales |value| / max to 0..1000.
  \param value     The angular value.
  \param max       The value that gives 1000.
  \param lowvalue  Results below it give 0.
  \return          0..1000.
*/
// 0x82918450
int SFXObj_SkateBoard::GetAngularValue(float value, float max, int lowvalue)
{
    int result = (int)(fabs(value) / max * 1000.0f);
    if (result > 1000)
        result = 1000;
    if (result < lowvalue)
        return 0;
    return result;
}

// 0x829184A0
void SFXObj_SkateBoard::SetupSFX(CSTATE_Base *StateBase)
{
    SndBase::SetupSFX(StateBase);
    mpPlayerState = static_cast<CSTATE_Player *>(m_pStateBase);
}

/**
  \brief The mixer's azimuth output enumval while the player state uses the mixer values or the
         skater bails, else 0 (straight ahead).
*/
// 0x82926138
int SFXObj_SkateBoard::GetAzimuthFromMixer(int enumval)
{
    if (mpPlayerState != NULL && (mpPlayerState->UseMixerValues() || mpPhysicsCtrl->InBailState()))
        return GetDMixOutput(enumval, Nicotine::DMixIO::DMX_AZIM);
    else
        return 0;
}

/**
  \brief The mixer's pitch output enumval; unit pitch when the player state does not use the mixer
         values, 0 without a player state.
*/
// 0x829184E8
int SFXObj_SkateBoard::GetPitchFromMixer(int enumval)
{
    if (mpPlayerState != NULL)
    {
        if (mpPlayerState->UseMixerValues())
            return GetDMixOutput(enumval, Nicotine::DMixIO::DMX_PITCH);
        return kSkateBoardPitchUnity;
    }

    return 0;
}

/**
  \brief The controller slot for Index: the player physics controller is slot 0, the player
         position controller slot 1.
*/
// 0x82918578
int SFXObj_SkateBoard::GetController(int Index)
{
    switch (Index)
    {
        case 0:
            return 0;
        case 1:
            return 1;
        default:
            return -1;
    }
}

/**
  \brief Takes psfxctl as the player physics controller (0) or the player position controller (1).
*/
// 0x829185A8
void SFXObj_SkateBoard::AttachController(SFXCTL *psfxctl)
{
    switch (psfxctl->GetSFX_ID())
    {
        case 0:
            mpPhysicsCtrl = static_cast<SFXCTL_PlayerPhysics *>(psfxctl);
            // Binary bug, kept: no break, so the physics controller is also taken as the
            // position controller.
        case 1:
            mpSFXCTLPlayerPosition = static_cast<SFXCTL_3DObjPos *>(psfxctl);
            break;
    }
}

/**
  \brief Switches the mixer output on, creates the four grain players, resets the surfaces, turn,
         braking, push and surface-pattern state, starts the local skater's grit and rocks
         (StartActiveSounds) and selects the first flange collection.
*/
// 0x829261F0
void SFXObj_SkateBoard::InitSFX()
{
    SndBase::InitSFX();

    for (int i = 0; i < eRollingWheel_Max; ++i)
    {
        for (int j = 0; j < eMaxTypes; ++j)
        {
#line 306
            XCORE_ASSERT(mBoardGrainPlayer[i][j] == 0);
            mBoardGrainPlayer[i][j] = new (kMemCategory_Audio, "AudBoard", EA::Allocator::MEM_PERM) AudBoard;
        }

        mSurfaceType[i] = eSurfaceType_Max;
        mCurrentRollingType[i] = eRollingType_Grain;
    }

    mSurfaceKey = SFXOBJ_SKATEBOARD_COLLECTION_DEFAULT;
    mfTurnIntensity = 0.0f;
    mfLastTurnIntensity = 0.0f;
    mfBreakingIntensity = 0.0f;
    mPushScale.ClearStages();
    mPushFrequency.ClearStages();

    if (static_cast<const CSTATE_Player *>(m_pStateBase)->IsLocalSkater())
        StartActiveSounds();

    mCurrentSurfacePattern = pegasus::eSurfacePatternType_None;
    mPatternScale.ClearStages();
    mbDuckingForSurfacePattern = false;

    mFlangeClass = Attrib::Database::Get().GetClass(Attrib::Gen::aud_flange::ClassKey());
    mFlangeKey = mFlangeClass->GetFirstCollection();
    mFlangeAttrib.Change(mFlangeKey);
}

/**
  \brief Loads the grain data file of a rolling surface into two asset slots.
  \param key     The surface's aud_skateboard collection (its GrainFile names the data).
  \param Load    Asset slot of the "load" grain player.
  \param NoLoad  Asset slot of the "no load" grain player (gets the same data).
*/
// 0x829322F0
void SFXObj_SkateBoard::LoadDataForSurface(unsigned __int64 key, eSkateBoardSFX Load, eSkateBoardSFX NoLoad)
{
    // The attributes are read through the leading wheel pair's instance (mFrontLeft), which the
    // surface updates select again later.
    mSkateboardAttrib[mFrontLeft].Change(key);

    char path[256];
    sprintf(path, "%s", mSkateboardAttrib[mFrontLeft].GrainFile());
    char *data = AudioAssetManagerSingleton::Get().SyncLoad(path, eBankID_SkateBoard, Load, eAssetType_Data, 0);
    pBoardData[Load] = data;
    pBoardData[NoLoad] = data;
}

/**
  \brief Follows the surface under each wheel pair (both for the local skater, the leading pair
         for others). When a pair rolls onto another surface, the mixer gets the surface-change
         trigger, the old rolling sound stops (or, for the local skater, moves over to the other
         pair when that one is silent), and the new surface's rolling sound starts: the two grain
         players on hard surfaces, an AEMS rolling patch on the others.
*/
// 0x82955880
void SFXObj_SkateBoard::UpdateSurfaceType()
{
    SetDMIX_Input(kSkateBoardMixInSurfaceChange, 0);

    for (int i = 0; i < eRollingWheel_Max; ++i)
    {
        eRollingWheel wheel = mFrontLeft;
        if (i == 1)
            wheel = (eRollingWheel)(wheel == eRollingWheel_First);
        eRollingWheel otherWheel = (eRollingWheel)(wheel == eRollingWheel_First);

        eSurfaceTypes surface = GetSurfaceType(wheel);
        if (surface != mSurfaceType[wheel])
        {
            if (mSurfaceType[wheel] != eSurfaceType_Max)
            {
                SetDMIX_Input(kSkateBoardMixInSurfaceChange, kSkateBoardFullLevel);

                if (!static_cast<const CSTATE_Player *>(m_pStateBase)->IsLocalSkater() || mbIsRolling[otherWheel])
                {
                    // Stop this pair's rolling sound.
                    if (mCurrentRollingType[wheel] == eRollingType_AEMS)
                    {
                        if (mpRolling[wheel] != NULL)
                        {
                            delete mpRolling[wheel];
                            mpRolling[wheel] = NULL;
                        }
                    }
                    else if (mbGrainsInitialized[wheel])
                    {
                        mBoardGrainPlayer[wheel][eNormal]->Destroy();
                        mBoardGrainPlayer[wheel][eNoLoad]->Destroy();
                        mbGrainsInitialized[wheel] = false;
                        FreeSkateBoardVoice(wheel, eNormal);
                        FreeSkateBoardVoice(wheel, eNoLoad);
                    }

                    mbIsRolling[wheel] = false;
                }
                else
                {
                    // The other pair is silent: it becomes the leading pair and takes the new surface.
                    eRollingWheel swap = wheel;
                    wheel = otherWheel;
                    otherWheel = swap;
                    mFrontLeft = (eRollingWheel)(mFrontLeft == eRollingWheel_First);
                }
            }

            mSurfaceType[wheel] = surface;
            if (surface != eSurfaceType_Max)
            {
                int LoadIndex = 0;
                int NoLoadIndex = 0;
                mSurfaceKey = GetSurfaceKey(surface, &LoadIndex, &NoLoadIndex);
                mSkateboardAttrib[wheel].Change(mSurfaceKey);

                eRollingType rollingType = GetRollingType(mSurfaceType[wheel]);

                // Both pairs on the same surface: only the first one sounds.
                if (surface != mSurfaceType[otherWheel])
                {
                    if (rollingType == eRollingType_AEMS)
                    {
                        mAEMSRollingID[wheel] = RollingSurfaceToAEMSIndex(surface);
                        mpRolling[wheel] = new Csis::Class_rolling(0, 0, kSkateBoardPitchUnity, 0, mAEMSRollingID[wheel], 0, surface, 0, 0,
                                                                   kSkateBoardFilterOpen, 0, kSkateBoardFullLevel);

                        char name[kSkateBoardLogLength];
                        rw::core::stdc::Snprintf(name, sizeof(name), "AEMS Rolling: %d", mAEMSRollingID[wheel]);
                        JuiceHookManagerSingleton::Get().SfxLogging(name);
                    }
#if defined(SK8_PC)
                    // PC port: a surface whose grain bank is not in the data (the vault names wood_ply_*.grain,
                    // shipped on neither disc, and the PS3 disc has no *_soft.grain: docs/ps3_source.md) gets no
                    // grain rolling sound instead of grain players on a NULL bank (AudBoard::Initialze reads it).
                    // The updates and the teardown only touch initialized pairs (mbGrainsInitialized).
                    else if (pBoardData[LoadIndex] == NULL || pBoardData[NoLoadIndex] == NULL)
                    {
                        static bool sLogged = false;
                        if (!sLogged)
                        {
                            sLogged = true;
                            sk8pc::Logf("[sk8pc] audio: no grain bank for rolling surface %d (wheel type %d): no grain rolling sound\n",
                                        int(surface), int(GetWheelType()));
                        }
                    }
#endif
                    else
                    {
                        CreateSkateBoardVoice(wheel, eNormal);
                        mBoardGrainPlayer[wheel][eNormal]->Initialze(*voicePlugInPtrs[wheel][eNormal], pBoardData[LoadIndex]);
                        mBoardGrainPlayer[wheel][eNormal]->mGrainParams = mSkateboardAttrib[wheel].GrainParams(eNormal);
                        mBoardGrainPlayer[wheel][eNormal]->Start();

                        CreateSkateBoardVoice(wheel, eNoLoad);
                        mBoardGrainPlayer[wheel][eNoLoad]->Initialze(*voicePlugInPtrs[wheel][eNoLoad], pBoardData[NoLoadIndex]);
                        mBoardGrainPlayer[wheel][eNoLoad]->mGrainParams = mSkateboardAttrib[wheel].GrainParams(eNoLoad);
                        mBoardGrainPlayer[wheel][eNoLoad]->Start();

                        mbGrainsInitialized[wheel] = true;

                        char name[kSkateBoardLogLength];
                        rw::core::stdc::Snprintf(name, sizeof(name), "Rolling Sound. Surface = %d", surface);
                        JuiceHookManagerSingleton::Get().SfxLogging(name);
                    }

                    mbIsRolling[wheel] = true;

                    if (wheel == mFrontLeft)
                        mSlopeFootBreak.Initialize(mSkateboardAttrib[wheel].FootBreakingParams());
                }

                mCurrentRollingType[wheel] = rollingType;
            }
        }

        // Other skaters only sound their leading pair.
        if (!static_cast<const CSTATE_Player *>(m_pStateBase)->IsLocalSkater())
            break;
    }
}

/**
  \brief Updates the push, rattle, turn and foot-braking state of the rolling sound: a push
         starts the push volume and frequency envelopes (smaller the faster the board goes) and,
         on a grain surface, a new rattle; foot braking against the direction of travel raises the
         braking intensity through the foot-brake slope.
  \param t  Time since the last update.
*/
// 0x82932438
void SFXObj_SkateBoard::UpdateRolling(float t)
{
    mSlopeFootBreak.Initialize(mSkateboardAttrib[mFrontLeft].FootBreakingParams());

    if (mpPhysicsCtrl->IsPushing())
        SetDMIX_Input(kSkateBoardMixInPushing, kSkateBoardFullLevel);
    else
        SetDMIX_Input(kSkateBoardMixInPushing, 0);

    if (mpPhysicsCtrl->IsPushStarted())
    {
        float startScale = mPushScale.IsFinished() ? 1.0f : mPushScale.GetValue();

        // Board speed in km/h, relative to the speed where a push has its smallest effect.
        float speed = (mpPhysicsCtrl->GetBoardSpeed() - 1.0f) * 3.6f;
        float speedRatio = eastl::min_alt(1.0f, eastl::max_alt(0.0f, speed / mSkateboardAttrib[mFrontLeft].Push_Max_Speed()));

        // Volume envelope: attack to the push volume, sustain, decay back to 1.
        float pushScale = mSkateboardAttrib[mFrontLeft].Push_Factor()
                          + (mSkateboardAttrib[mFrontLeft].Push_Factor_At_Max() - mSkateboardAttrib[mFrontLeft].Push_Factor()) * speedRatio;
        mPushScale.ClearStages();
        mPushScale.AddStage(startScale, pushScale, mSkateboardAttrib[mFrontLeft].Push_Attack(), Utils::LINEAR);
        mPushScale.AddLinkedStage(pushScale, mSkateboardAttrib[mFrontLeft].Push_Sustain(), Utils::LINEAR);
        mPushScale.AddLinkedStage(1.0f, mSkateboardAttrib[mFrontLeft].Push_Decay(), Utils::LINEAR);

        // Frequency envelope: attack to the push frequency shift, sustain, decay back to 0.
        float pushShift = mSkateboardAttrib[mFrontLeft].Push_Frequency_Shift()
                          + (mSkateboardAttrib[mFrontLeft].Push_Frequency_Shift_At_Max() - mSkateboardAttrib[mFrontLeft].Push_Frequency_Shift()) * speedRatio;
        mPushFrequency.ClearStages();
        mPushFrequency.AddStage(0.0f, pushShift, mSkateboardAttrib[mFrontLeft].Push_Frequency_Attack(), Utils::LINEAR);
        mPushFrequency.AddLinkedStage(pushShift, mSkateboardAttrib[mFrontLeft].Push_Frequency_Sustain(), Utils::LINEAR);
        mPushFrequency.AddLinkedStage(0.0f, mSkateboardAttrib[mFrontLeft].Push_Frequency_Decay(), Utils::LINEAR);

        if (mpRattle != NULL)
        {
            delete mpRattle;
            mpRattle = NULL;
        }

        if (mCurrentRollingType[mFrontLeft] == eRollingType_Grain)
        {
            int rattleSpeed = (int)(eastl::min_alt(1.0f, eastl::max_alt(0.0f, speed / mSkateboardAttrib[mFrontLeft].Rattle_MaxSpeed())) * 10000.0f);
            eRattleSurface rattleSurface = GetRattleSurface();
            mpRattle = new Csis::Rolling_Rattle_Class(0, 0, kSkateBoardPitchUnity, rattleSpeed, rattleSurface, 0, 1, 0, kSkateBoardFilterOpen, 0,
                                                      kSkateBoardFullLevel);

            char name[kSkateBoardLogLength];
            rw::core::stdc::Snprintf(name, sizeof(name), "Rattle: %d", rattleSurface);
            JuiceHookManagerSingleton::Get().SfxLogging(name);
        }
    }

    if (!mPushScale.IsFinished())
        mPushScale.Update(t);
    if (!mPushFrequency.IsFinished())
        mPushFrequency.Update(t);

    mfTurnIntensity = GetTurnIntensity();

    if (mpPhysicsCtrl->IsFootBrake())
    {
        using namespace rw::math::vpu;

        Vector3 acceleration = mpPhysicsCtrl->GetAcceleration();
        Vector3 velocity = mpPhysicsCtrl->GetVelocity();
        float deceleration = Magnitude(acceleration);
        float direction = Dot(Normalize(acceleration), Normalize(velocity));

        // Only braking against the direction of travel counts.
        if (direction < 0.0f)
        {
            mfBreakingIntensity = SmoothData(mfBreakingIntensity, mSlopeFootBreak.GetValue(fabs(direction) * deceleration), 0.05f);
            return;
        }
    }

    mfBreakingIntensity = SmoothData(mfBreakingIntensity, 0.0f, 0.05f);
}

/**
  \brief Moves current towards target by at most maxChange.
*/
// 0x829185E0
float SFXObj_SkateBoard::SmoothData(float current, float target, float maxChange)
{
    if (target - current > maxChange)
        return current + maxChange;
    if (current - target > maxChange)
        return current - maxChange;
    return target;
}

/**
  \brief Reads the game state for this update (g-force, surfaces, push and braking, voices) and
         starts or stops the skid, squeak, spider-crack and surface-pattern sounds.
  \param t  Time since the last update.
*/
// 0x82955F48
void SFXObj_SkateBoard::UpdateParams(float t)
{
    if (mpPlayerState->IsAttached())
    {
        UpdateGForce();
        UpdateSurfaceType();
        UpdateRolling(t);
        UpdateVoices();
        CheckForSkids();
        CheckForSqueaks();
        CheckForSpiderCracks();
        CheckForPatternScaling(t);
    }
}

/**
  \brief Evaluates the cubic Bezier curve whose control values are the y column (m[1], m[5], m[9],
         m[13]) of curve, at value (0..1).
*/
// 0x82918628
float GetValueFromSpline(float value, const Attrib::Types::Matrix *curve)
{
    float invT = 1.0f - value;
    float t = 1.0f - invT;
    return (t * t * t) * curve->m[1] + ((curve->m[5] * t + curve->m[9] * invT) * t * invT) * 3.0f + (invT * invT * invT) * curve->m[13];
}

/**
  \brief The board speed (raised by a push in progress) as a Csis speed (0..10000) of an AEMS
         rolling surface.
  \param surface  The aud_aems_rolling MaxSpeed index, or -1 for a top speed of 45 km/h.
*/
// 0x829263E8
int SFXObj_SkateBoard::GetAEMSSpeed(int surface)
{
    float speed = mpPhysicsCtrl->GetBoardSpeed();
    if (!mPushScale.IsFinished())
        speed = mPushScale.GetValue() * mpPhysicsCtrl->GetBoardSpeed();

    float maxSpeed = 45.0f;
    if (surface != -1)
        maxSpeed = mAEMSRollingAttrib.MaxSpeed(surface);

    return (int)(eastl::min_alt(1.0f, eastl::max_alt(0.0f, speed / maxSpeed * 3.6f)) * 10000.0f);
}

/**
  \brief Updates the sounds: the flange azimuth, each rolling pair's grain players (intensity from
         the speed ramp, volume from the mixer, turn, braking, manual, surface ducking and g-force)
         or AEMS rolling patch, then the skid, squeak, rattle, grit and rocks, spider-crack and
         surface-pattern sounds.
*/
// 0x8294FCB8
void SFXObj_SkateBoard::ProcessUpdate()
{
    if (!mpPlayerState->IsAttached())
        return;

    // Mixer azimuth (0..0x10000) in degrees.
    float azimuth = (float)GetAzimuthFromMixer(kSkateBoardMixOutAzimuth) * (1.0f / 65536.0f);
    AudioCoreSingleton::Get().SetFlangeAzimuth(0, azimuth * 360.0f);

    for (int wheel = 0; wheel < eRollingWheel_Max; ++wheel)
    {
        if (!mbIsRolling[wheel])
            continue;

        if (mCurrentRollingType[wheel] == eRollingType_AEMS)
        {
            if (mpRolling[wheel] == NULL)
                continue;

            int aemsSpeed = GetAEMSSpeed(mAEMSRollingID[wheel]);
            int dryLevel = GetDMixOutput(kSkateBoardMixOutRollingVolume, Nicotine::DMixIO::DMX_VOL);
            mpRolling[wheel]->SetVolume(kSkateBoardFullLevel);
            mpRolling[wheel]->SetDryLevel(dryLevel);
            mpRolling[wheel]->SetAzimuth(GetAzimuthFromMixer(kSkateBoardMixOutAzimuth));
            mpRolling[wheel]->SetPitch(GetPitchFromMixer(kSkateBoardMixOutPitch));
            mpRolling[wheel]->SetSpeed(aemsSpeed);
            mpRolling[wheel]->SetDistrict(0);

            // The grass patch has no reverb.
            if (mAEMSRollingID[wheel] == kSkateBoardAEMSGrass)
                mpRolling[wheel]->SetWetLevel(0);
            else
                mpRolling[wheel]->SetWetLevel(GetDMixOutput(kSkateBoardMixOutReverb, Nicotine::DMixIO::DMX_VOL));

            int loPass = GetDMixOutput(kSkateBoardMixOutLowPass, Nicotine::DMixIO::DMX_FREQ);
            int hiPass = GetDMixOutput(kSkateBoardMixOutHighPass, Nicotine::DMixIO::DMX_FREQ);
            mpRolling[wheel]->SetLoPass(loPass);
            mpRolling[wheel]->SetHiPass(hiPass);
            mpRolling[wheel]->SetManual(mpPhysicsCtrl->IsManual() || mpPhysicsCtrl->IsManualBrake());
            mpRolling[wheel]->CommitMemberData();
        }
        else if (mbGrainsInitialized[wheel])
        {
            // Binary bug, kept: the "no load" player gets the "load" grain parameters (index 0)
            // here, while UpdateSurfaceType gives it index 1.
            mBoardGrainPlayer[wheel][eNormal]->mGrainParams = mSkateboardAttrib[wheel].GrainParams(0);
            mBoardGrainPlayer[wheel][eNoLoad]->mGrainParams = mSkateboardAttrib[wheel].GrainParams(0);

            float speed = mpPhysicsCtrl->GetBoardSpeed();
            if (!mPushScale.IsFinished())
                speed = mPushScale.GetValue() * speed;

            AudBoard::UpdateParams lParams;
            lParams.Intensity = GetValueFromSpline(eastl::min_alt(1.0f, eastl::max_alt(0.0f, speed / mSkateboardAttrib[wheel].MaxSpeed() * 3.6f)),
                                                   &mSkateboardAttrib[wheel].Speed_Ramp());

            // "Load" player: the rolling volume, less while turning or braking.
            float mixVolume = (float)GetDMixOutput(kSkateBoardMixOutRollingVolume, Nicotine::DMixIO::DMX_VOL) * (1.0f / 32767.0f);
            float rollingVolume = (1.0f - eastl::max_alt(mfTurnIntensity, mfBreakingIntensity)) * mixVolume;
            if (IsInManual())
                rollingVolume = mSkateboardAttrib[wheel].Manual_Volume() * rollingVolume;
            if (mbDuckingForSurfacePattern)
                rollingVolume = mPatternScale.GetValue() * rollingVolume;
            lParams.Volume = rollingVolume;
            lParams.Pitch = (float)GetPitchFromMixer(kSkateBoardMixOutPitch) * (1.0f / 4096.0f);
            mBoardGrainPlayer[wheel][eNormal]->Update(lParams, m_pStateBase->GetDeltaTime());

            // "No load" player: the carve, a little less intense; a bowl adds to it.
            lParams.Intensity = lParams.Intensity - 0.1f;
            if (lParams.Intensity < 0.0f)
                lParams.Intensity = 0.0f;

            float carveVolume = mfTurnIntensity * ((float)GetDMixOutput(kSkateBoardMixOutCarveVolume, Nicotine::DMixIO::DMX_VOL) * (1.0f / 32767.0f));
            if (mbDuckingForSurfacePattern)
                carveVolume = mPatternScale.GetValue() * carveVolume;

            if (mGForceBowl > 0.0f)
            {
                float gForceMult = mSkateboardAttrib[mFrontLeft].GForce_Volume_Mult();
                float slowDown = 1.0f;
                if (mSkateboardAttrib[mFrontLeft].GForce_Slow_Down_Velocity() > 0.0f)
                    slowDown = eastl::min_alt(1.0f, eastl::max_alt(0.0f, speed / mSkateboardAttrib[mFrontLeft].GForce_Slow_Down_Velocity() * 3.6f));

                carveVolume = mGForceBowl * slowDown * gForceMult * rollingVolume + carveVolume;
                if (carveVolume > 1.0f)
                    carveVolume = 1.0f;
            }

            lParams.Volume = carveVolume;
            lParams.Pitch = (float)GetPitchFromMixer(kSkateBoardMixOutPitch) * (1.0f / 4096.0f);
            mBoardGrainPlayer[wheel][eNoLoad]->Update(lParams, m_pStateBase->GetDeltaTime());
        }
    }

    UpdateSkids();
    UpdateSqueaks();
    UpdateRattle();
    UpdateActiveSounds();
    UpdateSpiderCracks();
    UpdatePatternScaling();
}

/**
  \brief Whether the wheels slide: a power slide (the wheel slide value, but a grind only when it
         is a backslash), a revert, or a revert's slide angle still fading out.
*/
// 0x82932F28
bool SFXObj_SkateBoard::IsWheelSlide()
{
    if (mpPhysicsCtrl->GetWheelSlide() > 0.0f)
    {
        if (mpPhysicsCtrl->IsRailGrind())
        {
            // aud_rails Debug_GrindType: -1 uses the grind of the physics, else the grind type - 1.
            int debugGrindType = GlobalAttributesSingleton::Get().aud_rails_default->Debug_GrindType();
            Sk8::Physics::eGrindType grindType;
            if (debugGrindType == -1)
                grindType = mpPhysicsCtrl->GetGrindType();
            else
                grindType = (Sk8::Physics::eGrindType)(debugGrindType + 1);
            return grindType == Sk8::Physics::GRIND_TYPE_BACKSLASH;
        }

        return true;
    }

    if (mpPhysicsCtrl->GetIsReverting() || mAddToAngle > 0)
        return true;

    return false;
}

/**
  \brief The power-slide material of the front left wheel's surface (asphalt for untagged
         surfaces), printing the mapping when kShowPowerSlideSurface is set.
*/
// 0x82933078
ePSMaterial SFXObj_SkateBoard::GetPowerSlideSurface()
{
    ePSMaterial material = ePSMaterial_Asphalt;
    eAudioMaterialTypes wheelMaterial = mpPhysicsCtrl->GetWheelMaterial(Sk8::Physics::WHEEL_FRONT_LEFT);

    if (wheelMaterial < eAudioMaterialType_Max)
    {
        material = AudioSystemSingleton::Get().GetPowerSlideMaterial(wheelMaterial);

        if (kShowPowerSlideSurface)
        {
            switch (material)
            {
                case ePSMaterial_Asphalt:
#line 851
                    XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to ePSMaterial_Asphalt\n", wheelMaterial);
                    break;
                case ePSMaterial_Wood:
#line 854
                    XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to ePSMaterial_Wood\n", wheelMaterial);
                    break;
                case ePSMaterial_Concrete:
#line 857
                    XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to ePSMaterial_Concrete\n", wheelMaterial);
                    break;
                case ePSMaterial_Grass:
#line 860
                    XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to ePSMaterial_Grass\n", wheelMaterial);
                    break;
                case ePSMaterial_Dirt:
#line 863
                    XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to ePSMaterial_Dirt\n", wheelMaterial);
                    break;
            }
        }
    }
    else if (kShowPowerSlideSurface)
    {
#line 874
        XCORE_PRINT("Audio", "Warning: Untagged surface: eAudioMaterialType_Max to ePSMaterial_Asphalt\n");
    }

    return material;
}

/**
  \brief Starts the skid sound when the wheels start to slide on asphalt, wood or concrete, and
         sets the wheel-slide mixer input.
*/
// 0x82933310
void SFXObj_SkateBoard::CheckForSkids()
{
    if (!IsWheelSlide())
    {
        SetDMIX_Input(kSkateBoardMixInWheelSlide, 0);
        return;
    }

    SetDMIX_Input(kSkateBoardMixInWheelSlide, kSkateBoardFullLevel);
    if (mpWheelSkid != NULL)
        return;

    // aud_wheelslide Debug_PowerslideTestSurface: -1 uses the real surface.
    ePSMaterial surface = (ePSMaterial)GlobalAttributesSingleton::Get().aud_wheelslide_default->Debug_PowerslideTestSurface();
    if (surface == -1)
        surface = GetPowerSlideSurface();

    // Grass and dirt do not skid.
    if (surface >= ePSMaterial_Grass)
        return;

    int skidSpeed = (int)(eastl::min_alt(1.0f, eastl::max_alt(0.0f, mpPhysicsCtrl->GetBoardSpeed() * 0.08f)) * 10000.0f);
    int enterVolume = GlobalAttributesSingleton::Get().aud_wheelslide_default->EnterVolume();
    int exitVolume = GlobalAttributesSingleton::Get().aud_wheelslide_default->ExitVolume();

    // aud_wheelslide Debug_PowerslideTestWheels: -1 uses the real wheels.
    int wheelType = GlobalAttributesSingleton::Get().aud_wheelslide_default->Debug_PowerslideTestWheels();
    if (wheelType == -1)
        wheelType = mpPhysicsCtrl->GetWheelType();

    // Only the local skater's skid goes through the flange.
    int localSkater = 0;
    int flangeWet = 0;
    if (static_cast<const CSTATE_Player *>(m_pStateBase)->IsLocalSkater())
    {
        localSkater = 1;
        flangeWet = GetDMixOutput(kSkateBoardMixOutSkidFlange, Nicotine::DMixIO::DMX_VOL);
    }

    mpWheelSkid = new Csis::Class_wheels_skid(0, kSkateBoardFullLevel, 0, 0, 0, kSkateBoardFilterOpen, 0, skidSpeed, wheelType, surface,
                                              (int)(mpPhysicsCtrl->GetWheelSlide() * 90.0f), enterVolume, exitVolume, localSkater, flangeWet);

    char name[kSkateBoardLogLength];
    rw::core::stdc::Snprintf(name, sizeof(name), "WheelSkid: %d", surface);
    JuiceHookManagerSingleton::Get().SfxLogging(name);
}

/**
  \brief Starts a deck squeak when the skater stands on the board with two or more wheels down
         and tilts the deck past Squeak_Min_Angle (a new squeak each time the tilt changes side),
         and stops it when a foot leaves the deck.
*/
// 0x829337D8
void SFXObj_SkateBoard::CheckForSqueaks()
{
    bool tiltSign = true;

    if (!GlobalAttributesSingleton::Get().aud_skateboard_default->Squeak_Enabled())
        return;

    if (mpPhysicsCtrl->IsLeftFootOnDeck() && mpPhysicsCtrl->IsRightFootOnDeck() && mpPhysicsCtrl->GetNumWheelsOnGround() > 1)
    {
        int minAngle = GlobalAttributesSingleton::Get().aud_skateboard_default->Squeak_Min_Angle();
        float deckTilt = mpPhysicsCtrl->GetDeckTilt();
        float rollSpeed = fabs(mpPhysicsCtrl->GetDeckLocalXYZAngularSpeed().Z());

        // Tilt in degrees, doubled.
        if ((int)(fabs(deckTilt) * 114.59155f) < minAngle)
            return;

        if (deckTilt < 0.0f)
            tiltSign = false;

        if (mPrevSign != tiltSign && mpSqueaks != NULL)
        {
            delete mpSqueaks;
            mpSqueaks = NULL;
        }

        mPrevSign = tiltSign;

        if (mpSqueaks == NULL)
        {
            int skidSpeed = (int)(eastl::min_alt(1.0f, eastl::max_alt(0.0f, mpPhysicsCtrl->GetBoardSpeed() * 0.08f)) * 1000.0f);

            int velocity = GetAngularValue(rollSpeed, GlobalAttributesSingleton::Get().aud_skateboard_default->Squeak_Max_Angular_Vel(), kSkateBoardSqueakMinVelocity);

            mpSqueaks = new Csis::Class_Squeaks(0, kSkateBoardFullLevel, 0, 0, kSkateBoardPitchUnity, kSkateBoardFilterOpen, 0, skidSpeed,
                                                kSkateBoardSqueakAngle, velocity);
            JuiceHookManagerSingleton::Get().SfxLogging("Board Squeak");
        }
    }
    else if (mpSqueaks != NULL)
    {
        delete mpSqueaks;
        mpSqueaks = NULL;
    }
}

/**
  \brief Updates the skid sound, or deletes it when the wheels no longer slide. A revert adds
         to the slide angle (up to 45 degrees), which fades out again afterwards.
*/
// 0x82933BE8
void SFXObj_SkateBoard::UpdateSkids()
{
    if (mpWheelSkid == NULL)
        return;

    if (!IsWheelSlide())
    {
        if (mpWheelSkid != NULL)
            delete mpWheelSkid;
        mpWheelSkid = NULL;
        return;
    }

    int skidSpeed = (int)(eastl::min_alt(1.0f, eastl::max_alt(0.0f, mpPhysicsCtrl->GetBoardSpeed() * 0.08f)) * 10000.0f);

    if (mpPhysicsCtrl->GetIsReverting())
    {
        mAddToAngle += kSkateBoardRevertAngleStep;
        if (mAddToAngle > kSkateBoardRevertAngleMax)
            mAddToAngle = kSkateBoardRevertAngleMax;
    }
    else if (mAddToAngle != 0)
    {
        if (mAddToAngle > 0)
            mAddToAngle -= kSkateBoardRevertAngleDecay;
        if (mAddToAngle < 0)
            mAddToAngle = 0;
    }

    mpWheelSkid->SetSpeed(skidSpeed);
    mpWheelSkid->SetPitch(GetPitchFromMixer(kSkateBoardMixOutPitch));
    mpWheelSkid->SetVolume(kSkateBoardFullLevel);
    mpWheelSkid->SetDry(GetDMixOutput(kSkateBoardMixOutSkidVolume, Nicotine::DMixIO::DMX_VOL));
    mpWheelSkid->SetAzimuth(GetAzimuthFromMixer(kSkateBoardMixOutAzimuth));
    mpWheelSkid->SetWet(GetDMixOutput(kSkateBoardMixOutReverb, Nicotine::DMixIO::DMX_VOL));

    int lowPass = GetDMixOutput(kSkateBoardMixOutLowPass, Nicotine::DMixIO::DMX_FREQ);
    int highPass = GetDMixOutput(kSkateBoardMixOutHighPass, Nicotine::DMixIO::DMX_FREQ);
    mpWheelSkid->SetLowPass(lowPass);
    mpWheelSkid->SetHighPass(highPass);

    int slideAngle = mAddToAngle - (int)(mpPhysicsCtrl->GetWheelSlide() * -90.0f);
    if (slideAngle > kSkateBoardSlideAngleMax)
        slideAngle = kSkateBoardSlideAngleMax;
    mpWheelSkid->SetSlide_angle(slideAngle);

    ePSMaterial surface = (ePSMaterial)GlobalAttributesSingleton::Get().aud_wheelslide_default->Debug_PowerslideTestSurface();
    if (surface == -1)
        surface = GetPowerSlideSurface();
    mpWheelSkid->SetSurface(surface);

    int flangeWet = 0;
    if (static_cast<const CSTATE_Player *>(m_pStateBase)->IsLocalSkater())
        flangeWet = GetDMixOutput(kSkateBoardMixOutSkidFlange, Nicotine::DMixIO::DMX_VOL);
    mpWheelSkid->SetFlange_Wet(flangeWet);

    mpWheelSkid->CommitMemberData();
}

/**
  \brief Updates the deck squeak from the board speed and the deck's roll speed.
*/
// 0x82934108
void SFXObj_SkateBoard::UpdateSqueaks()
{
    if (mpSqueaks == NULL)
        return;

    int skidSpeed = (int)(eastl::min_alt(1.0f, eastl::max_alt(0.0f, mpPhysicsCtrl->GetBoardSpeed() * 0.08f)) * 1000.0f);

    int velocity = GetAngularValue(mpPhysicsCtrl->GetDeckLocalXYZAngularSpeed().Z(), GlobalAttributesSingleton::Get().aud_skateboard_default->Squeak_Max_Angular_Vel(),
                                   kSkateBoardSqueakMinVelocity);

    mpSqueaks->SetSpeed(skidSpeed);
    mpSqueaks->SetVelocity(velocity);
    mpSqueaks->SetPitch(GetPitchFromMixer(kSkateBoardMixOutPitch));
    mpSqueaks->SetVolume(kSkateBoardFullLevel);
    mpSqueaks->SetDry(GetDMixOutput(kSkateBoardMixOutSqueakVolume, Nicotine::DMixIO::DMX_VOL));
    mpSqueaks->SetWet(0);

    int lowPass = GetDMixOutput(kSkateBoardMixOutLowPass, Nicotine::DMixIO::DMX_FREQ);
    int highPass = GetDMixOutput(kSkateBoardMixOutHighPass, Nicotine::DMixIO::DMX_FREQ);
    mpSqueaks->SetLowPass(lowPass);
    mpSqueaks->SetHighPass(highPass);
    mpSqueaks->SetAzimuth(GetAzimuthFromMixer(kSkateBoardMixOutAzimuth));
    mpSqueaks->CommitMemberData();
}

/**
  \brief Updates the rattle from the mixer.
*/
// 0x82918698
void SFXObj_SkateBoard::UpdateRattle()
{
    if (mpRattle == NULL)
        return;

    int pitch = GetPitchFromMixer(kSkateBoardMixOutPitch);
    mpRattle->SetVolume(kSkateBoardFullLevel);
    mpRattle->SetDryLevel(GetDMixOutput(kSkateBoardMixOutRattleVolume, Nicotine::DMixIO::DMX_VOL));
    mpRattle->SetAzimuth(GetAzimuthFromMixer(kSkateBoardMixOutAzimuth));
    mpRattle->SetPitch(pitch);
    mpRattle->SetWetLevel(GetDMixOutput(kSkateBoardMixOutRattleReverb, Nicotine::DMixIO::DMX_VOL));

    int loPass = GetDMixOutput(kSkateBoardMixOutRattleLowPass, Nicotine::DMixIO::DMX_FREQ);
    int hiPass = GetDMixOutput(kSkateBoardMixOutRattleHighPass, Nicotine::DMixIO::DMX_FREQ);
    mpRattle->SetLoPass(loPass);
    mpRattle->SetHiPass(hiPass);
    mpRattle->CommitMemberData();
}

/**
  \brief The rolling surface under a wheel pair, or eSurfaceType_Max when it does not roll: a
         grind, or (local skater in a manual) the pair is in the air.
  \param wheel  The wheel pair (mFrontLeft: the front left wheel decides, else the rear right).
*/
// 0x829344B0
eSurfaceTypes SFXObj_SkateBoard::GetSurfaceType(eRollingWheel wheel)
{
    if (static_cast<const CSTATE_Player *>(m_pStateBase)->IsLocalSkater() && IsInManual())
    {
        if (wheel == mFrontLeft)
        {
            if (!mpPhysicsCtrl->GetLanded(Sk8::Physics::WHEEL_FRONT_LEFT))
                return eSurfaceType_Max;
        }
        else if (!mpPhysicsCtrl->GetLanded(Sk8::Physics::WHEEL_REAR_RIGHT))
        {
            return eSurfaceType_Max;
        }
    }

    if (mpPhysicsCtrl->IsRailGrind())
        return eSurfaceType_Max;

    // aud_skateboard Surface_Test: -1 uses the real surface.
    eSurfaceTypes surface = (eSurfaceTypes)mSkateboardAttrib[mFrontLeft].Surface_Test();
    if (surface != -1)
        return surface;

    eAudioMaterialTypes material;
    if (wheel == mFrontLeft)
        material = mpPhysicsCtrl->GetWheelMaterial(Sk8::Physics::WHEEL_FRONT_LEFT);
    else
        material = mpPhysicsCtrl->GetWheelMaterial(Sk8::Physics::WHEEL_REAR_RIGHT);

    // Untagged surfaces roll as smooth asphalt.
    surface = eSurfaceType_SmoothAsphalt;
    if (material < eAudioMaterialType_Max)
        surface = AudioSystemSingleton::Get().GetRollingMaterial(material);

    if (AudioSystemSingleton::Get().GetRollingSurfaceDebugOutput())
    {
        switch (surface)
        {
            case eSurfaceType_Plywood:
#line 1167
                XCORE_PRINT("AudioSFX", "[SFX] Material= %s         Surface Material = Plywood\n", gSurfaceTypes[material]);
                break;
            case eSurfaceType_RoughAsphalt:
#line 1170
                XCORE_PRINT("AudioSFX", "[SFX] Material= %s         Surface Material = RoughAsphalt\n", gSurfaceTypes[material]);
                break;
            case eSurfaceType_RoughConcrete:
#line 1173
                XCORE_PRINT("AudioSFX", "[SFX] Material= %s         Surface Material = RoughConcrete\n", gSurfaceTypes[material]);
                break;
            case eSurfaceType_SmoothAsphalt:
#line 1176
                XCORE_PRINT("AudioSFX", "[SFX] Material= %s         Surface Material = SmoothAsphalt\n", gSurfaceTypes[material]);
                break;
            case eSurfaceType_SmoothConcrete:
#line 1179
                XCORE_PRINT("AudioSFX", "[SFX] Material= %s         Surface Material = SmoothConcrete\n", gSurfaceTypes[material]);
                break;
            case eSurfaceType_WoodRamp:
#line 1182
                XCORE_PRINT("AudioSFX", "[SFX] Material= %s         Surface Material = WoodRamp\n", gSurfaceTypes[material]);
                break;
            case eSurfaceType_Aggregate:
#line 1185
                XCORE_PRINT("AudioSFX", "[SFX] Material= %s         Surface Material = Aggregate\n", gSurfaceTypes[material]);
                break;
            case eSurfaceType_Grass:
#line 1188
                XCORE_PRINT("AudioSFX", "[SFX] Material= %s         Surface Material = Grass\n", gSurfaceTypes[material]);
                break;
            case eSurfaceType_Dirt:
#line 1191
                XCORE_PRINT("AudioSFX", "[SFX] Material= %s         Surface Material = Dirt\n", gSurfaceTypes[material]);
                break;
            case eSurfaceType_Metal:
#line 1194
                XCORE_PRINT("AudioSFX", "[SFX] Material= %s         Surface Material = Metal\n", gSurfaceTypes[material]);
                break;
            case eSurfaceType_Manhole:
#line 1197
                XCORE_PRINT("AudioSFX", "[SFX] Material= %s         Surface Material = Manhole\n", gSurfaceTypes[material]);
                break;
            case eSurfaceType_Drain:
#line 1200
                XCORE_PRINT("AudioSFX", "[SFX] Material= %s         Surface Material = Drain\n", gSurfaceTypes[material]);
                break;
            case eSurfaceType_Grate:
#line 1203
                XCORE_PRINT("AudioSFX", "[SFX] Material= %s         Surface Material = Grate\n", gSurfaceTypes[material]);
                break;
            case eSurfaceType_Vehicle:
#line 1206
                XCORE_PRINT("AudioSFX", "[SFX] Material= %s         Surface Material = Vehicle\n", gSurfaceTypes[material]);
                break;
            default:
#line 1209
                XCORE_PRINT("AudioSFX", "[SFX] Material= %s         Surface Material = Unknown\n", gSurfaceTypes[material]);
                break;
        }
    }

    return surface;
}

/**
  \brief The aud_skateboard collection of a rolling surface for the current wheels, and the asset
         slots of its "load" and "no load" grain data.
  \param surface  A grain surface (plywood ... aggregate); other surfaces give the default
                  collection and leave the slots unchanged.
  \param pLoad    Receives the "load" slot (eSkateBoardSFX).
  \param pNoLoad  Receives the "no load" slot.
*/
// 0x829505E0
const unsigned __int64 SFXObj_SkateBoard::GetSurfaceKey(eSurfaceTypes surface, int *pLoad, int *pNoLoad)
{
    unsigned __int64 key = SFXOBJ_SKATEBOARD_COLLECTION_DEFAULT;
    eWheelType wheelType = GetWheelType();

    switch (surface)
    {
        case eSurfaceType_Plywood:
            if (wheelType == eWheelType_Soft)
            {
                *pLoad = eSkateBoard_Plywood_Soft_Load;
                key = SFXOBJ_SKATEBOARD_COLLECTION_PLYWOODSOFT;
                *pNoLoad = eSkateBoard_Plywood_Soft_NoLoad;
            }
            else
            {
                *pLoad = eSkateBoard_Plywood_Hard_Load;
                key = SFXOBJ_SKATEBOARD_COLLECTION_PLYWOOD;
                *pNoLoad = eSkateBoard_Plywood_Hard_NoLoad;
            }
            break;
        case eSurfaceType_RoughAsphalt:
            if (wheelType == eWheelType_Soft)
            {
                *pLoad = eSkateBoard_RoughAsphalt_Soft_Load;
                key = SFXOBJ_SKATEBOARD_COLLECTION_ROUGHASPHALTSOFT;
                *pNoLoad = eSkateBoard_RoughAsphalt_Soft_NoLoad;
            }
            else
            {
                *pLoad = eSkateBoard_RoughAsphalt_Hard_Load;
                key = SFXOBJ_SKATEBOARD_COLLECTION_ROUGHASPHALT;
                *pNoLoad = eSkateBoard_RoughAsphalt_Hard_NoLoad;
            }
            break;
        case eSurfaceType_RoughConcrete:
            if (wheelType == eWheelType_Soft)
            {
                *pLoad = eSkateBoard_RoughConcrete_Soft_Load;
                key = SFXOBJ_SKATEBOARD_COLLECTION_ROUGHCONCRETESOFT;
                *pNoLoad = eSkateBoard_RoughConcrete_Soft_NoLoad;
            }
            else
            {
                *pLoad = eSkateBoard_RoughConcrete_Hard_Load;
                key = SFXOBJ_SKATEBOARD_COLLECTION_ROUGHCONCRETE;
                *pNoLoad = eSkateBoard_RoughConcrete_Hard_NoLoad;
            }
            break;
        case eSurfaceType_SmoothAsphalt:
            if (wheelType == eWheelType_Soft)
            {
                *pLoad = eSkateBoard_SmoothAsphalt_Soft_Load;
                key = SFXOBJ_SKATEBOARD_COLLECTION_SMOOTHASPHALTSOFT;
                *pNoLoad = eSkateBoard_SmoothAsphalt_Soft_NoLoad;
            }
            else
            {
                *pLoad = eSkateBoard_SmoothAsphalt_Hard_Load;
                key = SFXOBJ_SKATEBOARD_COLLECTION_SMOOTHASPHALT;
                *pNoLoad = eSkateBoard_SmoothAsphalt_Hard_NoLoad;
            }
            break;
        case eSurfaceType_SmoothConcrete:
            if (wheelType == eWheelType_Soft)
            {
                *pLoad = eSkateBoard_SmoothConcrete_Soft_Load;
                key = SFXOBJ_SKATEBOARD_COLLECTION_SMOOTHCONCRETESOFT;
                *pNoLoad = eSkateBoard_SmoothConcrete_Soft_NoLoad;
            }
            else
            {
                *pLoad = eSkateBoard_SmoothConcrete_Hard_Load;
                key = SFXOBJ_SKATEBOARD_COLLECTION_SMOOTHCONCRETE;
                *pNoLoad = eSkateBoard_SmoothConcrete_Hard_NoLoad;
            }
            break;
        case eSurfaceType_WoodRamp:
            if (wheelType == eWheelType_Soft)
            {
                *pLoad = eSkateBoard_WoodRamp_Soft_Load;
                key = SFXOBJ_SKATEBOARD_COLLECTION_WOODRAMPSOFT;
                *pNoLoad = eSkateBoard_WoodRamp_Soft_NoLoad;
            }
            else
            {
                *pLoad = eSkateBoard_WoodRamp_Hard_Load;
                key = SFXOBJ_SKATEBOARD_COLLECTION_WOODRAMP;
                *pNoLoad = eSkateBoard_WoodRamp_Hard_NoLoad;
            }
            break;
        case eSurfaceType_Aggregate:
            if (wheelType == eWheelType_Soft)
            {
                *pLoad = eSkateBoard_Aggregate_Soft_Load;
                key = SFXOBJ_SKATEBOARD_COLLECTION_AGGREGATESOFT;
                *pNoLoad = eSkateBoard_Aggregate_Soft_NoLoad;
            }
            else
            {
                *pLoad = eSkateBoard_Aggregate_Hard_Load;
                key = SFXOBJ_SKATEBOARD_COLLECTION_AGGREGATE;
                *pNoLoad = eSkateBoard_Aggregate_Hard_NoLoad;
            }
            break;
    }

    return key;
}

/**
  \brief The carve intensity (0..Carve_MaxTurn): the turn scaled by the speed, none in a manual,
         changed by at most Carve_MaxChange_Into / Carve_MaxChange_Out per update.
*/
// 0x829264F0
float SFXObj_SkateBoard::GetTurnIntensity()
{
    using namespace rw::math::vpu;

    const float &maxTurn = mSkateboardAttrib[mFrontLeft].Carve_MaxTurn();
    float speedFactor = eastl::min_alt(maxTurn, eastl::max_alt(0.0f, (float)Magnitude(mpPhysicsCtrl->GetVelocity()) * 0.24f));

    float turn = speedFactor * mpPhysicsCtrl->GetTurn();
    if (turn > maxTurn)
        turn = maxTurn;
    if (turn < maxTurn * -1.0f)
        turn = maxTurn * -1.0f;

    if (IsInManual())
        turn = 0.0f;

    // Into a carve and out of it at different rates.
    if (turn > mfLastTurnIntensity)
        turn = SmoothData(mfLastTurnIntensity, turn, mSkateboardAttrib[mFrontLeft].Carve_MaxChange_Into());
    else
        turn = SmoothData(mfLastTurnIntensity, turn, mSkateboardAttrib[mFrontLeft].Carve_MaxChange_Out());
    mfLastTurnIntensity = turn;
    return fabs(turn);
}

/**
  \brief Clears the grain player voices and registers the Hilbert and complex ring modulator
         plug-ins their frequency shift needs.
*/
// 0x82934C50
void SFXObj_SkateBoard::InitVoices()
{
    pVoice[0][eNormal] = NULL;
    pVoice[0][eNoLoad] = NULL;
    pVoice[1][eNormal] = NULL;
    pVoice[1][eNoLoad] = NULL;

    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    AudioCoreSingleton::Get().GetPlugInRegistry()->RegisterPlugInRunTime(rw::audio::core::Hilbert::GetPlugInDescRunTime());
    AudioCoreSingleton::Get().GetPlugInRegistry()->RegisterPlugInRunTime(rw::audio::core::ComplexRingMod::GetPlugInDescRunTime());
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
}

/**
  \brief Creates the voice a grain player plays through: sub mix, high and low pass, frequency
         shift (Hilbert + complex ring modulator), flange and reverb sends, pan and the master
         send.
  \param grain  The wheel pair (eRollingWheel).
  \param type   The grain player (eGrainType).
*/
// 0x82934D98
void SFXObj_SkateBoard::CreateSkateBoardVoice(int grain, int type)
{
#line 1408
    XCORE_ASSERT(grain < eRollingWheel_Max);
    XCORE_ASSERT(type < eMaxTypes);

    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    rw::audio::core::PlugInDescRunTime *subMixHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::SubMix::GUID);
    rw::audio::core::PlugInDescRunTime *highPassHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::HighPassIir2::GUID);
    rw::audio::core::PlugInDescRunTime *lowPassHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::LowPassIir2::GUID);
    rw::audio::core::PlugInDescRunTime *hilbertHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Hilbert::GUID);
    rw::audio::core::PlugInDescRunTime *ringModHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::ComplexRingMod::GUID);
    rw::audio::core::PlugInDescRunTime *panHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Pan2D1::GUID);
    rw::audio::core::PlugInDescRunTime *sendHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Send::GUID);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    rw::audio::core::PlugInConfig voiceConfig[kSkateBoardVoiceNumPlugIns];
    voiceConfig[kSkateBoardVoiceSubMix].pConstructorParams = NULL;
    voiceConfig[kSkateBoardVoiceSubMix].plugInHandle = subMixHandle;
    voiceConfig[kSkateBoardVoiceSubMix].outputChannels = 1;
    voiceConfig[kSkateBoardVoiceHighPass].pConstructorParams = NULL;
    voiceConfig[kSkateBoardVoiceHighPass].plugInHandle = highPassHandle;
    voiceConfig[kSkateBoardVoiceHighPass].outputChannels = 1;
    voiceConfig[kSkateBoardVoiceLowPass].pConstructorParams = NULL;
    voiceConfig[kSkateBoardVoiceLowPass].plugInHandle = lowPassHandle;
    voiceConfig[kSkateBoardVoiceLowPass].outputChannels = 1;
    // The Hilbert transform makes the two (analytic) channels the ring modulator shifts.
    voiceConfig[kSkateBoardVoiceHilbert].pConstructorParams = NULL;
    voiceConfig[kSkateBoardVoiceHilbert].plugInHandle = hilbertHandle;
    voiceConfig[kSkateBoardVoiceHilbert].outputChannels = 2;
    voiceConfig[kSkateBoardVoiceRingMod].pConstructorParams = NULL;
    voiceConfig[kSkateBoardVoiceRingMod].plugInHandle = ringModHandle;
    voiceConfig[kSkateBoardVoiceRingMod].outputChannels = 1;
    voiceConfig[kSkateBoardVoiceFlangeSend].pConstructorParams = NULL;
    voiceConfig[kSkateBoardVoiceFlangeSend].plugInHandle = sendHandle;
    voiceConfig[kSkateBoardVoiceFlangeSend].outputChannels = 1;
    voiceConfig[kSkateBoardVoiceReverbSend].pConstructorParams = NULL;
    voiceConfig[kSkateBoardVoiceReverbSend].plugInHandle = sendHandle;
    voiceConfig[kSkateBoardVoiceReverbSend].outputChannels = 1;
    voiceConfig[kSkateBoardVoicePan].pConstructorParams = NULL;
    voiceConfig[kSkateBoardVoicePan].plugInHandle = panHandle;
    voiceConfig[kSkateBoardVoicePan].outputChannels = 6;
    voiceConfig[kSkateBoardVoiceMasterSend].pConstructorParams = NULL;
    voiceConfig[kSkateBoardVoiceMasterSend].plugInHandle = sendHandle;
    voiceConfig[kSkateBoardVoiceMasterSend].outputChannels = 6;

#line 1435
    XCORE_ASSERT(pVoice[grain][type] == 0);
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    pVoice[grain][type] = rw::audio::core::Voice::CreateInstance(kSkateBoardVoiceChannels, kSkateBoardVoiceNumPlugIns, voiceConfig, &voicePlugInPtrs[grain][type],
                                                                 rw::audio::core::System::GetInstance());
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    rw::audio::core::Send::ConnectByPointerParams connectByPointerParams;

    connectByPointerParams.pSubMix = AudioCoreSingleton::Get().GetMasterSubMix();
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    voicePlugInPtrs[grain][type][kSkateBoardVoiceMasterSend]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    connectByPointerParams.pSubMix = AudioCoreSingleton::Get().GetReverbSubMix();
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    voicePlugInPtrs[grain][type][kSkateBoardVoiceReverbSend]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    // The flange send starts silent; UpdateVoices opens it for the local skater.
    connectByPointerParams.pSubMix = AudioCoreSingleton::Get().GetFlangeSubMix(0x2000);
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    voicePlugInPtrs[grain][type][kSkateBoardVoiceFlangeSend]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    voicePlugInPtrs[grain][type][kSkateBoardVoiceFlangeSend]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, 0.0f);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
}

/**
  \brief Releases a grain player voice.
  \param grain  The wheel pair (eRollingWheel).
  \param type   The grain player (eGrainType).
*/
// 0x82935468
void SFXObj_SkateBoard::FreeSkateBoardVoice(int grain, int type)
{
#line 1463
    XCORE_ASSERT(grain < eRollingWheel_Max);
    XCORE_ASSERT(type < eMaxTypes);

    if (pVoice[grain][type] != NULL)
    {
        AudioCoreSingleton::Get().GetSystemPointer()->Lock();
        pVoice[grain][type]->Release();
        AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
        pVoice[grain][type] = NULL;
    }
}

/**
  \brief Updates the grain player voices of the rolling pairs: filters, frequency shift (manual,
         carve, push and g-force), pan, reverb and, for the local skater, the flange sends.
*/
// 0x829355A0
void SFXObj_SkateBoard::UpdateVoices()
{
    for (int wheel = 0; wheel < eRollingWheel_Max; ++wheel)
    {
        if (!mbGrainsInitialized[wheel] || mCurrentRollingType[wheel] != eRollingType_Grain)
            continue;

        rw::audio::core::PlugIn **loadPlugIns = voicePlugInPtrs[wheel][eNormal];
        rw::audio::core::PlugIn **noLoadPlugIns = voicePlugInPtrs[wheel][eNoLoad];

        int lowPass = GetDMixOutput(kSkateBoardMixOutLowPass, Nicotine::DMixIO::DMX_FREQ);
        int highPass = GetDMixOutput(kSkateBoardMixOutHighPass, Nicotine::DMixIO::DMX_FREQ);
        AudioCoreSingleton::Get().GetSystemPointer()->Lock();
        loadPlugIns[kSkateBoardVoiceHighPass]->SetAttribute(0, (float)highPass);
        loadPlugIns[kSkateBoardVoiceLowPass]->SetAttribute(0, (float)lowPass);
        AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
        AudioCoreSingleton::Get().GetSystemPointer()->Lock();
        noLoadPlugIns[kSkateBoardVoiceHighPass]->SetAttribute(0, (float)highPass);
        noLoadPlugIns[kSkateBoardVoiceLowPass]->SetAttribute(0, (float)lowPass);
        AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

        // Frequency shift of the "load" voice: manual, push and bowl.
        float loadShift = 0.0f;
        if (IsInManual())
            loadShift = mSkateboardAttrib[wheel].Manual_FequencyShift();
        if (!mPushFrequency.IsFinished())
            loadShift = mPushFrequency.GetValue() + loadShift;
        if (mGForceBowl > 0.0f)
            loadShift = mSkateboardAttrib[mFrontLeft].GForce_Frequency_Shift() * mGForceBowl + loadShift;
        AudioCoreSingleton::Get().GetSystemPointer()->Lock();
        loadPlugIns[kSkateBoardVoiceRingMod]->SetAttribute(0, loadShift);
        AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

        // Frequency shift of the "no load" voice: carve, push and bowl.
        float noLoadShift = mSkateboardAttrib[wheel].Carve_FrequencyShift();
        if (!mPushFrequency.IsFinished())
            noLoadShift = mPushFrequency.GetValue() + noLoadShift;
        if (mGForceBowl > 0.0f)
            noLoadShift = mSkateboardAttrib[mFrontLeft].GForce_Frequency_Shift_NoLoad() * mGForceBowl + noLoadShift;
        AudioCoreSingleton::Get().GetSystemPointer()->Lock();
        noLoadPlugIns[kSkateBoardVoiceRingMod]->SetAttribute(0, noLoadShift);
        AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

        // Mixer azimuth (0..0xFFFF) in degrees.
        float panAngle = (float)GetAzimuthFromMixer(kSkateBoardMixOutAzimuth) * (360.0f / 65535.0f);
        AudioCoreSingleton::Get().GetSystemPointer()->Lock();
        loadPlugIns[kSkateBoardVoicePan]->SetAttribute(rw::audio::core::Pan2D1::ATTRIBUTE_SETPANANGLE, panAngle);
        AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
        AudioCoreSingleton::Get().GetSystemPointer()->Lock();
        noLoadPlugIns[kSkateBoardVoicePan]->SetAttribute(rw::audio::core::Pan2D1::ATTRIBUTE_SETPANANGLE, panAngle);
        AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

        float reverb = (float)GetDMixOutput(kSkateBoardMixOutReverb, Nicotine::DMixIO::DMX_VOL) * (1.0f / 32767.0f);
        AudioCoreSingleton::Get().GetSystemPointer()->Lock();
        loadPlugIns[kSkateBoardVoiceReverbSend]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, reverb);
        noLoadPlugIns[kSkateBoardVoiceReverbSend]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, reverb);
        AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

        if (static_cast<const CSTATE_Player *>(m_pStateBase)->IsLocalSkater())
        {
            float loadFlange = (float)GetDMixOutput(kSkateBoardMixOutFlangeLoad, Nicotine::DMixIO::DMX_VOL) * (1.0f / 32767.0f);
            float noLoadFlange = (float)GetDMixOutput(kSkateBoardMixOutFlangeNoLoad, Nicotine::DMixIO::DMX_VOL) * (1.0f / 32767.0f);
            AudioCoreSingleton::Get().GetSystemPointer()->Lock();
            loadPlugIns[kSkateBoardVoiceFlangeSend]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, loadFlange);
            noLoadPlugIns[kSkateBoardVoiceFlangeSend]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, noLoadFlange);
            AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
        }
    }
}

/**
  \brief The rattle surface of the current surface collection. Only the hard-wheel collections
         are compared, so every soft-wheel surface rattles as rough asphalt (as in the binary).
*/
// 0x829188D8
eRattleSurface SFXObj_SkateBoard::GetRattleSurface()
{
    eRattleSurface surface = eRattleSurface_RoughAsphalt;

    if (mSurfaceKey == SFXOBJ_SKATEBOARD_COLLECTION_SMOOTHASPHALT)
        surface = eRattleSurface_SmoothAsphalt;
    else if (mSurfaceKey == SFXOBJ_SKATEBOARD_COLLECTION_ROUGHCONCRETE)
        surface = eRattleSurface_RoughConcrete;
    else if (mSurfaceKey == SFXOBJ_SKATEBOARD_COLLECTION_SMOOTHCONCRETE)
        surface = eRattleSurface_SmoothConcrete;
    else if (mSurfaceKey == SFXOBJ_SKATEBOARD_COLLECTION_PLYWOOD || mSurfaceKey == SFXOBJ_SKATEBOARD_COLLECTION_WOODRAMP)
        surface = eRattleSurface_Wood;
    else if (mSurfaceKey == SFXOBJ_SKATEBOARD_COLLECTION_AGGREGATE)
        surface = eRattleSurface_Aggregate;

    return surface;
}

/**
  \brief The top speed (km/h) of an AEMS rolling surface (aud_aems_rolling MaxSpeed index).
*/
// 0x829189E8
float SFXObj_SkateBoard::GetMaxRollingSpeed(unsigned int material)
{
    return mAEMSRollingAttrib.MaxSpeed(material);
}

/**
  \brief Starts the grit and rocks layers that roll with the local skater's board.
*/
// 0x82918A50
void SFXObj_SkateBoard::StartActiveSounds()
{
    float speed = mpPhysicsCtrl->GetBoardSpeed();

    int aemsSpeed = (int)(eastl::min_alt(1.0f, eastl::max_alt(0.0f, speed / GetMaxRollingSpeed(kSkateBoardAEMSGrit) * 3.6f)) * 10000.0f);
    mpGrit = new Csis::Class_rolling(0, 0, kSkateBoardPitchUnity, aemsSpeed, kSkateBoardAEMSGrit, 0, kSkateBoardRSurfaceDefault, 0, 0,
                                     kSkateBoardFilterOpen, 0, kSkateBoardFullLevel);

    aemsSpeed = (int)(eastl::min_alt(1.0f, eastl::max_alt(0.0f, speed / GetMaxRollingSpeed(kSkateBoardAEMSRocks) * 3.6f)) * 10000.0f);
    mpRocks = new Csis::Class_rolling(0, 0, kSkateBoardPitchUnity, aemsSpeed, kSkateBoardAEMSRocks, 0, kSkateBoardRSurfaceDefault, 0, 0,
                                      kSkateBoardFilterOpen, 0, kSkateBoardFullLevel);
}

/**
  \brief Updates the grit and rocks layers: mixer levels, speed and the surface under the board.
*/
// 0x82935E48
void SFXObj_SkateBoard::UpdateActiveSounds()
{
    float speed = mpPhysicsCtrl->GetBoardSpeed();

    if (mpGrit != NULL)
    {
        int dryLevel = GetDMixOutput(kSkateBoardMixOutGritVolume, Nicotine::DMixIO::DMX_VOL);
        mpGrit->SetVolume(kSkateBoardFullLevel);
        mpGrit->SetDryLevel(dryLevel);
        mpGrit->SetAzimuth(GetAzimuthFromMixer(kSkateBoardMixOutAzimuth));
        mpGrit->SetPitch(GetPitchFromMixer(kSkateBoardMixOutActivePitch));
        mpGrit->SetSpeed((int)(eastl::min_alt(1.0f, eastl::max_alt(0.0f, speed / GetMaxRollingSpeed(kSkateBoardAEMSGrit) * 3.6f)) * 10000.0f));
        mpGrit->SetDistrict(0);

        // The surface of the leading pair, else of the other pair; a grind keeps its own value.
        eSurfaceTypes surface = GetSurfaceType(mFrontLeft);
        if (surface == eSurfaceType_Max)
            surface = GetSurfaceType((eRollingWheel)(mFrontLeft == eRollingWheel_First));
        if (surface != eSurfaceType_Max)
            mpGrit->SetRSurface(surface);
        else if (mpPhysicsCtrl->IsRailGrind())
            mpGrit->SetRSurface(kSkateBoardRSurfaceGrind);

        mpGrit->SetManual(mpPhysicsCtrl->IsManual() || mpPhysicsCtrl->IsManualBrake());
        mpGrit->SetWetLevel(GetDMixOutput(kSkateBoardMixOutActiveReverb, Nicotine::DMixIO::DMX_VOL));

        int loPass = GetDMixOutput(kSkateBoardMixOutActiveLowPass, Nicotine::DMixIO::DMX_FREQ);
        int hiPass = GetDMixOutput(kSkateBoardMixOutActiveHighPass, Nicotine::DMixIO::DMX_FREQ);
        mpGrit->SetLoPass(loPass);
        mpGrit->SetHiPass(hiPass);
        mpGrit->CommitMemberData();
    }

    if (mpRocks != NULL)
    {
        int dryLevel = GetDMixOutput(kSkateBoardMixOutRocksVolume, Nicotine::DMixIO::DMX_VOL);
        mpRocks->SetVolume(kSkateBoardFullLevel);
        mpRocks->SetDryLevel(dryLevel);
        mpRocks->SetAzimuth(GetAzimuthFromMixer(kSkateBoardMixOutAzimuth));
        mpRocks->SetPitch(GetPitchFromMixer(kSkateBoardMixOutActivePitch));
        mpRocks->SetSpeed((int)(eastl::min_alt(1.0f, eastl::max_alt(0.0f, speed / GetMaxRollingSpeed(kSkateBoardAEMSRocks) * 3.6f)) * 10000.0f));
        mpRocks->SetDistrict(0);

        eSurfaceTypes surface = GetSurfaceType(mFrontLeft);
        if (surface == eSurfaceType_Max)
            surface = GetSurfaceType((eRollingWheel)(mFrontLeft == eRollingWheel_First));
        if (surface != eSurfaceType_Max)
            mpRocks->SetRSurface(surface);
        else if (mpPhysicsCtrl->IsRailGrind())
            mpRocks->SetRSurface(kSkateBoardRSurfaceGrind);

        mpRocks->SetManual(mpPhysicsCtrl->IsManual() || mpPhysicsCtrl->IsManualBrake());
        mpRocks->SetWetLevel(GetDMixOutput(kSkateBoardMixOutActiveReverb, Nicotine::DMixIO::DMX_VOL));

        int loPass = GetDMixOutput(kSkateBoardMixOutActiveLowPass, Nicotine::DMixIO::DMX_FREQ);
        int hiPass = GetDMixOutput(kSkateBoardMixOutActiveHighPass, Nicotine::DMixIO::DMX_FREQ);
        mpRocks->SetLoPass(loPass);
        mpRocks->SetHiPass(hiPass);
        mpRocks->CommitMemberData();
    }
}

/**
  \brief Deletes the grit and rocks layers.
*/
// 0x82918D80
void SFXObj_SkateBoard::EndActiveSounds()
{
    if (mpGrit != NULL)
    {
        delete mpGrit;
        mpGrit = NULL;
    }

    if (mpRocks != NULL)
    {
        delete mpRocks;
        mpRocks = NULL;
    }
}

/**
  \brief How a surface rolls: grass ... vehicle through AEMS patches, the rest through the grain
         players.
*/
// 0x82918E08
eRollingType SFXObj_SkateBoard::GetRollingType(eSurfaceTypes surfaceType)
{
    eRollingType rollingType = eRollingType_Grain;
    if (surfaceType >= eSurfaceType_Grass && surfaceType <= eSurfaceType_Vehicle)
        rollingType = eRollingType_AEMS;
    return rollingType;
}

/**
  \brief The SK8_AEMS_rolling surface of an AEMS rolling surface, or -1.
*/
// 0x82918E30
int SFXObj_SkateBoard::RollingSurfaceToAEMSIndex(eSurfaceTypes surfaceType)
{
    int index = -1;

    switch (surfaceType)
    {
        case eSurfaceType_Grass:
            index = kSkateBoardAEMSGrass;
            break;
        case eSurfaceType_Dirt:
            index = kSkateBoardAEMSDirt;
            break;
        case eSurfaceType_Metal:
            index = kSkateBoardAEMSMetal;
            break;
        case eSurfaceType_Manhole:
            index = kSkateBoardAEMSManhole;
            break;
        case eSurfaceType_Drain:
            index = kSkateBoardAEMSDrain;
            break;
        case eSurfaceType_Grate:
            index = kSkateBoardAEMSGrate;
            break;
        case eSurfaceType_Vehicle:
            index = kSkateBoardAEMSVehicle;
            break;
    }

    return index;
}

/**
  \brief Starts the spider-crack sound on a spider-crack surface pattern and deletes it off one.
*/
// 0x82936610
void SFXObj_SkateBoard::CheckForSpiderCracks()
{
    // aud_cracks Test_Pattern: -1 uses the real pattern.
    pegasus::tSurfacePatternType pattern = (pegasus::tSurfacePatternType)mDefaultCracksAttrib.Test_Pattern();
    if (pattern == -1)
        pattern = mpPhysicsCtrl->GetSurfacePattern(Sk8::Physics::WHEEL_FRONT_LEFT);

    int aemsSpeed = GetAEMSSpeed(kSkateBoardAEMSSpiderCracks);

    if (mpSpiderCracks == NULL)
    {
        if (pattern == pegasus::eSurfacePatternType_SpiderCrack)
        {
            mpSpiderCracks = new Csis::Class_rolling(0, 0, kSkateBoardPitchUnity, aemsSpeed, kSkateBoardAEMSSpiderCracks, 0, kSkateBoardRSurfaceDefault,
                                                     0, 0, kSkateBoardFilterOpen, 0, kSkateBoardFullLevel);
            JuiceHookManagerSingleton::Get().SfxLogging("Spider Cracks");
        }
    }
    else if (pattern != pegasus::eSurfacePatternType_SpiderCrack)
    {
        delete mpSpiderCracks;
        mpSpiderCracks = NULL;
    }
}

/**
  \brief Updates the spider-crack sound like the grit and rocks layers.
*/
// 0x82936840
void SFXObj_SkateBoard::UpdateSpiderCracks()
{
    if (mpSpiderCracks == NULL)
        return;

    int dryLevel = GetDMixOutput(kSkateBoardMixOutSpiderCracksVolume, Nicotine::DMixIO::DMX_VOL);
    mpSpiderCracks->SetVolume(kSkateBoardFullLevel);
    mpSpiderCracks->SetDryLevel(dryLevel);
    mpSpiderCracks->SetAzimuth(GetAzimuthFromMixer(kSkateBoardMixOutAzimuth));
    mpSpiderCracks->SetPitch(GetPitchFromMixer(kSkateBoardMixOutActivePitch));
    mpSpiderCracks->SetSpeed(GetAEMSSpeed(kSkateBoardAEMSSpiderCracks));
    mpSpiderCracks->SetDistrict(0);

    eSurfaceTypes surface = GetSurfaceType(mFrontLeft);
    if (surface == eSurfaceType_Max)
        surface = GetSurfaceType((eRollingWheel)(mFrontLeft == eRollingWheel_First));
    if (surface != eSurfaceType_Max)
        mpSpiderCracks->SetRSurface(surface);
    else if (mpPhysicsCtrl->IsRailGrind())
        mpSpiderCracks->SetRSurface(kSkateBoardRSurfaceGrind);

    mpSpiderCracks->SetManual(mpPhysicsCtrl->IsManual() || mpPhysicsCtrl->IsManualBrake());
    mpSpiderCracks->SetWetLevel(GetDMixOutput(kSkateBoardMixOutActiveReverb, Nicotine::DMixIO::DMX_VOL));

    int loPass = GetDMixOutput(kSkateBoardMixOutActiveLowPass, Nicotine::DMixIO::DMX_FREQ);
    int hiPass = GetDMixOutput(kSkateBoardMixOutActiveHighPass, Nicotine::DMixIO::DMX_FREQ);
    mpSpiderCracks->SetLoPass(loPass);
    mpSpiderCracks->SetHiPass(hiPass);
    mpSpiderCracks->CommitMemberData();
}

/**
  \brief Picks a random ducking volume between mVolumeDuckerMin and mVolumeDuckerMax (in steps
         of 0.01) and a random time between mVolumeDuckerMinTime and mVolumeDuckerMaxTime.
  \param duckerValue  Receives the volume.
  \param timerValue   Receives the time.
*/
// 0x82926778
void SFXObj_SkateBoard::CalcDuckerValues(float &duckerValue, int &timerValue)
{
    duckerValue = mVolumeDuckerMin;
    if (mVolumeDuckerMin != mVolumeDuckerMax)
    {
        int range = (int)((mVolumeDuckerMax - mVolumeDuckerMin) * 100.0f);
        if (range > 0)
        {
            int step = rw::math::Random() % range;
            duckerValue = (float)step * 0.01f;
        }
        else
        {
            if (range < 0)
                range = -range;
            int step = rw::math::Random() % range;
            duckerValue = (float)step * -0.01f;
        }

        duckerValue = duckerValue + mVolumeDuckerMin;
    }

    timerValue = mVolumeDuckerMinTime;
    if (mVolumeDuckerMaxTime != mVolumeDuckerMinTime)
    {
        int range = mVolumeDuckerMaxTime - mVolumeDuckerMinTime;
        if (range < 0)
            range = -range;
        timerValue = rw::math::Random() % range;
        timerValue = mVolumeDuckerMinTime + timerValue;
    }
}

/**
  \brief For the local skater: when the board rolls onto another surface pattern, reads the
         pattern's ducking range (aud_cracks) and, when it ducks, starts fading the rolling
         volume down to a random level; otherwise advances the current fade.
  \param t  Time since the last update.
*/
// 0x82936BD0
void SFXObj_SkateBoard::CheckForPatternScaling(float t)
{
    if (!static_cast<const CSTATE_Player *>(m_pStateBase)->IsLocalSkater())
        return;

    pegasus::tSurfacePatternType pattern = (pegasus::tSurfacePatternType)mDefaultCracksAttrib.Test_Pattern();
    if (pattern == -1)
        pattern = mpPhysicsCtrl->GetSurfacePattern(Sk8::Physics::WHEEL_FRONT_LEFT);

    if (pattern == mCurrentSurfacePattern)
    {
        if (!mPatternScale.IsFinished())
            mPatternScale.Update(t);
        return;
    }

    mCurrentSurfacePattern = pegasus::eSurfacePatternType_None;
    mPatternScale.ClearStages();
    mCurrentSurfacePattern = pattern;
    mbDuckingForSurfacePattern = false;

    if (pattern == pegasus::eSurfacePatternType_None)
        return;

    unsigned __int64 key = AudioSystemSingleton::Get().SurfacePatternToKey(pattern);
    Attrib::Gen::aud_cracks cracksAttrib;
    cracksAttrib.Change(key);
    mVolumeDuckerMin = cracksAttrib.Volume_Ducker_Min();
    mVolumeDuckerMax = cracksAttrib.Volume_Ducker_Max();
    mVolumeDuckerMinTime = cracksAttrib.Volume_Ducker_Time_Min();
    mVolumeDuckerMaxTime = cracksAttrib.Volume_Ducker_Time_Max();

    if (mVolumeDuckerMin != 1.0f || mVolumeDuckerMax != 1.0f)
    {
        float duckerValue = mVolumeDuckerMin;
        int timerValue = mVolumeDuckerMinTime;
        mbDuckingForSurfacePattern = true;
        CalcDuckerValues(duckerValue, timerValue);
        mPatternScale.ClearStages();
        mPatternScale.AddStage(1.0f, duckerValue, timerValue, Utils::LINEAR);
        mDuckingTarget = duckerValue;
    }
}

/**
  \brief While a surface pattern ducks the rolling volume: when a fade ends, fades back to full
         volume, or from full volume down to a new random level.
*/
// 0x82936E30
void SFXObj_SkateBoard::UpdatePatternScaling()
{
    if (!mbDuckingForSurfacePattern || !mPatternScale.IsFinished())
        return;

    unsigned __int64 key = AudioSystemSingleton::Get().SurfacePatternToKey(mCurrentSurfacePattern);
    Attrib::Gen::aud_cracks cracksAttrib;
    cracksAttrib.Change(key);
    mVolumeDuckerMin = cracksAttrib.Volume_Ducker_Min();
    mVolumeDuckerMax = cracksAttrib.Volume_Ducker_Max();
    mVolumeDuckerMinTime = cracksAttrib.Volume_Ducker_Time_Min();
    mVolumeDuckerMaxTime = cracksAttrib.Volume_Ducker_Time_Max();

    float duckerValue = mVolumeDuckerMin;
    int timerValue = mVolumeDuckerMinTime;
    CalcDuckerValues(duckerValue, timerValue);

    if (mDuckingTarget < 1.0f)
    {
        mPatternScale.ClearStages();
        mPatternScale.AddStage(mDuckingTarget, 1.0f, timerValue, Utils::LINEAR);
        mDuckingTarget = 1.0f;
    }
    else
    {
        mPatternScale.ClearStages();
        mPatternScale.AddStage(1.0f, duckerValue, timerValue, Utils::LINEAR);
        mDuckingTarget = duckerValue;
    }
}

/**
  \brief Whether the board is in a manual: from the start of a manual until all four or no
         wheels touch the ground again.
*/
// 0x82918ED0
bool SFXObj_SkateBoard::IsInManual()
{
    if (mpPhysicsCtrl->IsManual())
    {
        mbWasInManual = true;
        return true;
    }

    if (mbWasInManual)
    {
        int wheelsOnGround = mpPhysicsCtrl->GetNumWheelsOnGround();
        if (wheelsOnGround == 0 || wheelsOnGround == Sk8::Physics::WHEEL_NUM)
            mbWasInManual = false;
    }

    return mbWasInManual;
}

/**
  \brief The wheel type the rolling sounds use: aud_skateboard Wheels_Test (0 hard, 1 soft), else
         the skater's wheels.
*/
// 0x82937118
eWheelType SFXObj_SkateBoard::GetWheelType()
{
    int wheelsTest = mDefaultRollingAttrib.Wheels_Test();
    if (wheelsTest == eWheelType_Hard)
        return eWheelType_Hard;
    if (wheelsTest == eWheelType_Soft)
        return eWheelType_Soft;
    return mpPhysicsCtrl->GetWheelType();
}

/**
  \brief The g-force of the board's suspension compression on a grain surface: compression into
         a bowl (negative) and over a hill (positive), each 0..1, also sent to the mixer.
*/
// 0x82918F40
void SFXObj_SkateBoard::UpdateGForce()
{
    mGForceBowl = 0.0f;
    mGForceHill = 0.0f;

    if (mCurrentRollingType[mFrontLeft] == eRollingType_Grain)
    {
        float compression = mpPhysicsCtrl->GetCompression();
        if (compression < 0.0f)
            mGForceBowl = eastl::min_alt(1.0f, eastl::max_alt(0.0f, compression / mSkateboardAttrib[mFrontLeft].Max_Bowl_Compression()));
        else if (compression > 0.0f)
            mGForceHill = eastl::min_alt(1.0f, eastl::max_alt(0.0f, compression / mSkateboardAttrib[mFrontLeft].Max_Hill_Compression()));
    }

    SetDMIX_Input(kSkateBoardMixInGForceBowl, (int)(mGForceBowl * 32767.0f));
    SetDMIX_Input(kSkateBoardMixInGForceHill, (int)(mGForceHill * 32767.0f));
}

} // namespace Audio
} // namespace Sk8

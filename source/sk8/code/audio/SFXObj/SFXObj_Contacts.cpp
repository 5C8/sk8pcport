// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_Contacts: the skater's contact sounds: ollies and lands (wheel hits, L3
/// sweeteners and L4 layers), manuals, pushes, foot drags and stops, foot catches and scrapes, hand
/// grabs, body and board collisions, grunts, and the speech reactions to wipe-outs and scores.

#include "sfxobj_contacts.hpp"

#include <new>

#include "EASTL/algorithm.h"
#include "audio/audioassetmanager.h"
#include "audio/audiocore.h"
#include "audio/audiosystem.h"
#include "audio/music/musictasks.h"
#include "audio/SFXCTL/sfxctl_physics.hpp"
#include "audio/sk8_aems_skateboard.h"
#include "audio/sk8speechsystem.h"
#include "audio/splicer/spliceobjects.h"
#include "audio/States/state_player.hpp"
#include "generated/attribsys/classes/aud_cm_speechtuning.h"
#include "generated/attribsys/classes/aud_collisions.h"
#include "juice/juicehookmanager.h"
#include "presentation/presentation.h"
#include "presentation/visualdirector/vdpresentationstate.h"
#include "rw/math/random.h"
#include "scaffold/core/memory/memcategories.h"
#include "util/globalattributecollection.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<AudioCore, DynamicMemorySingletonTypeTraits<AudioCore> > AudioCoreSingleton;
typedef SingletonHolder<AudioAssetManager, DynamicMemorySingletonTypeTraits<AudioAssetManager> > AudioAssetManagerSingleton;
typedef SingletonHolder<Sk8SpeechSystem, DynamicMemorySingletonTypeTraits<Sk8SpeechSystem> > Sk8SpeechSystemSingleton;
typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > GlobalAttributesSingleton;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;

enum
{
    // Inputs of this object's mixer preset (triggers are set to full for one update).
    kContactsMixInOllie = 0,                ///< trigger: an ollie splice started
    kContactsMixInLand = 1,                 ///< trigger: the skater landed on the ground
    kContactsMixInLandForce = 2,            ///< how hard the last land was
    kContactsMixInFourWheelLandL2 = 3,      ///< trigger: four-wheel land at level two
    kContactsMixInFourWheelLandL3 = 4,      ///< trigger: four-wheel land at level three
    kContactsMixInFourWheelLandSpeed = 6,   ///< board speed of a four-wheel land, times 0.08 (0..1)
    kContactsMixInPlayerLand = 7,           ///< trigger: the local skater landed
    kContactsMixInFirstCollision = 8,       ///< trigger: the first body collision of a wipe-out
    kContactsMixInBail = 9,                 ///< full while the visual director reports a bail
    kContactsMixInL4Land = 10,              ///< trigger: an L4 land layer started

    // Outputs of this object's mixer preset.
    kContactsMixOutAzimuth = 0,
    kContactsMixOutPitch = 1,
    kContactsMixOutOllieLevelVolume = 2,    ///< playing ollie (scaled by the ollie volume attributes)
    kContactsMixOutWheelHitVolume = 3,      ///< playing lands (scaled by the land volume attributes)
    kContactsMixOutFootBrakeDry = 4,        ///< foot drag dry level while foot braking or power sliding
    kContactsMixOutManualBrakeDry = 5,      ///< foot drag dry level while manual braking
    kContactsMixOutPushVolume = 6,
    kContactsMixOutScrapeVolume = 7,        ///< ollie scrape
    kContactsMixOutFootCatchVolume = 8,
    kContactsMixOutFootScrapeVolume = 9,
    kContactsMixOutGruntVolume = 10,
    kContactsMixOutGruntPitch = 11,
    kContactsMixOutHandGrabVolume = 12,
    kContactsMixOutHandGrabPitch = 13,
    kContactsMixOutOllieL4Volume = 14,
    kContactsMixOutLandL4Volume = 15,
    kContactsMixOutOllieVolume = 16,        ///< wet level a new ollie splice starts with
    kContactsMixOutLandVolume = 17,         ///< wet level a new land splice starts with
    kContactsMixOutFootDragLowPass = 18,
    kContactsMixOutFootDragHighPass = 19,
    kContactsMixOutFootDragWet = 20,
    kContactsMixOutGruntSpliceVolume = 21,  ///< wet level a new grunt splice starts with
    kContactsMixOutGruntAzimuth = 22,

    // Asset slots of this object's banks (bank eBankID_Contacts).
    kContactsAssetDirtFeet = 0,
    kContactsAssetGrassFeet = 1,
    kContactsAssetFootPushes = 2,
    kContactsAssetSmoothConcreteFeet = 3,
    kContactsAssetWoodFeet = 4,
    kContactsAssetFootDrag = 5,
    kContactsAssetLandsHardConcrete = 6,
    kContactsAssetLandsHardWood = 7,
    kContactsAssetLandsSoftConcrete = 8,
    kContactsAssetLandsSoftWood = 9,
    kContactsAssetOlliesConcrete = 10,
    kContactsAssetOlliesWood = 11,
    kContactsAssetOllieScrapes = 12,
    kContactsAssetFootCatch = 13,
    kContactsAssetFootScrapes = 14,
    kContactsAssetHands = 15,
    kContactsAssetL4 = 16,

    kContactsNumWheels = 4,
    kContactsFullLevel = 0x7FFF,            ///< full mixer input / Csis level
    kContactsPitchUnity = 0x1000            ///< pitch that leaves a sample unchanged
};

/// The default collection of the aud_contacts, aud_rails and aud_materials classes.
#define SFXOBJ_CONTACTS_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

/// Names of the eAudioMaterialTypes values, for debug output.
const char *gSurfaceTypeStrings[84] = {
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

SndBase::TypeInfo SFXObj_Contacts::s_TypeInfo = { 65552, "SFXObj_Contacts", &SndBase::s_TypeInfo, SFXObj_Contacts::CreateObject };
static cVarIntRef kSlideSurface("Audio_Collision", "kSlideSurface", "Set Slide Surface", -1, -1, 3, NULL);
static cVarBoolRef kEnableSweetener("Audio_Contacts", "kEnableSweetener", "Enable L3", true, NULL);
static cVarBoolRef kEnableHandGrabOutput("Audio_Debug", "kEnableHandGrabOutput", "Enable Hand Grab Output", false, NULL);
static cVarBoolRef kEnableLandCollisionOutput("Audio_Collision", "kEnableLandCollisionOutput", "Enable Land Collision Output", true, NULL);
static cVarEnumRef kDebugAudioMaterial("Audio_Debug_Collisions", "kDebugAudioMaterial", "Debug Audio Material", 83, "Asphalt_Smooth,Asphalt_Rough,Concrete_Polished,Concrete_Rough,Concrete_Aggregate,Wood_Ramp,Plywood,Dirt,Metal,Grass," "Metal_Solid_Round_1,Metal_Solid_Round_1_Up,Metal_Solid_Round_2,Metal_Solid_Square_1,Metal_Solid_Square_2,Metal_Hollo" "w_Round_1,Metal_Hollow_Round_1_Dead,Metal_Hollow_Round_1_Dn,Metal_Hollow_Round_2,Metal_Hollow_Round_2_Dead,Metal_Hol" "low_Round_2_Dn,Metal_Hollow_Round_3,Metal_Hollow_Round_4,Metal_Hollow_Square_1,Metal_Hollow_Square_2,Metal_Hollow_Sq" "uare_3,Metal_Hollow_Square_3_Dead,Metal_Hollow_Square_4,Metal_Hollow_1,Metal_Hollow_2,Metal_Sheet,Metal_Complex_1,Me" "tal_Complex_2,Metal_Complex_3,Metal_Complex_4,Metal_Complex_5,Metal_Complex_6,Metal_Complex_7,Metal_Complex_8,Metal_" "Complex_Debris,Wood_1,Wood_1_Up,Wood_2,Wood_3,Wood_3_Up,Wood_4,Plastic_1,Plastic_2,Plastic_3,Plastic_4,Glass_Thick_L" "arge,Glass_Thin_Small,Concrete_Curb,Concrete_Bench,Leaves,Bush,Pottery,Paper,Cardboard,Garbage_Bag,Garbage_Spill,Bot" "tle,Tile_Ceramic,Marble_or_Slate,Brick_Smooth,Brick_Course,Manhole_Metal,Metal_Grate_Sewer,Metal_Grate_Planter,Board" ",Truck,Head,Torso,Leg,Arm,Foot,Skin,Denim,Cotton,BoneCrack,BoneSnap,FaceHit,GroinHit,eAudioMaterialType_Max", NULL);
static cVarBoolRef kUseDebugImpactForce("Audio_Debug_Collisions", "kUseDebugImpactForce", "Debug Impact Force - Use", false, NULL);
static cVarFloatRef kDebugImpactForce("Audio_Debug_Collisions", "kDebugImpactForce", "Debug Impact Force - Value", 0.0, 0.0, 1.0, NULL);
static cVarBoolRef kShowOllieAndLandSurface("Audio_Debug", "kShowOllieAndLandSurface", "Show Ollie and Land Surface Mapping", false, NULL);

#if defined(SK8_PC)
/// PC: the frames one audio update takes off the collision hold-offs (aud_collisions NumFramesOfNoBoardCollision,
/// NumFramesOfNoCollision / NumFramesOfNoTorsoCollision). The console updated the audio once per rendered frame,
/// 30 per second (GameModule::Render), and took one frame (at game speed) per update. The PC updates it once per
/// rendered frame at the monitor's rate or uncapped, so the board's 9 frames lasted 62 ms at 144 fps and 13 ms at
/// 700 fps: shorter than the deck contact force the audio reads (the largest of the last four 60 Hz physics ticks,
/// 67 ms), and one tail strike on a pop played the board hit twice at 144 fps and 4 to 8 times uncapped. Counting
/// the console's frames by elapsed time gives one board hit per pop again at any frame rate.
static float CollisionHoldOffStep(float gameSpeed, float deltaTime)
{
    return eastl::min_alt(gameSpeed, 1.0f) * deltaTime * 30.0f;
}
#endif
static cVarBoolRef kShowFootPushSurface("Audio_Debug", "kShowFootPushSurface", "Show Foot Push Surface Mapping", false, NULL);
static cVarBoolRef kShowFootStopSurface("Audio_Debug", "kShowFootStopSurface", "Show Foot Stop Surface Mapping", false, NULL);
static cVarBoolRef kShowBodySlideSurface("Audio_Debug", "kShowBodySlideSurface", "Show Body Slide Surface Mapping", false, NULL);

// 0x82913ED0
SndBase::TypeInfo *SFXObj_Contacts::GetTypeInfo() const
{
    return &SFXObj_Contacts::s_TypeInfo;
}

// 0x82913EE0
const char *SFXObj_Contacts::GetTypeName() const
{
    return SFXObj_Contacts::s_TypeInfo.typeName;
}

/**
  \brief Creates a contacts sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x82954600
SndBase *SFXObj_Contacts::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_Contacts *contacts = new (kMemCategory_Audio, "SFXObj_Contacts", EA::Allocator::MEM_PERM) SFXObj_Contacts;
        if (contacts != NULL)
            return contacts;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_Contacts), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_Contacts;
    }

    return NULL;
}

/**
  \brief Resets every splice slot and contact state, loads the banks and attributes (LoadData) and
         reads the collision intensity ranges (UpdateIntensityValues).
*/
// 0x8294A398
SFXObj_Contacts::SFXObj_Contacts()
    : mpPlayerState(NULL)
    , mpOllieL4(NULL)
    , mpLandL4(NULL)
    , mpScrape(NULL)
    , mpGrunt(NULL)
    , mLastInAir(false)
    , mLastInManual(false)
    , mLastInGrind(false)
    , mLastWasPushing(false)
    , mTimeSinceLandBuffer(0.0f)
    , mpFootDrag(NULL)
    , mContactsAttrib()
    , mRailsAttrib()
    , mMaterialsAttrib()
    , mL3Triggered(false)
    , mTimeInAir(0.0f)
    , mbWasWipingOut(false)
    , mNumFeetOnBoard(0)
    , mNumFeetScraping(0)
    , mbFirstCollision(false)
    , mbInBailLastUpdate(false)
    , mbFirstGrunt(true)
    , mLandTick(0)
    , mbWasBail(false)
    , mBailCount(0)
{
    mPushOn.mpSplice = NULL;
    mPushOff.mpSplice = NULL;
    mOllie.Init();

    for (int wheel = 0; wheel < kContactsNumWheels; ++wheel)
    {
        mpLand[wheel].Reset();
        mWheelPlayed[wheel] = true;
    }

    mpLvlThrSweetener.Reset();
    mOutOfManual.Reset();

    for (int part = 0; part < 8; ++part)
        mBodyPartCollisionCounter[part] = 0.0f;
    mBoardCollisionCounter = 0.0f;

    mpFootCatch[tFootInfo::eFeet_Right] = NULL;
    mpFootCatch[tFootInfo::eFeet_Left] = NULL;
    mpFootCatch[tFootInfo::eFeet_Both] = NULL;

    for (int foot = 0; foot < 2; ++foot)
    {
        mFeet[foot].Init();
        mpFootScrape[foot] = NULL;
    }

    LoadData();
    UpdateIntensityValues();

    for (int hand = 0; hand < tHandGrab::eHand_Count; ++hand)
    {
        mHandGrabsOn[hand].Init();
        mHandGrabsOff[hand].Init();
    }

    mSpeechTimer = 0.0f;
    mbCheckForWipeOutOver = false;
    mbWasWipeOut = false;
    mbWasHeadHitDuringWipeout = false;
    mbWasGroinHitDuringWipeout = false;
    mbWasVehicleHitDuringWipeout = false;
    mbWasPesonalBest = false;
    mPlayedProximitySpeech = false;
}

/**
  \brief Binds the default aud_contacts, aud_rails and aud_materials collections and loads the
         splice banks (pushes, feet, lands, ollies, scrapes, catches, hands, L4) and the foot drag bank.
*/
// 0x8292BB28
void SFXObj_Contacts::LoadData()
{
    mContactsAttrib.Change(SFXOBJ_CONTACTS_COLLECTION_DEFAULT);
    mRailsAttrib.Change(SFXOBJ_CONTACTS_COLLECTION_DEFAULT);
    mMaterialsAttrib.Change(SFXOBJ_CONTACTS_COLLECTION_DEFAULT);

    AudioAssetManagerSingleton::Get().SyncLoad("SKATE_foot_pushes.bnk", eBankID_Contacts, kContactsAssetFootPushes, eAssetType_SplicerData, SPLICE_TYPE_PUSHES_ROUGHCNC);
    AudioAssetManagerSingleton::Get().SyncLoad("Splice_woodfoot.bnk", eBankID_Contacts, kContactsAssetWoodFeet, eAssetType_SplicerData, SPLICE_TYPE_PUSHES_WOOD);
    AudioAssetManagerSingleton::Get().SyncLoad("Splice_dirtfeet.bnk", eBankID_Contacts, kContactsAssetDirtFeet, eAssetType_SplicerData, SPLICE_TYPE_PUSHES_DIRT);
    AudioAssetManagerSingleton::Get().SyncLoad("Splice_grassfeet.bnk", eBankID_Contacts, kContactsAssetGrassFeet, eAssetType_SplicerData, SPLICE_TYPE_PUSHES_GRASS);
    AudioAssetManagerSingleton::Get().SyncLoad("Splice_Smoothconc.bnk", eBankID_Contacts, kContactsAssetSmoothConcreteFeet, eAssetType_SplicerData, SPLICE_TYPE_PUSHES_SMTHCNC);
    AudioAssetManagerSingleton::Get().SyncLoad("FOOT_DRAG.abk", eBankID_Contacts, kContactsAssetFootDrag, eAssetType_AEMSBank, 0);
    AudioAssetManagerSingleton::Get().SyncLoad("Sk8_Lands_Hrd_Cnc.bnk", eBankID_Contacts, kContactsAssetLandsHardConcrete, eAssetType_SplicerData, SPLICE_TYPE_LANDS_CONCRETE_HARD);
    AudioAssetManagerSingleton::Get().SyncLoad("Sk8_Lands_Hrd_Wd.bnk", eBankID_Contacts, kContactsAssetLandsHardWood, eAssetType_SplicerData, SPLICE_TYPE_LANDS_WOOD_HARD);
    AudioAssetManagerSingleton::Get().SyncLoad("Sk8_Lands_Sft_Cnc.bnk", eBankID_Contacts, kContactsAssetLandsSoftConcrete, eAssetType_SplicerData, SPLICE_TYPE_LANDS_CONCRETE_SOFT);
    AudioAssetManagerSingleton::Get().SyncLoad("Sk8_Lands_Sft_Wd.bnk", eBankID_Contacts, kContactsAssetLandsSoftWood, eAssetType_SplicerData, SPLICE_TYPE_LANDS_WOOD_SOFT);
    AudioAssetManagerSingleton::Get().SyncLoad("SK8_Ollies_Cnc.bnk", eBankID_Contacts, kContactsAssetOlliesConcrete, eAssetType_SplicerData, SPLICE_TYPE_OLLIES_CONCRETE);
    AudioAssetManagerSingleton::Get().SyncLoad("SK8_Ollies_Wood.bnk", eBankID_Contacts, kContactsAssetOlliesWood, eAssetType_SplicerData, SPLICE_TYPE_OLLIES_WOOD);
    AudioAssetManagerSingleton::Get().SyncLoad("SK8_Ollie_Scrapes.bnk", eBankID_Contacts, kContactsAssetOllieScrapes, eAssetType_SplicerData, SPLICE_TYPE_OLLIES_SCRAPES);
    AudioAssetManagerSingleton::Get().SyncLoad("SK8_Foot_Catch.bnk", eBankID_Contacts, kContactsAssetFootCatch, eAssetType_SplicerData, SPLICE_TYPE_FOOT_CATCH);
    AudioAssetManagerSingleton::Get().SyncLoad("Foot_Scrapes.bnk", eBankID_Contacts, kContactsAssetFootScrapes, eAssetType_SplicerData, SPLICE_TYPE_FOOT_SCRAPES);
    AudioAssetManagerSingleton::Get().SyncLoad("Splice_Hands.bnk", eBankID_Contacts, kContactsAssetHands, eAssetType_SplicerData, SPLICE_TYPE_GRABS);
    AudioAssetManagerSingleton::Get().SyncLoad("L4_Lands_Ollies.bnk", eBankID_Contacts, kContactsAssetL4, eAssetType_SplicerData, SPLICE_TYPE_L4);
}

/**
  \brief Stops every sound and unloads the banks LoadData loaded.
*/
// 0x8292C138
SFXObj_Contacts::~SFXObj_Contacts()
{
    Destroy();
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Contacts, kContactsAssetDirtFeet);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Contacts, kContactsAssetGrassFeet);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Contacts, kContactsAssetFootPushes);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Contacts, kContactsAssetSmoothConcreteFeet);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Contacts, kContactsAssetWoodFeet);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Contacts, kContactsAssetFootDrag);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Contacts, kContactsAssetLandsHardConcrete);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Contacts, kContactsAssetLandsHardWood);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Contacts, kContactsAssetLandsSoftConcrete);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Contacts, kContactsAssetLandsSoftWood);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Contacts, kContactsAssetOlliesConcrete);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Contacts, kContactsAssetOlliesWood);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Contacts, kContactsAssetOllieScrapes);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Contacts, kContactsAssetFootCatch);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Contacts, kContactsAssetFootScrapes);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Contacts, kContactsAssetHands);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Contacts, kContactsAssetL4);
}

/**
  \brief Stops and deletes every splice that plays (ollie, out-of-manual, L4, pushes, scrape, foot
         catches and scrapes, lands, the L3 sweetener, the grunt and the hand grabs).
*/
// 0x82924F00
void SFXObj_Contacts::Destroy()
{
    if (mOllie.mpOllie != NULL)
    {
        delete mOllie.mpOllie;
        mOllie.mpOllie = NULL;
    }

    if (mOutOfManual.mpOutOfManual != NULL)
    {
        delete mOutOfManual.mpOutOfManual;
        mOutOfManual.mpOutOfManual = NULL;
    }

    if (mpOllieL4 != NULL)
    {
        delete mpOllieL4;
        mpOllieL4 = NULL;
    }

    if (mpLandL4 != NULL)
    {
        delete mpLandL4;
        mpLandL4 = NULL;
    }

    if (mPushOn.mpSplice != NULL)
    {
        delete mPushOn.mpSplice;
        mPushOn.mpSplice = NULL;
    }

    if (mPushOff.mpSplice != NULL)
    {
        delete mPushOff.mpSplice;
        mPushOff.mpSplice = NULL;
    }

    if (mpScrape != NULL)
    {
        delete mpScrape;
        mpScrape = NULL;
    }

    for (int foot = 0; foot < tFootInfo::eFeet_MaxNumSplices; ++foot)
    {
        if (mpFootCatch[foot] != NULL)
        {
            delete mpFootCatch[foot];
            mpFootCatch[foot] = NULL;
        }
    }

    for (int foot = 0; foot < 2; ++foot)
    {
        if (mpFootScrape[foot] != NULL)
        {
            delete mpFootScrape[foot];
            mpFootScrape[foot] = NULL;
        }
    }

    for (int wheel = 0; wheel < kContactsNumWheels; ++wheel)
    {
        if (mpLand[wheel].pSplice != NULL)
        {
            delete mpLand[wheel].pSplice;
            mpLand[wheel].pSplice = NULL;
        }
    }

    if (mpLvlThrSweetener.pSplice != NULL)
    {
        delete mpLvlThrSweetener.pSplice;
        mpLvlThrSweetener.Reset();
    }

    if (mpGrunt != NULL)
    {
        delete mpGrunt;
        mpGrunt = NULL;
    }

    for (int hand = 0; hand < tHandGrab::eHand_Count; ++hand)
    {
        mHandGrabsOn[hand].SafeDestroy();
        mHandGrabsOff[hand].SafeDestroy();
    }
}

// 0x82913EF8
void SFXObj_Contacts::Detach()
{
    mPlayedProximitySpeech = false;
    Destroy();
}

/**
  \brief The controller slot for Index: the player physics controller is slot 0.
*/
// 0x82913F18
int SFXObj_Contacts::GetController(int Index)
{
    return (Index == 0) ? 0 : -1;
}

/**
  \brief Takes psfxctl as the player physics controller when it is controller 0.
*/
// 0x82913F28
void SFXObj_Contacts::AttachController(SFXCTL *psfxctl)
{
    if (psfxctl->GetSFX_ID() == 0)
        mpPhysicsCtrl = static_cast<SFXCTL_PlayerPhysics *>(psfxctl);
}

// 0x82913F48
void SFXObj_Contacts::InitSFX()
{
    SndBase::InitSFX();
}

// 0x82913F78
void SFXObj_Contacts::SetupSFX(CSTATE_Base *StateBase)
{
    SndBase::SetupSFX(StateBase);
    mpPlayerState = static_cast<CSTATE_Player *>(m_pStateBase);
}

/**
  \brief The mixer's azimuth output enumval while the player state uses the mixer values or the
         skater bails, else 0 (straight ahead).
*/
// 0x829251E8
int SFXObj_Contacts::GetAzimuthFromMixer(int enumval)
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
// 0x82913FC0
int SFXObj_Contacts::GetPitchFromMixer(int enumval)
{
    if (mpPlayerState == NULL)
        return 0;

    if (mpPlayerState->UseMixerValues())
        return GetDMixOutput(enumval, Nicotine::DMixIO::DMX_PITCH);

    return kContactsPitchUnity;
}

/**
  \brief Checks every kind of contact for this update and starts its sounds.
  \param t  Time since the last update.
*/
// 0x82956B60
void SFXObj_Contacts::UpdateParams(float t)
{
    CheckForFootCatches();
    CheckForFootScrapes();
    bool manual = CheckForManual();
    CheckForWheelHits(manual);
    CheckForJumpsAndLands();
    CheckForStops();
    CheckForPushes();
    UpdateIntensityValues();
    CheckForBodyCollisions();
    CheckForBoardCollisions();
    CheckForCameraManSpeech();
    CheckForHandGrabs();
    CheckForScore();
    ProximitySpeech(t);
}

/**
  \brief Plays a random hand grab-on splice for hand (the in-air or the on-ground set).
*/
// 0x8292C5B8
void SFXObj_Contacts::PlayHandGrabOnSound(SFXObj_Contacts::tHandGrab::eHands hand, bool inair)
{
    tHandGrab &grab = mHandGrabsOn[hand];
    grab.SafeDestroy();

    // Grab sets: 0 in the air, 1 on the ground, 2 the grab-off sounds.
    unsigned int set = !inair;
    int first = mContactsAttrib.Hand_Grab_Index(set);
    int numRandoms = mContactsAttrib.Hand_Grab_NumRands(set);
    int spliceIndex = rw::math::Random() % (numRandoms + 1) + first - 1;

    if (kEnableHandGrabOutput)
    {
#line 417
        XCORE_PRINT("AudioSFX", "[SFX] Hand Grab On Splice Played: %d\n", spliceIndex);
    }

    grab.mpHandGrab = new (kMemCategory_Audio, "Hand Grab On Splice", 0) Splice(SPLICE_TYPE_GRABS, spliceIndex, AudioCoreSingleton::Get().GetMasterSubMix(), NULL, 0.0f);
    grab.mpHandGrab->Play(0, 0, 0, 0.0f);
}

/**
  \brief Plays a random hand grab-off splice for hand.
*/
// 0x8292C800
void SFXObj_Contacts::PlayHandGrabOffSound(SFXObj_Contacts::tHandGrab::eHands hand)
{
    tHandGrab &grab = mHandGrabsOff[hand];
    grab.SafeDestroy();

    int first = mContactsAttrib.Hand_Grab_Index(2);
    int numRandoms = mContactsAttrib.Hand_Grab_NumRands(2);
    int spliceIndex = rw::math::Random() % (numRandoms + 1) + first - 1;

    if (kEnableHandGrabOutput)
    {
#line 433
        XCORE_PRINT("AudioSFX", "[SFX] Hand Grab Off Splice Played: %d\n", spliceIndex);
    }

    grab.mpHandGrab = new (kMemCategory_Audio, "Hand Grab Off Splice", 0) Splice(SPLICE_TYPE_GRABS, spliceIndex, AudioCoreSingleton::Get().GetMasterSubMix(), NULL, 0.0f);
    grab.mpHandGrab->Play(0, 0, 0, 0.0f);
}

/**
  \brief Plays a grab-on sound for each hand that starts grabbing the board and a grab-off sound
         for each hand that lets go.
*/
// 0x8292CA30
void SFXObj_Contacts::CheckForHandGrabs()
{
    bool isGrabbingRight = mpPhysicsCtrl->GetIsGrabbingRight();
    bool isGrabbingLeft = mpPhysicsCtrl->GetIsGrabbingLeft();
    bool inAir = mpPhysicsCtrl->GetInAir();

    bool rightOn = !mHandGrabsOn[tHandGrab::eHand_Right].mbWasGrabbing && isGrabbingRight;
    bool leftOn = !mHandGrabsOn[tHandGrab::eHand_Left].mbWasGrabbing && isGrabbingLeft;
    bool rightOff = mHandGrabsOff[tHandGrab::eHand_Right].mbWasGrabbing && !isGrabbingRight;
    bool leftOff = mHandGrabsOff[tHandGrab::eHand_Left].mbWasGrabbing && !isGrabbingLeft;

    if (rightOn)
        PlayHandGrabOnSound(tHandGrab::eHand_Right, inAir);
    if (leftOn)
        PlayHandGrabOnSound(tHandGrab::eHand_Left, inAir);
    if (rightOff)
        PlayHandGrabOffSound(tHandGrab::eHand_Right);
    if (leftOff)
        PlayHandGrabOffSound(tHandGrab::eHand_Left);

    mHandGrabsOn[tHandGrab::eHand_Right].mbWasGrabbing = isGrabbingRight;
    mHandGrabsOn[tHandGrab::eHand_Left].mbWasGrabbing = isGrabbingLeft;
    mHandGrabsOff[tHandGrab::eHand_Right].mbWasGrabbing = isGrabbingRight;
    mHandGrabsOff[tHandGrab::eHand_Left].mbWasGrabbing = isGrabbingLeft;
}

/**
  \brief Plays the wheel hit (land) splices for the wheels that touched down this update: four or
         three wheels at once play a four-wheel land, two wheels the first or last pair, one wheel a
         single wheel hit; the wheels are then marked as played until they leave the ground.
  \param manual  Whether the skater is in a manual (no last-pair hit then).
*/
// 0x829546E8
void SFXObj_Contacts::CheckForWheelHits(bool manual)
{
    SetDMIX_Input(kContactsMixInFourWheelLandL2, 0);
    SetDMIX_Input(kContactsMixInFourWheelLandL3, 0);

    int curLanded[kContactsNumWheels];
    curLanded[0] = mpPhysicsCtrl->GetLanded(0);
    curLanded[1] = mpPhysicsCtrl->GetLanded(1);
    curLanded[2] = mpPhysicsCtrl->GetLanded(2);
    curLanded[3] = mpPhysicsCtrl->GetLanded(3);

    // Wheels that touched down and were not played yet, and the hardest of their hits.
    int numWheelsLanded = 0;
    eWheelHitLevel level = eWheelHitLevel_One;
    for (int wheel = 0; wheel < kContactsNumWheels; ++wheel)
    {
        if (curLanded[wheel] != 0)
        {
            if (!mWheelPlayed[wheel])
            {
                ++numWheelsLanded;
                if (mpPhysicsCtrl->GetImpactLevel(wheel) > level)
                    level = (eWheelHitLevel)mpPhysicsCtrl->GetImpactLevel(wheel);
            }
            else
            {
                curLanded[wheel] = 0;
            }
        }
        else
        {
            mWheelPlayed[wheel] = false;
        }
    }

    int numWheelsPrevious = 0;
    if (mWheelPlayed[0])
        numWheelsPrevious = 1;
    if (mWheelPlayed[1])
        ++numWheelsPrevious;
    if (mWheelPlayed[2])
        ++numWheelsPrevious;
    if (mWheelPlayed[3])
        ++numWheelsPrevious;

    // Other skaters never play the hardest hits.
    if (!mpPlayerState->IsLocalSkater() && numWheelsLanded > 0 && level == eWheelHitLevel_Three)
        level = eWheelHitLevel_Two;

    if (numWheelsLanded == 4)
    {
        if (level == eWheelHitLevel_Two)
        {
            float speed = eastl::min_alt(1.0f, eastl::max_alt(0.0f, mpPhysicsCtrl->GetBoardSpeed() * 0.08f));
            SetDMIX_Input(kContactsMixInFourWheelLandSpeed, (int)(speed * 32767.0f));
            SetDMIX_Input(kContactsMixInFourWheelLandL2, kContactsFullLevel);
        }
        else if (level == eWheelHitLevel_Three)
        {
            float speed = eastl::min_alt(1.0f, eastl::max_alt(0.0f, mpPhysicsCtrl->GetBoardSpeed() * 0.08f));
            SetDMIX_Input(kContactsMixInFourWheelLandSpeed, (int)(speed * 32767.0f));
            SetDMIX_Input(kContactsMixInFourWheelLandL3, kContactsFullLevel);
        }

        PlayWheelHit(eNumWheels_Four, level, false);
        MarkAsHit(curLanded, eNumWheels_Four);
        mL3Triggered = false;
        return;
    }

    if (numWheelsLanded <= 0)
        return;

    switch (numWheelsLanded)
    {
    case 2:
        switch (numWheelsPrevious)
        {
        case 0:
            mL3Triggered = level > eWheelHitLevel_Two;
            PlayWheelHit(eNumWheels_TwoFirst, level, false);
            MarkAsHit(curLanded, eNumWheels_TwoFirst);
            break;

        case 2:
            if (!manual && !mLastInManual)
                PlayWheelHit(eNumWheels_TwoLast, level, true);
            MarkAsHit(curLanded, eNumWheels_TwoLast);
            mL3Triggered = false;
            break;

        default:
            // Two more wheels cannot land with three already down.
#line 560
            XCORE_ASSERT(numWheelsPrevious != 3);
            PlayWheelHit(eNumWheels_Four, level, true);
            MarkAsHit(curLanded, eNumWheels_Four);
            mL3Triggered = false;
            break;
        }
        break;

    case 3:
        PlayWheelHit(eNumWheels_Four, level, true);
        MarkAsHit(curLanded, eNumWheels_Four);
        mL3Triggered = false;
        break;

    default:
        if (numWheelsPrevious == 3)
        {
            // The last wheel touched down: no sound.
            MarkAsHit(curLanded, eNumWheels_Four);
        }
        else if (numWheelsPrevious == 2)
        {
            if (!manual && !mLastInManual)
                PlayWheelHit(eNumWheels_TwoLast, level, true);
            MarkAsHit(curLanded, eNumWheels_Four);
            mL3Triggered = false;
        }
        else
        {
            if (numWheelsPrevious == 1)
            {
                PlayWheelHit(eNumWheels_One, level, mL3Triggered);
                mL3Triggered = level > eWheelHitLevel_Two;
            }
            else
            {
                mL3Triggered = level > eWheelHitLevel_Two;
                PlayWheelHit(eNumWheels_One, level, false);
            }

            MarkAsHit(curLanded, eNumWheels_One);
        }
        break;
    }
}

/**
  \brief Plays a land splice for numWheels wheels hitting at level in a free land slot; a level three
         hit plays a level two splice plus the L3 sweetener splice (unless check is set and an L3 hit
         already played).
*/
// 0x8294A670
void SFXObj_Contacts::PlayWheelHit(eNumWheels numWheels, eWheelHitLevel level, bool check)
{
    int slot = -1;
    for (int wheel = 0; wheel < kContactsNumWheels; ++wheel)
    {
        if (mpLand[wheel].pSplice == NULL)
        {
            slot = wheel;
            break;
        }
    }

    if (slot == -1)
        return;

    eOllieLandType landtypereg = eOllieLandType_Concrete_Hard;
    eOllieLandType landtypesweet = eOllieLandType_Concrete_Hard;
    SPLICE_TYPE splice = SPLICE_TYPE_UNKNOWN;
    SPLICE_TYPE sweetSplice = SPLICE_TYPE_UNKNOWN;

    bool playSweetener = false;
    if (level > eWheelHitLevel_Two)
    {
        level = eWheelHitLevel_Two;
        playSweetener = !check || !mL3Triggered;
    }

    int sweetIndex = 0;
    if (playSweetener)
        sweetIndex = GetSpliceIndexForLand(numWheels, eWheelHitLevel_Three, sweetSplice, landtypesweet);
    int index = GetSpliceIndexForLand(numWheels, level, splice, landtypereg);

    if (AudioSystemSingleton::Get().GetOllieLandDebugOutput())
    {
        switch (numWheels)
        {
        case eNumWheels_Four:
#line 663
            XCORE_PRINT("AudioSFX", "[SFX] Num Wheels = eNumWheels_Four, Playing L%d, I%d\n", level + 1, index);
            if (playSweetener && mpLvlThrSweetener.pSplice == NULL)
                XCORE_PRINT("AudioSFX", "[SFX] Num Wheels = eNumWheels_Four, Playing Sweetner I%d\n", sweetIndex);
            break;

        case eNumWheels_TwoFirst:
#line 667
            XCORE_PRINT("AudioSFX", "[SFX] Num Wheels = eNumWheels_TwoFirst, Playing L%d, I%d\n", level + 1, index);
            if (playSweetener && mpLvlThrSweetener.pSplice == NULL)
                XCORE_PRINT("AudioSFX", "[SFX] Num Wheels = eNumWheels_TwoFirst, Playing Sweetner I%d\n", sweetIndex);
            break;

        case eNumWheels_TwoLast:
#line 671
            XCORE_PRINT("AudioSFX", "[SFX] Num Wheels = eNumWheels_TwoLast, Playing L%d, I%d\n", level + 1, index);
            if (playSweetener && mpLvlThrSweetener.pSplice == NULL)
                XCORE_PRINT("AudioSFX", "[SFX] Num Wheels = eNumWheels_TwoLast, Playing Sweetner I%d\n", sweetIndex);
            break;

        case eNumWheels_One:
#line 675
            XCORE_PRINT("AudioSFX", "[SFX] Num Wheels = eNumWheels_One, Playing L%d, I%d\n", level + 1, index);
            if (playSweetener && mpLvlThrSweetener.pSplice == NULL)
                XCORE_PRINT("AudioSFX", "[SFX] Num Wheels = eNumWheels_One, Playing Sweetner I%d\n", sweetIndex);
            break;
        }
    }

    tWheelHitInfo &land = mpLand[slot];
    land.numWheels = numWheels;
    land.landtype = landtypereg;
    land.level = level;
    float volume = (float)GetDMixOutput(kContactsMixOutLandVolume, Nicotine::DMixIO::DMX_VOL) * (1.0f / kContactsFullLevel);
    land.pSplice = new (kMemCategory_Audio, "Land Splice", 0)
        Splice(splice, index, AudioCoreSingleton::Get().GetMasterSubMix(), AudioCoreSingleton::Get().GetReverbSubMix(), volume);
    land.pSplice->Play(0, 0, 0, 0.0f);

    if (playSweetener && mpLvlThrSweetener.pSplice == NULL && kEnableSweetener)
    {
        mpLvlThrSweetener.numWheels = numWheels;
        mpLvlThrSweetener.landtype = landtypesweet;
        float sweetVolume = (float)GetDMixOutput(kContactsMixOutLandVolume, Nicotine::DMixIO::DMX_VOL) * (1.0f / kContactsFullLevel);
        mpLvlThrSweetener.pSplice = new (kMemCategory_Audio, "L3 Splice", 0)
            Splice(sweetSplice, sweetIndex, AudioCoreSingleton::Get().GetMasterSubMix(), AudioCoreSingleton::Get().GetReverbSubMix(), sweetVolume);
        mpLvlThrSweetener.pSplice->Play(0, 0, 0, 0.0f);
    }
}

/**
  \brief Marks the wheels in pCurLanded as played (all four for a four-wheel hit).
*/
// 0x82914050
void SFXObj_Contacts::MarkAsHit(int *pCurLanded, eNumWheels numWheels)
{
    if (numWheels == eNumWheels_Four)
    {
        mWheelPlayed[0] = true;
        mWheelPlayed[1] = true;
        mWheelPlayed[2] = true;
        mWheelPlayed[3] = true;
    }
    else
    {
        for (int wheel = 0; wheel < kContactsNumWheels; ++wheel)
        {
            if (pCurLanded[wheel] != 0)
                mWheelPlayed[wheel] = true;
        }
    }
}

/**
  \brief Plays the ollie on take-off (when the skater leaves the ground doing a trick), the land
         when the skater comes back down onto the ground, and the rail land when a grind starts.
*/
// 0x82954DB0
void SFXObj_Contacts::CheckForJumpsAndLands()
{
    ++mLandTick;
    SetDMIX_Input(kContactsMixInOllie, 0);
    SetDMIX_Input(kContactsMixInLand, 0);
    SetDMIX_Input(kContactsMixInL4Land, 0);
    SetDMIX_Input(kContactsMixInPlayerLand, 0);

    bool inAir = mpPhysicsCtrl->GetInAir();
    bool isRailGrind = mpPhysicsCtrl->IsRailGrind();

    if (!mLastInAir && mpPhysicsCtrl->GetInAir())
    {
        if (mpPhysicsCtrl->IsPerformingTrick() && !mLastInGrind)
            TakeOffGround();
    }
    else if (mLastInAir && !mpPhysicsCtrl->GetInAir() && !mpPhysicsCtrl->IsRailGrind())
    {
        LandGround();
    }

    if (inAir)
        mTimeInAir = mpPhysicsCtrl->GetTimeInAir();

    bool isWipingOut = mpPhysicsCtrl->IsWipingOut();
    mLastInAir = inAir;
    mbWasWipingOut = isWipingOut;

    if (isRailGrind && !mLastInGrind)
        LandRail();
    mLastInGrind = isRailGrind;
}

/**
  \brief Plays a random foot catch splice for foot once it was off the board long enough and moves
         fast enough: L1, L2 or L3 by speed, from the catch set at arrayindex (three entries per set).
  \param startindex  First splice of the catch set.
  \param arrayindex  First Foot_Catch_Random entry of the set (L1; L2 and L3 follow).
  \param speed       Vertical speed of the catching foot.
  \param foot        The catching foot (eFeet_Both for both at once).
*/
// 0x8292CBB0
void SFXObj_Contacts::PlayFootCatch(SK8_Foot_Catch startindex, int arrayindex, float speed, tFootInfo::eFeet foot)
{
    if (mFeet[foot].mTimeInAir > GlobalAttributesSingleton::Get().aud_contacts_default->Foot_Catch_Min_Time() * 0.001f
        && speed >= GlobalAttributesSingleton::Get().aud_contacts_default->Foot_Catch_Min_Speed_L1())
    {
        // Each level's splices follow the previous levels' in the bank.
        int numRandoms = mContactsAttrib.Foot_Catch_Random(arrayindex);
        int index = startindex;
        if (speed >= GlobalAttributesSingleton::Get().aud_contacts_default->Foot_Catch_Min_Speed_L3())
        {
            numRandoms = mContactsAttrib.Foot_Catch_Random(arrayindex + 2);
            index = mContactsAttrib.Foot_Catch_Random(arrayindex) + index + mContactsAttrib.Foot_Catch_Random(arrayindex + 1);
        }
        else if (speed >= GlobalAttributesSingleton::Get().aud_contacts_default->Foot_Catch_Min_Speed_L2())
        {
            numRandoms = mContactsAttrib.Foot_Catch_Random(arrayindex + 1);
            index = mContactsAttrib.Foot_Catch_Random(arrayindex) + index;
        }

        unsigned int random = 0;
        if (numRandoms != 0)
            random = rw::math::Random() % numRandoms;

        if (mpFootCatch[foot] == NULL)
        {
            if (AudioSystemSingleton::Get().GetFootCatchDebugOutput())
            {
#line 801
                XCORE_PRINT("AudioSFX", "[SFX] Foot Catch Played: %d, Speed: %.2f, Foot: %d\n", random + index, speed, foot);
            }

            mpFootCatch[foot] = new (kMemCategory_Audio, "FootCatch Splice", 0) Splice(SPLICE_TYPE_FOOT_CATCH, random + index, AudioCoreSingleton::Get().GetMasterSubMix(), NULL, 0.0f);
            mpFootCatch[foot]->Play(0, 0, 0, 0.0f);
        }
    }
}

/**
  \brief Plays the foot catch of foot from the set that fits the number of feet already back on the
         board: none (both feet catch at once), one (first foot) or two (second foot).
*/
// 0x8292D028
void SFXObj_Contacts::PlayFootCatchHelper(float speed, tFootInfo::eFeet foot)
{
    if (mNumFeetOnBoard == 0)
    {
        PlayFootCatch(FtCtch_Both_feet_L1_1, 6, speed, foot);
    }
    else if (mNumFeetOnBoard == 1)
    {
        PlayFootCatch(FtCtch_First_foot_L1_1, 0, speed, foot);
    }
    else if (mNumFeetOnBoard == 2)
    {
        PlayFootCatch(FtCtch_2nd_foot_L1_1, 3, speed, foot);
        mNumFeetOnBoard = 0;
    }
}

/**
  \brief Times how long each foot is off the board and plays a foot catch when a foot (or both) comes
         back onto it.
*/
// 0x8292D0F8
void SFXObj_Contacts::CheckForFootCatches()
{
    SFXCTL_PlayerPhysics *physics = mpPhysicsCtrl;
    bool leftOnDeck = physics->IsLeftFootOnDeck();
    bool rightOnDeck = physics->IsRightFootOnDeck();

    if (!leftOnDeck)
        mFeet[tFootInfo::eFeet_Left].mTimeInAir = m_pStateBase->GetDeltaTime() + mFeet[tFootInfo::eFeet_Left].mTimeInAir;
    if (!rightOnDeck)
        mFeet[tFootInfo::eFeet_Right].mTimeInAir = m_pStateBase->GetDeltaTime() + mFeet[tFootInfo::eFeet_Right].mTimeInAir;

    // bWasInAir holds whether the foot was on the deck last update (the name says the opposite).
    bool rightCaught = rightOnDeck && !mFeet[tFootInfo::eFeet_Right].bWasInAir;
    bool leftCaught = leftOnDeck && !mFeet[tFootInfo::eFeet_Left].bWasInAir;

    if (rightCaught)
    {
        if (leftCaught)
        {
            // Binary bug, kept: mFeet has two entries, so mFeet[eFeet_Both].mTimeInAir is
            // mNumFeetScraping; PlayFootCatch reads the longer time in air back from there.
            mNumFeetOnBoard = 0;
            mFeet[tFootInfo::eFeet_Both].mTimeInAir = eastl::max_alt(mFeet[tFootInfo::eFeet_Right].mTimeInAir, mFeet[tFootInfo::eFeet_Left].mTimeInAir);
            PlayFootCatchHelper(eastl::max_alt(physics->GetLeftFootYSpeed(), physics->GetRightFootYSpeed()), tFootInfo::eFeet_Both);
            mFeet[tFootInfo::eFeet_Right].bWasInAir = rightOnDeck;
            mFeet[tFootInfo::eFeet_Left].bWasInAir = leftOnDeck;
            mFeet[tFootInfo::eFeet_Right].mTimeInAir = 0.0f;
            mFeet[tFootInfo::eFeet_Both].mTimeInAir = 0.0f;
            mFeet[tFootInfo::eFeet_Left].mTimeInAir = 0.0f;
        }
        else
        {
            ++mNumFeetOnBoard;
            PlayFootCatchHelper(physics->GetRightFootYSpeed(), tFootInfo::eFeet_Right);
            mFeet[tFootInfo::eFeet_Right].bWasInAir = rightOnDeck;
            mFeet[tFootInfo::eFeet_Left].bWasInAir = leftOnDeck;
            mFeet[tFootInfo::eFeet_Right].mTimeInAir = 0.0f;
        }
    }
    else
    {
        if (leftCaught)
        {
            ++mNumFeetOnBoard;
            PlayFootCatchHelper(physics->GetLeftFootYSpeed(), tFootInfo::eFeet_Left);
            mFeet[tFootInfo::eFeet_Left].mTimeInAir = 0.0f;
        }

        mFeet[tFootInfo::eFeet_Right].bWasInAir = rightOnDeck;
        mFeet[tFootInfo::eFeet_Left].bWasInAir = leftOnDeck;
    }
}

/**
  \brief Plays a random foot scrape splice for foot: the first set while one foot scrapes, the
         second (after the first set's splices) while both do.
*/
// 0x8292D2F0
void SFXObj_Contacts::PlayFootScrapeSound(unsigned int feetscraping, tFootInfo::eFeet foot)
{
    unsigned int random = 0;
    int first = 0;
    if (feetscraping > 1)
        first = mContactsAttrib.Foot_Scrape_Random(0);

    int numRandoms = mContactsAttrib.Foot_Scrape_Random(feetscraping - 1);
    if (numRandoms != 0)
        random = rw::math::Random() % numRandoms;

    mpFootScrape[foot] = new (kMemCategory_Audio, "Foot Scrape Splice", 0) Splice(SPLICE_TYPE_FOOT_SCRAPES, first + random, AudioCoreSingleton::Get().GetMasterSubMix(), NULL, 0.0f);
    mpFootScrape[foot]->Play(0, 0, 0, 0.0f);
}

/**
  \brief Plays a foot scrape for each foot on the deck that turns faster than Foot_Scrape_Min_Speed
         (hundredths) while the board has more than one wheel on the ground.
*/
// 0x8292D4B0
void SFXObj_Contacts::CheckForFootScrapes()
{
    if (!GlobalAttributesSingleton::Get().aud_contacts_default->Foot_Scrape_Enabled())
        return;

    if (mpPhysicsCtrl->GetNumWheelsOnGround() > 1)
    {
        if (mpPhysicsCtrl->IsRightFootOnDeck()
            && mpPhysicsCtrl->GetRightFootAngularSpeed() > GlobalAttributesSingleton::Get().aud_contacts_default->Foot_Scrape_Min_Speed() * 0.01f)
        {
            if (mNumFeetScraping > 1)
                mNumFeetScraping = 0;
            if (mpFootScrape[tFootInfo::eFeet_Right] == NULL)
                PlayFootScrapeSound(++mNumFeetScraping, tFootInfo::eFeet_Right);
        }

        if (mpPhysicsCtrl->IsLeftFootOnDeck()
            && mpPhysicsCtrl->GetLeftFootAngularSpeed() > GlobalAttributesSingleton::Get().aud_contacts_default->Foot_Scrape_Min_Speed() * 0.01f)
        {
            if (mNumFeetScraping > 1)
                mNumFeetScraping = 0;
            if (mpFootScrape[tFootInfo::eFeet_Left] == NULL)
                PlayFootScrapeSound(++mNumFeetScraping, tFootInfo::eFeet_Left);
        }

        if (mNumFeetScraping > 2)
            mNumFeetScraping = 0;
    }
}

/**
  \brief A random ollie splice of level for the surface under the board.
  \param splice    Receives the ollie bank (concrete or wood).
  \param material  Receives the ollie material.
  \return          The splice index.
*/
// 0x8294AD08
int SFXObj_Contacts::GetSpliceIndexForOllie(int level, SPLICE_TYPE &splice, eOLMaterial &material)
{
    eOllieLandType landType = GetOllieLandType();
    int index = 0;
    int numRand = 0;

    switch (landType)
    {
    case eOllieLandType_Concrete_Hard:
    case eOllieLandType_Concrete_Soft:
        index = mContactsAttrib.Ollie_Concrete_Index(level);
        numRand = mContactsAttrib.Ollie_Concrete_Random(level);
        splice = SPLICE_TYPE_OLLIES_CONCRETE;
        material = eOLMaterial_Concrete;
        break;

    case eOllieLandType_Wood_Hard:
    case eOllieLandType_Wood_Soft:
        index = mContactsAttrib.Ollie_Wood_Index(level);
        numRand = mContactsAttrib.Ollie_Wood_Random(level);
        splice = SPLICE_TYPE_OLLIES_WOOD;
        material = eOLMaterial_Wood;
        break;

    default:
#line 975
        XCORE_ASSERT(0);
        break;
    }

#line 977
    XCORE_ASSERT(numRand != 0);
    int result = rw::math::Random() % numRand + index;

    // Concrete splice 0 is never played: splice 5 replaces it.
    if ((landType == eOllieLandType_Concrete_Hard || landType == eOllieLandType_Concrete_Soft) && result == 0)
        result = 5;

    return result;
}

/**
  \brief Plays the ollie when the skater leaves the ground (not right after a land): its level by
         the jump fraction, an ollie scrape by board speed (or a trick with a scrape) and, for the
         local skater, the L4 ollie layer.
*/
// 0x8294AF50
void SFXObj_Contacts::TakeOffGround()
{
    bool justLanded = mLandTick < 2;

    if (mOllie.mpOllie != NULL)
    {
        delete mOllie.mpOllie;
        mOllie.Init();
    }

    if (mOllie.mpOllie != NULL || justLanded)
        return;

    int level = 0;
    float jumpFraction = mpPhysicsCtrl->GetJumpFraction();
    if (jumpFraction > mContactsAttrib.Ollie_Min_Value_For_L3())
        level = 2;
    else if (jumpFraction > mContactsAttrib.Ollie_Min_Value_For_L2())
        level = 1;

    SPLICE_TYPE splice = SPLICE_TYPE_UNKNOWN;
    int index = GetSpliceIndexForOllie(level, splice, mOllie.material);
    mOllie.level = level;
    float volume = (float)GetDMixOutput(kContactsMixOutOllieVolume, Nicotine::DMixIO::DMX_VOL) * (1.0f / kContactsFullLevel);
    mOllie.mpOllie = new (kMemCategory_Audio, "Ollie Splice", 0)
        Splice(splice, index, AudioCoreSingleton::Get().GetMasterSubMix(), AudioCoreSingleton::Get().GetReverbSubMix(), volume);
    mOllie.mpOllie->Play(0, 0, 0, 0.0f);
    SetDMIX_Input(kContactsMixInOllie, kContactsFullLevel);

    int scrapeLevel = -1;
    if (mpScrape == NULL)
    {
        float boardSpeed = mpPhysicsCtrl->GetBoardSpeed();
        if (boardSpeed > mContactsAttrib.Ollie_Min_Speed_For_L3_Scrape())
        {
            scrapeLevel = 2;
        }
        else if (boardSpeed > mContactsAttrib.Ollie_Min_Speed_For_L2_Scrape())
        {
            scrapeLevel = 1;
        }
        else
        {
            if (boardSpeed > mContactsAttrib.Ollie_Min_Speed_For_L1_Scrape())
                scrapeLevel = 0;
            if (mpPhysicsCtrl->IsTrickWithScrape())
                scrapeLevel = 1;
        }

        if (scrapeLevel != -1)
        {
            mpScrape = new (kMemCategory_Audio, "Scrape Splice", 0) Splice(SPLICE_TYPE_OLLIES_SCRAPES, scrapeLevel, AudioCoreSingleton::Get().GetMasterSubMix(), NULL, 0.0f);
            mpScrape->Play(0, 0, 0, 0.0f);
        }
    }

    if (AudioSystemSingleton::Get().GetOllieLandDebugOutput())
    {
        if (mpPhysicsCtrl->IsTrickWithScrape())
        {
#line 1052
            XCORE_PRINT("AudioSFX", "[SFX]  Jump! - L%d   Trick with scrape!   Scrape - L%d\n", level + 1, scrapeLevel + 1);
        }
        else if (scrapeLevel != -1.0f)
        {
#line 1054
            XCORE_PRINT("AudioSFX", "[SFX]  Jump! - L%d   Scrape - L%d\n", level + 1, scrapeLevel + 1);
        }
        else
        {
#line 1056
            XCORE_PRINT("AudioSFX", "[SFX]  Jump! - L%d\n", level + 1);
        }
    }

    if (AddInL4())
    {
        if (mpOllieL4 != NULL)
        {
            delete mpOllieL4;
            mpOllieL4 = NULL;
        }

        int l4Index = GetOllieL4Index();
        mpOllieL4 = new (kMemCategory_Audio, "OllieL4 Splice", 0) Splice(SPLICE_TYPE_L4, l4Index, AudioCoreSingleton::Get().GetMasterSubMix(), NULL, 0.0f);
        mpOllieL4->Play(0, 0, 0, 0.0f);
    }
}

// 0x829140B8
void SFXObj_Contacts::TakeOffRail()
{
}

/**
  \brief The land type under the front wheels: Debug_Surface when set, else the surface's ollie and
         land material, hard or soft by the wheel type.
*/
// 0x8292D6C0
eOllieLandType SFXObj_Contacts::GetOllieLandType()
{
    eOllieLandType landType = (eOllieLandType)mContactsAttrib.Debug_Surface();
    if (landType != -1)
        return landType;

    eOLMaterial material = eOLMaterial_Concrete;
    eAudioMaterialTypes wheelMaterial = mpPhysicsCtrl->GetWheelMaterial(0);
    if (wheelMaterial < eAudioMaterialType_Max)
    {
        material = AudioSystemSingleton::Get().GetOllieAndLandMaterial(wheelMaterial);
        if (kShowOllieAndLandSurface)
        {
            switch (material)
            {
            case eOLMaterial_Concrete:
#line 1121
                XCORE_PRINT("AudioSFX", "[SFX] Surface mapped: From MaterialType: %d, to eOLMaterial_Concrete\n", wheelMaterial);
                break;

            case eOLMaterial_Wood:
#line 1124
                XCORE_PRINT("AudioSFX", "[SFX] Surface mapped: From MaterialType: %d, to eOLMaterial_Wood\n", wheelMaterial);
                break;
            }
        }
    }
    else if (kShowOllieAndLandSurface)
    {
#line 1135
        XCORE_PRINT("AudioSFX", "[SFX] WARNING: untagged surface mapped: From eAudioMaterialType_Max, to eOLMaterial_Concrete\n");
    }

    if (mpPhysicsCtrl->GetWheelType() == eWheelType_Hard)
        return (material == eOLMaterial_Concrete) ? eOllieLandType_Concrete_Hard : eOllieLandType_Wood_Hard;
    else
        return (material == eOLMaterial_Concrete) ? eOllieLandType_Concrete_Soft : eOllieLandType_Wood_Soft;
}

/**
  \brief The push surface under the front wheels: Debug_Push_Surface when set, else the surface's
         stopping material (rough concrete for an untagged surface).
*/
// 0x8292D8C8
eFootDragSurface SFXObj_Contacts::GetPushSurface()
{
    eFootDragSurface surface = (eFootDragSurface)mContactsAttrib.Debug_Push_Surface();
    if (surface != -1)
        return surface;

    eAudioMaterialTypes wheelMaterial = mpPhysicsCtrl->GetWheelMaterial(0);
    if (wheelMaterial < eAudioMaterialType_Max)
    {
        surface = AudioSystemSingleton::Get().GetStoppingMaterial(wheelMaterial);
        if (kShowFootPushSurface)
        {
            switch (surface)
            {
            case eFootDragSurface_Ruff_Cnc:
#line 1178
                XCORE_PRINT("AudioSFX", "[SFX] Surface mapped: From MaterialType: %d, to eFootDragSurface_Ruff_Cnc\n", wheelMaterial);
                break;

            case eFootDragSurface_Smooth_Cnc:
#line 1181
                XCORE_PRINT("AudioSFX", "[SFX] Surface mapped: From MaterialType: %d, to eFootDragSurface_Smooth_Cnc\n", wheelMaterial);
                break;

            case eFootDragSurface_Wood:
#line 1184
                XCORE_PRINT("AudioSFX", "[SFX] Surface mapped: From MaterialType: %d, to eFootDragSurface_Wood\n", wheelMaterial);
                break;

            case eFootDragSurface_Dirt:
#line 1187
                XCORE_PRINT("AudioSFX", "[SFX] Surface mapped: From MaterialType: %d, to eFootDragSurface_Dirt\n", wheelMaterial);
                break;

            case eFootDragSurface_Grass:
#line 1190
                XCORE_PRINT("AudioSFX", "[SFX] Surface mapped: From MaterialType: %d, to eFootDragSurface_Grass\n", wheelMaterial);
                break;
            }
        }
    }
    else
    {
        surface = eFootDragSurface_Ruff_Cnc;
        if (kShowFootPushSurface)
        {
#line 1203
            XCORE_PRINT("AudioSFX", "[SFX] WARNING: untagged surface mapped: From eAudioMaterialType_Max, to eFootDragSurface_Ruff_Cnc\n");
        }
    }

    return surface;
}

/**
  \brief The foot drag (stop) surface: Debug_Stop_Surface when set, else the stopping material under
         the front wheels (the back wheels for a manual brake, where smooth concrete drags as rough).
*/
// 0x8292DBB0
eFootDragSurface SFXObj_Contacts::GetFootDragSurface(bool ismanualbrake)
{
    eFootDragSurface surface = (eFootDragSurface)mContactsAttrib.Debug_Stop_Surface();
    if (surface != -1)
        return surface;

    eAudioMaterialTypes wheelMaterial;
    if (ismanualbrake)
        wheelMaterial = mpPhysicsCtrl->GetWheelMaterial(2);
    else
        wheelMaterial = mpPhysicsCtrl->GetWheelMaterial(0);

    if (wheelMaterial < eAudioMaterialType_Max)
    {
        surface = AudioSystemSingleton::Get().GetStoppingMaterial(wheelMaterial);
        if (ismanualbrake && surface == eFootDragSurface_Smooth_Cnc)
            surface = eFootDragSurface_Ruff_Cnc;

        if (kShowFootStopSurface)
        {
            switch (surface)
            {
            case eFootDragSurface_Ruff_Cnc:
#line 1245
                XCORE_PRINT("AudioSFX", "[SFX] Surface mapped: From MaterialType: %d, to eFootDragSurface_Ruff_Cnc\n", wheelMaterial);
                break;

            case eFootDragSurface_Smooth_Cnc:
#line 1248
                XCORE_PRINT("AudioSFX", "[SFX] Surface mapped: From MaterialType: %d, to eFootDragSurface_Smooth_Cnc\n", wheelMaterial);
                break;

            case eFootDragSurface_Wood:
#line 1251
                XCORE_PRINT("AudioSFX", "[SFX] Surface mapped: From MaterialType: %d, to eFootDragSurface_Wood\n", wheelMaterial);
                break;

            case eFootDragSurface_Dirt:
#line 1254
                XCORE_PRINT("AudioSFX", "[SFX] Surface mapped: From MaterialType: %d, to eFootDragSurface_Dirt\n", wheelMaterial);
                break;

            case eFootDragSurface_Grass:
#line 1257
                XCORE_PRINT("AudioSFX", "[SFX] Surface mapped: From MaterialType: %d, to eFootDragSurface_Grass\n", wheelMaterial);
                break;
            }
        }
    }
    else
    {
        surface = eFootDragSurface_Ruff_Cnc;
        if (kShowFootStopSurface)
        {
#line 1270
            XCORE_PRINT("Audio", "WARNING: untagged surface mapped: From eAudioMaterialType_Max, to eFootDragSurface_Ruff_Cnc\n");
        }
    }

    return surface;
}

/**
  \brief A random land splice of level for numWheels wheels on the surface under the board.
  \param splice    Receives the land bank (concrete or wood, hard or soft).
  \param landtype  Receives the land type of the surface.
  \return          The splice index.
*/
// 0x8292DEE0
int SFXObj_Contacts::GetSpliceIndexForLand(eNumWheels numWheels, eWheelHitLevel level, SPLICE_TYPE &splice, eOllieLandType &landtype)
{
    // The land attributes have one entry per wheel count and level.
    unsigned int attribIndex = numWheels * eWheelHitLevel_MAX + level;
    eOllieLandType landType = GetOllieLandType();
    landtype = landType;

    // L3 hits of four wheels or a pair always use the hard concrete set.
    if (numWheels <= eNumWheels_TwoLast && level >= eWheelHitLevel_Three)
        landType = eOllieLandType_Concrete_Hard;

    int index = 0;
    int numRand = 0;
    switch (landType)
    {
    case eOllieLandType_Concrete_Hard:
        index = mContactsAttrib.Land_Concrete_Hard_Index(attribIndex);
        numRand = mContactsAttrib.Land_Concrete_Hard_Random(attribIndex);
        splice = SPLICE_TYPE_LANDS_CONCRETE_HARD;
        break;

    case eOllieLandType_Concrete_Soft:
        index = mContactsAttrib.Land_Concrete_Soft_Index(attribIndex);
        numRand = mContactsAttrib.Land_Concrete_Soft_Random(attribIndex);
        splice = SPLICE_TYPE_LANDS_CONCRETE_SOFT;
        break;

    case eOllieLandType_Wood_Hard:
        index = mContactsAttrib.Land_Wood_Hard_Index(attribIndex);
        numRand = mContactsAttrib.Land_Wood_Hard_Random(attribIndex);
        splice = SPLICE_TYPE_LANDS_WOOD_HARD;
        break;

    case eOllieLandType_Wood_Soft:
        index = mContactsAttrib.Land_Wood_Soft_Index(attribIndex);
        numRand = mContactsAttrib.Land_Wood_Soft_Random(attribIndex);
        splice = SPLICE_TYPE_LANDS_WOOD_SOFT;
        break;

    default:
#line 1318
        XCORE_ASSERT(0);
        break;
    }

#line 1321
    XCORE_ASSERT(numRand != 0);
    return rw::math::Random() % numRand + index;
}

/**
  \brief The skater landed on the ground: triggers the land mixer inputs, plays the L4 land layer
         for the local skater, a landing collision between the first landed wheel's surface and
         Land_Extra_Impact_Material scaled by the time in air, and sets the land force input from
         the hardest wheel hit.
*/
// 0x8292E228
void SFXObj_Contacts::LandGround()
{
    mLandTick = 0;
    SetDMIX_Input(kContactsMixInLand, kContactsFullLevel);

    if (AddInL4())
    {
        if (mpLandL4 != NULL)
        {
            delete mpLandL4;
            mpLandL4 = NULL;
        }

        int l4Index = GetLandL4Index();
        mpLandL4 = new (kMemCategory_Audio, "LandL4 Splice", 0) Splice(SPLICE_TYPE_L4, l4Index, AudioCoreSingleton::Get().GetMasterSubMix(), NULL, 0.0f);
        mpLandL4->Play(0, 0, 0, 0.0f);
        SetDMIX_Input(kContactsMixInL4Land, kContactsFullLevel);
    }

    // The surface of the first landed wheel that has one.
    eAudioMaterialTypes material = eAudioMaterialType_Max;
    for (int wheel = 0; wheel < kContactsNumWheels; ++wheel)
    {
        if (mpPhysicsCtrl->GetLanded(wheel))
        {
            material = mpPhysicsCtrl->GetWheelMaterial(wheel);
            if (material != eAudioMaterialType_Max)
                break;
        }
    }

    float impact = eastl::min_alt(1.0f, eastl::max_alt(0.0f, mTimeInAir / mContactsAttrib.Land_Extra_Max_TimeInAir()));

    if (AudioSystemSingleton::Get().HasLandSound(material))
    {
        eAudioMaterialTypes impactMaterial = mContactsAttrib.Land_Extra_Impact_Material();
        eCollisionLevel level = eCollisionLevel_L1;
        float lowValue = 0.0f;
        float highValue = mContactsAttrib.Land_Extra_Min_Level_L3();
        if (impact >= mContactsAttrib.Land_Extra_Min_Level_L3())
        {
            level = eCollisionLevel_L3;
            lowValue = mContactsAttrib.Land_Extra_Min_Level_L3();
            highValue = mContactsAttrib.Land_Extra_Max_Level_L3();
        }

        int volume1 = AudioSystemSingleton::Get().CalculateCollisionVolume(material, impactMaterial, level, lowValue, highValue, impact);
        int volume2 = AudioSystemSingleton::Get().CalculateCollisionVolume(impactMaterial, material, level, lowValue, highValue, impact);
        if (volume1 != 0 && volume2 != 0)
        {
            volume1 = (int)(volume1 * mContactsAttrib.Land_Extra_ImpactorVolume());
            volume2 = (int)(volume2 * mContactsAttrib.Land_Extra_ImpactedVolume());
            if (kEnableLandCollisionOutput)
            {
#line 1399
                XCORE_PRINT("AudioSFX", "[SFX] - Landing Collision Sound Played, level %d, volume1 = %d, volume2 = %d\n", (level == eCollisionLevel_L3) ? 3 : 1, volume1, volume2);
            }

            AudioSystemSingleton::Get().PlayCollisionSound(impactMaterial, material, level, level, mpPhysicsCtrl->GetBoardPosition(), volume1, volume2);
        }

        if (mpPlayerState->IsLocalSkater())
            SetDMIX_Input(kContactsMixInPlayerLand, kContactsFullLevel);
    }

    int numWheelsLanded = 0;
    int hardestHit = 0;
    for (int wheel = 0; wheel < kContactsNumWheels; ++wheel)
    {
        if (mpPhysicsCtrl->GetLanded(wheel))
        {
            ++numWheelsLanded;
            if (mpPhysicsCtrl->GetImpactLevel(wheel) > hardestHit)
                hardestHit = mpPhysicsCtrl->GetImpactLevel(wheel);
        }
    }

    int force = 0;
    if (numWheelsLanded > 0)
    {
        if (hardestHit == eWheelHitLevel_Two)
            force = 16000;
        else if (hardestHit == eWheelHitLevel_Three)
            force = kContactsFullLevel;
    }

    SetDMIX_Input(kContactsMixInLandForce, force);
}

/**
  \brief The material of the rail being ground (solid round metal when untagged).
*/
// 0x829140C0
eAudioMaterialTypes SFXObj_Contacts::GetRailMaterial(Sk8::Physics::eGrindType grindType)
{
    eAudioMaterialTypes material = mpPhysicsCtrl->GetGrindMaterial();
    if (material == eAudioMaterialType_Max)
        return eAudioMaterialType_Metal_Solid_Round_1;
    return material;
}

/**
  \brief The skater landed on a rail: plays a collision between the board (or the trucks) and the
         rail scaled by the grind impact, unless a rail land played in the last half second.
*/
// 0x8292EA58
void SFXObj_Contacts::LandRail()
{
    if (mTimeSinceLandBuffer > 0.0f)
        return;

    eAudioMaterialTypes railMaterial = static_cast<eAudioMaterialTypes>(static_cast<int>(kDebugAudioMaterial));
    if (railMaterial == eAudioMaterialType_Max)
        railMaterial = GetRailMaterial(mpPhysicsCtrl->GetGrindType());

    // Slides grind the deck, every other grind the trucks.
    eAudioMaterialTypes boardMaterial = eAudioMaterialType_Truck;
    Sk8::Physics::eGrindType grindType = mpPhysicsCtrl->GetGrindType();
    if (grindType == Sk8::Physics::GRIND_TYPE_BOARDSLIDE || grindType == Sk8::Physics::GRIND_TYPE_TIPSLIDE)
        boardMaterial = eAudioMaterialType_Board;

    float impact = mpPhysicsCtrl->GetGrindImpact();
    eCollisionLevel level = eCollisionLevel_L1;
    float lowValue = 0.0f;
    float highValue = mRailsAttrib.RailContactHighIntensity();
    if (impact > mRailsAttrib.RailContactHighIntensity())
    {
        level = eCollisionLevel_L3;
        lowValue = mRailsAttrib.RailContactHighIntensity();
        highValue = mRailsAttrib.RailContactMaxIntensity();
    }

    int volume1 = AudioSystemSingleton::Get().CalculateCollisionVolume(boardMaterial, railMaterial, level, lowValue, highValue, impact);
    int volume2 = AudioSystemSingleton::Get().CalculateCollisionVolume(railMaterial, boardMaterial, level, lowValue, highValue, impact);
    AudioSystemSingleton::Get().PlayCollisionSound(boardMaterial, railMaterial, level, level, mpPhysicsCtrl->GetPosition(), volume1, volume2);

    if (AudioSystemSingleton::Get().GetCollisionDebugOutput())
    {
#line 1489
        XCORE_PRINT("AudioSFX", "[SFX] Collision = %s,\tOther = %s,\t\tPlaying L%d and L%d\n", gSurfaceTypeStrings[boardMaterial], gSurfaceTypeStrings[railMaterial], FormatLevelForString(level), FormatLevelForString(level));
    }

    mTimeSinceLandBuffer = 0.5f;
}

/**
  \brief Tracks the manual: when the skater comes out of one with three or four wheels down, plays
         the out-of-manual land (the "tick" land set) and marks all wheels as played.
  \return  Whether the out-of-manual land played.
*/
// 0x8292EE38
bool SFXObj_Contacts::CheckForManual()
{
    bool played = false;
    bool isManual = mpPhysicsCtrl->IsManual();
    int numWheelsOnGround = mpPhysicsCtrl->GetNumWheelsOnGround();

    if (!isManual && mLastInManual)
    {
        if (numWheelsOnGround == 4 || numWheelsOnGround == 3)
        {
            if (mOutOfManual.mpOutOfManual != NULL)
            {
                delete mOutOfManual.mpOutOfManual;
                mOutOfManual.mpOutOfManual = NULL;
            }

            eOllieLandType landtype = eOllieLandType_Concrete_Hard;
            SPLICE_TYPE splice = SPLICE_TYPE_UNKNOWN;
            int index = GetSpliceIndexForLand(eNumWheels_Tick, eWheelHitLevel_One, splice, landtype);
            mOutOfManual.landtype = landtype;
            float volume = (float)GetDMixOutput(kContactsMixOutLandVolume, Nicotine::DMixIO::DMX_VOL) * (1.0f / kContactsFullLevel);
            mOutOfManual.mpOutOfManual = new (kMemCategory_Audio, "OutofManual Splice", 0)
                Splice(splice, index, AudioCoreSingleton::Get().GetMasterSubMix(), AudioCoreSingleton::Get().GetReverbSubMix(), volume);
            mOutOfManual.mpOutOfManual->Play(0, 0, 0, 0.0f);

            played = true;
            mWheelPlayed[0] = true;
            mWheelPlayed[1] = true;
            mWheelPlayed[2] = true;
            mWheelPlayed[3] = true;
            mLastInManual = false;
        }
        else if (numWheelsOnGround == 0)
        {
            mLastInManual = false;
        }
    }
    else
    {
        mLastInManual = isManual;
    }

    return played;
}

/**
  \brief Starts the foot drag sound when the skater starts foot braking, manual braking or power
         sliding on dirt or grass: speed by the board speed over Stop_Max_FootDrag_Speed, surface by
         GetFootDragSurface, the stop layer volumes from the default aud_contacts collection.
*/
// 0x8294B500
void SFXObj_Contacts::CheckForStops()
{
    bool powerSlide = PlayFootDragForPowerSlide();
    if ((mpPhysicsCtrl->IsFootBrake() || mpPhysicsCtrl->IsManualBrake() || powerSlide) && mpFootDrag == NULL)
    {
        float maxSpeed = GlobalAttributesSingleton::Get().aud_contacts_default->Stop_Max_FootDrag_Speed();
        float trim = GlobalAttributesSingleton::Get().aud_contacts_default->Stop_Speed_Trim_Value();
        // 3.6: m/s to km/h.
        float dragSpeed = eastl::min_alt(1.0f, eastl::max_alt(0.0f, (mpPhysicsCtrl->GetBoardSpeed() - trim) / maxSpeed * 3.6f));
        int speed = (int)(dragSpeed * 10000.0f);

        // Csis parts: 1 for the manual brake, 0 for the foot brake and power slides.
        mpFootDrag = new Csis::Class_foot_drag(0, kContactsFullLevel, 0, 0, 0, 25000, 0, speed,
                                               GetFootDragSurface(mpPhysicsCtrl->IsManualBrake()),
                                               GlobalAttributesSingleton::Get().aud_contacts_default->Stop_Enter_Volume(),
                                               GlobalAttributesSingleton::Get().aud_contacts_default->Stop_Exit_Fast_Volume(),
                                               GlobalAttributesSingleton::Get().aud_contacts_default->Stop_Exit_Slow_Volume(),
                                               GlobalAttributesSingleton::Get().aud_contacts_default->Stop_Loop_Volume(),
                                               (!mpPhysicsCtrl->IsFootBrake() && !powerSlide) ? 1 : 0);
        JuiceHookManagerSingleton::Get().SfxLogging("Foot Drag");
    }
}

/**
  \brief Whether the wheels power slide on a dirt or grass surface (which plays the foot drag).
*/
// 0x8292F040
bool SFXObj_Contacts::PlayFootDragForPowerSlide()
{
    if (mpPhysicsCtrl->GetWheelSlide() > 0.0f && !mpPhysicsCtrl->IsRailGrind())
    {
        eAudioMaterialTypes material = mpPhysicsCtrl->GetWheelMaterial(0);
        if (material < eAudioMaterialType_Max)
        {
            ePSMaterial powerSlideMaterial = AudioSystemSingleton::Get().GetPowerSlideMaterial(material);
            if (powerSlideMaterial == ePSMaterial_Grass || powerSlideMaterial == ePSMaterial_Dirt)
                return true;
        }
    }

    return false;
}

/**
  \brief Replaces the push-on splice by splice index of type on surface surf.
*/
// 0x8292F0F8
void SFXObj_Contacts::NewPushOnSplice(SPLICE_TYPE type, int index, eFootDragSurface surf)
{
    if (mPushOn.mpSplice != NULL)
    {
        delete mPushOn.mpSplice;
        mPushOn.mpSplice = NULL;
    }

    mPushOn.surface = surf;
    mPushOn.mpSplice = new (kMemCategory_Audio, "Push In Splice", 0) Splice(type, index, AudioCoreSingleton::Get().GetMasterSubMix(), NULL, 0.0f);
    mPushOn.mpSplice->Play(0, 0, 0, 0.0f);
}

/**
  \brief Replaces the push-off splice by splice index of type on surface surf.
*/
// 0x8292F230
void SFXObj_Contacts::NewPushOffSplice(SPLICE_TYPE type, int index, eFootDragSurface surf)
{
    if (mPushOff.mpSplice != NULL)
    {
        delete mPushOff.mpSplice;
        mPushOff.mpSplice = NULL;
    }

    mPushOff.surface = surf;
    mPushOff.mpSplice = new (kMemCategory_Audio, "Push Out Splice", 0) Splice(type, index, AudioCoreSingleton::Get().GetMasterSubMix(), NULL, 0.0f);
    mPushOff.mpSplice->Play(0, 0, 0, 0.0f);
}

/**
  \brief Plays a random push-on splice when the skater starts pushing and a push-off splice when
         the push ends, from the push bank of the surface (its push-off splices follow the push-on
         ones).
*/
// 0x8292F368
void SFXObj_Contacts::CheckForPushes()
{
    if (mpPhysicsCtrl->IsPushing())
    {
        if (!mLastWasPushing)
        {
            // The push banks are in eFootDragSurface order (SPLICE_TYPE_PUSHES_*).
            eFootDragSurface surface = GetPushSurface();
            int numRandoms = mContactsAttrib.Foot_Push_On_NumRandoms(surface);
            NewPushOnSplice((SPLICE_TYPE)surface, rw::math::Random() % numRandoms, surface);
            mLastWasPushing = true;
        }
    }
    else if (mLastWasPushing)
    {
        eFootDragSurface surface = GetPushSurface();
        int first = mContactsAttrib.Foot_Push_On_NumRandoms(surface);
        int numRandoms = mContactsAttrib.Foot_Push_Off_NumRandoms(surface);
        NewPushOffSplice((SPLICE_TYPE)surface, rw::math::Random() % numRandoms + first, surface);
        mLastWasPushing = false;
    }
}

/**
  \brief Reads the collision force ranges of body part from the default aud_collisions collection:
         the torso's own, or the ranges every other part shares.
*/
// 0x8292F518
void SFXObj_Contacts::GetForceValues(Sk8::Physics::SkeletonCollisionPart part)
{
    if (part == Sk8::Physics::SKELETON_COLLISION_TORSO)
    {
        mNumFramesOfNoCollision = GlobalAttributesSingleton::Get().aud_collisions_default->NumFramesOfNoTorsoCollision();
        mL1Min = GlobalAttributesSingleton::Get().aud_collisions_default->MinForceForTorsoCollision();
        mL1Max = GlobalAttributesSingleton::Get().aud_collisions_default->MinForceForTorsoL3();
        mL3Min = GlobalAttributesSingleton::Get().aud_collisions_default->MinForceForTorsoL3();
        mL3Max = GlobalAttributesSingleton::Get().aud_collisions_default->MaxForceForTorsoL3();
        mL4Min = GlobalAttributesSingleton::Get().aud_collisions_default->MinForceForTorsoL4();
        mL4Max = GlobalAttributesSingleton::Get().aud_collisions_default->MaxForceForTorsoL4();
    }
    else
    {
        mNumFramesOfNoCollision = GlobalAttributesSingleton::Get().aud_collisions_default->NumFramesOfNoCollision();
        mL1Min = GlobalAttributesSingleton::Get().aud_collisions_default->MinForceForCollision();
        mL1Max = GlobalAttributesSingleton::Get().aud_collisions_default->MinForceForL3();
        mL3Min = GlobalAttributesSingleton::Get().aud_collisions_default->MinForceForL3();
        mL3Max = GlobalAttributesSingleton::Get().aud_collisions_default->MaxForceForL3();
        mL4Min = GlobalAttributesSingleton::Get().aud_collisions_default->MinForceForL4();
        mL4Max = GlobalAttributesSingleton::Get().aud_collisions_default->MaxForceForL4();
    }
}

/**
  \brief Reads the board and sweetener (bone crack, bone snap, face hit) force ranges from the
         default aud_collisions collection.
*/
// 0x8292FB78
void SFXObj_Contacts::UpdateIntensityValues()
{
    mL1BoardMin = GlobalAttributesSingleton::Get().aud_collisions_default->MinForceForBoardCollision();
    mL1BoardMax = GlobalAttributesSingleton::Get().aud_collisions_default->MinForceForBoardL3();
    mL3BoardMin = GlobalAttributesSingleton::Get().aud_collisions_default->MinForceForBoardL3();
    mL3BoardMax = GlobalAttributesSingleton::Get().aud_collisions_default->MaxForceForBoardL3();
    mL4BoardMin = GlobalAttributesSingleton::Get().aud_collisions_default->MinForceForBoardL4();
    mL4BoardMax = GlobalAttributesSingleton::Get().aud_collisions_default->MaxForceForBoardL4();
    mBoneCrackBigMin = GlobalAttributesSingleton::Get().aud_collisions_default->MinForceForBoneCrackBig();
    mBoneCrackBigMax = GlobalAttributesSingleton::Get().aud_collisions_default->MaxForceForBoneCrackBig();
    mBoneCrackSmallMin = GlobalAttributesSingleton::Get().aud_collisions_default->MinForceForBoneCrackSmall();
    mBoneCrackSmallMax = GlobalAttributesSingleton::Get().aud_collisions_default->MaxForceForBoneCrackSmall();
    mBoneSnapMin = GlobalAttributesSingleton::Get().aud_collisions_default->MinForceForBoneSnap();
    mBoneSnapMax = GlobalAttributesSingleton::Get().aud_collisions_default->MaxForceForBoneSnap();
    mFaceHitL1Min = GlobalAttributesSingleton::Get().aud_collisions_default->MinForceForFaceHitL1();
    mFaceHitL1Max = GlobalAttributesSingleton::Get().aud_collisions_default->MaxForceForFaceHitL1();
    mFaceHitL3Min = GlobalAttributesSingleton::Get().aud_collisions_default->MinForceForFaceHitL3();
    mFaceHitL3Max = GlobalAttributesSingleton::Get().aud_collisions_default->MaxForceForFaceHitL3();
}

/**
  \brief The level number debug output prints for level (1, 3 or 4).
*/
// 0x829140E0
int SFXObj_Contacts::FormatLevelForString(eCollisionLevel level)
{
    if (level != eCollisionLevel_L1)
        return (level == eCollisionLevel_L4) ? 4 : 3;
    return 1;
}

// 0x82954F80
void SFXObj_Contacts::CheckForCollisions()
{
    UpdateIntensityValues();
    CheckForBodyCollisions();
    CheckForBoardCollisions();
    CheckForCameraManSpeech();
}

/**
  \brief Plays the collisions of the skater's body parts while bailing: per part hit harder than
         its L1 minimum (and not hit in the last NumFramesOfNoCollision frames), a collision of the
         part with the surface, the cloth layer, the bone crack/snap or face hit sweetener and, on
         the first collision of a bail, the torso layer; also records the head, groin, vehicle and
         NPC hits for the camera man's speech.
*/
// 0x8294BB10
void SFXObj_Contacts::CheckForBodyCollisions()
{
    SetDMIX_Input(kContactsMixInFirstCollision, 0);
    if (mpPhysicsCtrl->InBailState())
        SetDMIX_Input(kContactsMixInBail, (int)(Presentation::Get()->GetVisualDirectorPresentation().GetPresState()->GetVDReaderData().fBailSeverity * 32767.0f));
    else
        SetDMIX_Input(kContactsMixInBail, 0);

    if (mpPhysicsCtrl->InBailState() && !mbInBailLastUpdate)
        mbFirstCollision = true;
    mbInBailLastUpdate = mpPhysicsCtrl->InBailState();
    if (!mpPhysicsCtrl->InBailState())
        mbFirstGrunt = true;

    if (mpPhysicsCtrl->IsWipingOut() && mpPhysicsCtrl->IsWipeOutOver())
        return;

    for (int partIndex = Sk8::Physics::SKELETON_COLLISION_START; partIndex < Sk8::Physics::NUM_SKELETON_COLLISION_PARTS; ++partIndex)
    {
        Sk8::Physics::SkeletonCollisionPart part = (Sk8::Physics::SkeletonCollisionPart)partIndex;

        // Head and torso have their own ranges; every other part shares the left arm's.
        if (part <= Sk8::Physics::SKELETON_COLLISION_LEFTARM)
            GetForceValues(part);

        float force = mpPhysicsCtrl->GetSkeletonCollisionInfo().GetContactForce(part);
        if (force > mL1Min)
        {
            if (kUseDebugImpactForce)
                force = kDebugImpactForce;

            if (mBodyPartCollisionCounter[part] <= 0.0f)
            {
                eAudioMaterialTypes bodyMaterial = eAudioMaterialType_Max;
                eAudioMaterialTypes clothMaterial = eAudioMaterialType_Max;
                eAudioMaterialTypes sweetenerMaterial = eAudioMaterialType_Max;
                mBodyPartCollisionCounter[part] = (float)mNumFramesOfNoCollision;

                if (mpPhysicsCtrl->GetSkeletonCollisionInfo().IsGroinContact())
                    mbWasGroinHitDuringWipeout = true;
                if (mpPhysicsCtrl->GetSkeletonCollisionInfo().GetVehicleImpact() > GlobalAttributesSingleton::Get().aud_cm_speechtuning_default->GetMinVehicleImpactForce())
                    mbWasVehicleHitDuringWipeout = true;
                if (mpPhysicsCtrl->GetSkeletonCollisionInfo().GetSkaterImpact() > GlobalAttributesSingleton::Get().aud_cm_speechtuning_default->GetMinNPCImpactForce())
                    mbWasNPCHitDuringWipeout = true;

                switch (part)
                {
                case Sk8::Physics::SKELETON_COLLISION_HEAD:
                    bodyMaterial = eAudioMaterialType_Head;
                    if (force > GlobalAttributesSingleton::Get().aud_cm_speechtuning_default->HeadImpact_Min_Force())
                        mbWasHeadHitDuringWipeout = true;
                    sweetenerMaterial = mpPhysicsCtrl->GetSkeletonCollisionInfo().IsFaceContact() ? eAudioMaterialType_FaceHit : eAudioMaterialType_BoneCrack;
                    break;

                case Sk8::Physics::SKELETON_COLLISION_TORSO:
                    bodyMaterial = eAudioMaterialType_Torso;
                    clothMaterial = eAudioMaterialType_Cotton;
                    sweetenerMaterial = eAudioMaterialType_BoneCrack;
                    break;

                case Sk8::Physics::SKELETON_COLLISION_LEFTARM:
                case Sk8::Physics::SKELETON_COLLISION_RIGHTARM:
                    bodyMaterial = eAudioMaterialType_Arm;
                    clothMaterial = eAudioMaterialType_Skin;
                    sweetenerMaterial = eAudioMaterialType_BoneSnap;
                    break;

                case Sk8::Physics::SKELETON_COLLISION_LEFTLEG:
                case Sk8::Physics::SKELETON_COLLISION_RIGHTLEG:
                    bodyMaterial = eAudioMaterialType_Leg;
                    clothMaterial = eAudioMaterialType_Denim;
                    sweetenerMaterial = eAudioMaterialType_BoneSnap;
                    break;

                default:
#line 1882
                    XCORE_ASSERT(0);
                    break;
                }

                eAudioMaterialTypes otherMaterial = static_cast<eAudioMaterialTypes>(static_cast<int>(kDebugAudioMaterial));
                if (otherMaterial == eAudioMaterialType_Max)
                    otherMaterial = AudioSystemSingleton::Get().GetAudioMaterial(mpPhysicsCtrl->GetSkeletonCollisionInfo().GetAudioSurfaceType(part));

                float impactorLowValue = 0.0f;
                float impactorHighValue = 0.0f;
                eCollisionLevel impactorLevel = GetCollisionLevel(bodyMaterial, force, mL1Min, mL1Max, mL3Min, mL3Max, mL4Min, mL4Max, impactorLowValue, impactorHighValue);
                float impactedLowValue = 0.0f;
                float impactedHighValue = 0.0f;
                eCollisionLevel impactedLevel = GetCollisionLevel(otherMaterial, force, mL1Min, mL1Max, mL3Min, mL3Max, mL4Min, mL4Max, impactedLowValue, impactedHighValue);

                if (GlobalAttributesSingleton::Get().aud_collisions_default->PlayBodyCollide())
                {
                    int volume1 = AudioSystemSingleton::Get().CalculateCollisionVolume(bodyMaterial, otherMaterial, impactorLevel, impactorLowValue, impactorHighValue, force);
                    int volume2 = AudioSystemSingleton::Get().CalculateCollisionVolume(otherMaterial, bodyMaterial, impactedLevel, impactedLowValue, impactedHighValue, force);
                    AudioSystemSingleton::Get().PlayCollisionSound(bodyMaterial, otherMaterial, impactorLevel, impactedLevel, mpPhysicsCtrl->GetPosition(), volume1, volume2);

                    // The first hard hit of a bail grunts.
                    if (impactorLevel == eCollisionLevel_L3 && mbFirstGrunt && !PlayingGrunt() && mpPhysicsCtrl->InBailState())
                    {
                        PlayGrunt();
                        mbFirstGrunt = false;
                    }
                }

                if (GlobalAttributesSingleton::Get().aud_collisions_default->PlayBodyCloth() && clothMaterial != eAudioMaterialType_Max)
                {
                    int volume = AudioSystemSingleton::Get().CalculateCollisionVolume(bodyMaterial, otherMaterial, eCollisionLevel_L1, impactorLowValue, impactorHighValue, force);
                    AudioSystemSingleton::Get().PlayCollisionSound(clothMaterial, eAudioMaterialType_Max, eCollisionLevel_L1, eCollisionLevel_L1, mpPhysicsCtrl->GetPosition(), volume, 0);
                }

                if (sweetenerMaterial != eAudioMaterialType_Max)
                {
                    // Sweeteners play only above their own minimum force.
                    eCollisionLevel sweetenerLevel = eCollisionLevel_Num;
                    float sweetenerLowValue = 0.0f;
                    float sweetenerHighValue = 0.0f;
                    switch (sweetenerMaterial)
                    {
                    case eAudioMaterialType_BoneCrack:
                        if (bodyMaterial == eAudioMaterialType_Head)
                        {
                            if (force > mBoneCrackSmallMin)
                            {
                                sweetenerHighValue = mBoneCrackSmallMax;
                                sweetenerLevel = eCollisionLevel_L3;
                                sweetenerLowValue = mBoneCrackSmallMin;
                            }
                        }
                        else if (bodyMaterial == eAudioMaterialType_Torso)
                        {
                            if (force > mBoneCrackBigMin)
                            {
                                sweetenerHighValue = mBoneCrackBigMax;
                                sweetenerLevel = eCollisionLevel_L3;
                                sweetenerLowValue = mBoneCrackBigMin;
                            }
                        }
                        break;

                    case eAudioMaterialType_BoneSnap:
                        if (force > mBoneSnapMin)
                        {
                            sweetenerHighValue = mBoneSnapMax;
                            sweetenerLevel = eCollisionLevel_L3;
                            sweetenerLowValue = mBoneSnapMin;
                        }
                        break;

                    case eAudioMaterialType_FaceHit:
                        if (force > mFaceHitL3Min)
                        {
                            sweetenerHighValue = mFaceHitL3Max;
                            sweetenerLevel = eCollisionLevel_L3;
                            sweetenerLowValue = mFaceHitL3Min;
                        }
                        else if (force > mFaceHitL1Min)
                        {
                            sweetenerHighValue = mFaceHitL1Max;
                            sweetenerLevel = eCollisionLevel_L1;
                            sweetenerLowValue = mFaceHitL1Min;
                        }
                        break;
                    }

                    if (GlobalAttributesSingleton::Get().aud_collisions_default->PlayBodySweetners() && sweetenerLevel != eCollisionLevel_Num)
                    {
                        int volume = AudioSystemSingleton::Get().CalculateCollisionVolume(sweetenerMaterial, otherMaterial, sweetenerLevel, sweetenerLowValue, sweetenerHighValue, force);
                        AudioSystemSingleton::Get().PlayCollisionSound(sweetenerMaterial, eAudioMaterialType_Max, sweetenerLevel, eCollisionLevel_L1, mpPhysicsCtrl->GetPosition(), volume, 0);
                    }
                }

                if (AudioSystemSingleton::Get().GetCollisionDebugOutput())
                {
                    switch (bodyMaterial)
                    {
                    case eAudioMaterialType_Head:
#line 2021
                        XCORE_PRINT("AudioSFX", "[SFX] Collision = Head,\tOther = %s,\t\tPlaying L%d and L%d(force was %f)\n", gSurfaceTypeStrings[otherMaterial], FormatLevelForString(impactorLevel), FormatLevelForString(impactedLevel), force);
                        break;

                    case eAudioMaterialType_Torso:
#line 2024
                        XCORE_PRINT("AudioSFX", "[SFX] Collision = Torso,\tOther = %s,\t\tPlaying L%d and L%d (force was %f)\n", gSurfaceTypeStrings[otherMaterial], FormatLevelForString(impactorLevel), FormatLevelForString(impactedLevel), force);
                        break;

                    case eAudioMaterialType_Arm:
#line 2027
                        XCORE_PRINT("AudioSFX", "[SFX] Collision = Arm,\t\tOther = %s,\t\tPlaying L%d and L%d (force was %f)\n", gSurfaceTypeStrings[otherMaterial], FormatLevelForString(impactorLevel), FormatLevelForString(impactedLevel), force);
                        break;

                    case eAudioMaterialType_Leg:
#line 2030
                        XCORE_PRINT("AudioSFX", "[SFX] Collision = Leg,\t\tOther = %s,\t\tPlaying L%d and L%d (force was %f)\n", gSurfaceTypeStrings[otherMaterial], FormatLevelForString(impactorLevel), FormatLevelForString(impactedLevel), force);
                        break;
                    }
                }

                if (mbFirstCollision)
                    SetDMIX_Input(kContactsMixInFirstCollision, kContactsFullLevel);

                // A hard first hit of another part adds the torso's layer.
                if (GlobalAttributesSingleton::Get().aud_collisions_default->AddInTorsoOnL3() && mbFirstCollision
                    && part != Sk8::Physics::SKELETON_COLLISION_TORSO && impactorLevel >= eCollisionLevel_L3)
                {
                    int volume = AudioSystemSingleton::Get().CalculateCollisionVolume(eAudioMaterialType_Torso, otherMaterial, impactorLevel, impactorLowValue, impactorHighValue, force);
                    AudioSystemSingleton::Get().PlayCollisionSound(eAudioMaterialType_Torso, eAudioMaterialType_Max, eCollisionLevel_L3, eCollisionLevel_L3, mpPhysicsCtrl->GetPosition(), volume, 0);
                    if (AudioSystemSingleton::Get().GetCollisionDebugOutput())
                    {
#line 2055
                        XCORE_PRINT("AudioSFX", "[SFX] Collision = Torso Added In, Playing L3\n");
                    }
                }

                mbFirstCollision = false;
            }
        }

        // Count the part's no-collision frames down at game speed (at most one per update).
        if (mBodyPartCollisionCounter[part] > 0.0f)
#if defined(SK8_PC)
            mBodyPartCollisionCounter[part] -= CollisionHoldOffStep(mpPhysicsCtrl->GetGameSpeed(), m_pStateBase->GetDeltaTime());
#else
            mBodyPartCollisionCounter[part] -= eastl::min_alt(mpPhysicsCtrl->GetGameSpeed(), 1.0f);
#endif
    }
}

/**
  \brief Plays a collision of the board with the surface its deck hits harder than
         MinForceForBoardCollision (at most once per NumFramesOfNoBoardCollision frames).
*/
// 0x8294CB88
void SFXObj_Contacts::CheckForBoardCollisions()
{
    float force = mpPhysicsCtrl->GetDeckContactForce();
    if (force > GlobalAttributesSingleton::Get().aud_collisions_default->MinForceForBoardCollision())
    {
        if (kUseDebugImpactForce)
            force = kDebugImpactForce;

        if (mBoardCollisionCounter <= 0.0f)
        {
            mBoardCollisionCounter = (float)GlobalAttributesSingleton::Get().aud_collisions_default->NumFramesOfNoBoardCollision();

            eAudioMaterialTypes otherMaterial = static_cast<eAudioMaterialTypes>(static_cast<int>(kDebugAudioMaterial));
            if (otherMaterial == eAudioMaterialType_Max)
                otherMaterial = mpPhysicsCtrl->GetDeckMaterial();

            float impactorLowValue = 0.0f;
            float impactorHighValue = 0.0f;
            eCollisionLevel impactorLevel = GetCollisionLevel(eAudioMaterialType_Board, force, mL1BoardMin, mL1BoardMax, mL3BoardMin, mL3BoardMax, mL4BoardMin, mL4BoardMax, impactorLowValue, impactorHighValue);
            float impactedLowValue = 0.0f;
            float impactedHighValue = 0.0f;
            eCollisionLevel impactedLevel = GetCollisionLevel(otherMaterial, force, mL1BoardMin, mL1BoardMax, mL3BoardMin, mL3BoardMax, mL4BoardMin, mL4BoardMax, impactedLowValue, impactedHighValue);

            if (GlobalAttributesSingleton::Get().aud_collisions_default->PlayBoardCollide())
            {
                int volume1 = AudioSystemSingleton::Get().CalculateCollisionVolume(eAudioMaterialType_Board, otherMaterial, impactorLevel, impactorLowValue, impactorHighValue, force);
                int volume2 = AudioSystemSingleton::Get().CalculateCollisionVolume(otherMaterial, eAudioMaterialType_Board, impactedLevel, impactedLowValue, impactedHighValue, force);
                AudioSystemSingleton::Get().PlayCollisionSound(eAudioMaterialType_Board, otherMaterial, impactorLevel, impactedLevel, mpPhysicsCtrl->GetBoardPosition(), volume1, volume2);
            }

            if (AudioSystemSingleton::Get().GetCollisionDebugOutput())
            {
#line 2126
                XCORE_PRINT("AudioSFX", "[SFX] Collision = Board,\tOther = %s,\t\t Playing L%d and L%d (force was %f)\n", gSurfaceTypeStrings[otherMaterial], FormatLevelForString(impactorLevel), FormatLevelForString(impactedLevel), force);
            }
        }
    }

    if (mBoardCollisionCounter > 0.0f)
#if defined(SK8_PC)
        mBoardCollisionCounter -= CollisionHoldOffStep(mpPhysicsCtrl->GetGameSpeed(), m_pStateBase->GetDeltaTime());
#else
        mBoardCollisionCounter -= eastl::min_alt(mpPhysicsCtrl->GetGameSpeed(), 1.0f);
#endif
}

/**
  \brief Speech reactions to the local skater's wipe-outs: the announcer's slam lines when one
         starts in an X Games or community challenge, and when it is over the announcer's or camera
         man's NPC knockdown / vehicle lines; another skater's wipe-out gets that skater's own crash
         line.
*/
// 0x829302E0
void SFXObj_Contacts::CheckForCameraManSpeech()
{
    bool isWipingOut = mpPhysicsCtrl->IsWipingOut();
    bool isWipeOutOver = mpPhysicsCtrl->IsWipeOutOver();

    if (isWipingOut && !mbWasWipeOut)
    {
        mbCheckForWipeOutOver = true;
        if (mpPlayerState->IsLocalSkater())
        {
            if (AudioSystemSingleton::Get().IsXGamesChallenge())
            {
                if (rw::math::Random() & 1)
                    Sk8SpeechSystemSingleton::Get().PlayAnnouncerSpeech(kSPCH3_EventID_A0109_47_SuperSlam, kSPCH3_Invalid_Char_ID);
                else
                    Sk8SpeechSystemSingleton::Get().PlayAnnouncerSpeech(kSPCH3_EventID_A0107_47_Slam, kSPCH3_Invalid_Char_ID);
            }
            else if (AudioSystemSingleton::Get().IsCommunityChallenge())
            {
                if (rw::math::Random() & 1)
                    Sk8SpeechSystemSingleton::Get().PlayAnnouncerSpeech(kSPCH3_EventID_A0408_46_SuperSlam, kSPCH3_Invalid_Char_ID);
                else
                    Sk8SpeechSystemSingleton::Get().PlayAnnouncerSpeech(kSPCH3_EventID_A0407_46_Slam, kSPCH3_Invalid_Char_ID);
            }
        }
    }

    if (mbCheckForWipeOutOver && isWipeOutOver)
    {
        if (mpPlayerState->IsLocalSkater())
        {
            if (AudioSystemSingleton::Get().IsXGamesChallenge())
            {
                if (mbWasNPCHitDuringWipeout)
                    Sk8SpeechSystemSingleton::Get().PlayAnnouncerSpeech(kSPCH3_EventID_A0201_47_NPCKnockdown, kSPCH3_Invalid_Char_ID);
            }
            else if (!AudioSystemSingleton::Get().IsInChallenge())
            {
                if (mbWasNPCHitDuringWipeout)
                    Sk8SpeechSystemSingleton::Get().PlayCameraManSpeech(kSPCH2_EventID_C0810_NPCKnockdown_Skater, 0);
                else if (mbWasVehicleHitDuringWipeout)
                    Sk8SpeechSystemSingleton::Get().PlayCameraManSpeech(kSPCH2_EventID_C0803_GenVehCollideWithPlayer, 0);
            }
        }
        else
        {
            SPCHSK8Type_Main_Cast_Context character = mpPlayerState->GetSkaterMainCastContext();
            Challenge::eChallengeTypes challenge = AudioSystemSingleton::Get().GetCurrentChallengeType();
            if (challenge != Challenge::eChallengeTypes_SKATE)
            {
                SPCHType_SK8_EventID eventID;
                if (mbWasNPCHitDuringWipeout)
                {
                    if (character != kSPCHSK8_Main_Cast_Context_07_Gonz && character != kSPCHSK8_Main_Cast_Context_IP30_Joel)
                        eventID = kSPCHSK8_EventID_P202_IPImpactReaction;
                    else
                        eventID = kSPCHSK8_EventID_P314_IPCrash;
                }
                else
                {
                    switch (character)
                    {
                    case kSPCHSK8_Main_Cast_Context_IP31_Fabio:
                    case kSPCHSK8_Main_Cast_Context_IP32_eric:
                    case kSPCHSK8_Main_Cast_Context_IP33_Shingo:
                        eventID = kSPCHSK8_EventID_P414_SKATE_IPSlam;
                        break;

                    case kSPCHSK8_Main_Cast_Context_IP37_Sammi:
                    case kSPCHSK8_Main_Cast_Context_IP38_Mike:
                        eventID = kSPCHSK8_EventID_P314_IPCrash;
                        if (challenge == Challenge::eChallengeTypes_Jam)
                            eventID = kSPCHSK8_EventID_P320_JamIPLandNeg;
                        break;

                    case kSPCHSK8_Main_Cast_Context_SkaterFemale:
                        eventID = kSPCHSK8_EventID_P314_IPCrash;
                        if (challenge == Challenge::eChallengeTypes_Jam && mpPlayerState->GetSkaterCharIDContext() == kSPCHSK8_Char_ID_Context_2)
                            eventID = kSPCHSK8_EventID_P320_JamIPLandNeg;
                        break;

                    case kSPCHSK8_Main_Cast_Context_SkaterMale:
                        eventID = kSPCHSK8_EventID_P314_IPCrash;
                        if (challenge == Challenge::eChallengeTypes_Jam && mpPlayerState->GetSkaterCharIDContext() == kSPCHSK8_Char_ID_Context_1)
                            eventID = kSPCHSK8_EventID_P320_JamIPLandNeg;
                        break;

                    default:
                        eventID = kSPCHSK8_EventID_P314_IPCrash;
                        break;
                    }
                }

                Sk8SpeechSystemSingleton::Get().PlayMainCastSpeech(eventID, mpPlayerState->GetSkaterMainCastContext(), mpPlayerState->GetSkaterCharIDContext(), kSPCHSK8_Invalid_ShopTalklevel_Context, false);
            }

            if (mbWasNPCHitDuringWipeout && AudioSystemSingleton::Get().IsXGamesChallenge())
                Sk8SpeechSystemSingleton::Get().PlayAnnouncerSpeech(kSPCH3_EventID_A0201_47_NPCKnockdown, kSPCH3_Invalid_Char_ID);
        }

        mbCheckForWipeOutOver = false;
    }

    mbWasWipeOut = isWipingOut;
    if (!isWipingOut)
    {
        mbWasGroinHitDuringWipeout = false;
        mbWasVehicleHitDuringWipeout = false;
        mbWasNPCHitDuringWipeout = false;
        mbWasHeadHitDuringWipeout = false;
    }
}

/**
  \brief The collision level of material hit with force: L4 above L4Min (when the material has L4
         sounds), L3 above L3Min, else L1.
  \param lowValue   Receives the bottom of the level's force range.
  \param highValue  Receives the top of the level's force range.
*/
// 0x82930750
eCollisionLevel SFXObj_Contacts::GetCollisionLevel(eAudioMaterialTypes material, float force, float L1Min, float L1Max, float L3Min, float L3Max, float L4Min, float L4Max, float &lowValue, float &highValue)
{
    eCollisionLevel level = eCollisionLevel_L1;
    lowValue = L1Min;
    highValue = L1Max;

    if (force > L4Min)
    {
        if (AudioSystemSingleton::Get().HasL4Data(material))
        {
            lowValue = L4Min;
            highValue = L4Max;
            return eCollisionLevel_L4;
        }

        lowValue = L3Min;
        highValue = L3Max;
        level = eCollisionLevel_L3;
    }
    else if (force > L3Min)
    {
        lowValue = L3Min;
        highValue = L3Max;
        level = eCollisionLevel_L3;
    }

    return level;
}

/**
  \brief Updates every playing contact sound and deletes the finished ones.
*/
// 0x8294D068
void SFXObj_Contacts::ProcessUpdate()
{
    UpdateFootCatches();
    UpdateFootScrapes();
    UpdateJumpsAndLands();
    UpdateManual();
    UpdateStops();
    UpdatePushes();
    UpdateGrunts();
    UpdateHandGrabs();
}

/**
  \brief Updates the ollie, ollie scrape, land, L3 sweetener and L4 splices from the mixer (only
         the local skater's spread over the speakers) and deletes the finished ones; counts the
         rail land buffer down.
*/
// 0x829252A0
void SFXObj_Contacts::UpdateJumpsAndLands()
{
    if (mOllie.mpOllie != NULL)
    {
        if (!mOllie.mpOllie->IsPlaying())
        {
            delete mOllie.mpOllie;
            mOllie.Init();
        }
        else
        {
            int pitch = GetPitchFromMixer(kContactsMixOutPitch);
            int vol = GetDMixOutput(kContactsMixOutOllieLevelVolume, Nicotine::DMixIO::DMX_VOL);
            float scale = (mOllie.material == eOLMaterial_Concrete) ? mContactsAttrib.Ollie_Concrete_Volume(mOllie.level)
                                                                     : mContactsAttrib.Ollie_Wood_Volume(mOllie.level);
            vol = (int)(vol * scale);
            float spread = mpPlayerState->IsLocalSkater() ? 1.0f : 0.0f;
            mOllie.mpOllie->Update(vol, pitch, GetAzimuthFromMixer(kContactsMixOutAzimuth), m_pStateBase->GetDeltaTime(), spread);
        }
    }

    if (mpScrape != NULL)
    {
        if (!mpScrape->IsPlaying())
        {
            delete mpScrape;
            mpScrape = NULL;
        }
        else
        {
            int pitch = GetPitchFromMixer(kContactsMixOutPitch);
            mpScrape->Update(GetDMixOutput(kContactsMixOutScrapeVolume, Nicotine::DMixIO::DMX_VOL), pitch, GetAzimuthFromMixer(kContactsMixOutAzimuth), m_pStateBase->GetDeltaTime(), 0.0f);
        }
    }

    for (int wheel = 0; wheel < kContactsNumWheels; ++wheel)
    {
        tWheelHitInfo &land = mpLand[wheel];
        if (land.pSplice != NULL)
        {
            if (!land.pSplice->IsPlaying())
            {
                delete land.pSplice;
                land.Reset();
            }
            else
            {
                int vol = GetVolForWheelHit(land.numWheels, land.level, land.landtype);
                int pitch = GetPitchFromMixer(kContactsMixOutPitch);
                float spread = mpPlayerState->IsLocalSkater() ? 1.0f : 0.0f;
                land.pSplice->Update(vol, pitch, GetAzimuthFromMixer(kContactsMixOutAzimuth), m_pStateBase->GetDeltaTime(), spread);
            }
        }
    }

    if (mpLvlThrSweetener.pSplice != NULL)
    {
        if (!mpLvlThrSweetener.pSplice->IsPlaying())
        {
            delete mpLvlThrSweetener.pSplice;
            mpLvlThrSweetener.Reset();
        }
        else
        {
            int vol = GetVolForWheelHit(mpLvlThrSweetener.numWheels, eWheelHitLevel_Three, mpLvlThrSweetener.landtype);
            int pitch = GetPitchFromMixer(kContactsMixOutPitch);
            float spread = mpPlayerState->IsLocalSkater() ? 1.0f : 0.0f;
            mpLvlThrSweetener.pSplice->Update(vol, pitch, GetAzimuthFromMixer(kContactsMixOutAzimuth), m_pStateBase->GetDeltaTime(), spread);
        }
    }

    if (mpOllieL4 != NULL)
    {
        if (!mpOllieL4->IsPlaying())
        {
            delete mpOllieL4;
            mpOllieL4 = NULL;
        }
        else
        {
            int vol = GetDMixOutput(kContactsMixOutOllieL4Volume, Nicotine::DMixIO::DMX_VOL);
            int pitch = GetPitchFromMixer(kContactsMixOutPitch);
            int azimuth = GetAzimuthFromMixer(kContactsMixOutAzimuth);
            float spread = mpPlayerState->IsLocalSkater() ? 1.0f : 0.0f;
            mpOllieL4->Update(vol, pitch, azimuth, m_pStateBase->GetDeltaTime(), spread);
        }
    }

    if (mpLandL4 != NULL)
    {
        if (!mpLandL4->IsPlaying())
        {
            delete mpLandL4;
            mpLandL4 = NULL;
        }
        else
        {
            int vol = GetDMixOutput(kContactsMixOutLandL4Volume, Nicotine::DMixIO::DMX_VOL);
            int pitch = GetPitchFromMixer(kContactsMixOutPitch);
            int azimuth = GetAzimuthFromMixer(kContactsMixOutAzimuth);
            float spread = mpPlayerState->IsLocalSkater() ? 1.0f : 0.0f;
            mpLandL4->Update(vol, pitch, azimuth, m_pStateBase->GetDeltaTime(), spread);
        }
    }

    if (mTimeSinceLandBuffer > 0.0f)
        mTimeSinceLandBuffer -= m_pStateBase->GetDeltaTime();
}

/**
  \brief The volume of a wheel hit splice: the mixer's wheel hit volume scaled by the land volume
         attribute of the land type for numWheels and level.
*/
// 0x82914110
int SFXObj_Contacts::GetVolForWheelHit(eNumWheels numWheels, eWheelHitLevel level, eOllieLandType landtype)
{
#line 2472
    XCORE_ASSERT(numWheels != eNumWheels_Max);
    int vol = GetDMixOutput(kContactsMixOutWheelHitVolume, Nicotine::DMixIO::DMX_VOL);
    float scale = 1.0f;
    unsigned int attribIndex = numWheels * eWheelHitLevel_MAX + level;

    switch (landtype)
    {
    case eOllieLandType_Concrete_Hard:
        scale = mContactsAttrib.Land_Concrete_Hard_Volume(attribIndex);
        break;

    case eOllieLandType_Concrete_Soft:
        scale = mContactsAttrib.Land_Concrete_Soft_Volume(attribIndex);
        break;

    case eOllieLandType_Wood_Hard:
        scale = mContactsAttrib.Land_Wood_Hard_Volume(attribIndex);
        break;

    case eOllieLandType_Wood_Soft:
        scale = mContactsAttrib.Land_Wood_Soft_Volume(attribIndex);
        break;
    }

    return (int)(vol * scale);
}

/**
  \brief Updates the foot catch splices from the mixer and deletes the finished ones.
*/
// 0x82914290
void SFXObj_Contacts::UpdateFootCatches()
{
    for (int foot = 0; foot < tFootInfo::eFeet_MaxNumSplices; ++foot)
    {
        if (mpFootCatch[foot] != NULL)
        {
            if (!mpFootCatch[foot]->IsPlaying())
            {
                delete mpFootCatch[foot];
                mpFootCatch[foot] = NULL;
            }
            else
            {
                int pitch = GetPitchFromMixer(kContactsMixOutPitch);
                mpFootCatch[foot]->Update(GetDMixOutput(kContactsMixOutFootCatchVolume, Nicotine::DMixIO::DMX_VOL), pitch, GetAzimuthFromMixer(kContactsMixOutAzimuth), m_pStateBase->GetDeltaTime(), 0.0f);
            }
        }
    }
}

/**
  \brief Updates the out-of-manual splice from the mixer and deletes it when finished.
*/
// 0x829143C8
void SFXObj_Contacts::UpdateManual()
{
    if (mOutOfManual.mpOutOfManual != NULL)
    {
        if (!mOutOfManual.mpOutOfManual->IsPlaying())
        {
            delete mOutOfManual.mpOutOfManual;
            mOutOfManual.mpOutOfManual = NULL;
        }
        else
        {
            int vol = GetVolForWheelHit(eNumWheels_Tick, eWheelHitLevel_One, mOutOfManual.landtype);
            int pitch = GetPitchFromMixer(kContactsMixOutPitch);
            mOutOfManual.mpOutOfManual->Update(vol, pitch, GetAzimuthFromMixer(kContactsMixOutAzimuth), m_pStateBase->GetDeltaTime(), 0.0f);
        }
    }
}

/**
  \brief Updates the foot drag sound while the skater brakes or power slides (speed, levels,
         filters, azimuth, pitch and surface from the mixer) and stops it when braking ends.
*/
// 0x82930850
void SFXObj_Contacts::UpdateStops()
{
    if (mpFootDrag == NULL)
        return;

    bool powerSlide = PlayFootDragForPowerSlide();
    if (!mpPhysicsCtrl->IsFootBrake() && !mpPhysicsCtrl->IsManualBrake() && !powerSlide)
    {
        delete mpFootDrag;
        mpFootDrag = NULL;
        return;
    }

    // Unlike CheckForStops, the speed is trimmed by a fixed 0.5 here.
    float maxSpeed = GlobalAttributesSingleton::Get().aud_contacts_default->Stop_Max_FootDrag_Speed();
    float dragSpeed = eastl::min_alt(1.0f, eastl::max_alt(0.0f, (mpPhysicsCtrl->GetBoardSpeed() - 0.5f) / maxSpeed * 3.6f));
    mpFootDrag->SetSpeed((int)(dragSpeed * 10000.0f));
    mpFootDrag->SetVolume(kContactsFullLevel);
    mpFootDrag->SetDry(GetDMixOutput((mpPhysicsCtrl->IsFootBrake() || powerSlide) ? kContactsMixOutFootBrakeDry : kContactsMixOutManualBrakeDry, Nicotine::DMixIO::DMX_VOL));
    mpFootDrag->SetWet(GetDMixOutput(kContactsMixOutFootDragWet, Nicotine::DMixIO::DMX_VOL));
    int lowPass = GetDMixOutput(kContactsMixOutFootDragLowPass, Nicotine::DMixIO::DMX_FREQ);
    int highPass = GetDMixOutput(kContactsMixOutFootDragHighPass, Nicotine::DMixIO::DMX_FREQ);
    mpFootDrag->SetLowPass(lowPass);
    mpFootDrag->SetHighPass(highPass);
    mpFootDrag->SetAzimuth(GetAzimuthFromMixer(kContactsMixOutAzimuth));
    mpFootDrag->SetPitch(GetPitchFromMixer(kContactsMixOutPitch));
    mpFootDrag->SetSurface(GetFootDragSurface(mpPhysicsCtrl->IsManualBrake()));
    mpFootDrag->CommitMemberData();
}

/**
  \brief Updates the push-on and push-off splices (volume scaled by the surface's push volume) and
         deletes the finished ones.
*/
// 0x82914570
void SFXObj_Contacts::UpdatePushes()
{
    if (mPushOn.mpSplice != NULL)
    {
        if (!mPushOn.mpSplice->IsPlaying())
        {
            delete mPushOn.mpSplice;
            mPushOn.mpSplice = NULL;
        }
        else
        {
            int pitch = GetPitchFromMixer(kContactsMixOutPitch);
            int vol = GetDMixOutput(kContactsMixOutPushVolume, Nicotine::DMixIO::DMX_VOL);
            float scale = mContactsAttrib.Foot_Push_Volumes(mPushOn.surface);
            float dt = m_pStateBase->GetDeltaTime();
            int azimuth = GetAzimuthFromMixer(kContactsMixOutAzimuth);
            mPushOn.mpSplice->Update((int)(vol * scale), pitch, azimuth, dt, 0.0f);
        }
    }

    if (mPushOff.mpSplice != NULL)
    {
        if (!mPushOff.mpSplice->IsPlaying())
        {
            delete mPushOff.mpSplice;
            mPushOff.mpSplice = NULL;
        }
        else
        {
            int pitch = GetPitchFromMixer(kContactsMixOutPitch);
            int vol = GetDMixOutput(kContactsMixOutPushVolume, Nicotine::DMixIO::DMX_VOL);
            float scale = mContactsAttrib.Foot_Push_Volumes(mPushOff.surface);
            float dt = m_pStateBase->GetDeltaTime();
            int azimuth = GetAzimuthFromMixer(kContactsMixOutAzimuth);
            mPushOff.mpSplice->Update((int)(vol * scale), pitch, azimuth, dt, 0.0f);
        }
    }
}

/**
  \brief Updates the foot scrape splices from the mixer and deletes the finished ones.
*/
// 0x82914860
void SFXObj_Contacts::UpdateFootScrapes()
{
    for (int foot = 0; foot < 2; ++foot)
    {
        if (mpFootScrape[foot] != NULL)
        {
            if (!mpFootScrape[foot]->IsPlaying())
            {
                delete mpFootScrape[foot];
                mpFootScrape[foot] = NULL;
            }
            else
            {
                int pitch = GetPitchFromMixer(kContactsMixOutPitch);
                mpFootScrape[foot]->Update(GetDMixOutput(kContactsMixOutFootScrapeVolume, Nicotine::DMixIO::DMX_VOL), pitch, GetAzimuthFromMixer(kContactsMixOutAzimuth), m_pStateBase->GetDeltaTime(), 0.0f);
            }
        }
    }
}

/**
  \brief A bail grunt for another skater: the character's hit grunt speech when nobody speaks or
         this skater is the one speaking, else a grunt splice of the character.
*/
// 0x82930C70
void SFXObj_Contacts::PlayGrunt()
{
    if (mpPlayerState->IsLocalSkater())
        return;

    bool playSplice = true;
    if (!Sk8SpeechSystemSingleton::Get().SpeechPlaying(eSpeechInstance_Characters))
    {
        playSplice = false;
        Sk8SpeechSystemSingleton::Get().PlayMainCastSpeech(kSPCHSK8_EventID_P210_HitGrunt, mpPlayerState->GetSkaterMainCastContext(), mpPlayerState->GetSkaterCharIDContext(), kSPCHSK8_Invalid_ShopTalklevel_Context, false);
    }
    else if (Sk8SpeechSystemSingleton::Get().GetSpeakingSkaterId() == mpPlayerState->GetSkaterId())
    {
        playSplice = false;
        Sk8SpeechSystemSingleton::Get().PlayMainCastSpeech(kSPCHSK8_EventID_P210_HitGrunt, mpPlayerState->GetSkaterMainCastContext(), mpPlayerState->GetSkaterCharIDContext(), kSPCHSK8_Invalid_ShopTalklevel_Context, true);
    }

    if (playSplice)
    {
        if (mpGrunt != NULL)
        {
            delete mpGrunt;
            mpGrunt = NULL;
        }

        int index;
        if (mpPlayerState->GetSkaterCharacterType() == eSk8Character_Player)
            index = AudioSystemSingleton::Get().GetPlayerGruntIndex();
        else
            index = AudioSystemSingleton::Get().GetMainCastGruntIndex(mpPlayerState->GetSkaterMainCastContext());

        float volume = (float)GetDMixOutput(kContactsMixOutGruntSpliceVolume, Nicotine::DMixIO::DMX_VOL) * (1.0f / kContactsFullLevel);
        mpGrunt = new (kMemCategory_Audio, "Splice", 0)
            Splice(SPLICE_TYPE_GRUNTS, index, AudioCoreSingleton::Get().GetMasterSubMix(), AudioCoreSingleton::Get().GetReverbSubMix(), volume);
        mpGrunt->Play(0, 0, 0, 0.0f);
    }
}

/**
  \brief Updates the grunt splice from the mixer and deletes it when finished.
*/
// 0x82914998
void SFXObj_Contacts::UpdateGrunts()
{
    if (mpGrunt != NULL)
    {
        if (!mpGrunt->IsPlaying())
        {
            delete mpGrunt;
            mpGrunt = NULL;
        }
        else
        {
            int vol = GetDMixOutput(kContactsMixOutGruntVolume, Nicotine::DMixIO::DMX_VOL);
            int azimuth = GetAzimuthFromMixer(kContactsMixOutGruntAzimuth);
            int pitch = GetPitchFromMixer(kContactsMixOutGruntPitch);
            mpGrunt->Update(vol, pitch, azimuth, m_pStateBase->GetDeltaTime(), 0.0f);
        }
    }
}

/**
  \brief Updates the hand grab-on and grab-off splices (volume scaled by Hand_Grab_Volumes 0 and 1)
         and deletes the finished ones.
*/
// 0x82914A98
void SFXObj_Contacts::UpdateHandGrabs()
{
    for (int hand = 0; hand < tHandGrab::eHand_Count; ++hand)
    {
        if (mHandGrabsOn[hand].mpHandGrab != NULL)
        {
            if (!mHandGrabsOn[hand].mpHandGrab->IsPlaying())
            {
                delete mHandGrabsOn[hand].mpHandGrab;
                mHandGrabsOn[hand].mpHandGrab = NULL;
            }
            else
            {
                int pitch = GetPitchFromMixer(kContactsMixOutHandGrabPitch);
                int vol = GetDMixOutput(kContactsMixOutHandGrabVolume, Nicotine::DMixIO::DMX_VOL);
                float scale = mContactsAttrib.Hand_Grab_Volumes(0);
                float dt = m_pStateBase->GetDeltaTime();
                int azimuth = GetAzimuthFromMixer(kContactsMixOutAzimuth);
                mHandGrabsOn[hand].mpHandGrab->Update((int)(vol * scale), pitch, azimuth, dt, 0.0f);
            }
        }

        if (mHandGrabsOff[hand].mpHandGrab != NULL)
        {
            if (!mHandGrabsOff[hand].mpHandGrab->IsPlaying())
            {
                delete mHandGrabsOff[hand].mpHandGrab;
                mHandGrabsOff[hand].mpHandGrab = NULL;
            }
            else
            {
                int pitch = GetPitchFromMixer(kContactsMixOutHandGrabPitch);
                int vol = GetDMixOutput(kContactsMixOutHandGrabVolume, Nicotine::DMixIO::DMX_VOL);
                float scale = mContactsAttrib.Hand_Grab_Volumes(1);
                float dt = m_pStateBase->GetDeltaTime();
                int azimuth = GetAzimuthFromMixer(kContactsMixOutAzimuth);
                mHandGrabsOff[hand].mpHandGrab->Update((int)(vol * scale), pitch, azimuth, dt, 0.0f);
            }
        }
    }
}

/**
  \brief Whether the visual director reports a personal best that was just broken (outside
         replays).
*/
// 0x829259D0
bool SFXObj_Contacts::IsPersonalBest()
{
    if (Presentation::Get() == NULL || Presentation::Get()->IsInReplay())
        return false;

    const VisualDirector::VDReaderData &vdData = Presentation::Get()->GetVisualDirectorPresentation().GetPresState()->GetVDReaderData();
    for (int record = 0; record < 11; ++record)
    {
        if (vdData.bPersonalBest[record] && vdData.sPersonalBestInfo[record].mNormalizedUntilBroken == 1.0f)
            return true;
    }

    return false;
}

/**
  \brief Whether the L4 layers play (for the local skater only).
*/
// 0x82914D90
bool SFXObj_Contacts::AddInL4()
{
    return mpPlayerState->IsLocalSkater() ? true : false;
}

/**
  \brief A random L4 ollie splice.
*/
// 0x82914DD8
int SFXObj_Contacts::GetOllieL4Index()
{
    int index = mContactsAttrib.L4_Ollie_Index();
    int numRand = mContactsAttrib.L4_Ollie_Num_Rand();
#line 2832
    XCORE_ASSERT(numRand != 0);
    return rw::math::Random() % numRand + index;
}

/**
  \brief A random L4 land splice.
*/
// 0x82914EE0
int SFXObj_Contacts::GetLandL4Index()
{
    int index = mContactsAttrib.L4_Land_Index();
    int numRand = mContactsAttrib.L4_Land_Num_Rand();
#line 2841
    XCORE_ASSERT(numRand != 0);
    return rw::math::Random() % numRand + index;
}

/**
  \brief Makes the crowd react to the skater's score change, or to a bail: four updates after a
         bail starts without a wiped-out trick score, the crowd reacts as to a wiped-out score of 1.
*/
// 0x82930F40
void SFXObj_Contacts::CheckForScore()
{
    AudioPresentation::SkaterData skaterData = Presentation::Get()->GetAudioPresentation().GetSkater(mpPlayerState->GetSkaterId());
    bool local = skaterData.local;
    int score = skaterData.score;
    if (local)
    {
        score = 0;
        if (AudioSystemSingleton::Get().GetPlayerScoreChange() > 0)
            score = AudioSystemSingleton::Get().GetPlayerScoreChange();
    }

    int wipedOutScore = 0;
    if (local)
    {
        wipedOutScore = skaterData.wipedoutTrickScore;
        const VisualDirector::VDReaderData &vdData = Presentation::Get()->GetVisualDirectorPresentation().GetPresState()->GetVDReaderData();
        if (vdData.bBail)
        {
            if (!mbWasBail)
                mBailCount = 4;
        }
        else
        {
            mBailCount = 0;
        }

        mbWasBail = vdData.bBail;
        if (wipedOutScore > 0)
            mBailCount = 0;
        if (mBailCount > 0 && --mBailCount == 0)
            wipedOutScore = 1;
    }

    if (score != 0 || wipedOutScore > 0)
        AudioSystemSingleton::Get().PlayCrowdSound(mpPlayerState->GetSkaterId(), score, wipedOutScore, local);
}

// 0x82914FE8
void SFXObj_Contacts::CheckForReactionToScoreSpeech()
{
}

/**
  \brief The camera man greets another skater (pro) coming within ProGreet_Min_Distance, once,
         outside challenges and scenes and while no voice speaks.
  \param t  Time since the last update (unused).
*/
// 0x82931140
void SFXObj_Contacts::ProximitySpeech(float t)
{
    if (mpPlayerState->IsLocalSkater())
        return;

    AudioSystem &audioSystem = AudioSystemSingleton::Get();
    if (audioSystem.IsInChallenge())
        return;

    float distance = mpPhysicsCtrl->GetDistance();
    if (!audioSystem.JustFinishedChallenge() && distance > 0.0f
        && distance < GlobalAttributesSingleton::Get().aud_cm_speechtuning_default->ProGreet_Min_Distance() && !mPlayedProximitySpeech)
    {
        eSk8Characters character = mpPlayerState->GetSkaterCharacterType();
        if (!AudioSystemSingleton::Get().IsInNis() && !Sk8SpeechSystemSingleton::Get().SpeechPlaying(eSpeechInstance_Voices))
        {
            // The greeting's parameter is the pro's bit (character 1 is bit 0).
            // The console's slw takes the count's low 6 bits and gives 0 for 32..63 (character 0: count -1
            // -> 63 -> 0); C++ leaves such a shift undefined and x86 masks it to 5 bits (0x80000000).
            const unsigned int proShift = (unsigned int)(character - 1) & 63;
            Sk8SpeechSystemSingleton::Get().PlayCameraManSpeech(kSPCH2_EventID_C1502_Pro_Greet, proShift < 32 ? 1 << proShift : 0);
            mPlayedProximitySpeech = true;
        }
    }
}

} // namespace Audio
} // namespace Sk8

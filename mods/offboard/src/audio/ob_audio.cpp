// audio/ob_audio.cpp - the OffBoard mod's audio glue, sk83 side (see ob_audio_glue.h; the Skate 1 side is
// ob_audio_s1.cpp). Defines what the ported off-board audio (src/port/src/game/audio/, SFXObj_OffBoard) calls and the
// sk83 build had in its own audio framework:
//   * H19 PlayerSFXFlags + the registration of SFXObj_OffBoard (player object 9, ObjectID 0x10090);
//   * the bank load (EnsureBankLoaded) and the per-material table gAudioMaterialInfo;
//   * Splicer::Splice / SpliceVoice on Skate 1's splices, the Csis footstep class, AudioCore / AudioSystem views;
//   * the sk83 attribute accessors the decomp only declared (aud_general / aud_clothing / aud_material / aud_splicer /
//     aud_cluster) and the sk83 GlobalAttributeCollection audio slots;
//   * the off-board fields of sk83's SFXCTL_PlayerPhysics: a per-player record the physics side publishes
//     (PublishPhysics, H12) after running sk83's PhysOutConditioner_Audio::UpdateFeet, read by FillPhysicsView.

#include "glue/port_prelude.h"

#include "audio/ob_audio_glue.h"
#include "audio/ob_audio_s1.h"
#include "audio/footstepcommon.h"
#include "audio/sk83_audio_decls.h"
#include "audio/sk83_audio_attribs.h"
#include "audio/SFXObj/SFXObj_OffBoard.h"
#include "audio/StateManager/statemgr_base.hpp"
#include "audio/splicer/spliceobjects.h"
#include "obshared/physics/output/conditioners/audioconditioner.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "glue/mod_state.h"
#include "glue/player.h"
#include "offboard_hooks.h"
#include "attribsys/runtime/attribsys.h"
#include "sk8pc/log.h"

#include <atomic>
#include <math.h>
#include <string.h>

namespace {

/// sk83 SFX object index of SFXObj_OffBoard in a player audio state (ObjectID 0x10090; Skate 1 uses 0..8).
const int kOffBoardSFXIndex = 9;

/// The sk83 audio materials in eAudioMaterialTypes order (the values string of the kFootStepOverrideType cvar,
/// 0x820C7848); their lower-case names are the aud_material collection names.
const char *const kSk83AudioMaterialNames =
    "Asphalt_Smooth,Asphalt_Rough,Concrete_Polished,Concrete_Rough,Concrete_Aggregate,Wood_Ramp,Plywood,Dirt,Metal,Grass,"
    "Metal_Solid_Round_1,Metal_Solid_Round_1_Up,Metal_Solid_Round_2,Metal_Solid_Square_1,Metal_Solid_Square_2,"
    "Metal_Hollow_Round_1,Metal_Hollow_Round_1_Dead,Metal_Hollow_Round_1_Dn,Metal_Hollow_Round_2,Metal_Hollow_Round_2_Dead,"
    "Metal_Hollow_Round_2_Dn,Metal_Hollow_Round_3,Metal_Hollow_Round_4,Metal_Hollow_Square_1,Metal_Hollow_Square_2,"
    "Metal_Hollow_Square_3,Metal_Hollow_Square_3_Dead,Metal_Hollow_Square_4,Metal_Hollow_1,Metal_Hollow_2,Metal_Sheet,"
    "Metal_Complex_1,Metal_Complex_2,Metal_Complex_3,Metal_Complex_4,Metal_Complex_5,Metal_Complex_6,Metal_Complex_7,"
    "Metal_Complex_8,Metal_Complex_Debris,Wood_1,Wood_1_Up,Wood_2,Wood_3,Wood_3_Up,Wood_4,Plastic_1,Plastic_2,Plastic_3,"
    "Plastic_4,Glass_Thick_Large,Glass_Thin_Small,Concrete_Curb,Concrete_Bench,Leaves,Bush,Pottery,Paper,Cardboard,"
    "Garbage_Bag,Garbage_Spill,Bottle,Tile_Ceramic,Marble_or_Slate,Brick_Smooth,Brick_Course,Manhole_Metal,"
    "Metal_Grate_Sewer,Metal_Grate_Planter,DeepSnow,PackedSnow,Ice,Antennas,Chandelier,Plexiglass_Small,"
    "Plexiglass_Large,Potted_Plant,Crumpled_Paper,Cloth,Pop_Can,Paper_Cup,Wire_Cable,VolleyBall,OilDrum,DMORail,Fruit,"
    "Plastic_Bottle,Drum_Pylon,Metal_Rail_4,Wood_5,Metal_Ramp,Complex_Plastic_1,Water,Inflated_Balloon,"
    "Max_Mappable_Surface,Board,Truck,Head,Torso,Leg,Arm,Foot,HOMHead,HOMTorso,HOMLeg,HOMArm,HOMFoot,Skin,Denim,Cotton,"
    "BoneCrack,BoneSnap,FaceHit,BoardTumble,Metal_Hollow_Square_3_Dead_Rattle,Metal_Hollow_1_Rattle,"
    "Metal_Hollow_Square_3_Rattle,Metal_Hollow_2_Rattle,DMORail_Rattle,Antennas_Rattle,Metal_Complex_5_Rattle,"
    "Metal_Sheet_Rattle,Metal_Complex_1_Rattle,Wood_1_Rattle,Wood_2_Rattle,Wood_3_Rattle,Wood_4_Rattle,"
    "Plastic_1_Rattle,Plastic_2_Rattle,Plastic_3_Rattle,Plastic_4_Rattle,Cardboard_Rattle,Pottery_Rattle,"
    "Pottery_2_Rattle,Terrain_Concrete_Small,Terrain_Concrete_Medium,Terrain_Concrete_Large,Terrain_Wood_Small,"
    "Terrain_Wood_Medium,Terrain_Wood_Large,";

/// Skate 1's eAudioMaterialTypes equal sk83's up to Metal_Grate_Planter (68); Skate 1's 69.. are body parts.
const int kLastSharedMaterial = 68;

/// The physics frame (Skate 1 simulates at a fixed 60 Hz).
const float kPhysicsDt = 1.0f / 60.0f;

/// sk83 aud_material Nicotine_Type of the metal and HOM materials (their walk collision banks 1 / 2).
const int kNicotineTypeMetal = 1;
const int kNicotineTypeHOM = 9;

/// What the physics side publishes per player for the off-board sound object (sk83: the per-skater audio record
/// SFXCTL_PlayerPhysics::UpdateParams copies; MOD_DESIGN 1.8). Written at H12, read by the audio update.
struct PhysicsRecord
{
    std::atomic<unsigned int> seq;     // odd while being written
    const void *hilod;                 // the player it belongs to (NULL: unused)
    float hips[3];                     // Skate 1 PhysOut skeleton hips (= AudioPresentation SkaterData::skaterPos)
    bool isOffBoard;
    bool isJump;
    bool isHippyJump;
    bool isHoldingBoard;
    bool leftTouching;
    bool rightTouching;
    unsigned short leftSurfaceID;
    unsigned short rightSurfaceID;
    int terrain;
    int hippyStrength;
    float leftSlide;
    float rightSlide;
    float impactSpeed;
};

/// Per-player physics-side state (the conditioner Skate 1 lacks and the previous foot positions).
struct PhysicsSide
{
    const void *hilod;
    ::Sk8::OB::Physics::PhysOutConditioner_Audio conditioner;
    float lastFoot[2][3];
    bool lastValid;
    float impactSpeed;
};

PhysicsRecord gRecords[::Mods::OffBoard::kMaxPlayers];
PhysicsSide gSides[::Mods::OffBoard::kMaxPlayers];

bool gRegisteredLogged = false;
bool gFirstFootstepLogged = false;
bool gFirstSpliceLogged = false;
bool gMaterialsFilled = false;

float Length2(float x, float z)
{
    return sqrtf(x * x + z * z);
}

/// sk83 eAudioMaterialTypes of a Skate 1 collision surface ID (140 = none).
int Sk83MaterialOfSurface(unsigned short surfaceID)
{
    if (surfaceID == 0)
        return ::Sk8::OB::Audio::kAudioMaterial_None;
    const int material = ::Mods::OffBoard::Audio::AudioMaterialOfSurface(surfaceID);
    if (material < 0 || material > kLastSharedMaterial)
        return ::Sk8::OB::Audio::kAudioMaterial_None;
    return material;
}

/// gAudioMaterialInfo (sk83 0x832B8E48, filled by the sk83 audio system at run time): the aud_material collection of
/// each material (its lower-case name) and its walk collision bank.
void FillMaterialInfo()
{
    if (gMaterialsFilled)
        return;
    gMaterialsFilled = true;
    const char *p = kSk83AudioMaterialNames;
    for (int i = 0; i < ::Sk8::OB::Audio::kAudioMaterial_None && *p != '\0'; ++i)
    {
        const char *end = strchr(p, ',');
        const unsigned int len = end != NULL ? (unsigned int)(end - p) : (unsigned int)strlen(p);
        char name[64];
        unsigned int n = 0;
        for (; n < len && n + 1 < sizeof(name); ++n)
            name[n] = (p[n] >= 'A' && p[n] <= 'Z') ? (char)(p[n] - 'A' + 'a') : p[n];
        name[n] = '\0';
        p = end != NULL ? end + 1 : p + len;

        ::Sk8::OB::Audio::AudioMaterialInfo &info = ::Sk8::OB::Audio::gAudioMaterialInfo[i];
        info.mCollectionKey = Attrib::StringToKey(name);
        info.mUnknown04 = 0;
        info.mBank = 0;
        Attrib::Gen::aud_material material(Attrib::FindCollection(Attrib::Gen::aud_material::ClassKey(), info.mCollectionKey));
        const int nicotineType = material.GetLayout()->Nicotine_Type;
        if (nicotineType == kNicotineTypeMetal)
            info.mBank = 1;
        else if (nicotineType == kNicotineTypeHOM)
            info.mBank = 2;
    }
}

} // namespace

// ---- the sk83 audio framework pieces (sk83_audio_decls.h) -------------------------------------------------------
namespace Sk8 {
namespace OB {
namespace Audio {

AudioMaterialInfo gAudioMaterialInfo[kAudioMaterial_None];

AudioCore &AudioCore::Get()
{
    static AudioCore sCore;
    sCore.mpSystem = rw::audio::core::System::GetInstance();
    return sCore;
}

rw::audio::core::PlugIn *AudioCore::GetMasterSubMix()
{
    return ::Mods::OffBoard::Audio::MasterSubMix();
}

AudioSystem &AudioSystem::Get()
{
    static AudioSystem sSystem;
    return sSystem;
}

SpeechEventSink &SpeechEventSink::Get()
{
    static SpeechEventSink sSink;
    return sSink;
}

void SpeechEventSink::PostEvent(int, int, unsigned __int64, unsigned __int64, unsigned __int64, unsigned __int64,
                                unsigned __int64, int, tSpeechEventData)
{
    // Skate 1's speech banks have no off-board event (sk83 event 0x2056, class 0x126): dropped (sk83_audio_decls.h).
}

GlobalAttributeCollection &GlobalAttributeCollection::Get()
{
    static Attrib::Gen::aud_general sFootStep(Attrib::FindCollection(Attrib::Gen::aud_general::ClassKey(), Attrib::StringToKey("footstep")));
    static Attrib::Gen::aud_clothing sClothing(Attrib::FindCollection(Attrib::Gen::aud_clothing::ClassKey(), Attrib::StringToKey("default")));
    static Attrib::Gen::aud_randomeqtuning sEQ(Attrib::FindCollection(Attrib::Gen::aud_randomeqtuning::ClassKey(), Attrib::StringToKey("default")));
    static GlobalAttributeCollection sCollection = { &sFootStep, &sClothing, &sEQ };
    return sCollection;
}

rw::audio::core::Voice *FootStepSubmixVoiceStandIn()
{
    static int sStandIn;
    return reinterpret_cast<rw::audio::core::Voice *>(&sStandIn);
}

void FootStepUtils::CreateFootStepSubmixVoice(tSplicerFootStep &splice)
{
    // sk83 0x825F3EF0 builds a "FootStep SubMix" voice (not decompiled); Skate 1 has none: the stand-in
    // (sk83_audio_decls.h). Every footstep splice shares the plug-in list { master submix, NULL x 5 }.
    static rw::audio::core::PlugIn *sPlugIns[6];
    sPlugIns[0] = AudioCore::Get().GetMasterSubMix();
    splice.pVoice = FootStepSubmixVoiceStandIn();
    splice.pVoicePlugInPtrs = sPlugIns;
}

void SpliceVoice::CreateVoice(rw::audio::core::PlugIn *pSubMix)
{
    mPlugInStore[0] = pSubMix;
    mpPlugIns = mPlugInStore;
    mpVoice = NULL;
}

SpliceVoice::~SpliceVoice()
{
    delete mpSplice;
    mpSplice = NULL;
}

bool SpliceVoice::IsPlaying()
{
    return mpSplice != NULL && mpSplice->IsPlaying();
}

void SpliceVoice::Update(Splicer::SpliceUpdateParams params, float)
{
    if (mpSplice != NULL)
        mpSplice->Update(params);
}

int SFXObj_OffBoard::MixerOutput(int enumval, Nicotine::DMixIO::DMX_PRESET_TYPE type)
{
    // A mixer preset for this object (none in Skate 1's MixMapSTREET.mxb) wins.
    if (GetDMixOutputPtr() != NULL)
        return GetDMixOutput(enumval, type);

    switch (type)
    {
    case Nicotine::DMixIO::DMX_AZIM:
    {
        // The skater's direction from the listener: SFXObj_Clothing (player object 6) has it as its output 0.
        SndBase *clothing = (m_pStateBase != NULL) ? m_pStateBase->GetSFXObject(6) : NULL;
        return (clothing != NULL) ? clothing->GetDMixOutput(0, Nicotine::DMixIO::DMX_AZIM) : 0;
    }
    case Nicotine::DMixIO::DMX_PITCH:
        return 0x1000;                                   // unity (4.12)
    case Nicotine::DMixIO::DMX_FREQ:
        return (enumval == 5) ? 0 : 25000;               // 4 footstep low pass open, 5 high pass off
    case Nicotine::DMixIO::DMX_DEPTH:
        return 0;
    case Nicotine::DMixIO::DMX_VOL:
    default:
        // 6 footstep wet, 8 step splice wet level, 15 water splash wet level: no wet send; every other volume full.
        return (enumval == 6 || enumval == 8 || enumval == 15) ? 0 : 0x7FFF;
    }
}

} // namespace Audio
} // namespace OB
} // namespace Sk8

// ---- Splicer::Splice on Skate 1's splices (footstepcommon.h) ----------------------------------------------------
namespace Splicer {

namespace {
int VolumeOf(const SpliceUpdateParams &params)
{
    int v = (int)(params.mfVol * 32767.0f);
    return v < 0 ? 0 : (v > 0x7FFF ? 0x7FFF : v);
}
int PitchOf(const SpliceUpdateParams &params)
{
    int p = (int)(params.mfPitch * 4096.0f);   // Skate 1 splice pitch: 4.12
    return p < 0 ? 0 : p;
}
int AzimuthOf(const SpliceUpdateParams &params)
{
    // sk83: degrees (mixer azimuth * 360 / 65535); Skate 1: the mixer's 16-bit angle.
    int a = (int)(params.mfAz * (65535.0f / 360.0f));
    return a & 0xFFFF;
}
} // namespace

void *Splice::operator new(size_t size)
{
    return ::operator new(size);
}

void Splice::operator delete(void *ptr)
{
    ::operator delete(ptr);
}

Splice::Splice(signed char type, int index, rw::audio::core::PlugIn *pSubMix)
{
    int variant = -1;
    mpSplice = ::Mods::OffBoard::Audio::CreateSplice(type, index, pSubMix, &variant);
    if (!gFirstSpliceLogged && mpSplice != NULL)
    {
        gFirstSpliceLogged = true;
        sk8pc::Logf("[offboard] audio: first splice: sk83 bank %d splice 0x%X -> sk83_offboard.bnk splice %d\n", (int)type, index, variant);
    }
}

Splice::~Splice()
{
    delete mpSplice;
    mpSplice = NULL;
}

void Splice::Play(SpliceUpdateParams &params)
{
    if (mpSplice != NULL)
        mpSplice->Play(VolumeOf(params), PitchOf(params), AzimuthOf(params), params.mfSpread);
}

void Splice::Update(SpliceUpdateParams &params)
{
    if (mpSplice != NULL)
        mpSplice->Update(VolumeOf(params), PitchOf(params), AzimuthOf(params), params.mfDelta, params.mfSpread);
}

bool Splice::IsPlaying()
{
    return mpSplice != NULL && mpSplice->IsPlaying();
}

} // namespace Splicer

// ---- sk83 attribute accessors the decomp declares out of line (sk83_audio_attribs.h; keys: e_audio.tsv) ----------
namespace Attrib {
namespace Gen {

#define OB_AUDIO_ATTRIB(CLS, TYPE, NAME, KEY)                              \
    const TYPE &CLS::NAME() const                                          \
    {                                                                      \
        const void *value = GetAttributePointer(KEY, 0);                   \
        if (value == NULL)                                                 \
            value = Attrib::DefaultDataArea(sizeof(TYPE));                 \
        return *static_cast<const TYPE *>(value);                          \
    }

OB_AUDIO_ATTRIB(aud_general, int, Push_Flat_Walk_SmoothConcrete, 0xAB20E146838D7C78ull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Flat_Walk_RoughConcrete, 0x3BBE87D4AD063373ull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Flat_Walk_WoodSolid, 0x4C9EA044EBE2FDF1ull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Flat_Walk_WoodHollow, 0xB7E93C9B41D3623Eull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Flat_Walk_Metal, 0x04B91290FBDC9B0Cull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Flat_Walk_Dirt, 0x2EAB3B3BF179220Eull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Flat_Walk_Grass, 0x87826DD0C10EF899ull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Flat_Sprint_SmoothConcrete, 0xF8DC5242ECDD251Eull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Flat_Sprint_RoughConcrete, 0x2F15A57657F46419ull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Flat_Sprint_WoodSolid, 0x64C5D1568CC230C7ull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Flat_Sprint_WoodHollow, 0xB17DB39AB5D8E2A9ull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Flat_Sprint_Metal, 0x2A4857B6917A6DA5ull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Flat_Sprint_Dirt, 0x0AE1D8B3B204AD4Full)
OB_AUDIO_ATTRIB(aud_general, int, Push_Flat_Sprint_Grass, 0x84DC3A5AC20F8BABull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Up_Walk_SmoothConcrete, 0x834C9CF19DCDF2E9ull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Up_Walk_RoughConcrete, 0x26E85F5365DCA946ull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Up_Walk_WoodSolid, 0x9B5CC5F718BB378Cull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Up_Walk_WoodHollow, 0x8EFD80E6E75E6030ull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Up_Walk_Metal, 0x8B4D0DCD88C69351ull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Up_Walk_Dirt, 0xA41C276785312BBCull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Up_Walk_Grass, 0x0730458A198012BBull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Up_Sprint_SmoothConcrete, 0x8555FF5F7BBC9A91ull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Up_Sprint_RoughConcrete, 0xC73B4B7C3E75036Aull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Up_Sprint_WoodSolid, 0xBAA1E01CC885DDB8ull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Up_Sprint_WoodHollow, 0xFED89B4D0E22EE7Full)
OB_AUDIO_ATTRIB(aud_general, int, Push_Up_Sprint_Metal, 0xE327E0FE1D34B2C9ull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Up_Sprint_Dirt, 0xBD7CC72EED7A1F8Eull)
OB_AUDIO_ATTRIB(aud_general, int, Push_Up_Sprint_Grass, 0x35B79DF4BE6AE58Eull)
OB_AUDIO_ATTRIB(aud_general, int, PushWood_Flat_Walk_WoodSolid, 0x867E209ACD37725Bull)
OB_AUDIO_ATTRIB(aud_general, int, PushWood_Flat_Walk_WoodHollow, 0xCE7AE03E0CCC6177ull)
OB_AUDIO_ATTRIB(aud_general, int, PushWood_Flat_Sprint_WoodSolid, 0x530A7EFC33046E1Eull)
OB_AUDIO_ATTRIB(aud_general, int, PushWood_Flat_Sprint_WoodHollow, 0xA1EF70EAF73E5EF7ull)
OB_AUDIO_ATTRIB(aud_general, int, PushWood_Up_Walk_WoodSolid, 0xB4B42D9375194F70ull)
OB_AUDIO_ATTRIB(aud_general, int, PushWood_Up_Walk_WoodHollow, 0x39A46D66ECDCF93Full)
OB_AUDIO_ATTRIB(aud_general, int, PushWood_Up_Sprint_WoodSolid, 0xCA06A5910C60AB99ull)
OB_AUDIO_ATTRIB(aud_general, int, PushWood_Up_Sprint_WoodHollow, 0x3ACFF1FA0DD42376ull)
OB_AUDIO_ATTRIB(aud_general, int, Step_Grass_Walk_0, 0xA925081B59FD4279ull)
OB_AUDIO_ATTRIB(aud_general, int, Step_Grass_Walk_1, 0xC7474D8E4FF92CD3ull)
OB_AUDIO_ATTRIB(aud_general, int, Step_Grass_Run_0, 0xB99012740033005Full)
OB_AUDIO_ATTRIB(aud_general, int, Step_Grass_Run_1, 0x64262DACFE5A8566ull)
OB_AUDIO_ATTRIB(aud_general, int, Step_Metal_Walk_0, 0x72E9E3D5F10BC458ull)
OB_AUDIO_ATTRIB(aud_general, int, Step_Metal_Walk_1, 0xE939BD390E23B51Dull)
OB_AUDIO_ATTRIB(aud_general, int, Step_Metal_WalkAlt_0, 0xA252ECF250ABC01Dull)
OB_AUDIO_ATTRIB(aud_general, int, Step_Metal_WalkAlt_1, 0xD1A8520741975DFDull)
OB_AUDIO_ATTRIB(aud_general, int, Step_Metal_Run_0, 0x2D4AB518B123DFCCull)
OB_AUDIO_ATTRIB(aud_general, int, Step_Metal_Run_1, 0x07D77C3FB9CA800Eull)
OB_AUDIO_ATTRIB(aud_clothing, int, Hippy_Short_Up, 0xFCBAFB90598F3B83ull)
OB_AUDIO_ATTRIB(aud_clothing, int, Hippy_Short_Down, 0xF0F46BA2D527E511ull)
OB_AUDIO_ATTRIB(aud_clothing, int, Hippy_High_Up, 0x76DE6529A45AC896ull)
OB_AUDIO_ATTRIB(aud_clothing, int, Hippy_High_Down, 0x8AA9F40C9CEABCA6ull)
OB_AUDIO_ATTRIB(aud_material, int, HOM_Soft_L1, 0x137C683BFB506ECAull)
OB_AUDIO_ATTRIB(aud_material, int, HOM_Soft_L3, 0x5432B35224E4B1C1ull)
OB_AUDIO_ATTRIB(aud_material, int, HOM_Medium_L3, 0x3FCBE0407F833721ull)
OB_AUDIO_ATTRIB(aud_splicer, int, Water_Splash_Splice, 0x35D3B06292CDA10Bull)
OB_AUDIO_ATTRIB(aud_splicer, float, Water_Splash_LongTime, 0x9CD13431903E3719ull)
OB_AUDIO_ATTRIB(aud_splicer, int, Water_Splash_Long_Splice, 0xC17485220849574Dull)

#undef OB_AUDIO_ATTRIB

// 0x82633850
void aud_cluster::Change(unsigned __int64 collectionKey)
{
    Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
}

} // namespace Gen
} // namespace Attrib

// ---- the Csis class playercharacter_footstep (sk83_audio_decls.h) ------------------------------------------------
namespace Csis {

namespace {
/// The class in SK83_AEMS_OffBoard.csi (lane F csis_classes.tsv: system CRC 23624, class CRC 19758).
InterfaceId gPlayercharacter_footstepId = { "playercharacter_footstep", 23624, 19758 };
ClassHandle gPlayercharacter_footstepHandle;
} // namespace

// 0x82616558 (generated): stores the values (clamped as the setters clamp them) and creates the instance; as Skate 1's
// generated wrappers, it sets the class handle and retries when the handle was not set yet.
Playercharacter_footstep::Playercharacter_footstep(int common_parms_Volume, int common_parms_Azimuth, int common_parms_Pitch,
                                                   int common_parms_Speed, int common_parms_LowPass, int common_parms_HighPass,
                                                   int common_parms_WetFX, int common_parms_DryFX, int foot_heel, int foot_angle_vel,
                                                   int foot_slide_vel, int initiate_jump, int jump_landed, int foot_impact_speed,
                                                   int player_speed, int shoe_type, int foot_surface, int terrain, int step_vol,
                                                   int fine_grit_vol, int rough_grit_vol, int scuff_vol, int jump_vol, int slide_vol,
                                                   int plugin_chain)
    : mpClass(NULL)
{
    SetCommon_parms_Volume(common_parms_Volume);
    SetCommon_parms_Azimuth(common_parms_Azimuth);
    SetCommon_parms_Pitch(common_parms_Pitch);
    mData.common_parms_Speed = common_parms_Speed;
    SetCommon_parms_LowPass(common_parms_LowPass);
    SetCommon_parms_HighPass(common_parms_HighPass);
    SetCommon_parms_WetFX(common_parms_WetFX);
    SetCommon_parms_DryFX(common_parms_DryFX);
    SetPc_footstep_parms_foot_heel(foot_heel);
    SetPc_footstep_parms_foot_angle_vel(foot_angle_vel);
    SetPc_footstep_parms_foot_slide_vel(foot_slide_vel);
    SetPc_footstep_parms_initiate_jump(initiate_jump);
    SetPc_footstep_parms_jump_landed(jump_landed);
    SetPc_footstep_parms_foot_impact_speed(foot_impact_speed);
    SetPc_footstep_parms_player_speed(player_speed);
    SetPc_footstep_parms_shoe_type(shoe_type);
    SetPc_footstep_parms_foot_surface(foot_surface);
    SetPc_footstep_parms_terrain(terrain);
    SetPc_footstep_volumes_step_vol(step_vol);
    SetPc_footstep_volumes_fine_grit_vol(fine_grit_vol);
    SetPc_footstep_volumes_rough_grit_vol(rough_grit_vol);
    SetPc_footstep_volumes_scuff_vol(scuff_vol);
    SetPc_footstep_volumes_jump_vol(jump_vol);
    SetPc_footstep_volumes_slide_vol(slide_vol);
    mData.plugin_chain = plugin_chain;

    if (Class::CreateInstance(&gPlayercharacter_footstepHandle, &mData, &mpClass) < 0)
    {
        gPlayercharacter_footstepHandle.Set(&gPlayercharacter_footstepId);
        if (Class::CreateInstance(&gPlayercharacter_footstepHandle, &mData, &mpClass) < 0)
        {
            mpClass = NULL;
            static bool sLogged = false;
            if (!sLogged)
            {
                sLogged = true;
                sk8pc::Logf("[offboard] audio: Csis class playercharacter_footstep not found (SK83_AEMS_OffBoard.csi not subscribed?)\n");
            }
        }
    }
}

} // namespace Csis

// ---- hook H19, the bank, and the physics record ---------------------------------------------------------------------
namespace Mods {
namespace OffBoard {

namespace Audio {

int PlayerSFXFlags()
{
    if (!DataLoaded())
        return 0;

    // Registered once; registered again if Skate 1 ever clears its class lists (CSTATEMGR_Base::InitClassLists).
    ::Sk8::Audio::SndBase::TypeInfo *typeInfo = ::Sk8::OB::Audio::SFXObj_OffBoard::GetStaticTypeInfo();
    ::Sk8::Audio::CSTATEMGR_Base::SndBaseList &list = ::Sk8::Audio::CSTATEMGR_Base::m_SFXClassList;
    bool registered = false;
    for (::Sk8::Audio::CSTATEMGR_Base::SndBaseList::iterator it = list.begin(); it != list.end(); ++it)
    {
        if (*it == typeInfo)
        {
            registered = true;
            break;
        }
    }
    if (!registered)
    {
        ::Sk8::Audio::CSTATEMGR_Base::RegisterSFX(typeInfo);
        if (!gRegisteredLogged)
        {
            gRegisteredLogged = true;
            sk8pc::Logf("[offboard] audio: SFXObj_OffBoard registered (ObjectID 0x%X, player object %d, state SFX flag 0x%X)\n",
                        typeInfo->ObjectID, kOffBoardSFXIndex, 1 << kOffBoardSFXIndex);
        }
    }
    return 1 << kOffBoardSFXIndex;
}

bool EnsureBankLoaded()
{
    const bool loaded = LoadBankFiles();
    if (loaded)
        FillMaterialInfo();
    return loaded;
}

void PublishPhysics(::Sk8::Physics::PhysicalPlayerHiLOD &hilod)
{
    if (!DataLoaded())
        return;
    Player *player = FindPlayer(&hilod);
    if (player == NULL)
        return;
    const int slot = (int)(player - Players());
    if (slot < 0 || slot >= kMaxPlayers)
        return;
    PhysicsSide &side = gSides[slot];
    PhysicsRecord &record = gRecords[slot];

    if (side.hilod != &hilod)
    {
        side.hilod = &hilod;
        side.conditioner = ::Sk8::OB::Physics::PhysOutConditioner_Audio();
        side.lastValid = false;
        side.impactSpeed = 1.0f;
    }

    // sk83 PhysOutConditioner_Audio::Update -> UpdateFeet (the OffBoard part; Skate 1's conditioner has none).
    ::Sk8::OB::Physics::PhysOut &view = player->physOut;
    side.conditioner.mPhysOut = &view;
    side.conditioner.UpdateFeet();

    const ::Sk8::OB::Physics::PhysOut_OffBoard &offBoard = player->offBoard;
    const ::Sk8::OB::Physics::PhysOut_Audio &audio = player->audio;
    const rw::math::vpu::Vector3 leftFoot = player->skeleton.mSkeletonFootLeftPos;
    const rw::math::vpu::Vector3 rightFoot = player->skeleton.mSkeletonFootRightPos;
    const float feet[2][3] = { { (float)leftFoot.GetX(), (float)leftFoot.GetY(), (float)leftFoot.GetZ() },
                               { (float)rightFoot.GetX(), (float)rightFoot.GetY(), (float)rightFoot.GetZ() } };

    int state = 0;
    float hips[3] = { 0.0f, 0.0f, 0.0f };
    if (player->s1PhysOut != NULL)
    {
        state = (int)player->s1PhysOut->GetState()->GetPhysicsState();
        const rw::math::vpu::Vector3 &h = player->s1PhysOut->GetSkeleton()->GetSkeletonHipsPos();
        hips[0] = (float)h.GetX();
        hips[1] = (float)h.GetY();
        hips[2] = (float)h.GetZ();
    }
    const bool isOffBoard = IsModState(state);
    const bool leftDown = side.conditioner.mIsLeftFootTouching;
    const bool rightDown = side.conditioner.mIsRightFootTouching;

    // Foot speeds (the sk83 controller's foot slide speeds and foot impact speed come from records lane E could not
    // find; MOD_DESIGN 1.8): horizontal foot speed while the foot is down, vertical speed of the foot that lands.
    float slide[2] = { 0.0f, 0.0f };
    if (side.lastValid)
    {
        const bool down[2] = { leftDown, rightDown };
        const bool justLanded[2] = { audio.mLeftFootJustLanded, audio.mRightFootJustLanded };
        for (int f = 0; f < 2; ++f)
        {
            if (down[f])
                slide[f] = Length2(feet[f][0] - side.lastFoot[f][0], feet[f][2] - side.lastFoot[f][2]) / kPhysicsDt;
            if (justLanded[f])
            {
                float impact = fabsf(feet[f][1] - side.lastFoot[f][1]) / kPhysicsDt * 10.0f;
                side.impactSpeed = impact < 1.0f ? 1.0f : (impact > 99.0f ? 99.0f : impact);
            }
        }
    }
    memcpy(side.lastFoot, feet, sizeof(feet));
    side.lastValid = true;

    // eFootStepTerrain from UpdateFeet's stairs / up / down flags.
    int terrain = ::Sk8::OB::Audio::eFootStep_Flat;
    if (audio.mIsOnStairs && audio.mIsWalkingUp)
        terrain = ::Sk8::OB::Audio::eFootStep_StairUp;
    else if (audio.mIsOnStairs && audio.mIsWalkingDown)
        terrain = ::Sk8::OB::Audio::eFootStep_StairDown;
    else if (audio.mIsWalkingUp)
        terrain = ::Sk8::OB::Audio::eFootStep_InclineUp;
    else if (audio.mIsWalkingDown)
        terrain = ::Sk8::OB::Audio::eFootStep_InclineDown;

    record.seq.fetch_add(1, std::memory_order_acq_rel);
    record.hilod = &hilod;
    memcpy(record.hips, hips, sizeof(hips));
    record.isOffBoard = isOffBoard;
    record.isJump = isOffBoard && state == kState_BipedAir;
    record.isHippyJump = player->ground.mIsHippyJump;
    record.hippyStrength = record.isHippyJump ? 1 : 0;   // eNormalHippy (sk83's UpdateHippyJumpStrength not decompiled)
    record.isHoldingBoard = offBoard.mIsHoldingSkateboard;
    record.leftTouching = isOffBoard && leftDown;
    record.rightTouching = isOffBoard && rightDown;
    record.leftSurfaceID = side.conditioner.mLeftFootSurfaceIDOffBoard;
    record.rightSurfaceID = side.conditioner.mRightFootSurfaceIDOffBoard;
    record.terrain = terrain;
    record.leftSlide = slide[0];
    record.rightSlide = slide[1];
    record.impactSpeed = side.impactSpeed;
    record.seq.fetch_add(1, std::memory_order_acq_rel);
}

bool FillPhysicsView(int skaterID, ::Sk8::OB::Audio::SFXCTL_PlayerPhysics &view)
{
    view.Reset();
    if (!Active())
        return false;

    PresSkater skater;
    if (!GetPresentationSkater(skaterID, skater))
        return false;
    view.mvVelocity = rw::math::vpu::Vector3(skater.vel[0], skater.vel[1], skater.vel[2]);
    view.mPlayerSpeed = skater.speed;

    // The record of the player at the presentation skater's hips (presentation and physics see the same skaters;
    // the presentation index is not the physics player id).
    const float kMaxDistanceSq = 2.0f * 2.0f;
    int best = -1;
    float bestDistanceSq = kMaxDistanceSq;
    PhysicsRecord copy;
    Player *players = Players();
    for (int i = 0; i < kMaxPlayers; ++i)
    {
        if (!players[i].used || gRecords[i].hilod == NULL || gRecords[i].hilod != players[i].hilod)
            continue;
        const float dx = gRecords[i].hips[0] - skater.pos[0];
        const float dy = gRecords[i].hips[1] - skater.pos[1];
        const float dz = gRecords[i].hips[2] - skater.pos[2];
        const float distanceSq = dx * dx + dy * dy + dz * dz;
        if (distanceSq < bestDistanceSq)
        {
            best = i;
            bestDistanceSq = distanceSq;
        }
    }
    if (best < 0)
        return false;

    // A consistent copy (the physics may be publishing).
    const PhysicsRecord &record = gRecords[best];
    bool consistent = false;
    for (int attempt = 0; attempt < 4 && !consistent; ++attempt)
    {
        const unsigned int before = record.seq.load(std::memory_order_acquire);
        if ((before & 1u) != 0)
            continue;
        copy.isOffBoard = record.isOffBoard;
        copy.isJump = record.isJump;
        copy.isHippyJump = record.isHippyJump;
        copy.isHoldingBoard = record.isHoldingBoard;
        copy.leftTouching = record.leftTouching;
        copy.rightTouching = record.rightTouching;
        copy.leftSurfaceID = record.leftSurfaceID;
        copy.rightSurfaceID = record.rightSurfaceID;
        copy.terrain = record.terrain;
        copy.hippyStrength = record.hippyStrength;
        copy.leftSlide = record.leftSlide;
        copy.rightSlide = record.rightSlide;
        copy.impactSpeed = record.impactSpeed;
        consistent = record.seq.load(std::memory_order_acquire) == before;
    }
    if (!consistent)
        return false;

    view.mIsOffBoard = copy.isOffBoard;
    view.mIsJump = copy.isJump;
    view.mIsHippyJump = copy.isHippyJump;
    view.mHippyJumpStrength = copy.hippyStrength;
    view.mIsHoldingBoard = copy.isHoldingBoard;
    view.mLeftFootTouchingOffBoard = copy.leftTouching;
    view.mRightFootTouchingOffBoard = copy.rightTouching;
    view.mLeftFootSurfaceIDOffBoard = copy.leftSurfaceID;
    view.mRightFootSurfaceIDOffBoard = copy.rightSurfaceID;
    view.mLeftFootOffBoardSurface = Sk83MaterialOfSurface(copy.leftSurfaceID);
    view.mRightFootOffBoardSurface = Sk83MaterialOfSurface(copy.rightSurfaceID);
    view.mTerrain = copy.terrain;
    view.mLeftFootSlideWorldSpeed = copy.leftSlide;
    view.mRightFootSlideWorldSpeed = copy.rightSlide;
    view.mFootImpactSpeed = copy.impactSpeed;

    if (!gFirstFootstepLogged && (copy.leftTouching || copy.rightTouching))
    {
        gFirstFootstepLogged = true;
        sk8pc::Logf("[offboard] audio: first footstep (skater %d%s, %s foot, surface 0x%04X -> material %d, terrain %d, speed %.2f)\n",
                    skaterID, skater.local ? " local" : "", copy.leftTouching ? "left" : "right",
                    copy.leftTouching ? copy.leftSurfaceID : copy.rightSurfaceID,
                    copy.leftTouching ? view.mLeftFootOffBoardSurface : view.mRightFootOffBoardSurface, copy.terrain, skater.speed);
    }
    return true;
}

} // namespace Audio

// H19 (statemgr_player.cpp, CSTATEMGR_Player::EnterGamePlay): the extra player-state SFX object flag.
int PlayerSFXFlags()
{
    return Audio::PlayerSFXFlags();
}

} // namespace OffBoard
} // namespace Mods

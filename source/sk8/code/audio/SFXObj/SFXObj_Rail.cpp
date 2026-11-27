// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_Rail: the grind sounds of a player: one Csis grind sound while the board grinds a
/// rail or ledge (a second one for the other truck in a 50-50), set from the grind type, the grind
/// surface's material, the board speed and the mixer outputs.

#include "sfxobj_rail.hpp"

#include <new>

#include "EASTL/algorithm.h"
#include "audio/audioassetmanager.h"
#include "audio/audiosystem.h"
#include "audio/SFXCTL/sfxctl_physics.hpp"
#include "audio/sk8_aems_skateboard.h"
#include "audio/States/state_player.hpp"
#include "juice/juicehookmanager.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<AudioAssetManager, DynamicMemorySingletonTypeTraits<AudioAssetManager> > AudioAssetManagerSingleton;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;

enum
{
    // Mixer inputs and outputs of the rail preset.
    kRailMixInGrinding = 0,             ///< the board grinds
    kRailMixInGrindExit = 1,            ///< the board left the rail this frame
    kRailMixOutAzimuth = 0,
    kRailMixOutVolume = 1,              ///< grind volume (scaled by the surface's RailVol)
    kRailMixOutPitch = 2,
    kRailMixOutLowPass = 3,
    kRailMixOutHighPass = 4,
    kRailMixOutWetVolume = 5,
    kRailMixOutFlangeWet = 6,           ///< flange effect level (local skater only)

    // Csis grind sound parameters.
    kRailFullLevel = 0x7FFF,
    kRailLowPassOpen = 25000,           ///< open low-pass filter (Hz)
    kRailFullLoad = 1024,
    kRailSpeedScale = 10000,            ///< the speed parameter runs 0..10000

    kRailDebugUseGame = -1              ///< Debug_GrindType / Debug_RailType value: no override, use the game's
};

/// The default collection of aud_rails.
#define SFXOBJ_RAIL_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

static cVarBoolRef kShowGrindSurface("Audio_Debug", "kShowGrindSurface", "Show Grind Surface Mapping", false, NULL);

SndBase::TypeInfo SFXObj_Rail::s_TypeInfo = { 65584, "SFXObj_Rail", &SndBase::s_TypeInfo, SFXObj_Rail::CreateObject };

// 0x82915BD0
SndBase::TypeInfo *SFXObj_Rail::GetTypeInfo() const
{
    return &SFXObj_Rail::s_TypeInfo;
}

// 0x82915BE0
const char *SFXObj_Rail::GetTypeName() const
{
    return SFXObj_Rail::s_TypeInfo.typeName;
}

/**
  \brief Creates a rail sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x8294E080
SndBase *SFXObj_Rail::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_Rail *rail = new (kMemCategory_Audio, "SFXObj_Rail", EA::Allocator::MEM_PERM) SFXObj_Rail;
        if (rail != NULL)
            return rail;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_Rail), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_Rail;
    }

    return NULL;
}

static cVarBoolRef kNoRailWhenUntagged("Audio_Debug", "kNoRailWhenUntagged", "No Rail Sounds When Not Tagged", false, NULL);

/**
  \brief Selects the default rail attributes and loads the grind bank.
*/
// 0x82931BD0
SFXObj_Rail::SFXObj_Rail()
    : mpPlayerState(NULL),
      mCurrentGrindType(Sk8::Physics::GRIND_TYPE_NONE)
{
    mpRailSound[0] = NULL;
    mpRailSound[1] = NULL;
    mRailsAttrib.Change(SFXOBJ_RAIL_COLLECTION_DEFAULT);
    AudioAssetManagerSingleton::Get().SyncLoad("GRINDS.abk", eBankID_Rail, 0, eAssetType_AEMSBank, 0);
}

/**
  \brief Stops the grind sounds and unloads the grind bank.
*/
// 0x82931CF8
SFXObj_Rail::~SFXObj_Rail()
{
    Destroy();
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Rail, 0);
}

/**
  \brief Stops and frees both grind sounds.
*/
// 0x82925EA8
void SFXObj_Rail::Destroy()
{
    for (int i = 0; i < 2; ++i)
    {
        if (mpRailSound[i] != NULL)
        {
            delete mpRailSound[i];
            mpRailSound[i] = NULL;
        }
    }
}

// 0x82915C70
void SFXObj_Rail::Detach()
{
    Destroy();
}

// 0x82915C88
int SFXObj_Rail::GetController(int Index)
{
    return (Index == 0) ? 0 : -1;
}

/**
  \brief Takes psfxctl as the player physics controller when it is controller 0.
*/
// 0x82915C98
void SFXObj_Rail::AttachController(SFXCTL *psfxctl)
{
    if (psfxctl->GetSFX_ID() == 0)
        mpPhysicsCtrl = static_cast<SFXCTL_PlayerPhysics *>(psfxctl);
}

/**
  \brief Switches the mixer output on and selects the first collection of the flange attributes.
*/
// 0x82925F18
void SFXObj_Rail::InitSFX()
{
    SndBase::InitSFX();
    mFlangeClass = Attrib::Database::Get().GetClass(Attrib::Gen::aud_flange::ClassKey());
    mFlangeKey = mFlangeClass->GetFirstCollection();
    mFlangeAttrib.Change(mFlangeKey);
}

// 0x82915CB8
void SFXObj_Rail::SetupSFX(CSTATE_Base *StateBase)
{
    SndBase::SetupSFX(StateBase);
    mpPlayerState = static_cast<CSTATE_Player *>(m_pStateBase);
}

/**
  \brief The mixer's azimuth output enumval, or 0 (straight ahead) when the player state does not use
         the mixer values.
*/
// 0x82915D00
int SFXObj_Rail::GetAzimuthFromMixer(int enumval)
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
// 0x82915D88
int SFXObj_Rail::GetPitchFromMixer(int enumval)
{
    if (mpPlayerState == NULL)
        return 0;

    if (mpPlayerState->UseMixerValues())
        return GetDMixOutput(enumval, Nicotine::DMixIO::DMX_PITCH);

    return 4096;
}

/**
  \brief Tells the mixer whether the board grinds, starts the grind sound(s) when a grind begins and
         stops them when it ends.
  \param t  Time since the last update (unused).
*/
// 0x8294E1D0
void SFXObj_Rail::UpdateParams(float t)
{
    if (mpPhysicsCtrl->IsRailGrind())
        SetDMIX_Input(kRailMixInGrinding, kDMixInputMax);
    else
        SetDMIX_Input(kRailMixInGrinding, 0);

    if (mpPhysicsCtrl->WasRailGrind() && !mpPhysicsCtrl->IsRailGrind())
        SetDMIX_Input(kRailMixInGrindExit, kDMixInputMax);
    else
        SetDMIX_Input(kRailMixInGrindExit, 0);

    if (mpRailSound[0] == NULL)
    {
        if (!mpPhysicsCtrl->IsRailGrind())
            return;

        // Board speed above 0.5 m/s against the attribute's maximum (km/h).
        int speed = (int)(eastl::min_alt(1.0f, eastl::max_alt(0.0f, (mpPhysicsCtrl->GetBoardSpeed() - 0.5f) / mRailsAttrib.MaxSpeed() * 3.6f)) * kRailSpeedScale);

        int surface = mRailsAttrib.Debug_RailType();
        if (surface == kRailDebugUseGame)
            surface = GetSurfaceType(mpPhysicsCtrl->GetGrindType());

        // No grind sound on untagged geometry when kNoRailWhenUntagged is set.
        if (surface == eGrindMaterial_Untagged)
            return;

        Sk8::Physics::eGrindType grindType = (Sk8::Physics::eGrindType)mRailsAttrib.Debug_GrindType();
        if (grindType == kRailDebugUseGame)
            grindType = mpPhysicsCtrl->GetGrindType();
        mCurrentGrindType = grindType;

        int parts = CalcPartsFromType(grindType);
        int sweetenerVolume = GetSweetenerVolume(surface, parts);
        int enterVolume = GetEnterVolume(surface, parts);
        int exitVolume = GetExitVolume(surface, parts);

        int localSkater = 0;
        int flangeWet = 0;
        if (static_cast<const CSTATE_Player *>(m_pStateBase)->IsLocalSkater())
        {
            localSkater = 1;
            flangeWet = GetDMixOutput(kRailMixOutFlangeWet, Nicotine::DMixIO::DMX_VOL);
        }

        mpRailSound[0] = new Csis::Class_grind(0, kRailFullLevel, 0, 0, 0, kRailLowPassOpen, 0, speed, kRailFullLoad, surface, parts,
                                               sweetenerVolume, enterVolume, exitVolume, localSkater, flangeWet);
        char name[128];
        rw::core::stdc::Snprintf(name, sizeof(name), "Grind. Parts = %d Surface = %d", parts, surface);
        JuiceHookManagerSingleton::Get().SfxLogging(name);

        // A 50-50 grinds on both trucks: a second sound for the other truck.
        if (grindType == Sk8::Physics::GRIND_TYPE_5050)
        {
            sweetenerVolume = GetSweetenerVolume(surface, 1);
            enterVolume = GetEnterVolume(surface, 1);
            exitVolume = GetExitVolume(surface, 1);

            mpRailSound[1] = new Csis::Class_grind(0, kRailFullLevel, 0, 0, 0, kRailLowPassOpen, 0, speed, kRailFullLoad, surface, 1,
                                                   sweetenerVolume, enterVolume, exitVolume, localSkater, flangeWet);
            char name5050[128];
            rw::core::stdc::Snprintf(name5050, sizeof(name5050), "Grind. Parts = %d Surface = %d", 1, surface);
            JuiceHookManagerSingleton::Get().SfxLogging(name5050);
        }
    }
    else if (!mpPhysicsCtrl->IsRailGrind())
    {
        // The grind ended.
        for (int i = 0; i < 2; ++i)
        {
            if (mpRailSound[i] != NULL)
            {
                delete mpRailSound[i];
                mpRailSound[i] = NULL;
            }
        }

        mCurrentGrindType = Sk8::Physics::GRIND_TYPE_NONE;
    }
}

/**
  \brief The grind sound's parts parameter for a grind type: 0 for the board slides (board, tail/nose
         slide, backside slash), 2 for the truck grinds.
*/
// 0x82915E18
int SFXObj_Rail::CalcPartsFromType(Sk8::Physics::eGrindType type)
{
    int parts = 2;
    if (type == Sk8::Physics::GRIND_TYPE_BOARDSLIDE || type == Sk8::Physics::GRIND_TYPE_TIPSLIDE || type == Sk8::Physics::GRIND_TYPE_BACKSLASH)
        parts = 0;
    return parts;
}

/**
  \brief The grind volume scale of a surface for a parts value (RailVol0..2), 1 for other parts.
  \param surface  Grind material; clamped to the last entry of the table.
  \param parts    Parts parameter of the grind sound (0..2).
*/
// 0x82915E48
float SFXObj_Rail::GetRailVolumeMultiplier(int surface, int parts)
{
    int maxSurface = mRailsAttrib.Num_RailVol0();
    if (surface >= maxSurface)
        surface = maxSurface - 1;

#line 269
    XCORE_ASSERT(mRailsAttrib.Num_RailVol0() == mRailsAttrib.Num_RailVol1());
    XCORE_ASSERT(mRailsAttrib.Num_RailVol0() == mRailsAttrib.Num_RailVol2());

    float volume = 1.0f;
    switch (parts)
    {
        case 0:
            volume = mRailsAttrib.RailVol0(surface);
            break;
        case 1:
            volume = mRailsAttrib.RailVol1(surface);
            break;
        case 2:
            volume = mRailsAttrib.RailVol2(surface);
            break;
    }

    return volume;
}

/**
  \brief The sweetener volume (0..32767) of a surface for a parts value (SweetenerVol0..2), full for
         other parts.
*/
// 0x82916098
int SFXObj_Rail::GetSweetenerVolume(int surface, int parts)
{
    int maxSurface = mRailsAttrib.Num_SweetenerVol0();
    if (surface >= maxSurface)
        surface = maxSurface - 1;

#line 297
    XCORE_ASSERT(mRailsAttrib.Num_SweetenerVol0() == mRailsAttrib.Num_SweetenerVol1());
    XCORE_ASSERT(mRailsAttrib.Num_SweetenerVol0() == mRailsAttrib.Num_SweetenerVol2());

    float volume = 1.0f;
    switch (parts)
    {
        case 0:
            volume = mRailsAttrib.SweetenerVol0(surface);
            break;
        case 1:
            volume = mRailsAttrib.SweetenerVol1(surface);
            break;
        case 2:
            volume = mRailsAttrib.SweetenerVol2(surface);
            break;
    }

    return (int)(volume * 32767.0f);
}

/**
  \brief The grind-enter volume (0..32767) of a surface for a parts value (EnterVol0..2), full for
         other parts.
*/
// 0x82916308
int SFXObj_Rail::GetEnterVolume(int surface, int parts)
{
    int maxSurface = mRailsAttrib.Num_EnterVol0();
    if (surface >= maxSurface)
        surface = maxSurface - 1;

#line 327
    XCORE_ASSERT(mRailsAttrib.Num_EnterVol0() == mRailsAttrib.Num_EnterVol1());
    XCORE_ASSERT(mRailsAttrib.Num_EnterVol0() == mRailsAttrib.Num_EnterVol2());

    float volume = 1.0f;
    switch (parts)
    {
        case 0:
            volume = mRailsAttrib.EnterVol0(surface);
            break;
        case 1:
            volume = mRailsAttrib.EnterVol1(surface);
            break;
        case 2:
            volume = mRailsAttrib.EnterVol2(surface);
            break;
    }

    return (int)(volume * 32767.0f);
}

/**
  \brief The grind-exit volume (0..32767) of a surface for a parts value (ExitVol0..2), full for other
         parts.
*/
// 0x82916578
int SFXObj_Rail::GetExitVolume(int surface, int parts)
{
    int maxSurface = mRailsAttrib.Num_ExitVol0();
    if (surface >= maxSurface)
        surface = maxSurface - 1;

#line 357
    XCORE_ASSERT(mRailsAttrib.Num_ExitVol0() == mRailsAttrib.Num_ExitVol1());
    XCORE_ASSERT(mRailsAttrib.Num_ExitVol0() == mRailsAttrib.Num_ExitVol2());

    float volume = 1.0f;
    switch (parts)
    {
        case 0:
            volume = mRailsAttrib.ExitVol0(surface);
            break;
        case 1:
            volume = mRailsAttrib.ExitVol1(surface);
            break;
        case 2:
            volume = mRailsAttrib.ExitVol2(surface);
            break;
    }

    return (int)(volume * 32767.0f);
}

/**
  \brief Follows grind type changes while grinding (adds or drops the 50-50 sound) and sends the
         speed, mixer levels, filters, azimuth and pitch to the grind sounds.
*/
// 0x8294EA40
void SFXObj_Rail::ProcessUpdate()
{
    if (!mpPhysicsCtrl->IsRailGrind() || mpRailSound[0] == NULL)
        return;

    Sk8::Physics::eGrindType grindType = (Sk8::Physics::eGrindType)mRailsAttrib.Debug_GrindType();
    if (grindType == kRailDebugUseGame)
        grindType = mpPhysicsCtrl->GetGrindType();

    int parts = CalcPartsFromType(grindType);

    if (grindType != mCurrentGrindType)
    {
        if (grindType == Sk8::Physics::GRIND_TYPE_5050)
        {
            // Switched into a 50-50: add the second truck's sound.
            if (mpRailSound[1] == NULL)
            {
                int surface = mRailsAttrib.Debug_RailType();
                if (surface == kRailDebugUseGame)
                    surface = GetSurfaceType(mpPhysicsCtrl->GetGrindType());

                int sweetenerVolume = GetSweetenerVolume(surface, 1);
                int enterVolume = GetEnterVolume(surface, 1);
                int exitVolume = GetExitVolume(surface, 1);
                int speed = (int)(eastl::min_alt(1.0f, eastl::max_alt(0.0f, (mpPhysicsCtrl->GetBoardSpeed() - 0.5f) / mRailsAttrib.MaxSpeed() * 3.6f)) * kRailSpeedScale);

                int localSkater = 0;
                int flangeWet = 0;
                if (static_cast<const CSTATE_Player *>(m_pStateBase)->IsLocalSkater())
                {
                    localSkater = 1;
                    flangeWet = GetDMixOutput(kRailMixOutFlangeWet, Nicotine::DMixIO::DMX_VOL);
                }

                mpRailSound[1] = new Csis::Class_grind(0, kRailFullLevel, 0, 0, 0, kRailLowPassOpen, 0, speed, kRailFullLoad, surface, 1,
                                                       sweetenerVolume, enterVolume, exitVolume, localSkater, flangeWet);
                char name[128];
                rw::core::stdc::Snprintf(name, sizeof(name), "Grind. Parts = 1 Surface = %d", surface);
                JuiceHookManagerSingleton::Get().SfxLogging(name);
            }
        }
        else if (mCurrentGrindType == Sk8::Physics::GRIND_TYPE_5050 && mpRailSound[1] != NULL)
        {
            // Switched out of a 50-50: drop the second truck's sound.
            delete mpRailSound[1];
            mpRailSound[1] = NULL;
        }

        mCurrentGrindType = grindType;
    }

    int speed = (int)(eastl::min_alt(1.0f, eastl::max_alt(0.0f, (mpPhysicsCtrl->GetBoardSpeed() - 0.5f) / mRailsAttrib.MaxSpeed() * 3.6f)) * kRailSpeedScale);

    int surface = mRailsAttrib.Debug_RailType();
    if (surface == kRailDebugUseGame)
        surface = GetSurfaceType(mpPhysicsCtrl->GetGrindType());

    float railMult = GetRailVolumeMultiplier(surface, parts);
    int railVolume = (int)((float)GetDMixOutput(kRailMixOutVolume, Nicotine::DMixIO::DMX_VOL) * railMult);
    int azimuth = GetAzimuthFromMixer(kRailMixOutAzimuth);
    int pitch = GetPitchFromMixer(kRailMixOutPitch);

    for (int i = 0; i < 2; ++i)
    {
        if (mpRailSound[i] == NULL)
            continue;

        mpRailSound[i]->SetSpeed(speed);
        mpRailSound[i]->SetVolume(kRailFullLevel);
        mpRailSound[i]->SetDry(railVolume);
        mpRailSound[i]->SetWet(GetDMixOutput(kRailMixOutWetVolume, Nicotine::DMixIO::DMX_VOL));

        int flangeWet = 0;
        if (static_cast<const CSTATE_Player *>(m_pStateBase)->IsLocalSkater())
            flangeWet = GetDMixOutput(kRailMixOutFlangeWet, Nicotine::DMixIO::DMX_VOL);
        mpRailSound[i]->SetFlange_Wet(flangeWet);

        int lowPass = GetDMixOutput(kRailMixOutLowPass, Nicotine::DMixIO::DMX_FREQ);
        int highPass = GetDMixOutput(kRailMixOutHighPass, Nicotine::DMixIO::DMX_FREQ);
        mpRailSound[i]->SetLowPass(lowPass);
        mpRailSound[i]->SetHighPass(highPass);
        mpRailSound[i]->SetAzimuth(azimuth);
        mpRailSound[i]->SetPitch(pitch);

        // The second sound is the other truck of a 50-50.
        if (i == 0)
            mpRailSound[0]->SetParts(parts);
        else
            mpRailSound[i]->SetParts(grindType == Sk8::Physics::GRIND_TYPE_5050 ? 1 : 0);

        mpRailSound[i]->CommitMemberData();
    }
}

/**
  \brief The grind material of the rail being ground, from the physics' audio material (printing the
         mapping when kShowGrindSurface is set). Untagged geometry gives eGrindMaterial_Untagged when
         kNoRailWhenUntagged is set, else eGrindMaterial_Rail1.
  \param grindType  Grind type (unused).
*/
// 0x82931DC0
eGrindMaterial SFXObj_Rail::GetSurfaceType(Sk8::Physics::eGrindType grindType)
{
    eAudioMaterialTypes material = mpPhysicsCtrl->GetGrindMaterial();

    if (material == eAudioMaterialType_Max)
    {
        if (kNoRailWhenUntagged)
        {
            if (kShowGrindSurface)
            {
#line 540
                XCORE_PRINT("AudioSFX", "[SFX] overriden: From eAudioMaterialType_Max to eGrindMaterial_Untagged\n");
            }

            return eGrindMaterial_Untagged;
        }
        else
        {
            if (kShowGrindSurface)
            {
#line 550
                XCORE_PRINT("AudioSFX", "[SFX] overriden: From eAudioMaterialType_Max to eGrindMaterial_Rail1\n");
            }

            return eGrindMaterial_Rail1;
        }
    }

    eGrindMaterial grindMaterial = AudioSystemSingleton::Get().GetGrindMaterial(material);

    if (kShowGrindSurface)
    {
        switch (grindMaterial)
        {
            case eGrindMaterial_RoughConcrete:
#line 565
                XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to eGrindMaterial_RoughConcrete\n", material);
                break;
            case eGrindMaterial_SmoothConcrete:
#line 568
                XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to eGrindMaterial_SmoothConcrete\n", material);
                break;
            case eGrindMaterial_RoughWood:
#line 571
                XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to eGrindMaterial_RoughWood\n", material);
                break;
            case eGrindMaterial_SmoothWood:
#line 574
                XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to eGrindMaterial_SmoothWood\n", material);
                break;
            case eGrindMaterial_Rail1:
#line 577
                XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to eGrindMaterial_Rail1\n", material);
                break;
            case eGrindMaterial_Rail2:
#line 580
                XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to eGrindMaterial_Rail2\n", material);
                break;
            case eGrindMaterial_Rail3:
#line 583
                XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to eGrindMaterial_Rail3\n", material);
                break;
            case eGrindMaterial_Rail4:
#line 586
                XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to eGrindMaterial_Rail4\n", material);
                break;
            case eGrindMaterial_Coping:
#line 589
                XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to eGrindMaterial_Coping\n", material);
                break;
            case eGrindMaterial_Car:
#line 592
                XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to eGrindMaterial_Car\n", material);
                break;
            case eGrindMaterial_Plastic:
#line 595
                XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to eGrindMaterial_Plastic\n", material);
                break;
            case eGrindMaterial_BraidedBnch:
#line 598
                XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to eGrindMaterial_BraidedBnch\n", material);
                break;
            case eGrindMaterial_PerforatedBnch:
#line 601
                XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to eGrindMaterial_PerforatedBnch\n", material);
                break;
            case eGrindMaterial_Rail5:
#line 604
                XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to eGrindMaterial_Rail5\n", material);
                break;
            case eGrindMaterial_Untagged:
#line 607
                XCORE_PRINT("AudioSFX", "[SFX] mapped: From MaterialType: %d, to eGrindMaterial_Untagged\n", material);
                break;
        }
    }

    return grindMaterial;
}

} // namespace Audio
} // namespace Sk8

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Input::RumbleDataMapper: picks the controller rumble of the surface a skater rides, brakes or
/// grinds on from the rumble attributes, with debug overrides of the surface.

#include "RumbleDataMapper.h"

#include "audio/audiosystem.h"
#include "debug/debugoverlay.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/colour.h"

namespace Sk8 {
namespace Input {

/// Debug: force the surfaces below (kUseSurfaceOverrides) and print the surface picked (kSurfaceDebug).
#line 25
static cVarBoolRef kUseSurfaceOverrides("Input_Hardware_Vibrataion", "kUseSurfaceOverrides", "Surface - Use Overrides", false, NULL);
static cVarBoolRef kSurfaceDebug("Input_Hardware_Vibrataion", "kSurfaceDebug", "Surface Debug", false, NULL);

/// The surfaces forced while kUseSurfaceOverrides is on.
static cVarEnumRef kAudioSurfaceOverride("Input_Hardware_Vibrataion", "kAudioSurfaceOverride", "Surface - Ground Override", 0, "Audio::eSurfaceType_Plywood,Audio::eSurfaceType_RoughAsphalt,Audio::eSurfaceType_RoughConcrete,Audio::eSurfaceType_S" "moothAsphalt,Audio::eSurfaceType_SmoothConcrete,Audio::eSurfaceType_WoodRamp,Audio::eSurfaceType_Aggregate,Audio::eS" "urfaceType_Grass,Audio::eSurfaceType_Dirt,Audio::eSurfaceType_Metal,Audio::eSurfaceType_Manhole,Audio::eSurfaceType_" "Drain,Audio::eSurfaceType_Grate,", NULL);



static cVarEnumRef kPhysSurfaceOverride("Input_Hardware_Vibrataion", "kPhysSurfaceOverride", "Surface - Physics Override", 0, "pegasus::ePhysicsSurfaceType_Undefined,pegasus::ePhysicsSurfaceType_Smooth,pegasus::ePhysicsSurfaceType_Rough,pegasu" "s::ePhysicsSurfaceType_Slow,pegasus::ePhysicsSurfaceType_Slippery,pegasus::ePhysicsSurfaceType_VerySlow,pegasus::ePh" "ysicsSurfaceType_Unrideable,pegasus::ePhysicsSurfaceType_DoNotAlign,", NULL);



static cVarEnumRef kGrindSurfaceOverride("Input_Hardware_Vibrataion", "kGrindSurfaceOverride", "Surface - Grind Override", 14, "Audio::eGrindMaterial_RoughConcrete,Audio::eGrindMaterial_SmoothConcrete,Audio::eGrindMaterial_RoughWood,Audio::eGri" "ndMaterial_SmoothWood,Audio::eGrindMaterial_Rail1,Audio::eGrindMaterial_Rail2,Audio::eGrindMaterial_Rail3,Audio::eGr" "indMaterial_Rail4,Audio::eGrindMaterial_Coping,Audio::eGrindMaterial_Car,Audio::eGrindMaterial_Plastic,Audio::eGrind" "Material_BraidedBnch,Audio::eGrindMaterial_PerforatedBnch,Audio::eGrindMaterial_Rail5,Audio::eGrindMaterial_Untagged,", NULL);

/**
  \brief Loads the rumble attributes of each situation and the audio surface mapping.
*/
// 0x82A41D58
RumbleDataMapper::RumbleDataMapper()
#line 41
{
    sfxMapping.Change(0xD7EDBD362D7D2152ull);       // Attrib::StringToKey("default")
    grindTruckAtts.Change(0xDE26798A96F231F5ull);   // Attrib::StringToKey("grind_truck")
    grindDeckAtts.Change(0xECE8CC428D618BA7ull);    // Attrib::StringToKey("grind_deck")
    brakeFootAtts.Change(0x80E6E3876FF2B7B9ull);    // Attrib::StringToKey("brake_foot")
    brakeDeckAtts.Change(0x167232F0D4E6FF82ull);    // Attrib::StringToKey("brake_deck")
    ridingAtts.Change(0x7533D5640156C19Aull);       // Attrib::StringToKey("riding")
}

// 0x82A3D048
RumbleDataMapper::~RumbleDataMapper()
#line 51
{
}

/// One case of the surface switches below: the surface's name (for kSurfaceDebug) and its rumble attribute.
#define RUMBLE_SURFACE_CASE(surface, attribute) \
    case surface: \
        surfaceName = #attribute; \
        rumbleInfo = rumbleAttributes.attribute(); \
        break;

/**
  \brief The rumble of an audio surface: the rumble attribute of its rolling material.
  \param rumbleAttributes  The rumble attributes of the situation (riding, braking).
  \param surfaceType       The audio surface type.
  \return                  The rumble; zero for an undefined surface or one without rumble.
*/
// 0x82A45FB0
tRumbleInfo RumbleDataMapper::GetAudioSurfaceRumble(const Attrib::Gen::rumble &rumbleAttributes, pegasus::tAudioSurfaceType surfaceType) const
#line 55
{
    tRumbleInfo rumbleInfo(0.0f, 0.0f, 0.0f);
    const char *surfaceName = NULL;
    if (surfaceType != pegasus::eAudioSurfaceType_Undefined)
    {
        Sk8::Audio::eSurfaceTypes rollingMaterial = GetRollingMaterial(SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> >::Get().GetAudioMaterial(surfaceType));

        if (kUseSurfaceOverrides)
            rollingMaterial = static_cast<Sk8::Audio::eSurfaceTypes>(static_cast<int>(kAudioSurfaceOverride));

        switch (rollingMaterial)
        {
            RUMBLE_SURFACE_CASE(Sk8::Audio::eSurfaceType_Plywood, audio_plywood)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eSurfaceType_RoughAsphalt, audio_roughasphalt)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eSurfaceType_RoughConcrete, audio_roughconcrete)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eSurfaceType_SmoothAsphalt, audio_smoothasphalt)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eSurfaceType_SmoothConcrete, audio_smoothconcrete)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eSurfaceType_WoodRamp, audio_woodramp)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eSurfaceType_Aggregate, audio_aggregate)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eSurfaceType_Grass, audio_grass)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eSurfaceType_Dirt, audio_dirt)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eSurfaceType_Metal, audio_metal)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eSurfaceType_Manhole, audio_manhole)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eSurfaceType_Drain, audio_drain)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eSurfaceType_Grate, audio_grate)
            default:
                break;
        }
    }
    else
    {
        surfaceName = "Undefined";
    }

    if (kSurfaceDebug
        && surfaceName != NULL)
    {
        SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get().DrawText2D(380, 620, xcore::tRGBA::kRed, true, "%s", surfaceName);
    }

    return rumbleInfo;
}

/**
  \brief The rumble of a physics surface type.
  \param rumbleAttributes  The rumble attributes of the situation (riding, braking).
  \param surfaceType       The physics surface type.
  \return                  The rumble; zero for a surface without rumble.
*/
// 0x82A46438
tRumbleInfo RumbleDataMapper::GetPhysSurfaceRumble(const Attrib::Gen::rumble &rumbleAttributes, pegasus::tPhysicsSurfaceType surfaceType) const
#line 112
{
    tRumbleInfo rumbleInfo(0.0f, 0.0f, 0.0f);
    const char *surfaceName = NULL;

    if (kUseSurfaceOverrides)
        surfaceType = static_cast<pegasus::tPhysicsSurfaceType>(static_cast<int>(kPhysSurfaceOverride));

    switch (surfaceType)
    {
        RUMBLE_SURFACE_CASE(pegasus::ePhysicsSurfaceType_Undefined, physics_undefined)
        RUMBLE_SURFACE_CASE(pegasus::ePhysicsSurfaceType_Smooth, physics_smooth)
        RUMBLE_SURFACE_CASE(pegasus::ePhysicsSurfaceType_Rough, physics_rough)
        RUMBLE_SURFACE_CASE(pegasus::ePhysicsSurfaceType_Slow, physics_slow)
        RUMBLE_SURFACE_CASE(pegasus::ePhysicsSurfaceType_Slippery, physics_slippery)
        RUMBLE_SURFACE_CASE(pegasus::ePhysicsSurfaceType_VerySlow, physics_veryslow)
        RUMBLE_SURFACE_CASE(pegasus::ePhysicsSurfaceType_Unrideable, physics_unrideable)
        RUMBLE_SURFACE_CASE(pegasus::ePhysicsSurfaceType_DoNotAlign, physics_donotalign)
        default:
            break;
    }

    if (kSurfaceDebug
        && surfaceName != NULL)
    {
        SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get().DrawText2D(380, 620, xcore::tRGBA::kRed, true, "%s", surfaceName);
    }

    return rumbleInfo;
}

/**
  \brief The rumble of grinding on an audio surface: the rumble attribute of its grind material. An
         undefined surface grinds as untagged.
  \param rumbleAttributes  The rumble attributes of the situation (grinding on the trucks or the deck).
  \param surfaceType       The audio surface type.
  \return                  The rumble.
*/
// 0x82A46660
tRumbleInfo RumbleDataMapper::GetGrindSurfaceRumble(const Attrib::Gen::rumble &rumbleAttributes, pegasus::tAudioSurfaceType surfaceType) const



{
    tRumbleInfo rumbleInfo(0.0f, 0.0f, 0.0f);
    const char *surfaceName = NULL;
    if (surfaceType != pegasus::eAudioSurfaceType_Undefined)
    {
        Sk8::Audio::eGrindMaterial grindMaterial = GetGrindMaterial(SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> >::Get().GetAudioMaterial(surfaceType));
        if (kUseSurfaceOverrides)
            grindMaterial = static_cast<Sk8::Audio::eGrindMaterial>(static_cast<int>(kGrindSurfaceOverride));

        switch (grindMaterial)
        {
            RUMBLE_SURFACE_CASE(Sk8::Audio::eGrindMaterial_RoughConcrete, grind_roughconcrete)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eGrindMaterial_SmoothConcrete, grind_smoothconcrete)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eGrindMaterial_RoughWood, grind_roughwood)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eGrindMaterial_SmoothWood, grind_smoothwood)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eGrindMaterial_Rail1, grind_rail1)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eGrindMaterial_Rail2, grind_rail2)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eGrindMaterial_Rail3, grind_rail3)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eGrindMaterial_Rail4, grind_rail4)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eGrindMaterial_Coping, grind_coping)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eGrindMaterial_Car, grind_car)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eGrindMaterial_Plastic, grind_plastic)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eGrindMaterial_BraidedBnch, grind_braidedbnch)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eGrindMaterial_PerforatedBnch, grind_perforatedbnch)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eGrindMaterial_Rail5, grind_rail5)
            RUMBLE_SURFACE_CASE(Sk8::Audio::eGrindMaterial_Untagged, grind_untagged)
            default:
                break;
        }
    }
    else
    {
        surfaceName = "Undefined";
        rumbleInfo = rumbleAttributes.grind_untagged();
    }

    if (kSurfaceDebug
        && surfaceName != NULL)
    {
        SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get().DrawText2D(380, 620, xcore::tRGBA::kRed, true, "%s", surfaceName);
    }

    return rumbleInfo;
}

#undef RUMBLE_SURFACE_CASE

} // namespace Input
} // namespace Sk8

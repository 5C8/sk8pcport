// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The particle effect definitions (eParticleDef) and the per surface effect offsets.

#ifndef PRESENTATION_PARTICLE_PARTICLEENUMS_H
#define PRESENTATION_PARTICLE_PARTICLEENUMS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Particle {

/// The particle effects: the world effects, the skater's fluffy fluff, then per surface six effects
/// in eParticleDefOffset order (the surface's footbrake effect is its base).
enum eParticleDef
{
    kParticleDef_world_fire = 0,
    kParticleDef_world_smoke = 1,
    kParticleDef_world_glare = 2,
    kParticleDef_world_flashlights_n = 3,
    kParticleDef_world_flashlights_s = 4,
    kParticleDef_world_flashlights_e = 5,
    kParticleDef_world_flashlights_w = 6,
    kParticleDef_skater_fluffyfluff = 7,
    kParticleDef_asphaltsmooth_footbrake = 8,
    kParticleDef_asphaltsmooth_footpush = 9,
    kParticleDef_asphaltsmooth_wheelland = 10,
    kParticleDef_asphaltsmooth_wheelpowerslide = 11,
    kParticleDef_asphaltsmooth_wheelthrow = 12,
    kParticleDef_asphaltsmooth_wheelvelocity = 13,
    kParticleDef_concreterough_footbrake = 14,
    kParticleDef_concreterough_footpush = 15,
    kParticleDef_concreterough_wheelland = 16,
    kParticleDef_concreterough_wheelpowerslide = 17,
    kParticleDef_concreterough_wheelthrow = 18,
    kParticleDef_concreterough_wheelvelocity = 19,
    kParticleDef_dirt_footbrake = 20,
    kParticleDef_dirt_footpush = 21,
    kParticleDef_dirt_wheelland = 22,
    kParticleDef_dirt_wheelpowerslide = 23,
    kParticleDef_dirt_wheelthrow = 24,
    kParticleDef_dirt_wheelvelocity = 25,
    kParticleDef_grass_footbrake = 26,
    kParticleDef_grass_footpush = 27,
    kParticleDef_grass_wheelland = 28,
    kParticleDef_grass_wheelpowerslide = 29,
    kParticleDef_grass_wheelthrow = 30,
    kParticleDef_grass_wheelvelocity = 31,
    kParticleDef_leaves_footbrake = 32,
    kParticleDef_leaves_footpush = 33,
    kParticleDef_leaves_wheelland = 34,
    kParticleDef_leaves_wheelpowerslide = 35,
    kParticleDef_leaves_wheelthrow = 36,
    kParticleDef_leaves_wheelvelocity = 37,
    kParticleDef_Count = 38,
};

/// Offset of an effect from its surface's base definition (cSkaterParticleManager::GetSurfaceBase).
enum eParticleDefOffset
{
    kPSDefOffset_footbrake = 0,
    kPSDefOffset_footpush = 1,
    kPSDefOffset_wheelland = 2,
    kPSDefOffset_wheelpowerslide = 3,
    kPSDefOffset_wheelthrow = 4,
    kPSDefOffset_wheelvelocity = 5,
};

/// Hash of an eParticleDef: its value.
struct eParticleDef_hash
{
    unsigned int operator()(eParticleDef val) const
    {
        return val;
    }
};

/// A loaded particle definition: its "particleeffects" collection key and life time.
struct tParticleDef
{
    unsigned __int64 mKey;
    float mLifeTime;
};

} // namespace Particle
} // namespace Sk8

#endif // PRESENTATION_PARTICLE_PARTICLEENUMS_H

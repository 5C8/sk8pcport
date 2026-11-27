// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cLWVehicleCollision: a vehicle's collision bodies (one world part, one skater part) and their masses.
#include "lwvehiclecollision.h"

#include "livingworldcollisionbody.h"
#include "livingworld/entity/ilivingentity.h"
#include "rw/physics/assemblydefinition.h"
#include "scaffold/core/confman/consolevar.h"

namespace Sk8 {
namespace LivingWorld {

static cVarBoolRef kDrawVehicleWorldCollisionPart("AI_LivingWorld_Collision_Vehicle", "kDrawVehicleWorldCollisionPart", "Draw World Collision Part", true, NULL);
static cVarBoolRef kDrawVehicleSkaterCollisionPart("AI_LivingWorld_Collision_Vehicle", "kDrawVehicleSkaterCollisionPart", "Draw Skater Collision Part", false, NULL);
static cVarFloatRef kVehicleWorldCollisionDensity("AI_LivingWorld_Collision_Vehicle", "kVehicleWorldCollisionDensity", "World Collision Density", 500.0, 0.001f, 10000.0, NULL);
static cVarFloatRef kVehicleSkaterCollisionDensity("AI_LivingWorld_Collision_Vehicle", "kVehicleSkaterCollisionDensity", "Skater Collision Density", 500.0, 0.001f, 10000.0, NULL);

/**
  \brief Creates the world and skater collision bodies from the model's collision assemblies (the model keeps owning
         the assembly definitions), with the masses of FillWorldCollisionMasses / FillSkaterCollisionMasses.
  \param entity  The vehicle.
*/
// 0x82B17198
void cLWVehicleCollision::InitCollisionBodies(Sk8::ILivingEntity *entity)
{
    const LWModel *pModel = GetLivingWorldModel();
    if (pModel == NULL)
        return;

    eastl::fixed_vector<float, 4, false, eastl::allocator> masses;

    cLivingWorldCollisionBody *pWorldBody = new (kMemCategory_LivingWorld, "CollisionBody", EA::Allocator::MEM_PERM) cLivingWorldCollisionBody(entity);
    FillWorldCollisionMasses(masses);
    pWorldBody->Create(pModel->GetWorldCollisionModelHiLOD(), Sk8::Physics::GR_LW_VEHICLE_WORLD, masses, 0.0f, 0.0f, 0.0f);
    pWorldBody->DontDeleteAssemblyDefinition();
    SetWorldCollisionBodyHiLOD(pWorldBody);
    masses.clear();

    cLivingWorldCollisionBody *pSkaterBody = new (kMemCategory_LivingWorld, "CollisionBody", EA::Allocator::MEM_PERM) cLivingWorldCollisionBody(entity);
    FillSkaterCollisionMasses(masses);
    pSkaterBody->Create(pModel->GetSkaterCollisionModel(), Sk8::Physics::GR_LW_VEHICLE_SKATER, masses, 0.0f, 0.0f, 0.0f);
    pSkaterBody->DontDeleteAssemblyDefinition();
    SetSkaterCollisionBody(pSkaterBody);
}

/**
  \brief Whether the world collision part is drawn (kDrawVehicleWorldCollisionPart).
*/
// 0x82B11178
void cLWVehicleCollision::FillWorldCollisionVisibility(eastl::vector<bool,eastl::allocator> &visibility)
{
    visibility.push_back(kDrawVehicleWorldCollisionPart);
}

/**
  \brief Whether the skater collision part is drawn (kDrawVehicleSkaterCollisionPart).
*/
// 0x82B11208
void cLWVehicleCollision::FillSkaterCollisionVisibility(eastl::vector<bool,eastl::allocator> &visibility)
{
    visibility.push_back(kDrawVehicleSkaterCollisionPart);
}

/**
  \brief The mass of the world collision part: the model's bounding volume times kVehicleWorldCollisionDensity.
*/
// 0x82B11298
void cLWVehicleCollision::FillWorldCollisionMasses(eastl::fixed_vector<float,4,0,eastl::allocator> &masses)
{
    const float density = kVehicleWorldCollisionDensity;
    const rw::math::vpu::Vector3 dimensions = GetLivingWorldModel()->GetDimensions();
    const float volume = dimensions.GetX() * dimensions.GetY() * dimensions.GetZ();
    const float mass = volume * density;
    masses.push_back(mass);
}

/**
  \brief The mass of the skater collision part: the model's bounding volume times the world collision density.
*/
// 0x82B11388
void cLWVehicleCollision::FillSkaterCollisionMasses(eastl::fixed_vector<float,4,0,eastl::allocator> &masses)
{
    // Shipped bug, kept: the binary reads kVehicleWorldCollisionDensity here; kVehicleSkaterCollisionDensity (same
    // default, 500) is never read.
    const float density = kVehicleWorldCollisionDensity;
    const rw::math::vpu::Vector3 dimensions = GetLivingWorldModel()->GetDimensions();
    const float volume = dimensions.GetX() * dimensions.GetY() * dimensions.GetZ();
    const float mass = volume * density;
    masses.push_back(mass);
}

} // namespace LivingWorld
} // namespace Sk8

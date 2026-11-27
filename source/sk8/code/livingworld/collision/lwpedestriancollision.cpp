// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cLWPedestrianCollision: a pedestrian's collision bodies (one world part, two skater parts) and their masses.
#include "lwpedestriancollision.h"

#include "livingworldcollisionbody.h"
#include "livingworld/entity/ilivingentity.h"
#include "rw/physics/assemblydefinition.h"
#include "scaffold/core/confman/consolevar.h"

namespace Sk8 {
namespace LivingWorld {

static cVarBoolRef kDrawPedestrianSkaterCollisionPartMainBody("AI_LivingWorld_Collision_Pedestrian", "kDrawPedestrianSkaterCollisionPartMainBody", "Draw Skater Collision Part: MainBody", true, NULL);
static cVarBoolRef kDrawPedestrianSkaterCollisionPartSecondaryBody("AI_LivingWorld_Collision_Pedestrian", "kDrawPedestrianSkaterCollisionPartSecondaryBody", "Draw Skater Collision Part: SecondaryBody", true, NULL);
static cVarBoolRef kDrawPedestrianWorldCollisionPart("AI_LivingWorld_Collision_Pedestrian", "kDrawPedestrianWorldCollisionPart", "Draw World Collision Part", true, NULL);
static cVarFloatRef kPedestrianWorldCollisionDensity("AI_LivingWorld_Collision_Pedestrian", "kPedestrianWorldCollisionDensity", "World Collision Density", 0.08f, 0.001f, 100.0, NULL);
static cVarFloatRef kPedestrianSkaterCollisionDensityMain("AI_LivingWorld_Collision_Pedestrian", "kPedestrianSkaterCollisionDensityMain", "Skater Collision Density: MainBody", 30.0, 0.001f, 100.0, NULL);
static cVarFloatRef kPedestrianSkaterCollisionDensitySecondary("AI_LivingWorld_Collision_Pedestrian", "kPedestrianSkaterCollisionDensitySecondary", "Skater Collision Density: SecondaryBody", 0.08f, 0.001f, 100.0, NULL);

/**
  \brief Creates the world and skater collision bodies from the model's collision assemblies (the model keeps owning
         the assembly definitions), with the masses of FillWorldCollisionMasses / FillSkaterCollisionMasses.
  \param entity  The pedestrian.
*/
// 0x82B17430
void cLWPedestrianCollision::InitCollisionBodies(Sk8::ILivingEntity *entity)
{
    const LWModel *pModel = GetLivingWorldModel();
    if (pModel == NULL)
        return;

    eastl::fixed_vector<float, 4, false, eastl::allocator> masses;

    cLivingWorldCollisionBody *pWorldBody = new (kMemCategory_LivingWorld, "CollisionBody", EA::Allocator::MEM_PERM) cLivingWorldCollisionBody(entity);
    FillWorldCollisionMasses(masses);
    pWorldBody->Create(pModel->GetWorldCollisionModelHiLOD(), Sk8::Physics::GR_LW_PED_WORLD, masses, 0.0f, 0.0f, 0.0f);
    pWorldBody->DontDeleteAssemblyDefinition();
    SetWorldCollisionBodyHiLOD(pWorldBody);
    masses.clear();

    cLivingWorldCollisionBody *pSkaterBody = new (kMemCategory_LivingWorld, "CollisionBody", EA::Allocator::MEM_PERM) cLivingWorldCollisionBody(entity);
    FillSkaterCollisionMasses(masses);
    pSkaterBody->Create(pModel->GetSkaterCollisionModel(), Sk8::Physics::GR_LW_PED_SKATER, masses, 0.0f, 0.0f, 0.0f);
    pSkaterBody->DontDeleteAssemblyDefinition();
    SetSkaterCollisionBody(pSkaterBody);
}

/**
  \brief Whether the world collision part is drawn (kDrawPedestrianWorldCollisionPart).
*/
// 0x82B11478
void cLWPedestrianCollision::FillWorldCollisionVisibility(eastl::vector<bool,eastl::allocator> &visibility)
{
    visibility.push_back(kDrawPedestrianWorldCollisionPart);
}

/**
  \brief Whether the main and the secondary skater collision parts are drawn.
*/
// 0x82B11508
void cLWPedestrianCollision::FillSkaterCollisionVisibility(eastl::vector<bool,eastl::allocator> &visibility)
{
    visibility.push_back(kDrawPedestrianSkaterCollisionPartMainBody);
    visibility.push_back(kDrawPedestrianSkaterCollisionPartSecondaryBody);
}

/**
  \brief The mass of the world collision part: the model's bounding volume times kPedestrianWorldCollisionDensity.
*/
// 0x82B11608
void cLWPedestrianCollision::FillWorldCollisionMasses(eastl::fixed_vector<float,4,0,eastl::allocator> &masses)
{
    const rw::math::vpu::Vector3 dimensions = GetLivingWorldModel()->GetDimensions();
    const float volume = dimensions.GetX() * dimensions.GetY() * dimensions.GetZ();
    const float mass = kPedestrianWorldCollisionDensity * volume;
    masses.push_back(mass);
}

/**
  \brief The masses of the main and the secondary skater collision parts: the model's bounding volume times their
         densities.
*/
// 0x82B11700
void cLWPedestrianCollision::FillSkaterCollisionMasses(eastl::fixed_vector<float,4,0,eastl::allocator> &masses)
{
    const rw::math::vpu::Vector3 dimensions = GetLivingWorldModel()->GetDimensions();
    const float volume = dimensions.GetX() * dimensions.GetY() * dimensions.GetZ();
    float mass = kPedestrianSkaterCollisionDensityMain * volume;
    masses.push_back(mass);
    mass = kPedestrianSkaterCollisionDensitySecondary * volume;
    masses.push_back(mass);
}

} // namespace LivingWorld
} // namespace Sk8

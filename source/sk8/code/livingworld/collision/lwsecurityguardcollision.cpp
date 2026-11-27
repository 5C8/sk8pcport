// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cLWSecurityGuardCollision: a security guard's skater collision parts (main and secondary body, two arms).
#include "lwsecurityguardcollision.h"

#include "scaffold/core/confman/consolevar.h"

namespace Sk8 {
namespace LivingWorld {

static cVarBoolRef kDrawSGSkaterCollisionPartMainBody("AI_LivingWorld_Collision_SecurityGuard", "kDrawSGSkaterCollisionPartMainBody", "Draw Skater Collision Part: MainBody", true, NULL);
static cVarBoolRef kDrawSGSkaterCollisionPartSecondaryBody("AI_LivingWorld_Collision_SecurityGuard", "kDrawSGSkaterCollisionPartSecondaryBody", "Draw Skater Collision Part: SecondaryBody", true, NULL);
static cVarBoolRef kDrawSGSkaterCollisionPartLeftArm("AI_LivingWorld_Collision_SecurityGuard", "kDrawSGSkaterCollisionPartLeftArm", "Draw Skater Collision Part: LeftArm", true, NULL);
static cVarBoolRef kDrawSGSkaterCollisionPartRightArm("AI_LivingWorld_Collision_SecurityGuard", "kDrawSGSkaterCollisionPartRightArm", "Draw Skater Collision Part: RightArm", true, NULL);
static cVarFloatRef kSGSkaterCollisionDensityMain("AI_LivingWorld_Collision_SecurityGuard", "kSGSkaterCollisionDensityMain", "Skater Collision Density: MainBody", 18.0, 0.001f, 100.0, NULL);
static cVarFloatRef kSGSkaterCollisionDensitySecondary("AI_LivingWorld_Collision_SecurityGuard", "kSGSkaterCollisionDensitySecondary", "Skater Collision Density: SecondaryBody", 4.0, 0.001f, 100.0, NULL);
static cVarFloatRef kSGSkaterCollisionDensityArms("AI_LivingWorld_Collision_SecurityGuard", "kSGSkaterCollisionDensityArms", "Skater Collision Density: Arms", 4.0, 0.001f, 100.0, NULL);

/**
  \brief Whether the main body, secondary body, left arm and right arm skater collision parts are drawn.
*/
// 0x82B11850
void cLWSecurityGuardCollision::FillSkaterCollisionVisibility(eastl::vector<bool,eastl::allocator> &visibility)
{
    visibility.push_back(kDrawSGSkaterCollisionPartMainBody);
    visibility.push_back(kDrawSGSkaterCollisionPartSecondaryBody);
    visibility.push_back(kDrawSGSkaterCollisionPartLeftArm);
    visibility.push_back(kDrawSGSkaterCollisionPartRightArm);
}

/**
  \brief The masses of the skater collision parts: the model's bounding volume times the main, secondary and (for both
         arms) arm densities.
*/
// 0x82B11A00
void cLWSecurityGuardCollision::FillSkaterCollisionMasses(eastl::fixed_vector<float,4,0,eastl::allocator> &masses)
{
    const rw::math::vpu::Vector3 dimensions = GetLivingWorldModel()->GetDimensions();
    const float volume = dimensions.GetX() * dimensions.GetY() * dimensions.GetZ();
    float mass = kSGSkaterCollisionDensityMain * volume;
    masses.push_back(mass);
    mass = kSGSkaterCollisionDensitySecondary * volume;
    masses.push_back(mass);
    mass = kSGSkaterCollisionDensityArms * volume;
    masses.push_back(mass);
    masses.push_back(mass);
}

} // namespace LivingWorld
} // namespace Sk8

// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cLivingWorldCollision: drives a living world entity's world and skater collision bodies towards the entity's target
/// part transforms, and draws them for debugging.
#include "livingworldcollision.h"

#include "livingworldcollisionbody.h"
#include "debug/debugoverlay.h"
#include "livingworld/entity/ilivingentity.h"
#include "physics/physicsutility.h"
#include "rw/math/vpu/detail/xbox2/matrix33_operation_platform_inline.h"
#include "rw/physics/assembly.h"
#include "rw/physics/part.h"
#include "scaffold/core/math/math.h"

namespace Sk8 {
namespace LivingWorld {

static cVarBoolRef kEnableEntityMassLiveUpdates("AI_LivingWorld_Collision", "kEnableEntityMassLiveUpdates", "Enable Entity Mass Live Updates", false, NULL);
static cVarBoolRef kDrawEntityWorldCollisionVolumes("AI_LivingWorld_Collision", "kDrawEntityWorldCollisionVolumes", "Draw Entity World Collision Volumes", false, NULL);
static cVarBoolRef kDrawEntitySkaterCollisionVolumes("AI_LivingWorld_Collision", "kDrawEntitySkaterCollisionVolumes", "Draw Entity Skater Collision Volumes", false, NULL);
static cVarBoolRef kDrawCollisionVolumeLinearVelocity("AI_LivingWorld_Collision", "kDrawCollisionVolumeLinearVelocity", "Draw Collision Volumes Linear Velocity", false, NULL);
static cVarBoolRef kDrawCollisionVolumeAngularVelocity("AI_LivingWorld_Collision", "kDrawCollisionVolumeAngularVelocity", "Draw Collision Volumes Angular Velocity", false, NULL);
static cVarBoolRef kLWClampVelocity("AI_LivingWorld_Collision", "kLWClampVelocity", "Clamp velocity of LW bodies", true, NULL);
static cVarFloatRef kLWClampMaxVelocity("AI_LivingWorld_Collision", "kLWClampMaxVelocity", "Clamp velocity of LW bodies", 60.0, 0.0, 1000.0, NULL);

typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > DebugOverlayHolder;

/**
  \brief No collision bodies or model yet.
*/
// 0x82AE5190
cLivingWorldCollision::cLivingWorldCollision()
    : NumRecoveryAttempts(0)
    , RequiredToBeginColliding(false)
    , ForcedToRecover(false)
    , Colliding(false)
    , CollidingWithSkater(false)
    , WorldCollisionBodyHiLOD(NULL)
    , SkaterCollisionBody(NULL)
{
}

/**
  \brief Takes the collision bodies out of the world and deletes them (the model reference is released).
*/
// 0x82AE52D0
cLivingWorldCollision::~cLivingWorldCollision()
{
    if (WorldCollisionBodyHiLOD != NULL)
        WorldCollisionBodyHiLOD->RemoveFromWorld();
    if (SkaterCollisionBody != NULL)
        SkaterCollisionBody->RemoveFromWorld();

    delete WorldCollisionBodyHiLOD;
    delete SkaterCollisionBody;
}

/**
  \brief Adds the world collision body to a physics island as an active body.
  \param island          The island.
  \param partTransforms  The transforms of the body's parts.
*/
// 0x82AD7E40
void cLivingWorldCollision::AddWorldCollisionBodyToWorld(Sk8::Physics::Island &island, const eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms)
{
    if (WorldCollisionBodyHiLOD != NULL)
    {
#line 53
        XCORE_ASSERT(partTransforms.size() != 0);
        WorldCollisionBodyHiLOD->AddToWorld(island, partTransforms, rw::physics::ACTIVE_BODY);
    }
}

/**
  \brief Adds the skater collision body to a physics island as an active body.
  \param island          The island.
  \param partTransforms  The transforms of the body's parts.
*/
// 0x82AD7EE0
void cLivingWorldCollision::AddSkaterCollisionBodyToWorld(Sk8::Physics::Island &island, const eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms)
{
    if (SkaterCollisionBody != NULL)
    {
#line 62
        XCORE_ASSERT(partTransforms.size() != 0);
        SkaterCollisionBody->AddToWorld(island, partTransforms, rw::physics::ACTIVE_BODY);
    }
}

/**
  \brief Takes the world collision body out of the world.
*/
// 0x82ACB8D0
void cLivingWorldCollision::RemoveWorldCollisionBodyFromWorld()
{
    if (WorldCollisionBodyHiLOD != NULL)
        WorldCollisionBodyHiLOD->RemoveFromWorld();
}

/**
  \brief Takes the skater collision body out of the world.
*/
// 0x82ACB900
void cLivingWorldCollision::RemoveSkaterCollisionBodyFromWorld()
{
    if (SkaterCollisionBody != NULL)
        SkaterCollisionBody->RemoveFromWorld();
}

/**
  \brief Moves both collision bodies towards the entity's target part transforms (refreshing the part masses first when
         kEnableEntityMassLiveUpdates is set).
  \param dT       The time step.
  \param pEntity  The entity.
*/
// 0x82AFA8E8
void cLivingWorldCollision::UpdateCollisions(const float dT, Sk8::ILivingEntity *pEntity)
{
    if (kEnableEntityMassLiveUpdates)
    {
        tPartMassesVector masses;
        FillWorldCollisionMasses(masses);
        WorldCollisionBodyHiLOD->SetMasses(masses);
        masses.clear();
        FillSkaterCollisionMasses(masses);
        SkaterCollisionBody->SetMasses(masses);
        masses.clear();
    }

    tPartTransformsVector partTransforms;
    pEntity->FillWorldCollisionPartTargetTransforms(partTransforms);
    UpdateWorldCollisionBody(dT, partTransforms);
    partTransforms.clear();
    pEntity->FillSkaterCollisionPartTargetTransforms(partTransforms);
    UpdateSkaterCollisionBody(dT, partTransforms);
}

/**
  \brief Moves the world collision body towards the target part transforms.
*/
// 0x82AEF850
void cLivingWorldCollision::UpdateWorldCollisionBody(float dT, const eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms)
{
#line 116
    XCORE_ASSERT(partTransforms.size() != 0);
    UpdateCollisionBodyPartsFromTransform(dT, WorldCollisionBodyHiLOD, partTransforms);
}

/**
  \brief Moves the skater collision body towards the target part transforms.
*/
// 0x82AEF8F8
void cLivingWorldCollision::UpdateSkaterCollisionBody(float dT, const eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms)
{
#line 122
    XCORE_ASSERT(partTransforms.size() != 0);
    UpdateCollisionBodyPartsFromTransform(dT, SkaterCollisionBody, partTransforms);
}

/**
  \brief Gives each part of a collision body in the world the linear and angular velocity that takes it from its
         current transform to its target transform in one time step (the linear velocity limited to kLWClampMaxVelocity
         when kLWClampVelocity), wakes it, and optionally draws the velocities.
  \param dT              The time step.
  \param collisionBody   The body (nothing happens when it is NULL or not in the world).
  \param partTransforms  The target transforms, at least one per part.
*/
// 0x82AE5410
void cLivingWorldCollision::UpdateCollisionBodyPartsFromTransform(float dT, cLivingWorldCollisionBody *collisionBody, const eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms)
{
    if (collisionBody == NULL || !collisionBody->IsInWorld())
        return;

    const rw::math::vpu::VecFloat invDT(1.0f / dT);
    const unsigned int numParts = collisionBody->GetAssembly()->GetNumParts();
#line 132
    XCORE_ASSERT_MSG(numParts <= partTransforms.size(), "Number of transforms should be greater than or equal equal to the number of parts in the assembly\n");

    for (unsigned int i = 0; i < numParts; ++i)
    {
        const rw::math::vpu::Matrix44Affine &targetTransform = partTransforms[i];
        const rw::math::vpu::Vector3 targetPos = targetTransform.GetW();
        const rw::math::vpu::Matrix44Affine currentTransform = collisionBody->GetAssembly()->Part(i).GetTransform();
        const rw::math::vpu::Matrix33 currentRotation(currentTransform.GetX(), currentTransform.GetY(), currentTransform.GetZ());

        // The rotation from the current to the target orientation, as a rotation vector in world space.
        const rw::math::vpu::Matrix33 angularDisplacementMatrix = rw::math::vpu::OrthoNormalize(
            rw::math::vpu::Mult(rw::math::vpu::Matrix33(targetTransform.GetX(), targetTransform.GetY(), targetTransform.GetZ()),
                                rw::math::vpu::Transpose(currentRotation)));
        const rw::math::vpu::Vector3 angularDisplacement = rw::math::vpu::Mult(Math::RotationVectorFromMatrix33(angularDisplacementMatrix), currentRotation);

        rw::math::vpu::Vector3 linVel = (targetPos - currentTransform.GetW()) * invDT;
        if (kLWClampVelocity)
            linVel = Sk8::Physics::PhysicsUtility::ClampVectorWithinMaxLength(linVel, kLWClampMaxVelocity);

        const rw::math::vpu::Vector3 angVel = angularDisplacement * invDT;
        collisionBody->GetAssembly()->Part(i).GetBody()->SetVelocity(linVel);
        collisionBody->GetAssembly()->Part(i).GetBody()->SetAngularVelocity(angVel);
        collisionBody->GetAssembly()->Part(i).Activate();

        // The velocities as arrows from the target position, with their values next to it (a line per part).
        Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        if (kDrawCollisionVolumeLinearVelocity)
        {
            const rw::math::vpu::VecFloat magLinVel = rw::math::vpu::Magnitude(linVel);
            debugOverlay.DrawText3D(targetPos + rw::math::vpu::Vector3(0.5f, 0.5f, 0.0f) + rw::math::vpu::Vector3(0.0f, 0.1f, 0.0f) * (float)i, 25.0f,
                                    xcore::tRGBA::kPurple, "LinVel: %f %f %f, Mag:%f",
                                    linVel.GetX().GetFloat(), linVel.GetY().GetFloat(), linVel.GetZ().GetFloat(), magLinVel.GetFloat());
            debugOverlay.DrawArrow(targetPos, targetPos + linVel, xcore::tRGBA::kGreen, xcore::tRGBA::kTransparent, 1);
        }

        if (kDrawCollisionVolumeAngularVelocity)
        {
            const rw::math::vpu::VecFloat magAngVel = rw::math::vpu::Magnitude(angVel);
            debugOverlay.DrawText3D(targetPos + rw::math::vpu::Vector3(0.5f, 0.2f, 0.0f) + rw::math::vpu::Vector3(0.5f, 0.5f, 0.0f) * (float)i, 25.0f,
                                    xcore::tRGBA::kPurple, "AngVel: %f %f %f, Mag:%f",
                                    angVel.GetX().GetFloat(), angVel.GetY().GetFloat(), angVel.GetZ().GetFloat(), magAngVel.GetFloat());
            debugOverlay.DrawArrow(targetPos, targetPos + angVel, xcore::tRGBA::kYellow, xcore::tRGBA::kTransparent, 1);
        }
    }
}

/**
  \brief How far the collision bodies are shifted along the up vector: half the model's height.
  \param upVector  The up vector.
*/
// 0x82AD7F80
rw::math::vpu::Vector3 cLivingWorldCollision::GetCollisionBodyShiftAmount(const rw::math::vpu::Vector3 &upVector)
{
    return upVector * (LivingWorldModel->GetDimensions().GetY() * 0.5f);
}

/**
  \brief Draws the world collision body (half transparent green), with the part visibility the entity gives.
  \param debugOverlay  The overlay to draw in.
*/
// 0x82AE5CE8
void cLivingWorldCollision::DebugDrawWorldCollisionBody(Sk8::Debug::DebugOverlay &debugOverlay)
{
    if (WorldCollisionBodyHiLOD != NULL && WorldCollisionBodyHiLOD->IsInWorld())
    {
        eastl::vector<bool, eastl::allocator> visibility;
        xcore::tRGBA colour = xcore::tRGBA::kGreen;
        colour.Alpha() = 0.5f;
        FillWorldCollisionVisibility(visibility);
        if (!visibility.empty())
            WorldCollisionBodyHiLOD->DebugDraw(debugOverlay, colour, visibility);
        else
            WorldCollisionBodyHiLOD->DebugDraw(debugOverlay, colour);
    }
}

/**
  \brief Draws the skater collision body (half transparent; red while colliding, else blue), with the part visibility
         the entity gives.
  \param debugOverlay  The overlay to draw in.
*/
// 0x82AE5E28
void cLivingWorldCollision::DebugDrawSkaterCollisionBody(Sk8::Debug::DebugOverlay &debugOverlay)
{
    if (SkaterCollisionBody != NULL && SkaterCollisionBody->IsInWorld())
    {
        xcore::tRGBA colour = xcore::tRGBA::kBlue;
        if (Colliding)
            colour = xcore::tRGBA::kRed;
        colour.Alpha() = 0.5f;

        eastl::vector<bool, eastl::allocator> visibility;
        FillSkaterCollisionVisibility(visibility);
        if (!visibility.empty())
            SkaterCollisionBody->DebugDraw(debugOverlay, colour, visibility);
        else
            SkaterCollisionBody->DebugDraw(debugOverlay, colour);
    }
}

/**
  \brief Draws the collision bodies the console variables ask for.
  \param debugOverlay  The overlay to draw in.
*/
// 0x82AE5FC0
void cLivingWorldCollision::CollisionDebugDraw(Sk8::Debug::DebugOverlay &debugOverlay)
{
    if (kDrawEntityWorldCollisionVolumes)
        DebugDrawWorldCollisionBody(debugOverlay);
    if (kDrawEntitySkaterCollisionVolumes)
        DebugDrawSkaterCollisionBody(debugOverlay);
}

/**
  \brief Called when the entity's simulation level changes; the collision needs nothing.
  \return  true.
*/
// 0x82ACB930
bool cLivingWorldCollision::OnLOSimFrameRateSwitch(eLOSimType fromType, eLOSimType toType, Sk8::Physics::Island &island, Sk8::ILivingEntity *pEntity)
{
    return true;
}

} // namespace LivingWorld
} // namespace Sk8

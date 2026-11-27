// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::LWSecurityGuardModel: the security guard model's collision definitions.

#include "lwsecurityguardmodel.h"

#include "livingworld/entity/pedestrian/anim/pedestriananimdata.h"
#include "physics/physicsutility.h"
#include "rw/collision/capsule.h"
#include "rw/math/vpu/detail/xbox2/matrix44affine_operation_platform_inline.h"
#include "rw/physics/assemblydefinition.h"
#include "rw/physics/partdefinition.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/xallocator.h"

typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > TheXAllocator;

namespace Sk8 {
namespace LivingWorld {

static cVarFloatRef kSGWorldCollisionLengthOffset("AI_LivingWorld_Collision_SecurityGuard", "kSGWorldCollisionLengthOffset", "World Collision Length Offset", 0.1f, 0.0, 1.0, NULL);

/**
  \brief Constructs the model of a security guard.
  \param pedConstructInfo  The guard's animation construction info.
*/
// 0x82B56CD0
LWSecurityGuardModel::LWSecurityGuardModel(Sk8::tPedestrianAnimConstructInfo *pedConstructInfo)
    : LWPedestrianModel(pedConstructInfo)
{
}

// 0x82B56550
LWSecurityGuardModel::~LWSecurityGuardModel()
{
}

/**
  \brief Builds the world collision: one capsule, a quarter wider than the model's radius, whose length is half
         the model's height minus kSGWorldCollisionLengthOffset and minus the capsule's radius.
*/
// 0x82B557A8
void LWSecurityGuardModel::CreateWorldCollisionDefinition()
{
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_LivingWorld);

    rw::math::vpu::Vector3 halfDimensions = GetDimensions() * 0.5f;
    float radius = GetRadius() * 1.25f;
    float length = halfDimensions.GetY() - (float)kSGWorldCollisionLengthOffset - radius;
    rw::collision::CapsuleVolume *capsule = Physics::PhysicsUtility::CreateCollisionCapsule(allocator, radius, length);

    mpWorldCollisionModelHiLOD = Physics::PhysicsUtility::CreateAssemblyDefinition(allocator, 1, 0);
    mpWorldCollisionModelHiLOD->PartDef(0).SetVolume(capsule);
    mpWorldCollisionModelHiLOD->SetCullingTable(GetCollisionCullingTable());
    mIsWorldCollisionModelHiLODFromPipe = false;
}

/**
  \brief Builds the skater collision: the pedestrian's two bodies plus one capsule per arm, each turned a quarter
         turn about Y.
*/
// 0x82B55998
void LWSecurityGuardModel::CreateSkaterCollisionDefinition()
{
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_LivingWorld);

    mpSkaterCollisionModel = Physics::PhysicsUtility::CreateAssemblyDefinition(allocator, eSecurityGuardsCollisionVolume_Count, 0);
    LWPedestrianModel::AddPedestrianPartsToSkaterCollisionModel(mpSkaterCollisionModel);

    rw::collision::CapsuleVolume *leftArm = Physics::PhysicsUtility::CreateCollisionCapsule(allocator, 0.1f, 0.2f);
    rw::collision::CapsuleVolume *rightArm = Physics::PhysicsUtility::CreateCollisionCapsule(allocator, 0.1f, 0.2f);
    *leftArm->GetRelativeTransform() = rw::math::vpu::Matrix44AffineFromYRotationAngle(rw::math::vpu::VecFloat(rw::math::fpu::HALF_PI));
    *rightArm->GetRelativeTransform() = rw::math::vpu::Matrix44AffineFromYRotationAngle(rw::math::vpu::VecFloat(rw::math::fpu::HALF_PI));

    mpSkaterCollisionModel->PartDef(eSecurityGuardsCollisionVolume_LeftArm).SetVolume(leftArm);
    mpSkaterCollisionModel->PartDef(eSecurityGuardsCollisionVolume_RightArm).SetVolume(rightArm);
    mpSkaterCollisionModel->SetCullingTable(GetCollisionCullingTable());
    mIsSkaterCollisionModelFromPipe = false;
}

} // namespace LivingWorld
} // namespace Sk8

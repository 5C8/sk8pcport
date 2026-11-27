// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::LWPedestrianModel: the pedestrian model's attributes and collision definitions.

#include "lwpedestrianmodel.h"

#include "generated/attribsys/classes/livingworld_models.h"
#include "livingworld/entity/pedestrian/anim/pedestriananimdata.h"
#include "physics/physicsutility.h"
#include "rw/collision/capsule.h"
#include "rw/physics/assemblydefinition.h"
#include "rw/physics/partdefinition.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/xallocator.h"

typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > TheXAllocator;

namespace Sk8 {
namespace LivingWorld {

static cVarFloatRef kPedestrianWorldCollisionLengthOffset("AI_LivingWorld_Collision_Pedestrian", "kPedestrianWorldCollisionLengthOffset", "World Collision Length Offset", 0.05f, 0.0, 1.0, NULL);

/**
  \brief Constructs the model of a pedestrian.
  \param pedConstructInfo  The pedestrian's animation construction info.
*/
// 0x82B56BB8
LWPedestrianModel::LWPedestrianModel(Sk8::tPedestrianAnimConstructInfo *pedConstructInfo)
    : PedAnimInfo(pedConstructInfo),
      mbHasCellPhone(false)
{
}

// 0x82B56508
LWPedestrianModel::~LWPedestrianModel()
{
}

/**
  \brief Creates the model: reads whether the pedestrian has a cell phone from the recipe's livingworld_models
         attributes, then creates the LWModel part.
  \param assetID    The model's asset.
  \param recipeKey  The recipe's attribute collection key.
  \return           What LWModel::Create returns.
*/
// 0x82B54680
bool LWPedestrianModel::Create(assman::cAssetID assetID, unsigned __int64 recipeKey)
{
    Attrib::Gen::livingworld_models pedestrianModelAttribs(recipeKey, 0);

    mbHasCellPhone = pedestrianModelAttribs.Has_CellPhone();
    return LWModel::Create(assetID, recipeKey);
}

/**
  \brief Builds the world collision: one capsule, a quarter wider than the model's radius, whose length is half
         the model's height minus kPedestrianWorldCollisionLengthOffset and minus the capsule's radius.
*/
// 0x82B55268
void LWPedestrianModel::CreateWorldCollisionDefinition()
{
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_LivingWorld);

    rw::math::vpu::Vector3 halfDimensions = GetDimensions() * 0.5f;
    float radius = GetRadius() * 1.25f;
    float length = halfDimensions.GetY() - (float)kPedestrianWorldCollisionLengthOffset - radius;
    rw::collision::CapsuleVolume *capsule = Physics::PhysicsUtility::CreateCollisionCapsule(allocator, radius, length);

    mpWorldCollisionModelHiLOD = Physics::PhysicsUtility::CreateAssemblyDefinition(allocator, 1, 0);
    mpWorldCollisionModelHiLOD->PartDef(0).SetVolume(capsule);
    mpWorldCollisionModelHiLOD->SetCullingTable(GetCollisionCullingTable());
    mIsWorldCollisionModelHiLODFromPipe = false;
}

/**
  \brief Puts the pedestrian's two bodies into parts 0 and 1 of a skater collision assembly: a main body capsule
         (radius 0.9 times the model's radius, length half the height less 0.1 and less that radius) and a wider
         secondary body capsule (radius 1.25 times the model's radius, length half the height less that radius).
  \param assemblyDef  The skater collision assembly.
*/
// 0x82B55458
void LWPedestrianModel::AddPedestrianPartsToSkaterCollisionModel(rw::physics::AssemblyDefinition *assemblyDef)
{
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_LivingWorld);

    rw::math::vpu::Vector3 halfDimensions = GetDimensions() * 0.5f;
    float mainBodyRadius = GetRadius() * 0.9f;
    float mainBodyLength = halfDimensions.GetY() - 0.1f - mainBodyRadius;
    float secondaryBodyRadius = GetRadius() * 1.25f;
    float secondaryBodyLength = halfDimensions.GetY() - secondaryBodyRadius;

    rw::collision::CapsuleVolume *mainBody = Physics::PhysicsUtility::CreateCollisionCapsule(allocator, mainBodyRadius, mainBodyLength);
    rw::collision::CapsuleVolume *secondaryBody = Physics::PhysicsUtility::CreateCollisionCapsule(allocator, secondaryBodyRadius, secondaryBodyLength);

    assemblyDef->PartDef(ePedestrianCollisionVolume_MainBody).SetVolume(mainBody);
    assemblyDef->PartDef(ePedestrianCollisionVolume_SecondaryBody).SetVolume(secondaryBody);
}

/**
  \brief Builds the skater collision: the pedestrian's two bodies.
*/
// 0x82B556C0
void LWPedestrianModel::CreateSkaterCollisionDefinition()
{
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_LivingWorld);

    mpSkaterCollisionModel = Physics::PhysicsUtility::CreateAssemblyDefinition(allocator, ePedestrianCollisionVolume_Count, 0);
    AddPedestrianPartsToSkaterCollisionModel(mpSkaterCollisionModel);
    mpSkaterCollisionModel->SetCullingTable(GetCollisionCullingTable());
    mIsSkaterCollisionModelFromPipe = false;
}

/**
  \brief Frees the collision definitions and releases the culling table.
  \return  true.
*/
// 0x82B53E68
bool LWPedestrianModel::Destroy()
{
    DestroyWorldCollisionDefinition();
    DestroySkaterCollisionDefinition();
    DestroyCollisionCullingTable();
    return true;
}

} // namespace LivingWorld
} // namespace Sk8

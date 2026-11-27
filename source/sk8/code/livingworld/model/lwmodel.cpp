// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::LWModel: model creation from the recipe's attributes, the collision culling table and the
/// default collision definitions (a capsule for the world, a box for the skater).

#include "lwmodel.h"

#include "generated/attribsys/classes/livingworld_models.h"
#include "physics/physicsinventory.h"
#include "physics/physicsutility.h"
#include "rw/collision/box.h"
#include "rw/collision/capsule.h"
#include "rw/core/bittable/bittable.h"
#include "rw/physics/assemblydefinition.h"
#include "rw/physics/partdefinition.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "xcore/impl/xallocator.h"

typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > TheXAllocator;

namespace Sk8 {
namespace LivingWorld {

const Util::FastString<60> LWModel::kLWModelCullingTable("LWModelCullingTable");

// 0x82B56A20
LWModel::LWModel()
    : mAssetID(assman::kNullAssetID),
      mDimensions(0.0f, 0.0f, 0.0f),
      mpWorldCollisionModelLowLOD(NULL),
      mpWorldCollisionModelHiLOD(NULL),
      mpSkaterCollisionModel(NULL),
      mIsWorldCollisionModelLowLODFromPipe(false),
      mIsWorldCollisionModelHiLODFromPipe(false),
      mIsSkaterCollisionModelFromPipe(false)
{
}

// 0x82B56320
LWModel::~LWModel()
{
    Destroy();
}

/**
  \brief Creates the model: reads its dimensions from the recipe's livingworld_models attributes, then gets the
         collision culling table and builds the world and skater collision definitions.
  \param assetID    The model's asset (not used here).
  \param recipeKey  The recipe's attribute collection key.
  \return           true.
*/
// 0x82B54550
bool LWModel::Create(assman::cAssetID assetID, unsigned __int64 recipeKey)
{
    Attrib::Gen::livingworld_models modelAttribs(recipeKey, 0);

    SetDimensions(modelAttribs.Model_Dimensions());
    CreateCollisionCullingTable(LWModel::kLWModelCullingTable, 4);
    CreateWorldCollisionDefinition();
    CreateSkaterCollisionDefinition();
    return true;
}

/**
  \brief Frees the collision definitions and releases the culling table.
  \return  true.
*/
// 0x82B53DD8
bool LWModel::Destroy()
{
    DestroyWorldCollisionDefinition();
    DestroySkaterCollisionDefinition();
    DestroyCollisionCullingTable();
    return true;
}

/**
  \brief Gets the collision culling table from the simulation's inventory, creating and adding it when no model
         has made it yet: a numParts x numParts table with every bit set (every part pair collides).
  \param cullingTableKey  The table's inventory key.
  \param numParts         The number of collision parts.
  \return                 true.
*/
// 0x82B581C0
bool LWModel::CreateCollisionCullingTable(const Util::FastString<60> &cullingTableKey, unsigned int numParts)
{
    Inventory &inventory = TheSimulation::Get().GetInventory();

    if (!inventory.FindResource(cullingTableKey, mCollisionCullingTable))
    {
        rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_LivingWorld);
        rw::Resource resource = allocator.Allocate(rw::BitTable::GetResourceDescriptor(numParts, numParts));
        rw::BitTable *cullingTable = rw::BitTable::Initialize(resource, numParts, numParts);

        for (unsigned int row = 0; row < numParts; ++row)
        {
            for (unsigned int column = 0; column < numParts; ++column)
            {
                cullingTable->SetBit(row, column);
            }
        }

        mCollisionCullingTable = inventory.AddResource(cullingTable, cullingTableKey);
    }

    return true;
}

// 0x82B53E58
bool LWModel::DestroyCollisionCullingTable()
{
    return true;
}

/**
  \brief Builds the default world collision: one capsule whose radius is the larger of the model's half width and
         half depth and whose length is its half height less 0.1.
*/
// 0x82B54BF0
void LWModel::CreateWorldCollisionDefinition()
{
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_LivingWorld);

    rw::math::vpu::Vector3 halfDimensions = GetDimensions() * 0.5f;
    float length = halfDimensions.GetY() - 0.1f;
    float radius = rw::math::Max<float>(halfDimensions.GetX(), halfDimensions.GetZ());
    rw::collision::CapsuleVolume *capsule = Physics::PhysicsUtility::CreateCollisionCapsule(allocator, radius, length);

    mpWorldCollisionModelHiLOD = Physics::PhysicsUtility::CreateAssemblyDefinition(allocator, 1, 0);
    mpWorldCollisionModelHiLOD->PartDef(0).SetVolume(capsule);
    mpWorldCollisionModelHiLOD->SetCullingTable(GetCollisionCullingTable());
    mIsWorldCollisionModelHiLODFromPipe = false;
}

/**
  \brief Builds the default skater collision: one box of the model's dimensions.
*/
// 0x82B54D90
void LWModel::CreateSkaterCollisionDefinition()
{
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_LivingWorld);

    rw::math::vpu::Vector3 halfDimensions = GetDimensions() * 0.5f;
    rw::collision::BoxVolume *box = Physics::PhysicsUtility::CreateCollisionBox(allocator, halfDimensions.GetX(), halfDimensions.GetY(), halfDimensions.GetZ());

    mpSkaterCollisionModel = Physics::PhysicsUtility::CreateAssemblyDefinition(allocator, 1, 0);
    mpSkaterCollisionModel->PartDef(0).SetVolume(box);
    mpSkaterCollisionModel->SetCullingTable(GetCollisionCullingTable());
    mIsSkaterCollisionModelFromPipe = false;
}

/**
  \brief Frees the world collision definition: its part volumes too unless they came from the asset pipeline.
*/
// 0x82B54EF0
void LWModel::DestroyWorldCollisionDefinition()
{
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_LivingWorld);

    if (!mIsWorldCollisionModelHiLODFromPipe && mpWorldCollisionModelHiLOD != NULL)
    {
        unsigned int numParts = mpWorldCollisionModelHiLOD->GetNumParts();

        for (unsigned int part = 0; part < numParts; ++part)
        {
            allocator.Free(mpWorldCollisionModelHiLOD->PartDef(part).GetVolume());
        }
    }

    if (mpWorldCollisionModelHiLOD != NULL)
    {
        // The culling table belongs to the inventory.
        mpWorldCollisionModelHiLOD->SetCullingTable(NULL);
        allocator.Free(mpWorldCollisionModelHiLOD);
    }

    mpWorldCollisionModelHiLOD = NULL;
}

/**
  \brief Frees the skater collision definition: its part volumes too unless they came from the asset pipeline.
*/
// 0x82B55060
void LWModel::DestroySkaterCollisionDefinition()
{
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_LivingWorld);

    if (!mIsSkaterCollisionModelFromPipe && mpSkaterCollisionModel != NULL)
    {
        unsigned int numParts = mpSkaterCollisionModel->GetNumParts();

        for (unsigned int part = 0; part < numParts; ++part)
        {
            allocator.Free(mpSkaterCollisionModel->PartDef(part).GetVolume());
        }
    }

    if (mpSkaterCollisionModel != NULL)
    {
        // The culling table belongs to the inventory.
        mpSkaterCollisionModel->SetCullingTable(NULL);
        allocator.Free(mpSkaterCollisionModel);
    }

    mpSkaterCollisionModel = NULL;
}

/**
  \brief The model's radius: the larger of its half width and half depth.
*/
// 0x82B551D0
const float LWModel::GetRadius() const
{
    rw::math::vpu::Vector3 halfDimensions = GetDimensions() * 0.5f;
    return rw::math::Max<float>(halfDimensions.GetX(), halfDimensions.GetZ());
}

} // namespace LivingWorld
} // namespace Sk8

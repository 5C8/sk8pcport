// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::LWVehicleModel: a vehicle's model, sized from its pegasus world instance, with a box world
/// collision and the wheel radius read from the render model's bones.

#include "lwvehiclemodel.h"

#include <string.h>

#include "xcore/containers/xmap.h"
#include "EASTL/map.h"
#include "physics/iphysical.h"
#include "rw/collision/aabbox.h"
#include "rw/collision/volume.h"
#include "rw/collision/featureintersection.h"
#include "rw/math/vpu/matrix44affine.h"
#include "score/trickpattern.h"
#include "util/collector.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/containers/xless.h"
#include "EASTL/fixed_hash_map.h"
#include "xcore/containers/xvector.h"
#include "assman/assetid.h"
#include "pegasus/pegasus.h"
#include "rw/core/resource/resourcetarget.h"
#include "scaffold/util/StringPool.h"
#include "pegasus/raindata.h"
#include "xcore/containers/xhash_map.h"
#include "xcore/containers/xstring.h"
#include "recipes/hat_types.h"
#include "recipes/recipedefs.h"
#include "assets/gameassetmanager.h"
#include "assman/asset.h"
#include "generated/attribsys/classes/livingworld_models.h"
#include "pegasus/rmodeldata.h"
#include "physics/physicsutility.h"
#include "recipes/characterschema.h"
#include "rw/collision/box.h"
#include "rw/core/bittable/bittable.h"
#include "rw/math/vpu/scalar.h"
#include "rw/physics/assemblydefinition.h"
#include "rw/physics/partdefinition.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "pegasus/cmodeldata.h"
#include "xcore/impl/print.h"
#include "xcore/impl/xallocator.h"

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > TheXAllocator;

namespace Sk8 {
namespace LivingWorld {

/// The recipe components of a character schema, by name.
typedef xcore::xmap<Util::PooledString, Schema::tComponent *, 38, 0, eastl::less<Util::PooledString> > ComponentMap;
/// A recipe component's models, by asset id.
typedef xcore::xmap<assman::cAssetID, Schema::tModel, 38, 0, eastl::less<assman::cAssetID> > ModelMap;
/// A model's levels of detail, by lod number.
typedef xcore::xmap<unsigned char, Schema::tLod, 38, 0, eastl::less<unsigned char> > LodMap;

/// The bone whose height gives the wheel radius.
#define WHEEL_BONE_NAME "LeftFront_wheel"

// 0x82B56DF8
#line 16
LWVehicleModel::LWVehicleModel() : mWheelRadius(0.0f)
{
}

// 0x82B56578
#line 20
LWVehicleModel::~LWVehicleModel()
{
}

/**
  \brief Finds the pegasus world instance of a vehicle that has a collision mesh: looks through the levels of
         detail of every model of every component of the vehicle's character schema (locked meanwhile) for one
         whose registered instance has a collision model with at least one mesh.
  \param assetID  The vehicle's asset (its character schema in the asset registry).
  \return         The first such instance, or NULL (logged) when the schema is missing or none has one.
*/
// 0x82B59BC0
#line 24
pegasus::tInstance *LWVehicleModel::GetValidtInstance(assman::cAssetID assetID)
{
    Schema::CharacterSchema *pRecipe = TheGameAssetManager::Get().GetRegistryObject<Schema::CharacterSchema>(assetID);

    XCORE_PRINT("LivingWorld", "Checking the ValidtInstance of Vehicle %#I64x\n", (unsigned __int64)assetID);

    if (pRecipe != NULL)
    {
        pRecipe->Lock(__FILE__, __LINE__);
        const ComponentMap &components = pRecipe->GetComponents();

        // The models and levels of detail are walked through copies (the binary copies each tModel and tLod).
        for (ComponentMap::const_iterator componentIt = components.begin(); componentIt != components.end(); ++componentIt)
        {
            Schema::tComponent *pComponent = componentIt->second;

            for (ModelMap::iterator modelIt = pComponent->models.begin(); modelIt != pComponent->models.end(); ++modelIt)
            {
                Schema::tModel mod = modelIt->second;

                for (LodMap::iterator lodIt = mod.lods.begin(); lodIt != mod.lods.end(); ++lodIt)
                {
                    Schema::tLod lod = lodIt->second;


                    pegasus::tInstance *pInstance = TheGameAssetManager::Get().GetRegistryObject<pegasus::tInstance>(lod.assetid);
                    if (pInstance != NULL)
                    {
                        pegasus::tCModelData *pCollisionModel = pInstance->m_pCModel;

                        if (pCollisionModel != NULL && pCollisionModel->m_iNumMeshes > 0)
                        {
                            pRecipe->Unlock();
                            return pInstance;
                        }
                    }
                }
            }
        }
        pRecipe->Unlock();
    }

    XCORE_PRINT("LivingWorld", "Vehicle %#I64x does not have a collision volume\n", (unsigned __int64)assetID);

    return NULL;
}

/**
  \brief Creates the model: from the vehicle's mesh when it has a collision mesh (CreateFromMesh), otherwise sized
         by the recipe's livingworld_models Model_Dimensions, with its Wheel_Radius, and created as a plain LWModel.
  \param assetID    The vehicle's asset.
  \param recipeKey  The recipe's attribute collection key.
  \return           Whether the model was created.
*/
// 0x82B5A328
#line 71
bool LWVehicleModel::Create(assman::cAssetID assetID, unsigned __int64 recipeKey)
{
    bool created = CreateFromMesh(assetID, recipeKey);

    if (!created)
    {

        Attrib::Gen::livingworld_models vehicleModelAttribs(recipeKey, 0);
        SetDimensions(vehicleModelAttribs.Model_Dimensions());
        SetWheelRadius(rw::math::vpu::VecFloat(vehicleModelAttribs.Wheel_Radius()));

        created = LWModel::Create(assetID, recipeKey);
    }

    return created;
}

/**
  \brief The wheel radius of a render model: the height (absolute y of the translation row of the inverse bind
         pose matrix) of the bone named pBoneName.
  \param pRenderModelData  The vehicle's render model.
  \param pBoneName         Name of the wheel bone.
  \return                  The radius, or 0 when the model has no such bone.
*/
// 0x82B55B98
#line 88
rw::math::vpu::VecFloat LWVehicleModel::GetWheelRadiusFromModelData(const pegasus::tRModelData *pRenderModelData, const char *pBoneName) const
{
    rw::math::vpu::VecFloat wheelRadius(0.0f);

    for (unsigned int boneIndex = 0; boneIndex < pRenderModelData->m_iNumBones; ++boneIndex)
    {
        if (strcmp((const char *)pRenderModelData->m_pBoneNameTable[boneIndex], pBoneName) == 0)
        {
            wheelRadius = rw::math::vpu::Abs(pRenderModelData->m_pIBPMatrices[boneIndex].GetW().GetY());
            break;
        }
    }

    return wheelRadius;
}

/**
  \brief Builds the world collision (high LOD): one box of the model's dimensions, with the model's collision
         culling table.
*/
// 0x82B55C78
#line 107
void LWVehicleModel::CreateWorldCollisionDefinition()
{
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_LivingWorld);

    rw::math::vpu::Vector3 halfDimensions = GetDimensions() * 0.5f;


    rw::collision::BoxVolume *pBox = Physics::PhysicsUtility::CreateCollisionBox(allocator, halfDimensions.GetX(), halfDimensions.GetY(), halfDimensions.GetZ());



    mpWorldCollisionModelHiLOD = Physics::PhysicsUtility::CreateAssemblyDefinition(allocator, 1, 0);
    mpWorldCollisionModelHiLOD->PartDef(0).SetVolume(pBox);
    mpWorldCollisionModelHiLOD->SetCullingTable(GetCollisionCullingTable());
    mIsWorldCollisionModelHiLODFromPipe = false;
}

/**
  \brief Creates the model from the vehicle's pegasus world instance: the dimensions of its render model's bounding
         box, the wheel radius from the render model's bones, the collision culling table, the box world collision
         (CreateWorldCollisionDefinition) and a skater collision assembly holding the first mesh of its collision
         model.
  \param assetID    The vehicle's asset.
  \param recipeKey  The recipe's attribute collection key (unused).
  \return           false when the vehicle has no instance with a render model and a collision mesh.
*/
// 0x82B5A070
#line 124
bool LWVehicleModel::CreateFromMesh(assman::cAssetID assetID, unsigned __int64 recipeKey)
{
    pegasus::tInstance *pInstance = GetValidtInstance(assetID);
    if (pInstance == NULL)
    {
        return false;
    }

    pegasus::tRModelData *pRenderModel = pInstance->m_pRModel;
    pegasus::tCModelData *pCollisionModel = pInstance->m_pCModel;

    if (pRenderModel == NULL || pCollisionModel == NULL || pCollisionModel->m_iNumMeshes < 1)
    {
        return false;
    }

    mAssetID = assetID;

    SetDimensions(rw::math::vpu::Vector3((pRenderModel->m_BBox.m_Max - pRenderModel->m_BBox.m_Min).GetVector()));
    SetWheelRadius(GetWheelRadiusFromModelData(pRenderModel, WHEEL_BONE_NAME));


    CreateCollisionCullingTable(kLWModelCullingTable, 4);

    CreateWorldCollisionDefinition();

    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_LivingWorld);
    rw::collision::Volume *pVolume = pCollisionModel->m_pMeshTable[0].m_Mesh.m_pVolume;


    mpSkaterCollisionModel = Physics::PhysicsUtility::CreateAssemblyDefinition(allocator, 1, 0);
    mpSkaterCollisionModel->PartDef(0).SetVolume(pVolume);
    mpSkaterCollisionModel->SetCullingTable(GetCollisionCullingTable());
    mIsSkaterCollisionModelFromPipe = true;

    return true;
}

} // namespace LivingWorld
} // namespace Sk8

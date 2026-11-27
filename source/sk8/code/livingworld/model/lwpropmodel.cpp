// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::LWPropModel: a prop's model, sized and given collision from its pegasus world instance.

#include "lwpropmodel.h"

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
#include "rw/core/bittable/bittable.h"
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

// 0x82B56F20
#line 15
LWPropModel::LWPropModel()
{
}

// 0x82B565E0
#line 19
LWPropModel::~LWPropModel()
{
}

/**
  \brief Finds the pegasus world instance of a prop that has a collision mesh: looks through the levels of
         detail of every model of every component of the prop's character schema (locked meanwhile) for one
         whose registered instance has a collision model with at least one mesh.
  \param assetID  The prop's asset (its character schema in the asset registry).
  \return         The first such instance, or NULL (logged) when the schema is missing or none has one.
*/
// 0x82B59590
#line 23
pegasus::tInstance *LWPropModel::GetValidtInstance(assman::cAssetID assetID)
{
    Schema::CharacterSchema *pRecipe = TheGameAssetManager::Get().GetRegistryObject<Schema::CharacterSchema>(assetID);

    XCORE_PRINT("LivingWorld", "Checking the ValidtInstance of Prop %#I64x\n", (unsigned __int64)assetID);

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

    XCORE_PRINT("LivingWorld", "Prop %#I64x does not have a collision volume\n", (unsigned __int64)assetID);

    return NULL;
}

/**
  \brief Creates the model: from the prop's mesh when it has a collision mesh (CreateFromMesh), otherwise sized
         by the recipe's livingworld_models Model_Dimensions and created as a plain LWModel.
  \param assetID    The prop's asset.
  \param recipeKey  The recipe's attribute collection key.
  \return           Whether the model was created.
*/
// 0x82B5A228
#line 70
bool LWPropModel::Create(assman::cAssetID assetID, unsigned __int64 recipeKey)
{
    bool created = CreateFromMesh(assetID, recipeKey);

    if (!created)
    {

        Attrib::Gen::livingworld_models propModelAttribs(recipeKey, 0);
        SetDimensions(propModelAttribs.Model_Dimensions());

        created = LWModel::Create(assetID, recipeKey);
    }

    return created;
}

/**
  \brief Creates the model from the prop's pegasus world instance: the dimensions of its render model's bounding
         box, and world (high LOD) and skater collision assemblies that both hold the first mesh of its collision
         model, with the model's collision culling table.
  \param assetID    The prop's asset.
  \param recipeKey  The recipe's attribute collection key (unused).
  \return           false when the prop has no instance with a render model and a collision mesh.
*/
// 0x82B59A40
#line 86
bool LWPropModel::CreateFromMesh(assman::cAssetID assetID, unsigned __int64 recipeKey)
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

    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_LivingWorld);

    rw::collision::Volume *pVolume = pCollisionModel->m_pMeshTable[0].m_Mesh.m_pVolume;

    // Both collision models are the pipeline's collision mesh.
    mIsWorldCollisionModelHiLODFromPipe = true;
    mIsSkaterCollisionModelFromPipe = true;


    rw::BitTable *pCullingTable = GetCollisionCullingTable();

    mpWorldCollisionModelHiLOD = Physics::PhysicsUtility::CreateAssemblyDefinition(allocator, 1, 0);
    mpWorldCollisionModelHiLOD->PartDef(0).SetVolume(pVolume);
    mpWorldCollisionModelHiLOD->SetCullingTable(pCullingTable);

    mpSkaterCollisionModel = Physics::PhysicsUtility::CreateAssemblyDefinition(allocator, 1, 0);
    mpSkaterCollisionModel->PartDef(0).SetVolume(pVolume);
    mpSkaterCollisionModel->SetCullingTable(pCullingTable);

    return true;
}

} // namespace LivingWorld
} // namespace Sk8

// (c) Electronic Arts. All Rights Reserved.
/// \file
/// CharacterSchema: a character recipe (components, models, LODs, materials), the arenas it loads,
/// the tInstance arrays the presentation draws, recipe replacement, texture stamping and packing.
#include "characterschema.h"

#include "characterrecipeloader.h"
#include "recipehelperfunctions.h"
#include "schemamanager.h"
#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "assman/asset.h"
#include "render/imageoperateman.h"
#include "render/renderman.h"
#include "Util/ByteStream.h"
#include "EASTL/algorithm.h"

#include <stdio.h>
#include <string.h>

namespace Schema {

typedef SingletonHolder<SchemaManager, DynamicMemorySingletonTypeTraits<SchemaManager> > SchemaManagerSingleton;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerSingleton;
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > XAllocatorSingleton;

typedef xcore::xmap<Util::PooledString, tComponent *, 38, 0, eastl::less<Util::PooledString> > ComponentMap;
typedef xcore::xmap<assman::cAssetID, tModel, 38, 0, eastl::less<assman::cAssetID> > ModelMap;
typedef xcore::xmap<unsigned char, tLod, 38, 0, eastl::less<unsigned char> > LodMap;
typedef xcore::xmap<assman::cAssetID, tMaterial, 38, 0, eastl::less<assman::cAssetID> > MaterialVariantMap;
typedef xcore::xvector<tMaterialInstance, 38, 0> MaterialInstanceVector;
typedef xcore::xfixed_hash_map<Util::PooledString, tShaderParam, 38, 0, 4, 2, 1, xcore::hash<Util::PooledString>, eastl::equal_to<Util::PooledString>, 0> ShaderParamMap;
typedef xcore::xvector<assman::cAssetID, 38, 0> AssetIDVector;
typedef xcore::xhash_map<assman::cAssetID, eastl::pair<renderengine::Texture *, rw::Resource>, 38, 0, eastl::hash<assman::cAssetID>, eastl::equal_to<assman::cAssetID>, 0> CreatedTextureMap;
typedef xcore::xhash_map<assman::cAssetID, assman::cAssetID, 38, 0, eastl::hash<assman::cAssetID>, eastl::equal_to<assman::cAssetID>, 0> SwappedTextureMap;

/// Version of the Pack format (Unpack rejects any other).
enum { kSchemaPackVersion = 4 };

const char *CharacterSchema::categoryMapping[6] = { "marquee", "livingworld", "vehicle", "createacharacter", "undefined", "test" };

/**
  \brief Creates an empty schema (state undefined) holding one reference.
  \param clone  How the schema clones the tInstances it binds.
*/
// 0x82ECE538
#line 29
CharacterSchema::CharacterSchema(CharacterSchema::tInstanceCloneType clone)
    : mRecipeName("")
    , mSchemaName("none")
    , mCompositeAsset()
    , mAssetID(assman::kNullAssetID)
    , mState(undefined)
    , mCategory(Category_Undefined)
    , mMemCategory(kMemCategory_CharUnknown)
    , mCreatedFromXmlFile(true)
    , mTInstanceCloneType(clone)
    , mVersion(0.0f)
    , mGeoToLoad()
    , mTexToLoad()
    , mArenasToLoad()
    , mSchemaDeletedListeners()
    , mSchemaDeletedListenersMutex(NULL, true)
    , mSchemaModelChangingListeners()
    , mSchemaModelChangingListenersMutex(NULL, true)
    , mNumPendingOperationListenersRemaining(0)
    , mComponentsToUnLoadAndDelete()
    , mAddedTInstances()
    , mToBeRemovedTInstances()
    , mSchemaMutex(NULL, true)
    , mRefCount(1)
    , mCharacterLods(NULL)
    , mNumCharacterLods(0)
#line 34
{
}

/// Deletes the components (their cloned tInstances, arena references and created textures) and the
/// tInstance arrays. The schema must be out of the registry, unreferenced, unlocked and listener-free.
// 0x82EDA260
#line 39
CharacterSchema::~CharacterSchema()
{
    XCORE_ASSERT(mRefCount==0);
    XCORE_ASSERT(mSchemaDeletedListeners.size() == 0);
    XCORE_ASSERT(mSchemaModelChangingListeners.size() == 0);
    XCORE_ASSERT(mSchemaMutex.GetLockCount() == 0);

    XCORE_ASSERT_MSG(GameAssetManagerSingleton::Get().GetRegistryAsset(mAssetID) == NULL, "The schema being deleted is still in the registry - are you trying to just call delete on the pointer? You must use RequestUnload() in the SchemaManager");


    for (ComponentMap::iterator it = mCompositeAsset.begin(); it != mCompositeAsset.end(); )
    {
        tComponent *comp = it->second;

        for (ModelMap::iterator modelIt = comp->models.begin(); modelIt != comp->models.end(); ++modelIt)
        {
            tModel *model = &modelIt->second;
            DeleteAnyClonedTInstancesOfModel(model);
            DeRefArenasOfModel(model);
        }
        FreeComponentsCreatedTextures(comp);
        delete comp;
        it = mCompositeAsset.erase(it);
    }

    DestroyTInstanceArray();

    XCORE_PRINT("Schema", "---- schema %s::%s(%#I64x) deleted\n", mSchemaName.c_str(), mRecipeName.c_str(), mAssetID);
}

/**
  \brief Sets the schema's asset ID (the schema must be locked).
  \param assetId  The ID it is registered under.
*/
// 0x82EB6DF0
#line 71
void CharacterSchema::SetAssetID(assman::cAssetID assetId)
{
    XCORE_ASSERT(mSchemaMutex.GetLockCount()==1);
    mAssetID = assetId;
}

/**
  \brief Locks the schema and remembers who locked it.
  \param filename     Source file of the caller.
  \param line_number  Line of the caller.
*/
// 0x82EB6E68
#line 80
void CharacterSchema::Lock(const char *filename, int line_number)
{
    mSchemaMutex.Lock();

    XCORE_ASSERT(mSchemaMutex.GetLockCount()==1);

    XCORE_ASSERT(strlen(filename) < 245);
    sprintf(mCallerDescription, "%s line:%4d\n", filename, line_number);
}

/// Unlocks the schema (it must be locked once).
// 0x82EB6F48
#line 100
void CharacterSchema::Unlock()
{
    XCORE_ASSERT(mSchemaMutex.GetLockCount()==1);
    mSchemaMutex.Unlock();
}

/**
  \brief Loads (adds a reference to) the geometry and texture arenas a model's LODs use.
  \param model  The model.
*/
// 0x82ECBA48
#line 107
void CharacterSchema::RefArenasOfModel(const tModel *model)
{
    {

        AssetIDVector geoIDs = GetLoadedModelGeoArenas(model);
        for (AssetIDVector::iterator it = geoIDs.begin(); it != geoIDs.end(); ++it)
        {
            // Each load adds a reference to an arena that is already loaded.

            SchemaManagerSingleton::Get().LoadArena(*it, mMemCategory);
        }
    }

    {

        AssetIDVector texIDs = GetLoadedModelTextureArenas(model);
        for (AssetIDVector::iterator it = texIDs.begin(); it != texIDs.end(); ++it)
        {


            SchemaManagerSingleton::Get().LoadArena(*it, mMemCategory);
        }
    }
}

/**
  \brief Unloads (drops a reference to) the geometry and texture arenas a model's LODs use.
  \param model  The model.
*/
// 0x82ECBC70
#line 133
void CharacterSchema::DeRefArenasOfModel(const tModel *model)
{
    {

        AssetIDVector geoIDs = GetLoadedModelGeoArenas(model);
        for (AssetIDVector::iterator it = geoIDs.begin(); it != geoIDs.end(); ++it)
        {


            XCORE_PRINT("SchemaDebug", "+-+-+- requesting unload of a GEO rx2 : (%#I64x)\n", *it);
            SchemaManagerSingleton::Get().UnloadArena(*it);
        }
    }

    {

        AssetIDVector texIDs = GetLoadedModelTextureArenas(model);
        for (AssetIDVector::iterator it = texIDs.begin(); it != texIDs.end(); ++it)
        {


            XCORE_PRINT("SchemaDebug", "+-+-+- requesting unload of a TEXTURE rx2 : (%#I64x)\n", *it);
            SchemaManagerSingleton::Get().UnloadArena(*it);
        }
    }
}

/**
  \brief Destroys the tInstance clones the model's LODs own (not the shared "missing model" instance).
  \param mod  The model.
*/
// 0x82EC7000
#line 161
void CharacterSchema::DeleteAnyClonedTInstancesOfModel(tModel *mod)
{

    pegasus::tInstance *missingModelTInstance = GameAssetManagerSingleton::Get().GetRegistryAsset(SchemaManagerSingleton::Get().GetMissingModelTInstance())->AssetObject<pegasus::tInstance>();

    for (LodMap::iterator lodIt = mod->lods.begin(); lodIt != mod->lods.end(); ++lodIt)
    {
        tLod *lod = &lodIt->second;













        if (lod->p_instance != missingModelTInstance && lod->p_instance != NULL)
        {
            switch (mTInstanceCloneType)
            {
            case CloneType_NoClone:
                break;
            case CloneType_MaterialClone:
                DestroyCloneTInstanceMaterial(lod->p_instance);
                break;
            case CloneType_EverythingButBlendTargetsClone:
                DestroyCloneTInstanceEverythingButBlendTargets(lod->p_instance, &lod->p_instanceCloneResources);
                break;
            default:
                XCORE_ASSERT(0);
                break;
            }
        }
    }
}

/**
  \brief Lists the geometry arenas loaded for a model's LODs.
  \param mod    The model.
  \return       The loaded geometry arena IDs.
*/
// 0x82ECA068
#line 203
xcore::xvector<assman::cAssetID,38,0> CharacterSchema::GetLoadedModelGeoArenas(const tModel *mod) const
{



    AssetIDVector arenas;
    for (LodMap::const_iterator lodIt = mod->lods.begin(); lodIt != mod->lods.end(); ++lodIt)
    {
        const tLod *lod = &lodIt->second;
        if (lod->loadedassetid != assman::kNullAssetID)
        {
            arenas.push_back(lod->loadedassetid);
        }
    }

    return arenas;
}

/**
  \brief Lists the texture arenas loaded for the shader parameters of a model's materials.
  \param mod    The model.
  \return       The loaded texture arena IDs.
*/
// 0x82ECA130
#line 221
xcore::xvector<assman::cAssetID,38,0> CharacterSchema::GetLoadedModelTextureArenas(const tModel *mod) const
{
    AssetIDVector arenas;


    for (LodMap::const_iterator lodIt = mod->lods.begin(); lodIt != mod->lods.end(); ++lodIt)
    {
        for (MaterialInstanceVector::const_iterator matInstIt = lodIt->second.materialinstances.begin(); matInstIt != lodIt->second.materialinstances.end(); ++matInstIt)
        {
            for (MaterialVariantMap::const_iterator variantIt = matInstIt->materialVariants.begin(); variantIt != matInstIt->materialVariants.end(); ++variantIt)
            {


                for (ShaderParamMap::const_iterator paramIt = variantIt->second.shaderparams.begin(); paramIt != variantIt->second.shaderparams.end(); ++paramIt)
                {
                    const tShaderParam *param = &paramIt->second;

                    if (param->loadedassetid != assman::kNullAssetID)
                    {



                        arenas.push_back(param->loadedassetid);
                    }
                }
            }
        }
    }

    return arenas;
}

/**
  \brief The tInstance array of one LOD.
  \param lod_level  The LOD.
*/
// 0x82EB6FB8
#line 253
const pegasus::tInstance **CharacterSchema::GetTInstances(int lod_level) const
{
    XCORE_ASSERT(lod_level < mNumCharacterLods);
    return const_cast<const pegasus::tInstance **>(mCharacterLods[lod_level].mModelInstances);
}

/**
  \brief Lists the bound tInstances of one LOD over the shown components.
  \param lod_level  The LOD.
  \return           The tInstances.
*/
// 0x82ECCB68
#line 259
xcore::xvector<pegasus::tInstance *,38,0> CharacterSchema::GetAllTInstancesOfLod(const int lod_level) const
{
    xcore::xvector<pegasus::tInstance *,38,0> instances;


    for (ComponentMap::const_iterator compIt = mCompositeAsset.begin(); compIt != mCompositeAsset.end(); ++compIt)
    {
        const tComponent *comp = compIt->second;
        if (ShouldShowComponent(compIt->first))
        {
            for (ModelMap::const_iterator modelIt = comp->models.begin(); modelIt != comp->models.end(); ++modelIt)
            {
                const tModel *model = &modelIt->second;

                for (LodMap::const_iterator lodIt = model->lods.begin(); lodIt != model->lods.end(); ++lodIt)
                {
                    const tLod *lod = &lodIt->second;
                    const char lodLevel = lodIt->first;

                    if (lod->p_instance != NULL && lodLevel == lod_level)
                    {



                        instances.push_back(lod->p_instance);
                    }
                }
            }
        }
    }


    return instances;
}

/// Unloads the geometry arenas of every LOD (only schemas that clone everything but the blend
/// targets own their geometry). The schema must be locked.
// 0x82EBD4E8
#line 295
void CharacterSchema::UnloadGeoArenas()
{
    XCORE_ASSERT(mSchemaMutex.GetLockCount()==1);

    XCORE_ASSERT(mTInstanceCloneType == CloneType_EverythingButBlendTargetsClone);


    for (ComponentMap::iterator compIt = mCompositeAsset.begin(); compIt != mCompositeAsset.end(); ++compIt)
    {
        tComponent *comp = compIt->second;

        for (ModelMap::iterator modelIt = comp->models.begin(); modelIt != comp->models.end(); ++modelIt)
        {
            tModel *model = &modelIt->second;


            for (LodMap::iterator lodIt = model->lods.begin(); lodIt != model->lods.end(); ++lodIt)
            {
                tLod *lod = &lodIt->second;
                if (lod->loadedassetid != assman::kNullAssetID)
                {
                    SchemaManagerSingleton::Get().UnloadArena(lod->loadedassetid);
                    lod->loadedassetid = assman::kNullAssetID;
                }
            }
        }
    }
}

/**
  \brief Adds a component under a name; a second component of the same name is reported and not
         added. The schema must be locked.
  \param name  The component name.
  \param comp  The component.
*/
// 0x82ED05B0
#line 329
void CharacterSchema::AddComponent(const char *name, tComponent *comp)
{
    XCORE_ASSERT(mSchemaMutex.GetLockCount()==1);

    ComponentMap::iterator it = mCompositeAsset.find(Util::PooledString(name));
    if (it == mCompositeAsset.end())
    {

        mCompositeAsset[Util::PooledString(name)] = comp;
    }
    else
    {
        XCORE_SPAM("-- ERROR -- trying to add another component with the same name (%s), check your recipe (%s::%s)\n", name, mSchemaName.c_str(), mRecipeName.c_str());
    }
}

/// Works out the arenas the schema needs and requests their loads. The schema must be locked and
/// in state schemaLoaded.
// 0x82ED01A8


void CharacterSchema::Load()
{
    XCORE_ASSERT(mSchemaMutex.GetLockCount()==1);
    XCORE_ASSERT(mState == schemaLoaded);

    ExtractAssetList();
    RequestPendingLoads();

    // RequestPendingLoads keeps the arenas in mArenasToLoad until each one is added or missing.

    XCORE_ASSERT_MSG(!mArenasToLoad.empty(), "Trying to load a completely empty schema?");

}

/**
  \brief Binds a registered tInstance to every LOD that names it and has none yet, cloning it as the
         schema's clone type says.
  \param assetID   The tInstance's asset ID.
  \param category  Asset category (unused).
*/
// 0x82EC71D0
#line 369
void CharacterSchema::AddtInstance(assman::cAssetID assetID, const char *category)
{
    if (mState == schemaLoaded)
    {

        // Several LODs (of several components) may share one tInstance asset.
        for (ComponentMap::iterator compIt = mCompositeAsset.begin(); compIt != mCompositeAsset.end(); ++compIt)
        {
            tComponent *comp = compIt->second;

            for (ModelMap::iterator modelIt = comp->models.begin(); modelIt != comp->models.end(); ++modelIt)
            {
                tModel *model = &modelIt->second;
                for (LodMap::iterator lodIt = model->lods.begin(); lodIt != model->lods.end(); ++lodIt)
                {
                    tLod *lod = &lodIt->second;

                    if (lod->assetid == assetID)
                    {
                        // The asset is registered: it is the one the loader just added.

                        pegasus::tInstance *instance = GameAssetManagerSingleton::Get().GetRegistryAsset(assetID)->AssetObject<pegasus::tInstance>();


                        if (lod->p_instance == NULL)
                        {
                            XCORE_PRINT("SchemaDebug", "--------- found a matching tInstance (%s::%s) %#I64x\n", GetSchemaName(), GetInstanceName(), assetID);

                            switch (mTInstanceCloneType)
                            {
                            case CloneType_NoClone:
                                lod->p_instance = instance;
                                break;
                            case CloneType_MaterialClone:
                                lod->p_instance = CloneTInstanceMaterial(instance);
                                break;
                            case CloneType_EverythingButBlendTargetsClone:
                                XCORE_ASSERT(lod->p_instanceCloneResources == NULL);
                                lod->p_instance = CloneTInstanceEverythingButBlendTargets(instance, &lod->p_instanceCloneResources);
                                break;
                            default:
                                XCORE_ASSERT_MSG(false, "Unknown Clone Type!\n");
                                break;
                            }
                        }
                    }
                }
            }
        }
    }




}

/**
  \brief Whether a component is drawn: the beard is not when the schema has a rostral (the beard is
         stamped into the rostral's texture instead, see StampTextures).
  \param comp_name  The component name.
*/
// 0x82EC7440
#line 426
bool CharacterSchema::ShouldShowComponent(const Util::PooledString &comp_name) const
{
    bool hiddenByRostral = comp_name == "Beard" && mCompositeAsset.find("Rostral") != mCompositeAsset.end();
    return !hiddenByRostral;




}

/// Binds the "missing model" tInstance to every LOD of the shown components that has none.
// 0x82EC7510
void CharacterSchema::BindAllNullTInstancesToMissingGeo()
{
    pegasus::tInstance *missingModelTInstance = GameAssetManagerSingleton::Get().GetRegistryAsset(SchemaManagerSingleton::Get().GetMissingModelTInstance())->AssetObject<pegasus::tInstance>();




    for (ComponentMap::iterator compIt = mCompositeAsset.begin(); compIt != mCompositeAsset.end(); ++compIt)
    {

        tComponent *comp = compIt->second;

        if (ShouldShowComponent(compIt->first))
        {


            for (ModelMap::iterator modelIt = comp->models.begin(); modelIt != comp->models.end(); ++modelIt)
            {
                tModel *model = &modelIt->second;
                for (LodMap::iterator lodIt = model->lods.begin(); lodIt != model->lods.end(); ++lodIt)
                {
                    tLod *lod = &lodIt->second;

                    if (lod->p_instance == NULL)
                    {

                        lod->p_instance = missingModelTInstance;
                    }
                }
            }
        }
    }
}

/// Builds the per-LOD tInstance arrays from the bound LODs of the shown components; with nothing
/// bound at all, everything is bound to the "missing model" geometry first.
// 0x82EC76B0
#line 479
void CharacterSchema::BuildTInstanceArray()
{

    DestroyTInstanceArray();

    // Count the LODs: one more than the highest LOD level that has a tInstance.
    bool foundTInstance = false;
    mNumCharacterLods = 0;



    for (ComponentMap::iterator compIt = mCompositeAsset.begin(); compIt != mCompositeAsset.end(); ++compIt)
    {

        tComponent *comp = compIt->second;

        if (ShouldShowComponent(compIt->first))
        {

            for (ModelMap::iterator modelIt = comp->models.begin(); modelIt != comp->models.end(); ++modelIt)
            {
                tModel *model = &modelIt->second;
                for (LodMap::iterator lodIt = model->lods.begin(); lodIt != model->lods.end(); ++lodIt)
                {
                    tLod *lod = &lodIt->second;
                    if (lod->p_instance != NULL)
                    {



                        foundTInstance = true;


                        int numLods = lodIt->first + 1;

                        if (numLods > mNumCharacterLods)
                        {
                            mNumCharacterLods = numLods;
                        }
                    }
                }
            }
        }
    }




    if (!foundTInstance)
    {
        XCORE_SPAM("--ERROR-- none of the specified geometry was able to be loaded for recipe %s::%s - binding all to \"missing model\" geometry\n", mSchemaName.c_str(), mRecipeName.c_str());



        BindAllNullTInstancesToMissingGeo();


        for (ComponentMap::iterator compIt = mCompositeAsset.begin(); compIt != mCompositeAsset.end(); ++compIt)
        {
            tComponent *comp = compIt->second;

            if (ShouldShowComponent(compIt->first))
            {
                for (ModelMap::iterator modelIt = comp->models.begin(); modelIt != comp->models.end(); ++modelIt)
                {
                    tModel *model = &modelIt->second;
                    for (LodMap::iterator lodIt = model->lods.begin(); lodIt != model->lods.end(); ++lodIt)
                    {
                        tLod *lod = &lodIt->second;
                        if (lod->p_instance != NULL)
                        {

                            foundTInstance = true;




                            int numLods = lodIt->first + 1;


                            if (numLods > mNumCharacterLods)
                            {
                                mNumCharacterLods = numLods;
                            }
                        }
                    }
                }
            }
        }
        XCORE_ASSERT(foundTInstance);
    }


    XCORE_ASSERT(mCharacterLods == 0);
    XCORE_ASSERT(mNumCharacterLods > 0);

    mCharacterLods = new (kMemCategory_Recipe, "CharacterSchema_CharacterLod", EA::Allocator::MEM_PERM) CharacterLod[mNumCharacterLods];

    for (int lodlevel = 0; lodlevel < mNumCharacterLods; ++lodlevel)
    {
        mCharacterLods[lodlevel].mNumParts = 0;
    }

    // Count the parts of each LOD.

    for (ComponentMap::iterator compIt = mCompositeAsset.begin(); compIt != mCompositeAsset.end(); ++compIt)
    {
        tComponent *comp = compIt->second;


        if (ShouldShowComponent(compIt->first))
        {

            for (ModelMap::iterator modelIt = comp->models.begin(); modelIt != comp->models.end(); ++modelIt)
            {
                tModel *model = &modelIt->second;
                for (LodMap::iterator lodIt = model->lods.begin(); lodIt != model->lods.end(); ++lodIt)
                {
                    tLod *lod = &lodIt->second;
                    if (lod->p_instance != NULL)
                    {


                        int lodlevel = lodIt->first;

                        ++mCharacterLods[lodlevel].mNumParts;
                    }
                }
            }
        }
    }

    // Allocate each LOD's array; mNumParts counts again while it is filled.
    for (int lodlevel = 0; lodlevel < mNumCharacterLods; ++lodlevel)
    {
        if (mCharacterLods[lodlevel].mNumParts != 0)
        {
            mCharacterLods[lodlevel].mModelInstances = new (kMemCategory_Recipe, "CharacterSchema_CharacterLod", EA::Allocator::MEM_PERM) pegasus::tInstance *[mCharacterLods[lodlevel].mNumParts];
        }
        else
        {
            mCharacterLods[lodlevel].mModelInstances = NULL;
        }
        mCharacterLods[lodlevel].mNumParts = 0;
    }

    for (ComponentMap::iterator compIt = mCompositeAsset.begin(); compIt != mCompositeAsset.end(); ++compIt)
    {
        tComponent *comp = compIt->second;
        if (!ShouldShowComponent(compIt->first))
        {
            continue;
        }

        for (ModelMap::iterator modelIt = comp->models.begin(); modelIt != comp->models.end(); ++modelIt)
        {
            tModel *model = &modelIt->second;
            for (LodMap::iterator lodIt = model->lods.begin(); lodIt != model->lods.end(); ++lodIt)
            {
                tLod *lod = &lodIt->second;
                if (lod->p_instance != NULL)
                {
                    int lodlevel = lodIt->first;

                    CharacterLod &characterLod = mCharacterLods[lodlevel];
                    // Asserted per part: the array is NULL for a LOD the count found empty.

                    XCORE_ASSERT(mCharacterLods[lodlevel].mModelInstances != NULL);
                    characterLod.mModelInstances[characterLod.mNumParts++] = lod->p_instance;
                }
            }
        }
    }
    XCORE_ASSERT_MSG(mCharacterLods[0].mNumParts != 0, "%s has no data in the lod level 0\n", mSchemaName.c_str());
}

/// Frees the per-LOD tInstance arrays.
// 0x82EB7038
#line 662
void CharacterSchema::DestroyTInstanceArray()
{
    if (mCharacterLods != NULL)
    {

        XCORE_ASSERT(mNumCharacterLods > 0);
        for (int lodlevel = 0; lodlevel < mNumCharacterLods; ++lodlevel)
        {
            delete[] mCharacterLods[lodlevel].mModelInstances;
        }
        delete[] mCharacterLods;

        mCharacterLods = NULL;
        mNumCharacterLods = 0;
    }
}


/**
  \brief Creates a recipe from this (master) schema: for each selected component, a copy of the
         chosen model whose material instances keep only the chosen material variant. The new
         recipe is registered, tracked and its assets requested. This schema must be locked.
  \param name                  Name of the new recipe (registered as "<schema>::<name>").
  \param selectionMap          Model and material variant to use, by component name.
  \param assetsLoadedCallback  Told when the recipe's assets are loaded.
  \param clone                 How the new recipe clones its tInstances.
  \return                      The new recipe.
*/
// 0x82ED5808
#line 687
CharacterSchema *CharacterSchema::CreateRecipeByComponentModelAndMaterialVariant(const char *name, const xcore::xmap<Util::PooledString,eastl::pair<assman::cAssetID,assman::cAssetID>,38,0,eastl::less<Util::PooledString> > &selectionMap, assman::cAssetRequestCallback *assetsLoadedCallback, const CharacterSchema::tInstanceCloneType clone) const
{
    Util::PooledString asset_id_string;

    asset_id_string.sprintf("%s::%s", mSchemaName.c_str(), name);
    assman::cAssetID recipe_id(asset_id_string.c_str());

    XCORE_ASSERT_MSG(GameAssetManagerSingleton::Get().GetRegistryAsset(recipe_id) == NULL, "--ERROR-- CreateRecipeByComponentModelAndMaterialVariant: Request to generate a recipe %s from schema %s was already found in the registry\n", name, mSchemaName.c_str());

    XCORE_ASSERT(mSchemaMutex.GetLockCount()==1);
    XCORE_ASSERT(this->mState == schemaLoaded);

    CharacterSchema *recipe = new (kMemCategory_Recipe, "CreateRecipeByComponentModelAndMaterialVariant", EA::Allocator::MEM_PERM) CharacterSchema(clone);
    recipe->mRecipeName = name;
    recipe->mSchemaName = mSchemaName.c_str();
    recipe->mAssetID = recipe_id;
    recipe->mState = schemaLoaded;
    recipe->mCategory = mCategory;
    recipe->mMemCategory = mMemCategory;
    recipe->mCreatedFromXmlFile = false;
    recipe->mVersion = mVersion;

    recipe->Lock(__FILE__, __LINE__);






    for (xcore::xmap<Util::PooledString, eastl::pair<assman::cAssetID, assman::cAssetID>, 38, 0, eastl::less<Util::PooledString> >::const_iterator selectionIt = selectionMap.begin(); selectionIt != selectionMap.end(); ++selectionIt)
    {
        const Util::PooledString &componentName = selectionIt->first;
        ComponentMap::const_iterator srcCompIt = mCompositeAsset.find(componentName);

        if (srcCompIt == mCompositeAsset.end())
        {

            XCORE_SPAM("--ERROR-- CreateRecipeByComponentModelAndMaterialVariant:  requested component (%s) not found (%s::%s)\n", componentName.c_str(), GetSchemaName(), GetInstanceName());
            continue;
        }

        const tComponent *srcComp = srcCompIt->second;
        tComponent *comp = new (kMemCategory_Recipe, "tComponent", EA::Allocator::MEM_PERM) tComponent;
        recipe->AddComponent(srcCompIt->first.c_str(), comp);

        assman::cAssetID chosenModelAssetID = selectionIt->second.first;
        assman::cAssetID chosenMaterialVariantAssetID = selectionIt->second.second;

        if (chosenModelAssetID == assman::kNullAssetID || chosenMaterialVariantAssetID == assman::kNullAssetID)
        {
            XCORE_PRINT("Schema", "--WARNING-- Recipe for replacing? Otherwise: CreateRecipeByComponentModelAndMaterialVariant: either requested model or material variant is NULL in component %s  (%s::%s)\n", componentName.c_str(), GetSchemaName(), GetInstanceName());
            continue;
        }

        ModelMap::const_iterator srcModelIt = srcComp->models.find(chosenModelAssetID);

        if (srcModelIt == srcComp->models.end())
        {

            XCORE_SPAM("--ERROR-- CreateRecipeByComponentModelAndMaterialVariant:  requested model (%#I64x) not found in component (%s) (%s::%s)\n", chosenModelAssetID, componentName.c_str(), GetSchemaName(), GetInstanceName());
        }

        // Binary bug, kept: a model that was not found is still copied, from the map's end
        // node (there is no continue after the report above).
        comp->models[chosenModelAssetID].lods = srcModelIt->second.lods;

        tModel *model = &comp->models[chosenModelAssetID];

        for (LodMap::iterator lodIt = model->lods.begin();
             lodIt != model->lods.end(); ++lodIt)
        {
            tLod *lod = &lodIt->second;

            XCORE_ASSERT(lod->p_instance == NULL);

            for (MaterialInstanceVector::iterator matInstIt = lod->materialinstances.begin();
                 matInstIt != lod->materialinstances.end(); ++matInstIt)
            {
                // Keep only the requested material variant of each material instance (or,
                // when it is missing, the first one).
                MaterialVariantMap::iterator variantIt = matInstIt->materialVariants.find(chosenMaterialVariantAssetID);

                if (variantIt != matInstIt->materialVariants.end())
                {


                    tMaterial selectedMaterialValue = variantIt->second;


                    matInstIt->materialVariants.clear();


                    matInstIt->materialVariants[chosenMaterialVariantAssetID] = selectedMaterialValue;
                }
                else
                {

                    XCORE_SPAM("--ERROR-- CreateRecipeByComponentModelAndMaterialVariant:  requested material variant (%#I64x) not found in requested model (%#I64x) in component %s (%s::%s)\n", chosenMaterialVariantAssetID, chosenModelAssetID, componentName.c_str(), GetSchemaName(), GetInstanceName());

                    if (matInstIt->materialVariants.size() != 0)
                    {
                        assman::cAssetID selectedMaterialKey = matInstIt->materialVariants.begin()->first;

                        tMaterial selectedMaterialValue = matInstIt->materialVariants.begin()->second;


                        matInstIt->materialVariants.clear();


                        matInstIt->materialVariants[selectedMaterialKey] = selectedMaterialValue;
                    }
                    else
                    {

                        matInstIt->materialVariants.clear();
                    }
                }
            }
        }
    }



    recipe->Unlock();

    SchemaManagerSingleton::Get().LoadSchemaAssets(recipe, assetsLoadedCallback, recipe->GetMemCategory());
    GameAssetManagerSingleton::Get().AddRegistryAsset(recipe_id, kAssetType_Schema, recipe);
    SchemaManagerSingleton::Get().TrackLoadedRecipe(recipe);

    return recipe;
}

/// Rebinds the material textures of every component's tInstances.
// 0x82ECA300
#line 819
void CharacterSchema::RebindToMaterials()
{
    for (ComponentMap::iterator compIt = mCompositeAsset.begin(); compIt != mCompositeAsset.end(); ++compIt)
    {
        RebindComponentToMaterial(compIt->second);
    }
}

/**
  \brief Points the material channels of a component's cloned tInstances at the textures the
         component's material asks for: a texture created by StampTextures, else a swapped
         texture, else the registered one (the missing texture when it is not registered).
  \param comp  The component.
*/
// 0x82EC8060
#line 830
void CharacterSchema::RebindComponentToMaterial(tComponent *comp)
{
    if (mTInstanceCloneType == CloneType_MaterialClone || mTInstanceCloneType == CloneType_EverythingButBlendTargetsClone)
    {






        for (ModelMap::iterator mod_it = comp->models.begin(); mod_it != comp->models.end(); ++mod_it)
        {
            tModel *model = &mod_it->second;


            for (LodMap::iterator lod_it = model->lods.begin(); lod_it != model->lods.end(); ++lod_it)
            {
                tLod *lod = &lod_it->second;

                if (lod->p_instance == NULL)
                    return;

                if (lod->materialinstances.size() == 0)
                {
                    XCORE_PRINT("Schema", "--ERROR-- RebindComponentToMaterial: lod with no material instances (%s::%s)\n", GetSchemaName(), GetInstanceName());
                    continue;
                }

                if (lod->materialinstances.size() > 1)
                {
                    XCORE_PRINT("Schema", "--WARNING-- RebindComponentToMaterial: lod with > 1 material instance, we only rebind the first (%s::%s)\n", GetSchemaName(), GetInstanceName());
                }

                tMaterialInstance *matInst = &lod->materialinstances[0];

                if (matInst->materialVariants.size() == 0)
                {
                    XCORE_PRINT("Schema", "--ERROR-- RebindComponentToMaterial: material instances with no material variants (%s::%s)\n", GetSchemaName(), GetInstanceName());
                    continue;
                }

                if (matInst->materialVariants.size() > 1)
                {
                    XCORE_PRINT("Schema", "--WARNING-- RebindComponentToMaterial: lod with > 1 material variant, we only rebind the first (%s::%s)\n", GetSchemaName(), GetInstanceName());
                }





                pegasus::tRModelData *rmodel = lod->p_instance->m_pRModel;
                tMaterial *material = &matInst->materialVariants.begin()->second;
                for (int meshLoop = 0; meshLoop < rmodel->m_iNumMeshes; ++meshLoop)
                {
                    pegasus::tRMaterial *rmaterial = rmodel->m_pMeshTable[meshLoop].m_pMaterial;
                    for (unsigned int channelIndex = 0; channelIndex < rmaterial->m_uiNumChannels; ++channelIndex)
                    {
                        const char *channelName = reinterpret_cast<const char *>(rmaterial->m_pChannels[channelIndex].m_ShaderInput.Pointer);

                        // The shader's "eccentric" input takes the recipe's "detail" texture.
                        ShaderParamMap::iterator param_iter;
                        if (rw::core::stdc::StringCompare("eccentric", channelName) == 0)
                            param_iter = material->shaderparams.find("detail");
                        else
                            param_iter = material->shaderparams.find(channelName);

                        if (param_iter != material->shaderparams.end())
                        {
                            tShaderParam *param = &param_iter->second;
                            renderengine::Texture *texture;
                            assman::cAsset *asset;

                            CreatedTextureMap::iterator created_tex_it = comp->createdTextures.find(param->assetid);
                            SwappedTextureMap::iterator swapped_tex_it = comp->swappedTextures.find(param->assetid);

                            if (created_tex_it != comp->createdTextures.end())
                            {
                                texture = created_tex_it->second.first;
                            }
                            else if (swapped_tex_it != comp->swappedTextures.end())
                            {

                                assman::cAssetID swappedTextureID = swapped_tex_it->second;
                                asset = GameAssetManagerSingleton::Get().GetRegistryAsset(swappedTextureID);
                                if (asset == NULL)
                                {
                                    XCORE_SPAM("--ERROR-- RebindComponentToMaterial: unable to find swapped texture %#I64x for channel %s in registry\n", swappedTextureID, channelName);
                                    asset = GameAssetManagerSingleton::Get().GetRegistryAsset(Sk8::Render::GfxMan->GetMissingTexture());
                                }
                                texture = asset->AssetObject<tGameTextureAsset>()->mTexture;


                            }
                            else
                            {
                                asset = GameAssetManagerSingleton::Get().GetRegistryAsset(param->assetid);

                                if (asset == NULL)
                                {
                                    XCORE_SPAM("--ERROR-- RebindComponentToMaterial: unable to find texture %#I64x for channel %s in registry\n", param->assetid, channelName);

                                    param->assetid = Sk8::Render::GfxMan->GetMissingTexture();
                                    asset = GameAssetManagerSingleton::Get().GetRegistryAsset(Sk8::Render::GfxMan->GetMissingTexture());
                                }
                                tGameTextureAsset *textureAsset = asset->AssetObject<tGameTextureAsset>();
                                texture = textureAsset->mTexture;
                            }

                            rmaterial->m_pChannels[channelIndex].m_pStream = texture;
                        }
                    }
                }
            }
        }
    }
}

/**
  \brief Tells the deleted listeners the schema is going; each one answers with
         ListenerDeletedCompleted.
  \param sentNotifications  Set to whether any listener was told.
*/
// 0x82EBAC28
#line 945
void CharacterSchema::NotifyOfUnload(bool &sentNotifications)
{
    XCORE_ASSERT(mNumPendingOperationListenersRemaining == 0);

    if (mSchemaDeletedListeners.empty())
    {
        sentNotifications = false;
    }
    else
    {
        for (xcore::xvector<ISchemaDeletedListener *,38,0>::iterator it = mSchemaDeletedListeners.begin(); it != mSchemaDeletedListeners.end(); ++it)
        {
            ++mNumPendingOperationListenersRemaining;
            (*it)->SchemaDeleted(mAssetID);
        }
        sentNotifications = true;
    }
}

/// A deleted listener finished; the last one moves the schema manager's front request on to the
/// unload.
// 0x82EBD678
#line 964
void CharacterSchema::ListenerDeletedCompleted()
{

    EA::Thread::AutoMutex lock(mSchemaDeletedListenersMutex);

    XCORE_ASSERT(this->mNumPendingOperationListenersRemaining > 0);

    --mNumPendingOperationListenersRemaining;

    if (mNumPendingOperationListenersRemaining == 0)
    {

        SchemaManagerSingleton::Get().UpdateFrontRequestState(SchemaManager::RequestState_Unload);
    }
}

/**
  \brief Replaces the components this schema shares with another schema by copies of the other's
         (the old ones wait in mComponentsToUnLoadAndDelete until ReplaceCleanUp), referencing their
         arenas and cloning their tInstances; the tInstances added and to be removed are collected
         for the models-changing listeners.
  \param operande              The schema whose components replace this one's.
  \param requiresTextureStamp  Set to whether the result needs StampTextures.
*/
// 0x82ED62F8
#line 984
void CharacterSchema::Replace(const CharacterSchema *operande, bool &requiresTextureStamp)
{








    XCORE_ASSERT(mAddedTInstances.empty());
    XCORE_ASSERT(mToBeRemovedTInstances.empty());


    for (ComponentMap::const_iterator srccomp_it = operande->mCompositeAsset.begin();
         srccomp_it != operande->mCompositeAsset.end(); ++srccomp_it)
    {
        Util::PooledString curSrcCompName = srccomp_it->first;


        ComponentMap::iterator rep_iter = mCompositeAsset.find(curSrcCompName);
        const tComponent *srcComp = srccomp_it->second;


        if (rep_iter != mCompositeAsset.end())
        {
            // The old component is deleted (with its clones and arena references) by ReplaceCleanUp.
            tComponent *oldComp = rep_iter->second;
            mComponentsToUnLoadAndDelete[rep_iter->first] = oldComp;

            for (ModelMap::iterator modelIt = oldComp->models.begin(); modelIt != oldComp->models.end(); ++modelIt)
            {
                XCORE_PRINT("SchemaDebug", "--------- Old Component Name = %s\n", rep_iter->first.c_str());
                XCORE_PRINT("SchemaDebug", "--------- Old Model Name = %#I64x\n", modelIt->first);

                for (LodMap::iterator lodIt = modelIt->second.lods.begin(); lodIt != modelIt->second.lods.end(); ++lodIt)
                {
                    if (lodIt->second.p_instance != NULL)
                    {

                        mToBeRemovedTInstances.push_back(eastl::pair<pegasus::tInstance *, unsigned char>(lodIt->second.p_instance, lodIt->first));
                    }
                }
            }





            mCompositeAsset.erase(rep_iter);
        }


        XCORE_ASSERT(this->mCompositeAsset.find( curSrcCompName ) == this->mCompositeAsset.end());

        tComponent *comp = new (kMemCategory_Recipe, "tComponent", EA::Allocator::MEM_PERM) tComponent;
        mCompositeAsset[curSrcCompName] = comp;

        XCORE_PRINT("SchemaDebug", "--------- New Component Name = %s\n", curSrcCompName.c_str());

        for (ModelMap::const_iterator srcModelIt = srcComp->models.begin();
             srcModelIt != srcComp->models.end(); ++srcModelIt)
        {

            comp->models[srcModelIt->first].lods = srcModelIt->second.lods;
            XCORE_PRINT("SchemaDebug", "--------- New Model Name = %#I64x\n", srcModelIt->first);



            tModel *model = &comp->models[srcModelIt->first];


            RefArenasOfModel(model);

            for (LodMap::iterator lodIt = model->lods.begin();
                 lodIt != model->lods.end(); ++lodIt)
            {

                tLod *lod = &lodIt->second;


                lod->p_instanceCloneResources = NULL;


                if (lod->p_instance != NULL)
                {
                    switch (mTInstanceCloneType)
                    {
                    case CloneType_NoClone:

                        XCORE_ASSERT(operande->mTInstanceCloneType == CloneType_NoClone);
                        break;
                    case CloneType_MaterialClone:
                        lod->p_instance = CloneTInstanceMaterial(lod->p_instance);
                        break;
                    case CloneType_EverythingButBlendTargetsClone:
                        lod->p_instance = CloneTInstanceEverythingButBlendTargets(lod->p_instance, &lod->p_instanceCloneResources);
                        break;
                    default:
                        XCORE_ASSERT(0);
                        break;
                    }


                    mAddedTInstances.push_back(eastl::pair<pegasus::tInstance *, unsigned char>(lod->p_instance, lodIt->first));
                }
            }
        }
    }



    requiresTextureStamp = false;
    // A beard or a rostral among the new components means the rostral texture may need restamping.
    if (operande->mCompositeAsset.find("Beard") != operande->mCompositeAsset.end() || operande->mCompositeAsset.find("Rostral") != operande->mCompositeAsset.end())
    {
        if (NeedsTextureStamp())
        {
            requiresTextureStamp = true;
        }
    }
}

/// Tells the models-changing listeners which tInstances Replace added and which go; each one
/// answers with ListenerModelsChangingCompleted.
// 0x82EBAD00
#line 1107
void CharacterSchema::NotifyOfModelsChanging()
{

    XCORE_ASSERT(!this->mSchemaModelChangingListeners.empty());

    for (xcore::xvector<ISchemaModelsChangingListener *,38,0>::iterator it = mSchemaModelChangingListeners.begin(); it != mSchemaModelChangingListeners.end(); ++it)
    {
        ++mNumPendingOperationListenersRemaining;
        (*it)->SchemaModelsChanging(mAssetID, mAddedTInstances, mToBeRemovedTInstances);
    }
}

/// A models-changing listener finished; the last one moves the schema manager's front request
/// on to replaced.
// 0x82EBD740
#line 1119
void CharacterSchema::ListenerModelsChangingCompleted()
{

    EA::Thread::AutoMutex lock(mSchemaModelChangingListenersMutex);

    XCORE_ASSERT(this->mNumPendingOperationListenersRemaining > 0);

    --mNumPendingOperationListenersRemaining;

    if (mNumPendingOperationListenersRemaining == 0)
    {

        SchemaManagerSingleton::Get().UpdateFrontRequestState(SchemaManager::RequestState_Replaced);
    }
}

/// Finishes a Replace once the listeners are done: rebuilds the tInstance arrays and deletes the
/// replaced components and the textures the replacement retired.
// 0x82ED6CD8
#line 1136
void CharacterSchema::ReplaceCleanUp()
{
    BuildTInstanceArray();




    for (ComponentMap::iterator compIt = mComponentsToUnLoadAndDelete.begin(); compIt != mComponentsToUnLoadAndDelete.end(); ++compIt)
    {
        tComponent *comp = compIt->second;


        for (ModelMap::iterator modelIt = comp->models.begin(); modelIt != comp->models.end(); ++modelIt)
        {
            tModel *model = &modelIt->second;
            DeleteAnyClonedTInstancesOfModel(model);
            DeRefArenasOfModel(model);
        }

        FreeComponentsCreatedTextures(comp);
        delete comp;
    }


    for (ComponentMap::iterator compIt = mCompositeAsset.begin(); compIt != mCompositeAsset.end(); ++compIt)
    {

        FreeComponentsCreatedTexturesToRemove(compIt->second);
    }

    mComponentsToUnLoadAndDelete.clear();

    mAddedTInstances.clear();
    mToBeRemovedTInstances.clear();
}

/// Works out the arena files of every unbound LOD (geometry) and of their materials' shader
/// parameters (textures), giving each the asset ID it loads under, and queues them in mGeoToLoad
/// and mTexToLoad.
// 0x82ECF290
#line 1172
void CharacterSchema::ExtractAssetList()
{
    Util::PooledString modelGeoFolder = mSchemaName;

    // A living world "slurpee" recipe (schema name with _EEPRULS) uses the art of its base schema.

    if (mCategory == Category_LivingWorld)
    {

        if (rw::core::stdc::FindSubStringInString(mSchemaName.c_str(), "_EEPRULS") != NULL)
        {
            char buffer[256];

            rw::core::stdc::StringCopy(buffer, mSchemaName.c_str());
            char *slurpee = rw::core::stdc::FindSubStringInString(buffer, "_EEPRULS");
            XCORE_ASSERT(slurpee);
            *slurpee = '\0';
            modelGeoFolder = Util::PooledString(buffer);
        }
    }






    const char *categoryName = categoryMapping[mCategory];
    for (ComponentMap::iterator component_it = mCompositeAsset.begin(); component_it != mCompositeAsset.end(); ++component_it)
    {
        tComponent *comp = component_it->second;
        for (ModelMap::iterator model_it = comp->models.begin(); model_it != comp->models.end(); ++model_it)
        {
            tModel *model = &model_it->second;

            for (LodMap::iterator lod_it = model->lods.begin(); lod_it != model->lods.end(); ++lod_it)
            {
                tLod *lod = &lod_it->second;
                if (lod->p_instance == NULL)
                {
                    char tempFileName[256];

                    // Geometry: the LOD's arena, loaded under the hash of its full path.

                    sprintf(tempFileName, "data\\content\\%s\\model\\%s\\%s\\%0#18I64x%s", categoryName, modelGeoFolder.c_str(), component_it->first.c_str(), lod->arenaassetid, ASSMANEX_ARENA_EXT);

                    lod->loadedassetid = assman::cAssetID(tempFileName);
                    mGeoToLoad.push_back(eastl::make_pair(Util::PooledString(tempFileName), lod->loadedassetid));

                    for (MaterialInstanceVector::iterator matInstIt = lod->materialinstances.begin();
                         matInstIt != lod->materialinstances.end(); ++matInstIt)
                    {

                        for (MaterialVariantMap::iterator variantIt = matInstIt->materialVariants.begin();

                             variantIt != matInstIt->materialVariants.end(); ++variantIt)
                        {
                            tMaterial *material = &variantIt->second;

                            for (ShaderParamMap::iterator paramIt = material->shaderparams.begin();
                                 paramIt != material->shaderparams.end(); ++paramIt)
                            {
                                tShaderParam *param = &paramIt->second;

                                // Textures: shared by every recipe, loaded under the hash of the
                                // file name alone.




                                sprintf(tempFileName, "%0#18I64x%s", param->assetid, ASSMANEX_ARENA_EXT);
                                param->loadedassetid = assman::cAssetID(tempFileName);
                                sprintf(tempFileName, "data\\content\\%s\\texture\\%0#18I64x%s", categoryName, param->assetid, ASSMANEX_ARENA_EXT);

                                mTexToLoad.push_back(eastl::make_pair(Util::PooledString(tempFileName), param->loadedassetid));
                            }
                        }
                    }
                }
            }
        }
    }
}

/// Requests the loads of the queued texture and geometry arenas; each arena waits in mArenasToLoad
/// until AddArena or MissingArena.
// 0x82ECA360
#line 1256
void CharacterSchema::RequestPendingLoads()
{


    for (xcore::xvector<eastl::pair<Util::PooledString,assman::cAssetID>,38,0>::iterator it = mTexToLoad.begin(), itEnd = mTexToLoad.end(); it != itEnd; ++it)
    {
        const char *filename = it->first.c_str();
        assman::cAssetID assetId = it->second;
        SchemaManagerSingleton::Get().LoadArena(filename, assetId, mMemCategory);
        XCORE_PRINT("SchemaDebug", "+++++++ requesting load of a TEX rx2 : %s(%#I64x)\n", filename, assetId);
        mArenasToLoad.push_back(assetId);
    }
    mTexToLoad.clear();

    for (xcore::xvector<eastl::pair<Util::PooledString,assman::cAssetID>,38,0>::iterator it = mGeoToLoad.begin(), itEnd = mGeoToLoad.end(); it != itEnd; ++it)
    {

        const char *filename = it->first.c_str();
        assman::cAssetID assetId = it->second;

        SchemaManagerSingleton::Get().LoadArena(filename, assetId, mMemCategory);
        XCORE_PRINT("SchemaDebug", "+++++++ requesting load of a GEO rx2 : %s(%#I64x)\n", filename, assetId);
        mArenasToLoad.push_back(assetId);
    }
    mGeoToLoad.clear();
}

/**
  \brief An arena failed to load: it is reported and dropped from the pending ones, and the LODs
         and shader parameters that would have used it forget it. With no arena left pending,
         the schema manager's front request has its assets loaded.
  \param assetID  The arena.
*/
// 0x82EBD808
#line 1288
void CharacterSchema::MissingArena(assman::cAssetID assetID)
{

    AssetIDVector::iterator it = eastl::find(mArenasToLoad.begin(), mArenasToLoad.end(), assetID);
    if (it != mArenasToLoad.end())
    {
        XCORE_SPAM(" -- ART/PIPE ERROR -- Missing arena (%s::%s) %#I64x (%d arenas remaining)\n", mSchemaName.c_str(), mRecipeName.c_str(), assetID, mArenasToLoad.size());
        xcore::vector_eraseback(mArenasToLoad, it);
    }



    for (ComponentMap::iterator compIt = mCompositeAsset.begin();
         compIt != mCompositeAsset.end(); ++compIt)
    {
        tComponent *comp = compIt->second;

        for (ModelMap::iterator modelIt = comp->models.begin(); modelIt != comp->models.end(); ++modelIt)
        {
            tModel *model = &modelIt->second;

            for (LodMap::iterator lodIt = model->lods.begin(); lodIt != model->lods.end(); ++lodIt)
            {
                tLod *lod = &lodIt->second;
                if (lod->loadedassetid == assetID)
                {
                    lod->loadedassetid = assman::kNullAssetID;
                }

                for (MaterialInstanceVector::iterator matInstIt = lod->materialinstances.begin();
                     matInstIt != lod->materialinstances.end(); ++matInstIt)
                {
                    for (MaterialVariantMap::iterator variantIt = matInstIt->materialVariants.begin();
                         variantIt != matInstIt->materialVariants.end(); ++variantIt)
                    {
                        tMaterial *material = &variantIt->second;
                        for (ShaderParamMap::iterator paramIt = material->shaderparams.begin();
                             paramIt != material->shaderparams.end(); ++paramIt)
                        {
                            tShaderParam *param = &paramIt->second;
                            if (param->loadedassetid == assetID)
                            {
                                param->loadedassetid = assman::kNullAssetID;
                            }
                        }
                    }
                }
            }
        }
    }


    if (mArenasToLoad.empty())
    {

        SchemaManagerSingleton::Get().UpdateFrontRequestState(SchemaManager::RequestState_AssetLoaded);
    }
}

/**
  \brief An arena was loaded: it is dropped from the pending ones. The last one gives the schema
         manager's front request its assets.
  \param assetID  The arena.
*/
// 0x82EBDBA0
#line 1352
void CharacterSchema::AddArena(assman::cAssetID assetID)
{
    AssetIDVector::iterator it = eastl::find(mArenasToLoad.begin(), mArenasToLoad.end(), assetID);
    if (it != mArenasToLoad.end())
    {
        XCORE_PRINT("SchemaDebug", "------- Adding arena (%s::%s) %#I64x (%d arenas remaining)\n", mSchemaName.c_str(), mRecipeName.c_str(), assetID, mArenasToLoad.size());
        xcore::vector_eraseback(mArenasToLoad, it);

        if (mArenasToLoad.empty())
        {

            SchemaManagerSingleton::Get().UpdateFrontRequestState(SchemaManager::RequestState_AssetLoaded);
        }
    }
}

/**
  \brief Adds a listener told when the schema is deleted (the schema must be locked).
  \param listener  The listener.
*/
// 0x82ECBEB0
void CharacterSchema::AddDeletedListener(ISchemaDeletedListener *listener)
{
    XCORE_ASSERT(mSchemaMutex.GetLockCount()==1);
    mSchemaDeletedListeners.push_back(listener);
}

/**
  \brief Removes a deleted listener (the schema must be locked).
  \param listener  The listener.
*/
// 0x82EC88F8
void CharacterSchema::RemoveDeletedListener(ISchemaDeletedListener *listener)
{
    XCORE_ASSERT(mSchemaMutex.GetLockCount()==1);
    xcore::xvector<ISchemaDeletedListener *,38,0>::iterator toRemove = eastl::find(mSchemaDeletedListeners.begin(), mSchemaDeletedListeners.end(), listener);
    XCORE_ASSERT(toRemove != mSchemaDeletedListeners.end());
    mSchemaDeletedListeners.erase(toRemove);
    XCORE_ASSERT(eastl::find( mSchemaDeletedListeners.begin(), mSchemaDeletedListeners.end(), listener ) == mSchemaDeletedListeners.end());
}

/**
  \brief Adds a listener told when the schema's models change (the schema must be locked).
  \param listener  The listener.
*/
// 0x82ECBF70
void CharacterSchema::AddModelsChangingListener(ISchemaModelsChangingListener *listener)
{
    XCORE_ASSERT(mSchemaMutex.GetLockCount()==1);
    mSchemaModelChangingListeners.push_back(listener);
}

/**
  \brief Removes a models-changing listener (the schema must be locked).
  \param listener  The listener.
*/
// 0x82EC8A10
void CharacterSchema::RemoveModelsChangingListener(ISchemaModelsChangingListener *listener)
{
    XCORE_ASSERT(mSchemaMutex.GetLockCount()==1);
    xcore::xvector<ISchemaModelsChangingListener *,38,0>::iterator toRemove = eastl::find(mSchemaModelChangingListeners.begin(), mSchemaModelChangingListeners.end(), listener);
    XCORE_ASSERT(toRemove != mSchemaModelChangingListeners.end());
    mSchemaModelChangingListeners.erase(toRemove);
    XCORE_ASSERT(eastl::find( mSchemaModelChangingListeners.begin(), mSchemaModelChangingListeners.end(), listener ) == mSchemaModelChangingListeners.end());
}

/// Prints the schema: components, models, LODs, material instances, variants and shader
/// parameters, marking missing geometry and textures. The schema must be locked.
// 0x82EC0100
#line 1425
void CharacterSchema::PrintOut() const
{
    XCORE_ASSERT(mSchemaMutex.GetLockCount()==1);

    XCORE_SPAM("----------------------------------------------------------\n");
    XCORE_SPAM("-compositemodel name = %s:%s\n", mSchemaName.c_str(), mRecipeName.c_str());

    for (ComponentMap::const_iterator component_it = mCompositeAsset.begin();
         component_it != mCompositeAsset.end(); ++component_it)
    {
        XCORE_SPAM("\t-component name = %s\n", component_it->first.c_str());

        const tComponent *comp = component_it->second;

        for (ModelMap::const_iterator modelIt = comp->models.begin(); modelIt != comp->models.end(); ++modelIt)
        {
            XCORE_SPAM("\t\t-model asset id = %#I64x\n", modelIt->first);

            const tModel *model = &modelIt->second;

            for (LodMap::const_iterator lodIt = model->lods.begin(); lodIt != model->lods.end(); ++lodIt)
            {
                XCORE_SPAM("\t\t\t-lod index = %u\n", lodIt->first);

                const tLod *lod = &lodIt->second;

                if (lod->p_instance == NULL)
                {
                    XCORE_SPAM("\t\t\t--MISSING GEO!--\n");
                }

                for (MaterialInstanceVector::const_iterator matInstIt = lod->materialinstances.begin();
                     matInstIt != lod->materialinstances.end(); ++matInstIt)
                {
                    XCORE_SPAM("\t\t\t\t-material instance \n");


                    for (MaterialVariantMap::const_iterator variantIt = matInstIt->materialVariants.begin();

                         variantIt != matInstIt->materialVariants.end(); ++variantIt)
                    {
                        XCORE_SPAM("\t\t\t\t\t-material variant asset id = %#I64x\n", variantIt->first);

                        const tMaterial *material = &variantIt->second;

                        for (ShaderParamMap::const_iterator paramIt = material->shaderparams.begin();
                             paramIt != material->shaderparams.end(); ++paramIt)
                        {
                            XCORE_SPAM("\t\t\t\t\t\t-shaderparam %s: asset id = %#I64x\n", paramIt->first.c_str(), paramIt->second.assetid);

                            if (paramIt->second.assetid == Sk8::Render::GfxMan->GetMissingTexture())
                            {
                                XCORE_SPAM("\t\t\t\t\t\t--MISSING TEXTURE!--\n");
                            }
                        }
                    }
                }
            }
        }
    }
}

/// Prints the arena and tInstance asset IDs of every LOD that has no tInstance. The schema must
/// be locked.
// 0x82EBDD38


void CharacterSchema::PrintOutMissingParts() const
{
    XCORE_ASSERT(mSchemaMutex.GetLockCount()==1);

    for (ComponentMap::const_iterator compIt = mCompositeAsset.begin();
         compIt != mCompositeAsset.end(); ++compIt)
    {
        const tComponent *comp = compIt->second;

        for (ModelMap::const_iterator modelIt = comp->models.begin(); modelIt != comp->models.end(); ++modelIt)
        {
            const tModel *model = &modelIt->second;

            for (LodMap::const_iterator lodIt = model->lods.begin(); lodIt != model->lods.end(); ++lodIt)
            {

                if (lodIt->second.p_instance == NULL)
                {
                    XCORE_SPAM("\t Missing arena : %#I64x\n", lodIt->second.arenaassetid);
                    XCORE_SPAM("\t\t Missing instance : %#I64x\n", lodIt->second.assetid);
                }
            }
        }
    }
}

/// Whether the schema has both a beard and a rostral (StampTextures then draws the beard into the
/// rostral's texture).
// 0x82EC8B28

bool CharacterSchema::NeedsTextureStamp() const
{

    bool needsStamp = false;

    if (mCompositeAsset.find("Beard") != mCompositeAsset.end() && mCompositeAsset.find("Rostral") != mCompositeAsset.end())
    {
        needsStamp = true;
    }

    return needsStamp;
}

/// Stamps the beard's diffuse texture into a copy of the rostral's (the stamped copy replaces the
/// rostral texture through createdTextures, and the beard's normal map is swapped in for the
/// rostral's), or, with no beard model, takes a previous stamp back out; then rebinds the
/// rostral's materials.
// 0x82ED0740
#line 1535
void CharacterSchema::StampTextures()
{


    XCORE_ASSERT(CharacterSchema::NeedsTextureStamp());

    // Only cloned materials can be pointed at the stamped texture.







    XCORE_ASSERT(this->mTInstanceCloneType == CloneType_MaterialClone || this->mTInstanceCloneType == CloneType_EverythingButBlendTargetsClone);

    Sk8::Render::cImageOperateMan *imageOperateMan = Sk8::Render::RenderMan::Get()->GetImageOperateMan();





    tComponent *rostral = mCompositeAsset["Rostral"];
    XCORE_ASSERT(rostral && ( rostral->models.size() == 1 ));

    tModel *rostral_model = &rostral->models.begin()->second;
    XCORE_ASSERT(rostral_model && rostral_model->lods.size());

    tLod *rostral_lod = &rostral_model->lods.begin()->second;
    XCORE_ASSERT(rostral_lod && rostral_lod->materialinstances.size());

    tMaterialInstance *rostral_mat_inst = rostral_lod->materialinstances.begin();
    XCORE_ASSERT(rostral_mat_inst && rostral_mat_inst->materialVariants.size());

    tMaterial *rostral_mat = &rostral_mat_inst->materialVariants.begin()->second;
    XCORE_ASSERT(rostral_mat && rostral_mat->shaderparams.size());

    XCORE_ASSERT(rostral_mat->shaderparams.find("diffuse") != rostral_mat->shaderparams.end());
    tShaderParam *rostral_diffuse_param = &rostral_mat->shaderparams.find("diffuse")->second;


    tComponent *beard = mCompositeAsset["Beard"];
    XCORE_ASSERT(beard);

    if (beard->models.size() != 0)
    {
        tModel *beard_model = &beard->models.begin()->second;


        XCORE_ASSERT(beard_model && beard_model->lods.size());

        tLod *beard_lod = &beard_model->lods.begin()->second;
        XCORE_ASSERT(beard_lod && beard_lod->materialinstances.size());

        tMaterialInstance *beard_mat_inst = beard_lod->materialinstances.begin();
        XCORE_ASSERT(beard_mat_inst && beard_mat_inst->materialVariants.size());

        tMaterial *beard_mat = &beard_mat_inst->materialVariants.begin()->second;
        XCORE_ASSERT(beard_mat && beard_mat->shaderparams.size());

        XCORE_ASSERT(beard_mat->shaderparams.find("diffuse") != beard_mat->shaderparams.end());
        tShaderParam *beard_diffuse_param = &beard_mat->shaderparams.find("diffuse")->second;

        XCORE_ASSERT(beard_diffuse_param->assetid != Sk8::Render::GfxMan->GetMissingTexture());

        tGameTextureAsset *beard_tex_asset = GameAssetManagerSingleton::Get().GetRegistryObject<tGameTextureAsset>(beard_diffuse_param->assetid);

        if (beard_tex_asset == NULL)
        {
            XCORE_SPAM("--ERROR-- StampTextures: unable to find beard texture %#I64x in registry, not stamping\n", beard_diffuse_param->assetid);
            return;
        }
        renderengine::Texture *beard_tex = beard_tex_asset->mTexture;


        XCORE_ASSERT(rostral_diffuse_param->assetid != Sk8::Render::GfxMan->GetMissingTexture());

        tGameTextureAsset *rostral_tex_asset = GameAssetManagerSingleton::Get().GetRegistryObject<tGameTextureAsset>(rostral_diffuse_param->assetid);

        if (rostral_tex_asset == NULL)
        {
            XCORE_SPAM("--ERROR-- StampTextures: unable to find rostral texture %#I64x in registry, not stamping\n", rostral_diffuse_param->assetid);
            return;
        }
        renderengine::Texture *rostral_tex = rostral_tex_asset->mTexture;

        // A previous stamp is retired (freed by ReplaceCleanUp) before the new one replaces it.
        XCORE_ASSERT(rostral->createdTexturesToRemove.empty());

        CreatedTextureMap::iterator created_iter = rostral->createdTextures.find(rostral_diffuse_param->assetid);

        if (created_iter != rostral->createdTextures.end())
        {

            rostral->createdTexturesToRemove[created_iter->first] = created_iter->second;
        }

        rw::Resource rostral_with_beard_tex_res;

        renderengine::Texture *rostral_with_beard_tex = NULL;
        imageOperateMan->CloneTextureWithoutCopy(rostral_tex, &rostral_with_beard_tex, rostral_with_beard_tex_res);
        XCORE_ASSERT(rostral_with_beard_tex != NULL);


        imageOperateMan->BlendTexturesWithoutAllocate(rostral_tex, beard_tex, rostral_with_beard_tex, 0, 0);


        eastl::pair<renderengine::Texture *, rw::Resource> created_rostral_tex(rostral_with_beard_tex, rostral_with_beard_tex_res);
        rostral->createdTextures[rostral_diffuse_param->assetid] = created_rostral_tex;

        // The beard's normal map replaces the rostral's.
        ShaderParamMap::iterator beard_normal_it = beard_mat->shaderparams.find("normal");
        if (beard_normal_it != beard_mat->shaderparams.end())
        {
            ShaderParamMap::iterator rostral_normal_it = rostral_mat->shaderparams.find("normal");
            if (rostral_normal_it != rostral_mat->shaderparams.end())
            {


                rostral->swappedTextures[rostral_normal_it->second.assetid] = beard_normal_it->second.assetid;
            }
        }
    }
    else
    {
        // No beard model any more: retire the stamp and the normal map swap.
        XCORE_ASSERT(rostral->createdTexturesToRemove.empty());

        CreatedTextureMap::iterator created_iter = rostral->createdTextures.find(rostral_diffuse_param->assetid);

        if (created_iter != rostral->createdTextures.end())
        {

            rostral->createdTexturesToRemove[created_iter->first] = created_iter->second;
            rostral->createdTextures.erase(created_iter);
        }


        ShaderParamMap::iterator rostral_normal_it = rostral_mat->shaderparams.find("normal");
        if (rostral_normal_it != rostral_mat->shaderparams.end())
        {

            SwappedTextureMap::iterator swapped_normal_iter = rostral->swappedTextures.find(rostral_normal_it->second.assetid);
            if (swapped_normal_iter != rostral->swappedTextures.end())
            {
                rostral->swappedTextures.erase(swapped_normal_iter);
            }
        }
    }


    RebindComponentToMaterial(rostral);

}

/**
  \brief Releases the textures a component created (StampTextures) and frees their resources.
  \param comp  The component.
*/
// 0x82EC05C0
#line 1691
void CharacterSchema::FreeComponentsCreatedTextures(tComponent *comp)
{
    for (CreatedTextureMap::iterator it = comp->createdTextures.begin();
         it != comp->createdTextures.end(); ++it)
    {
        renderengine::Texture *texture = it->second.first;
        rw::Resource &resource = it->second.second;

        texture->Release();
        XAllocatorSingleton::Get().GetResourceAllocator(kMemCategory_Render).Free(resource);
    }
    comp->createdTextures.clear();
}

/**
  \brief Releases the retired created textures of a component and frees their resources.
  \param comp  The component.
*/
// 0x82EC0728
#line 1705
void CharacterSchema::FreeComponentsCreatedTexturesToRemove(tComponent *comp)
{
    for (CreatedTextureMap::iterator it = comp->createdTexturesToRemove.begin();
         it != comp->createdTexturesToRemove.end(); ++it)
    {
        renderengine::Texture *texture = it->second.first;
        rw::Resource &resource = it->second.second;

        texture->Release();
        XAllocatorSingleton::Get().GetResourceAllocator(kMemCategory_Render).Free(resource);
    }
    comp->createdTexturesToRemove.clear();
}

/**
  \brief Packs the schema (name, category, memory category, clone type and every component down to
         the shader parameters) into a byte stream, followed by the packed size. The schema must be
         locked.
  \param bs  The stream.
*/
// 0x82EC0890
#line 1721
void CharacterSchema::Pack(Sk8::ByteStream &bs) const
{
    XCORE_ASSERT(mSchemaMutex.GetLockCount()==1);

    uint32_t posStart = bs.GetPos();
    const int version = kSchemaPackVersion;
    bs.Write(version);
    bs.WriteString(mSchemaName.c_str());
    bs.WriteEnum(mCategory);
    bs.Write(mMemCategory.GetID());
    bs.WriteEnum(mTInstanceCloneType);
    bs.Write(mCompositeAsset.size());

    for (ComponentMap::const_iterator compIt = mCompositeAsset.begin();
         compIt != mCompositeAsset.end(); ++compIt)
    {
        const tComponent *comp = compIt->second;


        bs.WriteString(compIt->first.c_str());
        bs.Write(comp->models.size());

        // Asset IDs go out as their 64-bit values.
        for (ModelMap::const_iterator modelIt = comp->models.begin();
             modelIt != comp->models.end(); ++modelIt)
        {
            const tModel *model = &modelIt->second;

            bs.Write(static_cast<unsigned __int64>(modelIt->first));
            bs.Write(model->lods.size());

            for (LodMap::const_iterator lodIt = model->lods.begin();
                 lodIt != model->lods.end(); ++lodIt)
            {
                const tLod *lod = &lodIt->second;





                bs.Write(lodIt->first);
                bs.Write(static_cast<unsigned __int64>(lod->assetid));
                bs.Write(static_cast<unsigned __int64>(lod->arenaassetid));
                bs.Write(lod->materialinstances.size());


                for (MaterialInstanceVector::const_iterator matInstIt = lod->materialinstances.begin(); matInstIt != lod->materialinstances.end(); ++matInstIt)
                {


                    bs.Write(matInstIt->materialVariants.size());

                    for (MaterialVariantMap::const_iterator variantIt = matInstIt->materialVariants.begin();

                         variantIt != matInstIt->materialVariants.end(); ++variantIt)
                    {
                        const tMaterial *material = &variantIt->second;


                        bs.Write(static_cast<unsigned __int64>(variantIt->first));
                        bs.Write(material->shaderparams.size());

                        for (ShaderParamMap::const_iterator paramIt = material->shaderparams.begin();
                             paramIt != material->shaderparams.end(); ++paramIt)
                        {




                            bs.WriteString(paramIt->first.c_str());
                            bs.Write(static_cast<unsigned __int64>(paramIt->second.assetid));
                        }
                    }
                }
            }
        }
    }

    uint32_t posDiff = bs.GetPos() - posStart;
    bs.Write(posDiff);

    XCORE_ASSERT_MSG(!bs.HadError(), "Schema packing error - likely you passed in too small a buffer");

    XCORE_PRINT("Schema", "CharacterSchema::Pack size: %u bytes (%s::%s)\n", posDiff, mSchemaName.c_str(), mRecipeName.c_str());
}

/**
  \brief Unpacks a schema packed by Pack into this empty one (state undefined); it is then in
         state schemaLoaded. The schema must be locked.
  \param bs          The stream.
  \param recipeName  Name of the recipe.
  \param assetID     Asset ID of the recipe.
*/
// 0x82ED6E20
#line 1807
void CharacterSchema::Unpack(Sk8::ByteStream &bs, const Util::PooledString &recipeName, const assman::cAssetID assetID)
{
    XCORE_ASSERT(mSchemaMutex.GetLockCount()==1);
    XCORE_ASSERT(this->mState == undefined);

    mRecipeName = recipeName;
    mAssetID = assetID;

    uint32_t posStart = bs.GetPos();
    int version;

    bs.Read(version);
    XCORE_ASSERT_MSG(version == kSchemaPackVersion, "Recipe to be unpacked was packed with a different schema version - perhaps an old / out of sync profile?");

    char schemaName[256];
    bs.ReadString(schemaName, sizeof(schemaName));
    mSchemaName = schemaName;

    int categoryInt;
    bs.Read(categoryInt);
    Category category = static_cast<Category>(categoryInt);
    XCORE_ASSERT(category != Category_Undefined);
    mCategory = category;

    unsigned int memCategoryUInt;
    bs.Read(memCategoryUInt);

    mMemCategory = xcore::MemCategoryID(memCategoryUInt);

    int cloneTypeInt;
    bs.Read(cloneTypeInt);
    // A clone type given at construction wins over the packed one.
    if (mTInstanceCloneType == CloneType_Undefined)
    {

        mTInstanceCloneType = static_cast<tInstanceCloneType>(cloneTypeInt);
    }

    unsigned int numComponents;

    bs.Read(numComponents);

    for (unsigned int curCompIdx = 0; curCompIdx < numComponents; ++curCompIdx)
    {
        char compName[256];
        bs.ReadString(compName, sizeof(compName));
        tComponent *comp = new (kMemCategory_Recipe, "tComponent", EA::Allocator::MEM_PERM) tComponent;
        mCompositeAsset[Util::PooledString(compName)] = comp;

        unsigned int numModels;
        bs.Read(numModels);

        for (unsigned int modelIndex = 0; modelIndex < numModels; ++modelIndex)
        {
            unsigned __int64 modelID;
            bs.Read(modelID);


            tModel tmp;
            tModel &newModel = comp->models.insert(eastl::make_pair(modelID, tmp)).first->second;

            unsigned int numLods;
            bs.Read(numLods);

            for (unsigned int lodIndex = 0; lodIndex < numLods; ++lodIndex)
            {
                unsigned char lodIdx;
                bs.Read(lodIdx);
                unsigned __int64 modTAssetID;

                bs.Read(modTAssetID);
                unsigned __int64 modArenaTAssetID;


                bs.Read(modArenaTAssetID);

                // The tInstance and the arena are bound again when the schema loads.
                LodMap::value_type lodValue(lodIdx);
                lodValue.second.assetid = modTAssetID;
                lodValue.second.arenaassetid = modArenaTAssetID;
                lodValue.second.loadedassetid = assman::kNullAssetID;


                tLod &lod = newModel.lods.insert(lodValue).first->second;

                unsigned int numMatInst;
                bs.Read(numMatInst);
                lod.materialinstances.resize(numMatInst);

                for (unsigned int matInstIndex = 0; matInstIndex < numMatInst; ++matInstIndex)
                {
                    tMaterialInstance &matInst = lod.materialinstances[matInstIndex];

                    unsigned int numMatVar;
                    bs.Read(numMatVar);

                    for (unsigned int variantIndex = 0; variantIndex < numMatVar; ++variantIndex)
                    {
                        unsigned __int64 matVarTAssetID;
                        bs.Read(matVarTAssetID);


                        tMaterial mat;
                        tMaterial &newMaterial = matInst.materialVariants.insert(eastl::make_pair(matVarTAssetID, mat)).first->second;

                        unsigned int numShaderParams;
                        bs.Read(numShaderParams);

                        for (unsigned int paramIndex = 0; paramIndex < numShaderParams; ++paramIndex)
                        {
                            char shaderParamChannel[256];
                            bs.ReadString(shaderParamChannel, sizeof(shaderParamChannel));
                            Util::PooledString shaderParamChannelString(shaderParamChannel);
                            unsigned __int64 shaderParamTAssetID;

                            bs.Read(shaderParamTAssetID);

                            tShaderParam param;
                            param.assetid = shaderParamTAssetID;
                            param.loadedassetid = assman::kNullAssetID;

                            newMaterial.shaderparams[shaderParamChannelString] = param;
                        }
                    }
                }
            }
        }
    }

    uint32_t posEnd = bs.GetPos();
    uint32_t posDiff;
    bs.Read(posDiff);

    mState = schemaLoaded;

    XCORE_ASSERT(posDiff == (uint32_t)(posEnd-posStart));
    XCORE_ASSERT(!bs.HadError());
}

/**
  \brief The name of a category (as recipe files and paths spell it).
  \param category  The category.
*/
// 0x82EB70F0
#line 1947
const char *CharacterSchema::GetCategoryString(CharacterSchema::Category category)
{
    XCORE_ASSERT(category < Category_Count);
    return categoryMapping[category];
}

/**
  \brief The category of a name (Category_Undefined when none has it).
  \param categoryString  The name.
*/
// 0x82EB7160
#line 1954
CharacterSchema::Category CharacterSchema::GetCategory(const char *categoryString)
{
    for (int category = Category_Marquee; category < Category_Count; ++category)
    {
        if (rw::core::stdc::StringCompare(categoryMapping[category], categoryString) == 0)
        {
            return static_cast<Category>(category);
        }
    }

    return Category_Undefined;
}

} // namespace Schema

// (c) Electronic Arts. All Rights Reserved.
/// \file
/// A character schema (recipe): the components, models and materials that make up a character,
/// the geometry and texture arenas they need, and the listeners told when it changes or goes.

#ifndef RECIPES_CHARACTERSCHEMA_H
#define RECIPES_CHARACTERSCHEMA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xvector.h"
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
#include "pegasus/pegasus.h"
#include "rw/core/resource/resourcetarget.h"
#include "pegasus/raindata.h"
#include "xcore/containers/xhash_map.h"
#include "xcore/containers/xstring.h"
#include "recipes/hat_types.h"
#include "recipes/recipedefs.h"
#include "assman/assetid.h"
#include "EASTL/intrusive_ptr.h"
#include "eathread/eathread_mutex.h"
#include "scaffold/util/StringPool.h"
#include "xcore/impl/memory.h"
#include "xcore/containers/xfixed_hash_map.h"  // tMaterial::shaderparams
namespace Schema {

// Schema::tMaterialInstance is defined below, after tMaterial (its map of tMaterial needs tMaterial
// complete) and before tLod (EASTL's vector of material instances needs it complete).
struct tMaterialInstance;

/// A shader parameter: the asset id and the loaded asset id.
struct tShaderParam
{
    assman::cAssetID assetid;
    assman::cAssetID loadedassetid;
};

/// A material: its shader parameters by name.
struct tMaterial
{
    xcore::xfixed_hash_map<Util::PooledString,tShaderParam,38,0,4,2,1,xcore::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,0> shaderparams;
};

/// One material instance of a recipe level of detail (tLod::materialinstances): its material
/// variants by asset id. Its copy constructor, default constructor, destructor and copy
/// assignment are compiler-generated (PDB attr 0x103). The map needs tMaterial complete
/// (eastl::use_first instantiates the map's value pair), so it follows tMaterial.
struct tMaterialInstance
{
    xcore::xmap<assman::cAssetID,tMaterial,38,0,eastl::less<assman::cAssetID> > materialVariants;
};

/// The resources of a cloned instance: vertex descriptor, index buffer, vertex buffer, mesh helper and
/// remap table.
struct tInstanceCloneResources
{
    rw::Resource vertexDescriptorRes;
    rw::Resource indexBufferRes;
    rw::Resource vertexBufferRes;
    rw::Resource meshHelperRes;
    rw::Resource remapTableRes;
};

/// One level of detail of a model: asset ids (asset, arena asset, loaded asset), the pegasus instance, its
/// clone resources and the material instances.
struct tLod
{
    assman::cAssetID assetid;
    assman::cAssetID arenaassetid;
    assman::cAssetID loadedassetid;
    pegasus::tInstance *p_instance;
    tInstanceCloneResources *p_instanceCloneResources;
    xcore::xvector<tMaterialInstance,38,0> materialinstances;
};

/// A model: its levels of detail by lod number.
struct tModel
{
    xcore::xmap<unsigned char,tLod,38,0,eastl::less<unsigned char> > lods;
};

/// A recipe component: its models by asset id, and the textures created at run time (and those to remove)
/// or swapped in.
struct tComponent
{
    xcore::xmap<assman::cAssetID,tModel,38,0,eastl::less<assman::cAssetID> > models;
    xcore::xhash_map<assman::cAssetID,eastl::pair<renderengine::Texture *,rw::Resource>,38,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0> createdTextures;
    xcore::xhash_map<assman::cAssetID,eastl::pair<renderengine::Texture *,rw::Resource>,38,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0> createdTexturesToRemove;
    xcore::xhash_map<assman::cAssetID,assman::cAssetID,38,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0> swappedTextures;
};

} // namespace Schema

namespace assman {

class cAssetRequestCallback;

} // namespace assman

namespace Sk8 {

class ByteStream;

} // namespace Sk8
class SchemaManager;
namespace Schema {

/// Told when a schema it registered with (CharacterSchema::AddDeletedListener) is deleted.
class ISchemaDeletedListener
{
public:
    // 0x82DEFB80
    virtual ~ISchemaDeletedListener()
    {
    }

    virtual void SchemaDeleted(assman::cAssetID schemaID) = 0;
};

/// Told when the models of a schema it registered with (CharacterSchema::AddModelsChangingListener)
/// change: the tInstances added and those about to be removed, with their LOD.
class ISchemaModelsChangingListener
{
public:
    // 0x82DEFBF8
    virtual ~ISchemaModelsChangingListener()
    {
    }

    virtual void SchemaModelsChanging(assman::cAssetID schemaID, xcore::xvector<eastl::pair<pegasus::tInstance *,unsigned char>,38,0> &addedTInstances, xcore::xvector<eastl::pair<pegasus::tInstance *,unsigned char>,38,0> &toBeRemovedTInstances) = 0;
};

/// A character recipe built from a schema: named components (models with their materials and
/// textures) per LOD, the arenas to load for them, its state and category, reference count and
/// the listeners to notify. Shared through SchemaManager, locked with Lock/Unlock.
class CharacterSchema
{
public:
    enum Category
    {
        Category_Marquee = 0,
        Category_LivingWorld = 1,
        Category_Vehicle = 2,
        Category_CreateACharacter = 3,
        Category_Undefined = 4,
        Category_Test = 5,
        Category_Count = 6,
    };

    enum tInstanceCloneType
    {
        CloneType_NoClone = 0,
        CloneType_MaterialClone = 1,
        CloneType_EverythingButBlendTargetsClone = 2,
        CloneType_Undefined = 3,
    };

    enum State
    {
        undefined = -1,
        schemaLoaded = 0,
        assetsLoaded = 1,
    };

    /// The model instances of one level of detail.
    struct CharacterLod
    {
        pegasus::tInstance **mModelInstances;
        unsigned int mNumParts;
    };

    enum
    {
        mMaxCallerDesciption = 256,
    };

protected:
    Util::PooledString mRecipeName;
    Util::PooledString mSchemaName;
    xcore::xmap<Util::PooledString,tComponent *,38,0,eastl::less<Util::PooledString> > mCompositeAsset;
    assman::cAssetID mAssetID;
    CharacterSchema::State mState;
    CharacterSchema::Category mCategory;
    xcore::MemCategoryID mMemCategory;
    bool mCreatedFromXmlFile;
    CharacterSchema::tInstanceCloneType mTInstanceCloneType;
    float mVersion;
    xcore::xvector<eastl::pair<Util::PooledString,assman::cAssetID>,38,0> mGeoToLoad;
    xcore::xvector<eastl::pair<Util::PooledString,assman::cAssetID>,38,0> mTexToLoad;
    xcore::xvector<assman::cAssetID,38,0> mArenasToLoad;
    xcore::xvector<ISchemaDeletedListener *,38,0> mSchemaDeletedListeners;
    EA::Thread::Mutex mSchemaDeletedListenersMutex;
    xcore::xvector<ISchemaModelsChangingListener *,38,0> mSchemaModelChangingListeners;
    EA::Thread::Mutex mSchemaModelChangingListenersMutex;
    int mNumPendingOperationListenersRemaining;
    xcore::xmap<Util::PooledString,tComponent *,38,0,eastl::less<Util::PooledString> > mComponentsToUnLoadAndDelete;
    xcore::xvector<eastl::pair<pegasus::tInstance *,unsigned char>,38,0> mAddedTInstances;
    xcore::xvector<eastl::pair<pegasus::tInstance *,unsigned char>,38,0> mToBeRemovedTInstances;
    EA::Thread::Mutex mSchemaMutex;
    int mRefCount;
    CharacterSchema::CharacterLod *mCharacterLods;
    int mNumCharacterLods;
    static const char *categoryMapping[6];
    char mCallerDescription[256];

public:
    CharacterSchema(CharacterSchema::tInstanceCloneType clone = CloneType_Undefined);

    ~CharacterSchema();

    void Lock(const char *filename, int line_number);

    void Unlock();

    // 0x82DEFC70
    assman::cAssetID GetAssetID() const
    {
        return mAssetID;
    }

    // 0x82EB6500
    float GetVersion() const
    {
        return mVersion;
    }

    // 0x82EBCFD0
    const char *GetInstanceName() const
    {
        return mRecipeName.c_str();
    }

    // 0x82ADED08
    const char *GetSchemaName() const
    {
        return mSchemaName.c_str();
    }

    // 0x82EB6510
    CharacterSchema::State GetState() const
    {
        return mState;
    }

    bool IsCreatedFromXml() const;

    static CharacterSchema::Category GetCategory(const char *categoryString);

    // 0x82AC6EC0
    CharacterSchema::Category GetCategory() const
    {
        return mCategory;
    }

    static const char *GetCategoryString(CharacterSchema::Category category);

    // 0x82EB6520
    const char *GetCategoryString() const
    {
        return CharacterSchema::categoryMapping[mCategory];
    }

    // 0x82EB6540
    xcore::MemCategoryID GetMemCategory() const
    {
        return mMemCategory;
    }

    const pegasus::tInstance **GetTInstances(int lod_level) const;

    xcore::xvector<pegasus::tInstance *,38,0> GetAllTInstancesOfLod(const int lod_level) const;

    // 0x82DEFC80
    unsigned int GetNumParts(const int lod_level) const
    {
        if (mCharacterLods != NULL && lod_level < mNumCharacterLods)
            return mCharacterLods[lod_level].mNumParts;
        return 0;
    }

    // 0x82B53EE8, 0x82EB6550: one line each, as the asserts report lines 207 and 208.
#line 207
    const xcore::xmap<Util::PooledString,tComponent *,38,0,eastl::less<Util::PooledString> > &GetComponents() const { XCORE_ASSERT(mSchemaMutex.GetLockCount()==1); return mCompositeAsset; }
    void SetCategory(CharacterSchema::Category category) { XCORE_ASSERT(mSchemaMutex.GetLockCount()==1); mCategory = category; }

    // 0x82EB65D0
    void SetMemCategory(xcore::MemCategoryID memCategory)
    {
        mMemCategory = memCategory;
    }

    // 0x82EBFB88
    void SetSchemaName(const char *name)
    {
        mSchemaName = name;
    }

    // 0x82EB65E0
    void SetVersion(float version)
    {
        mVersion = version;
    }

    void SetAssetID(assman::cAssetID assetId);

    // 0x82EB65F0
    void SetState(CharacterSchema::State state)
    {
        mState = state;
    }

    void AddComponent(const char *name, tComponent *comp);

    void Load();

    void AddtInstance(assman::cAssetID assetID, const char *category);

    void AddArena(assman::cAssetID assetID);

    void MissingArena(assman::cAssetID assetID);

    // 0x82EB6600
    int IncRef()
    {
        return ++mRefCount;
    }

    // 0x82EB6620
    int DecRef()
    {
        return --mRefCount;
    }

    void AddDeletedListener(ISchemaDeletedListener *listener);

    void RemoveDeletedListener(ISchemaDeletedListener *listener);

    void ListenerDeletedCompleted();

    void AddModelsChangingListener(ISchemaModelsChangingListener *listener);

    void RemoveModelsChangingListener(ISchemaModelsChangingListener *listener);

    void ListenerModelsChangingCompleted();

    CharacterSchema *CreateRecipeByComponentModelAndMaterialVariant(const char *name, const xcore::xmap<Util::PooledString,eastl::pair<assman::cAssetID,assman::cAssetID>,38,0,eastl::less<Util::PooledString> > &selectionMap, assman::cAssetRequestCallback *assetsLoadedCallback, const CharacterSchema::tInstanceCloneType clone) const;

    void UnloadGeoArenas();

    bool NeedsTextureStamp() const;

    void StampTextures();

    void PrintOut() const;

    void PrintOutMissingParts() const;

    void BindAllNullTInstancesToMissingGeo();

    void Replace(const CharacterSchema *operande, bool &requiresTextureStamp);

    void NotifyOfModelsChanging();

    void ReplaceCleanUp();

    void NotifyOfUnload(bool &sentNotifications);

protected:
    void ExtractAssetList();

    void RequestPendingLoads();

    void RefArenasOfModel(const tModel *model);

    void DeRefArenasOfModel(const tModel *model);

    void DeleteAnyClonedTInstancesOfModel(tModel *mod);

    void BuildTInstanceArray();

    void DestroyTInstanceArray();

    void RebindToMaterials();

    void RebindComponentToMaterial(tComponent *comp);

    bool ShouldShowComponent(const Util::PooledString &comp_name) const;

    xcore::xvector<assman::cAssetID,38,0> GetLoadedModelGeoArenas(const tModel *model) const;

    xcore::xvector<assman::cAssetID,38,0> GetLoadedModelTextureArenas(const tModel *model) const;

    static void FreeComponentsCreatedTextures(tComponent *comp);

    static void FreeComponentsCreatedTexturesToRemove(tComponent *comp);

public:
    void Pack(Sk8::ByteStream &bs) const;
    friend class ::SchemaManager;    // parses (Unpack) and finishes (BuildTInstanceArray, RebindToMaterials) the schemas it loads
private:
    void Unpack(Sk8::ByteStream &bs, const Util::PooledString &recipeName, const assman::cAssetID assetID);
};

} // namespace Schema

#endif // RECIPES_CHARACTERSCHEMA_H

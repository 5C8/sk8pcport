// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cProcessArenaAsset: turns a loaded arena into a cArena asset and registers every table-of-contents entry in it.
#include "processarenaasset.h"

#include "gameassetmanager.h"
#include "gameassets.h"
#include "assman/asset.h"
#include "assmanex/assettypes.h"
#include "pegasus/arenadictionary.inl"
#include "pegasus/instancedata.h"
#include "pegasus/instancetypes.h"
#include "pegasus/tableofcontents.h"
#include "pegasus/triggerinstancedata.h"
#include "pegasus/versiondata.h"
#include "rw/core/arena/arena.h"
#include "xcore/impl/print.h"

#include <string.h>

namespace { typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerHolder; }

/// The singleton's debug name (allocation name in DynamicMemorySingletonTypeTraits::Construct).
// 0x8445C64C
template <>
const char *SingletonHolder<cProcessArenaAsset, DynamicMemorySingletonTypeTraits<cProcessArenaAsset> >::sName = "Sk8::TheProcessArenaAsset";

namespace assman {

bool HACK_TEXTURE_JUST_LOADED;
bool HACK_IN_ADD_ASSET;

} // namespace assman

/**
  \brief Registers the arena asset callbacks with the game asset manager and a Process/Unprocess pair for each
         table-of-contents entry type an arena can hold.
*/
// 0x828B22A8
#line 35
cProcessArenaAsset::cProcessArenaAsset()
{
    GameAssetManagerHolder::Get().RegisterAssetCallbacks(assman::kAssetType_Arena, ProcessArena, UnprocessArena, this);

    RegisterTocCallbacks(renderengine::RWGOBJECTTYPE_TEXTURE, ProcessTexture, UnprocessTexture, this);
    RegisterTocCallbacks(assman::kAssetTocType_Texture, ProcessTexture, UnprocessTexture, this);
    RegisterTocCallbacks(assman::kAssetTocType_CubeMapTexture, ProcessTexture, UnprocessTexture, this);
    RegisterTocCallbacks(assman::kAssetTocType_MiniMapTexture, ProcessMiniMapTexture, UnprocessMiniMapTexture, this);

    RegisterTocCallbacks(pegasus::RWOBJECTTYPE_RENDERMATERIALDATA, ProcessMaterial, UnprocessMaterial, this);
    RegisterTocCallbacks(pegasus::RWOBJECTTYPE_INSTANCEDATA, ProcessInstanceList, UnprocessInstanceList, this);

    RegisterTocCallbacks(pegasus::RWOBJECTTYPE_TRIGGERINSTANCEDATA, ProcessTriggerInstanceList, UnprocessTriggerInstanceList, this);


    RegisterTocCallbacks(pegasus::RWOBJECTTYPE_LOCATIONDESCDATA, ProcessLocationData, UnprocessLocationData, this);

    RegisterTocCallbacks(pegasus::RWOBJECTTYPE_SPLINEDATA, ProcessSplineList, UnprocessSplineList, this);

    // The three parts of a world painter layer all go to the same callbacks.
#line 54
    RegisterTocCallbacks(pegasus::RWOBJECTTYPE_WORLDPAINTERQUADTREEDATA, ProcessWorldPainter, UnprocessWorldPainter, this);
    RegisterTocCallbacks(pegasus::RWOBJECTTYPE_WORLDPAINTERDICTIONARYDATA, ProcessWorldPainter, UnprocessWorldPainter, this);
    RegisterTocCallbacks(pegasus::RWOBJECTTYPE_WORLDPAINTERLAYERDATA, ProcessWorldPainter, UnprocessWorldPainter, this);

    RegisterTocCallbacks(pegasus::RWOBJECTTYPE_RAINDATA, ProcessRAINData, UnprocessRAINData, this);

    RegisterTocCallbacks(pegasus::RWOBJECTTYPE_NAVMESHDATA, ProcessNavMesh, UnprocessNavMesh, this);

    RegisterTocCallbacks(pegasus::RWOBJECTTYPE_MASSIVEDATA, ProcessMassiveData, UnprocessMassiveData, this);

    RegisterTocCallbacks(pegasus::RWOBJECTTYPE_AIPATHDATA, ProcessAIPathData, UnprocessAIPathData, this);

    RegisterTocCallbacks(pegasus::RWOBJECTTYPE_WAYPOINTDATA, ProcessWaypointData, UnprocessWaypointData, this);

    RegisterTocCallbacks(pegasus::RWOBJECTTYPE_DEPTHMAPDATA, ProcessDepthMapData, UnprocessDepthMapData, this);
}

/**
  \brief Unregisters the table-of-contents callbacks and the arena asset callbacks.
*/
// 0x828A6D90
#line 71
cProcessArenaAsset::~cProcessArenaAsset()
{
    // The binary has the whole body on line 100, so the list was one macro. Binary bug, kept: it unregisters
    // RENDERMODELDATA and COLLISIONMODELDATA, which the constructor never registers, and leaves the AIPATHDATA and
    // DEPTHMAPDATA callbacks registered.
#define UNREGISTER_ARENA_CALLBACKS()                                                    \
    UnregisterTocCallbacks(renderengine::RWGOBJECTTYPE_TEXTURE);                        \
    UnregisterTocCallbacks(assman::kAssetTocType_Texture);                              \
    UnregisterTocCallbacks(assman::kAssetTocType_CubeMapTexture);                       \
    UnregisterTocCallbacks(assman::kAssetTocType_MiniMapTexture);                       \
    UnregisterTocCallbacks(pegasus::RWOBJECTTYPE_INSTANCEDATA);                         \
    UnregisterTocCallbacks(pegasus::RWOBJECTTYPE_RENDERMODELDATA);                      \
    UnregisterTocCallbacks(pegasus::RWOBJECTTYPE_RENDERMATERIALDATA);                   \
    UnregisterTocCallbacks(pegasus::RWOBJECTTYPE_TRIGGERINSTANCEDATA);                  \
    UnregisterTocCallbacks(pegasus::RWOBJECTTYPE_LOCATIONDESCDATA);                     \
    UnregisterTocCallbacks(pegasus::RWOBJECTTYPE_SPLINEDATA);                           \
    UnregisterTocCallbacks(pegasus::RWOBJECTTYPE_COLLISIONMODELDATA);                   \
    UnregisterTocCallbacks(pegasus::RWOBJECTTYPE_WORLDPAINTERDICTIONARYDATA);           \
    UnregisterTocCallbacks(pegasus::RWOBJECTTYPE_WORLDPAINTERQUADTREEDATA);             \
    UnregisterTocCallbacks(pegasus::RWOBJECTTYPE_WORLDPAINTERLAYERDATA);                \
    UnregisterTocCallbacks(pegasus::RWOBJECTTYPE_RAINDATA);                             \
    UnregisterTocCallbacks(pegasus::RWOBJECTTYPE_NAVMESHDATA);                          \
    UnregisterTocCallbacks(pegasus::RWOBJECTTYPE_MASSIVEDATA);                          \
    UnregisterTocCallbacks(pegasus::RWOBJECTTYPE_WAYPOINTDATA);                         \
    GameAssetManagerHolder::Get().UnregisterAssetCallbacks(assman::kAssetType_Arena)




    UNREGISTER_ARENA_CALLBACKS();
}
#undef UNREGISTER_ARENA_CALLBACKS

/**
  \brief Sets the callbacks that process and unprocess table-of-contents entries of one type.
  \param type       The entry's object type (never an ArenaDictionary: arenas hold those for themselves).
  \param process    Called for each entry of the type when an arena is processed.
  \param unprocess  Called for each entry of the type when an arena is unprocessed.
  \param userdata   Passed to both.
*/
// 0x828A7030
#line 103
void cProcessArenaAsset::RegisterTocCallbacks(unsigned int type, void (*process)(cAssetList *, const pegasus::tTOCEntry &, void *), void (*unprocess)(const pegasus::tTOCEntry &, void *), void *userdata)
{
    XCORE_ASSERT(type != EA::ArenaDictionary::OBJECT_TYPE);

    tCallback callback;
    callback.mProcess = process;
    callback.mUnprocess = unprocess;
    callback.mUserData = userdata;


    mTocCallbackMap.insert(eastl::make_pair(type, callback));
}

/// Removes the callbacks of a table-of-contents entry type (RegisterTocCallbacks).
// 0x8289B268
#line 116
void cProcessArenaAsset::UnregisterTocCallbacks(unsigned int type)
{
    mTocCallbackMap.erase(type);
}

/**
  \brief Fixes a loaded arena up from its memory dump.
  \param resource  The arena's resource; its main memory holds the arena.
  \return          The arena, or NULL if the fixup could not start.
*/
// 0x8288BB80
#line 121
rw::core::arena::Arena *cProcessArenaAsset::InitializeFromMemoryDump(const rw::Resource &resource)
{
    unsigned int isFixupOk = 1;
    rw::core::arena::ArenaIterator iterator;

    rw::core::arena::Arena *arena = static_cast<rw::core::arena::Arena *>(resource.GetMemoryResource());
    XCORE_ASSERT(arena);

    arena->SetArenaGroup(NULL);


    if (rw::core::arena::Arena::FixupStart(arena, &iterator, resource, &isFixupOk))
    {
        while (rw::core::arena::Arena::FixupNext(&iterator))
        {
        }
        XCORE_ASSERT(isFixupOk);
        return arena;
    }

    return NULL;
}

/**
  \brief Asset callback of the arena asset type: fixes the arena up, makes a cArena of it and runs the registered
         Process callback of each table-of-contents entry, then registers the cArena as the asset.
  \param assetID        ID of the arena asset.
  \param assetResource  The loaded arena.
  \param userdata       The cProcessArenaAsset (registered with the callbacks).
  \return               The registered asset.
*/
// 0x828AF468
#line 144
assman::cAsset *cProcessArenaAsset::ProcessArena(assman::cAssetID assetID, rw::Resource assetResource, void *userdata)
{
    cProcessArenaAsset *processAssetArena = static_cast<cProcessArenaAsset *>(userdata);

    rw::core::arena::Arena *arena = InitializeFromMemoryDump(assetResource);

    // The arena must use exactly the memory the asset info described.

    const assman::cAssetInfo *assetInfo = GameAssetManagerHolder::Get().GetAssetInfo(assetID);
    XCORE_ASSERT(assetInfo);

    const rw::ResourceDescriptor &rd1 = assetInfo->AssetResourceDescriptor();
    const rw::ResourceDescriptor &rd2 = arena->GetResourceDescriptor();

    for (unsigned int i = 0; i < rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES; ++i)
    {
        XCORE_ASSERT(rd1.GetBaseResourceDescriptor(i).GetSize() == rd2.GetBaseResourceDescriptor(i).GetSize());
    }



    const pegasus::tVersionData *versionData = pegasus::tVersionData::GetFromArena(arena);
    if (versionData != NULL && versionData->m_uiVersion != pegasus::tVersionData::VERSION)
    {

        XCORE_PRINT("Asset", "WARNING:Invalid Pegasus Version %d:%d detected for arena with assetid (%#I64x) . Expecting (%d:%d)\n", versionData->m_uiVersion, versionData->m_uiRevision, assetID, pegasus::tVersionData::VERSION, pegasus::tVersionData::REVISION);
    }

    cArena *arenaAssets = NULL;
    unsigned int numExportedObjects = arena->GetNumExportedObjects();

    // Find the arena's table of contents and process each entry of a registered type.
#line 175
    for (unsigned int i = 0; i < numExportedObjects; ++i)
    {
        rw::core::arena::ArenaExportedObject arenaObject;

        if (arena->GetExportedObjectByIndex(i, &arenaObject) == 0)
        {
            XCORE_ASSERT(0);
        }

        if (arenaObject.typeId == pegasus::RWOBJECTTYPE_TABLEOFCONTENTS)
        {
            const pegasus::tTableOfContents *toc = static_cast<const pegasus::tTableOfContents *>(arenaObject.ptr);

            arenaAssets = new (kMemCategory_Asset, "cArena", EA::Allocator::MEM_PERM) cArena(arena, toc->Items());

            for (unsigned int entryIndex = 0; entryIndex < toc->Items(); ++entryIndex)
            {
                const pegasus::tTOCEntry &entry = toc->GetItem(entryIndex);



                cTocCallbackMap::iterator it = processAssetArena->mTocCallbackMap.find(entry.m_Type);

                if (it != processAssetArena->mTocCallbackMap.end())
                {

                    it->second.mProcess(arenaAssets, entry, it->second.mUserData);
                }
            }

            break;
        }
    }

    if (arenaAssets == NULL)
        arenaAssets = new (kMemCategory_Asset, "cArena", EA::Allocator::MEM_PERM) cArena(arena, 0);

    return GameAssetManagerHolder::Get().AddRegistryAsset(assetID, assman::kAssetType_Arena, arenaAssets);
}

/**
  \brief Asset callback of the arena asset type: runs the registered Unprocess callback of each table-of-contents
         entry, removes the asset and deletes its cArena, and has the game asset manager release the arena later.
  \param asset     The arena asset.
  \param userdata  The cProcessArenaAsset (registered with the callbacks).
  \return          An empty resource (the arena's memory is released with the arena).
*/
// 0x828AFAA8
#line 215
rw::Resource cProcessArenaAsset::UnprocessArena(assman::cAsset *asset, void *userdata)
{
    cArena *arenaAssets = asset->AssetObject<cArena>();
    rw::core::arena::Arena *arena = arenaAssets->GetRwArena();
    cProcessArenaAsset *processAssetArena = static_cast<cProcessArenaAsset *>(userdata);

    unsigned int numExportedObjects = arena->GetNumExportedObjects();

    for (unsigned int i = 0; i < numExportedObjects; ++i)
    {
        rw::core::arena::ArenaExportedObject arenaObject;

        if (arena->GetExportedObjectByIndex(i, &arenaObject) == 0)
        {
            XCORE_ASSERT(0);
        }

        if (arenaObject.typeId == pegasus::RWOBJECTTYPE_TABLEOFCONTENTS)
        {
            const pegasus::tTableOfContents *toc = static_cast<const pegasus::tTableOfContents *>(arenaObject.ptr);

            for (unsigned int entryIndex = 0; entryIndex < toc->Items(); ++entryIndex)
            {
                const pegasus::tTOCEntry &entry = toc->GetItem(entryIndex);


                cTocCallbackMap::iterator it = processAssetArena->mTocCallbackMap.find(entry.m_Type);

                if (it != processAssetArena->mTocCallbackMap.end())
                {

                    it->second.mUnprocess(entry, it->second.mUserData);
                }
            }

            break;
        }
    }

    GameAssetManagerHolder::Get().RemRegistryAsset(asset);

    delete arenaAssets;

    GameAssetManagerHolder::Get().DeferArenaRelease(arena);

    return rw::Resource();
}

// Prints and asserts when an asset of this ID is already registered (two arenas holding the same asset).
#define CHECK_DUPLICATE_ASSET(assetType, assetID)                                              \
    if (GameAssetManagerHolder::Get().GetRegistryAsset(assetID) != NULL)                        \
    {                                                                                           \
        XCORE_PRINT("Asset", "DUPLICATE Asset %s, 0x%I64x\n", #assetType, assetID);              \
        XCORE_ASSERT(0);                                                                        \
    }

/**
  \brief Registers a texture or cube map entry as a tGameTextureAsset.
  \param assetList  The arena's assets.
  \param entry      The entry; its object is the texture.
*/
// 0x828AFEC0
#line 265
void cProcessArenaAsset::ProcessTexture(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata)
{

    if (assman::HACK_IN_ADD_ASSET)
    {
        assman::HACK_TEXTURE_JUST_LOADED = true;
    }
#line 276
    assman::cAssetID assetID = entry.m_uiGuid;

    tGameTextureAsset *textureAsset = new (kMemCategory_Asset, "tGameTextureAsset", EA::Allocator::MEM_PERM) tGameTextureAsset;
    textureAsset->mTexture = static_cast<renderengine::Texture *>(entry.m_pObject);

#line 301
    CHECK_DUPLICATE_ASSET(kAssetType_Texture, assetID);
    assman::cAsset *asset = GameAssetManagerHolder::Get().AddRegistryAsset(assetID, kAssetType_Texture, textureAsset);

    assetList->AddAsset(asset);
}

/// Removes a texture entry's asset and deletes its tGameTextureAsset.
// 0x82892A68
#line 307
void cProcessArenaAsset::UnprocessTexture(const pegasus::tTOCEntry &entry, void *userdata)
{


    tGameTextureAsset *textureAsset = static_cast<tGameTextureAsset *>(GameAssetManagerHolder::Get().RemRegistryAsset(entry.m_uiGuid));
    if (textureAsset != NULL)
    {
        delete textureAsset;
    }
}

/// Registers a minimap texture entry as a tGameTextureAsset.
// 0x828B0098
#line 318
void cProcessArenaAsset::ProcessMiniMapTexture(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata)
{

    assman::cAssetID assetID = entry.m_uiGuid;
    tGameTextureAsset *textureAsset = new (kMemCategory_Asset, "RENDER_MiniMapTexture", EA::Allocator::MEM_PERM) tGameTextureAsset;
    textureAsset->mTexture = static_cast<renderengine::Texture *>(entry.m_pObject);

    CHECK_DUPLICATE_ASSET(kAssetType_MiniMapTexture, assetID);
    assman::cAsset *asset = GameAssetManagerHolder::Get().AddRegistryAsset(assetID, kAssetType_MiniMapTexture, textureAsset);
    assetList->AddAsset(asset);
}

/// Removes a minimap texture entry's asset and deletes its tGameTextureAsset.
// 0x82892B28
#line 330
void cProcessArenaAsset::UnprocessMiniMapTexture(const pegasus::tTOCEntry &entry, void *userdata)
{


    tGameTextureAsset *textureAsset = static_cast<tGameTextureAsset *>(GameAssetManagerHolder::Get().RemRegistryAsset(entry.m_uiGuid));

    delete textureAsset;
}

/// Registers a material entry (its object is the asset's data).
// 0x828B0248
#line 339
void cProcessArenaAsset::ProcessMaterial(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata)
{

    assman::cAssetID assetID = entry.m_uiGuid;
    CHECK_DUPLICATE_ASSET(kAssetType_Material, assetID);
    assman::cAsset *asset = GameAssetManagerHolder::Get().AddRegistryAsset(assetID, kAssetType_Material, entry.m_pObject);
    assetList->AddAsset(asset);
}

/// Removes a material entry's asset.
// 0x82892BE0
#line 348
void cProcessArenaAsset::UnprocessMaterial(const pegasus::tTOCEntry &entry, void *userdata)
{

    GameAssetManagerHolder::Get().RemRegistryAsset(entry.m_uiGuid);
}

/**
  \brief Registers each instance of an instance list entry as an asset of the type for its instance type
         (marquee, create-a-character, living world, environment or trigger; other types are ignored).
*/
// 0x828B03A8
#line 354
void cProcessArenaAsset::ProcessInstanceList(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata)
{
    pegasus::tInstanceData *instanceData = static_cast<pegasus::tInstanceData *>(entry.m_pObject);

    if (instanceData->m_TypeID == pegasus::kAssetType_Instance_Marquee)
    {
        pegasus::tInstance *instance = instanceData->m_Instances.Pointer;
        for (unsigned int i = 0; i < instanceData->m_uiNumInstances; ++i, ++instance)
        {
            assman::cAssetID instanceAssetID = instance->m_uiGuid;
            CHECK_DUPLICATE_ASSET(kAssetType_MarqueeInstance, instanceAssetID);
            assman::cAsset *asset = GameAssetManagerHolder::Get().AddRegistryAsset(instanceAssetID, kAssetType_MarqueeInstance, instance);
            assetList->AddAsset(asset);
        }
    }
    else if (instanceData->m_TypeID == pegasus::kAssetType_Instance_CreateACharacter)
    {
        pegasus::tInstance *instance = instanceData->m_Instances.Pointer;
        for (unsigned int i = 0; i < instanceData->m_uiNumInstances; ++i, ++instance)
        {
            assman::cAssetID instanceAssetID = instance->m_uiGuid;
            CHECK_DUPLICATE_ASSET(kAssetType_CACInstance, instanceAssetID);
            assman::cAsset *asset = GameAssetManagerHolder::Get().AddRegistryAsset(instanceAssetID, kAssetType_CACInstance, instance);
            assetList->AddAsset(asset);
        }
    }
    else if (instanceData->m_TypeID == pegasus::kAssetType_Instance_LivingWorld)
    {
        pegasus::tInstance *instance = instanceData->m_Instances.Pointer;
        for (unsigned int i = 0; i < instanceData->m_uiNumInstances; ++i, ++instance)
        {
            assman::cAssetID instanceAssetID = instance->m_uiGuid;
            CHECK_DUPLICATE_ASSET(kAssetType_LWInstance, instanceAssetID);
            assman::cAsset *asset = GameAssetManagerHolder::Get().AddRegistryAsset(instanceAssetID, kAssetType_LWInstance, instance);
            assetList->AddAsset(asset);
        }
    }
    else if (instanceData->m_TypeID == pegasus::kAssetType_Instance_Environment)
    {
        pegasus::tInstance *instance = instanceData->m_Instances.Pointer;
        for (unsigned int i = 0; i < instanceData->m_uiNumInstances; ++i, ++instance)
        {
            assman::cAssetID instanceAssetID = instance->m_uiGuid;
            CHECK_DUPLICATE_ASSET(kAssetType_EnviroInstance, instanceAssetID);
            assman::cAsset *asset = GameAssetManagerHolder::Get().AddRegistryAsset(instanceAssetID, kAssetType_EnviroInstance, instance);
            assetList->AddAsset(asset);
        }
    }
    else if (instanceData->m_TypeID == pegasus::kAssetType_Instance_Trigger)
    {
        pegasus::tInstance *instance = instanceData->m_Instances.Pointer;
        for (unsigned int i = 0; i < instanceData->m_uiNumInstances; ++i, ++instance)
        {
            assman::cAssetID instanceAssetID = instance->m_uiGuid;
            CHECK_DUPLICATE_ASSET(kAssetType_WorldTrigger, instanceAssetID);
            assman::cAsset *asset = GameAssetManagerHolder::Get().AddRegistryAsset(instanceAssetID, kAssetType_WorldTrigger, instance);
            assetList->AddAsset(asset);
        }
    }
}

/// Removes the assets ProcessInstanceList registered for an instance list entry.
// 0x82892C90
#line 415
void cProcessArenaAsset::UnprocessInstanceList(const pegasus::tTOCEntry &entry, void *userdata)
{
    pegasus::tInstanceData *instanceData = static_cast<pegasus::tInstanceData *>(entry.m_pObject);

    if (instanceData->m_TypeID == pegasus::kAssetType_Instance_Marquee)
    {
        pegasus::tInstance *instance = instanceData->m_Instances.Pointer;
        for (unsigned int i = 0; i < instanceData->m_uiNumInstances; ++i, ++instance)
        {

            GameAssetManagerHolder::Get().RemRegistryAsset(instance->m_uiGuid);
        }
    }
    else if (instanceData->m_TypeID == pegasus::kAssetType_Instance_CreateACharacter)
    {
        pegasus::tInstance *instance = instanceData->m_Instances.Pointer;
        for (unsigned int i = 0; i < instanceData->m_uiNumInstances; ++i, ++instance)
        {

            GameAssetManagerHolder::Get().RemRegistryAsset(instance->m_uiGuid);
        }
    }
    else if (instanceData->m_TypeID == pegasus::kAssetType_Instance_LivingWorld)
    {
        pegasus::tInstance *instance = instanceData->m_Instances.Pointer;
        for (unsigned int i = 0; i < instanceData->m_uiNumInstances; ++i, ++instance)
        {

            GameAssetManagerHolder::Get().RemRegistryAsset(instance->m_uiGuid);
        }
    }
    else if (instanceData->m_TypeID == pegasus::kAssetType_Instance_Environment)
    {
        pegasus::tInstance *instance = instanceData->m_Instances.Pointer;
        for (unsigned int i = 0; i < instanceData->m_uiNumInstances; ++i, ++instance)
        {

            GameAssetManagerHolder::Get().RemRegistryAsset(instance->m_uiGuid);
        }
    }
    else if (instanceData->m_TypeID == pegasus::kAssetType_Instance_Trigger)
    {
        pegasus::tInstance *instance = instanceData->m_Instances.Pointer;
        for (unsigned int i = 0; i < instanceData->m_uiNumInstances; ++i, ++instance)
        {

            GameAssetManagerHolder::Get().RemRegistryAsset(instance->m_uiGuid);
        }
    }
}

/// Registers each trigger of a trigger instance list entry as a full world trigger asset (keyed by its local guid).
// 0x828B0AD0
#line 466
void cProcessArenaAsset::ProcessTriggerInstanceList(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata)
{

    pegasus::tTriggerInstanceData *instanceData = static_cast<pegasus::tTriggerInstanceData *>(entry.m_pObject);

    pegasus::tTriggerInstance *triggerInstance = instanceData->m_Instances.Pointer;
    for (unsigned int i = 0; i < instanceData->m_uiNumInstances; ++i, ++triggerInstance)
    {
        assman::cAssetID instanceAssetID = triggerInstance->m_uiGuidLocal;
        CHECK_DUPLICATE_ASSET(kAssetType_WorldTriggerFull, instanceAssetID);
        assman::cAsset *asset = GameAssetManagerHolder::Get().AddRegistryAsset(instanceAssetID, kAssetType_WorldTriggerFull, triggerInstance);
        assetList->AddAsset(asset);
    }

}

/// Removes the assets ProcessTriggerInstanceList registered for a trigger instance list entry.
// 0x82893088
#line 482
void cProcessArenaAsset::UnprocessTriggerInstanceList(const pegasus::tTOCEntry &entry, void *userdata)
{

    pegasus::tTriggerInstanceData *instanceData = static_cast<pegasus::tTriggerInstanceData *>(entry.m_pObject);

    pegasus::tTriggerInstance *triggerInstance = instanceData->m_Instances.Pointer;
    for (unsigned int i = 0; i < instanceData->m_uiNumInstances; ++i, ++triggerInstance)
    {

        GameAssetManagerHolder::Get().RemRegistryAsset(triggerInstance->m_uiGuidLocal);
    }

}

/// Registers a spline list entry (its object is the asset's data).
// 0x828B0D40
#line 496
void cProcessArenaAsset::ProcessSplineList(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata)
{

    void *splineData = entry.m_pObject;
    assman::cAssetID assetID = entry.m_uiGuid;
    CHECK_DUPLICATE_ASSET(kAssetType_SplineList, assetID);
    assman::cAsset *asset = GameAssetManagerHolder::Get().AddRegistryAsset(assetID, kAssetType_SplineList, splineData);
    assetList->AddAsset(asset);
}

/// Removes a spline list entry's asset.
// 0x828931C0
#line 506
void cProcessArenaAsset::UnprocessSplineList(const pegasus::tTOCEntry &entry, void *userdata)
{

    GameAssetManagerHolder::Get().RemRegistryAsset(entry.m_uiGuid);
}

/// Registers a world painter quad tree, dictionary or layer entry as a world painter layer asset.
// 0x828B0EA0
#line 512
void cProcessArenaAsset::ProcessWorldPainter(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata)
{

    void *worldPainterData = entry.m_pObject;
    assman::cAssetID assetID = entry.m_uiGuid;
    CHECK_DUPLICATE_ASSET(kAssetType_WorldPainterLayer, assetID);
    assman::cAsset *asset = GameAssetManagerHolder::Get().AddRegistryAsset(assetID, kAssetType_WorldPainterLayer, worldPainterData);
    assetList->AddAsset(asset);
}

/// Removes a world painter entry's asset.
// 0x82893270
#line 522
void cProcessArenaAsset::UnprocessWorldPainter(const pegasus::tTOCEntry &entry, void *userdata)
{
    GameAssetManagerHolder::Get().RemRegistryAsset(entry.m_uiGuid);
}

/// Registers a nav mesh entry.
// 0x828B1000
#line 527
void cProcessArenaAsset::ProcessNavMesh(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata)
{

    void *navMeshData = entry.m_pObject;
    assman::cAssetID assetID = entry.m_uiGuid;
    CHECK_DUPLICATE_ASSET(kAssetType_NavMesh, assetID);
    assman::cAsset *asset = GameAssetManagerHolder::Get().AddRegistryAsset(assetID, kAssetType_NavMesh, navMeshData);
    assetList->AddAsset(asset);
}

/// Removes a nav mesh entry's asset.
// 0x82893320
#line 537
void cProcessArenaAsset::UnprocessNavMesh(const pegasus::tTOCEntry &entry, void *userdata)
{
    GameAssetManagerHolder::Get().RemRegistryAsset(entry.m_uiGuid);
}

/// Registers a Massive (in-game advertising) data entry.
// 0x828B1160
#line 542
void cProcessArenaAsset::ProcessMassiveData(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata)
{

    void *massiveData = entry.m_pObject;
    assman::cAssetID assetID = entry.m_uiGuid;
    CHECK_DUPLICATE_ASSET(kAssetType_MassiveData, assetID);
    assman::cAsset *asset = GameAssetManagerHolder::Get().AddRegistryAsset(assetID, kAssetType_MassiveData, massiveData);
    assetList->AddAsset(asset);
}

/// Removes a Massive data entry's asset.
// 0x828933D0
#line 552
void cProcessArenaAsset::UnprocessMassiveData(const pegasus::tTOCEntry &entry, void *userdata)
{

    GameAssetManagerHolder::Get().RemRegistryAsset(entry.m_uiGuid);
}

/// Registers a location description entry as a location list asset.
// 0x828B12C0
#line 559
void cProcessArenaAsset::ProcessLocationData(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata)
{

    void *locationData = entry.m_pObject;
    assman::cAssetID assetID = entry.m_uiGuid;
    CHECK_DUPLICATE_ASSET(kAssetType_LocationList, assetID);
    assman::cAsset *asset = GameAssetManagerHolder::Get().AddRegistryAsset(assetID, kAssetType_LocationList, locationData);
    assetList->AddAsset(asset);
}

/// Removes a location description entry's asset.
// 0x82893480
#line 569
void cProcessArenaAsset::UnprocessLocationData(const pegasus::tTOCEntry &entry, void *userdata)
{

    GameAssetManagerHolder::Get().RemRegistryAsset(entry.m_uiGuid);
}

/// Registers a RAIN data entry.
// 0x828B1420
#line 575
void cProcessArenaAsset::ProcessRAINData(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata)
{

    void *rainData = entry.m_pObject;
    assman::cAssetID assetID = entry.m_uiGuid;
    CHECK_DUPLICATE_ASSET(kAssetType_RAINData, assetID);
    assman::cAsset *asset = GameAssetManagerHolder::Get().AddRegistryAsset(assetID, kAssetType_RAINData, rainData);
    assetList->AddAsset(asset);
}

/// Removes a RAIN data entry's asset.
// 0x82893530
#line 585
void cProcessArenaAsset::UnprocessRAINData(const pegasus::tTOCEntry &entry, void *userdata)
{

    GameAssetManagerHolder::Get().RemRegistryAsset(entry.m_uiGuid);
}

/// Registers a waypoint data entry.
// 0x828B1580
#line 591
void cProcessArenaAsset::ProcessWaypointData(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata)
{

    void *waypointData = entry.m_pObject;
    assman::cAssetID assetID = entry.m_uiGuid;
    CHECK_DUPLICATE_ASSET(kAssetType_WaypointData, assetID);
    assman::cAsset *asset = GameAssetManagerHolder::Get().AddRegistryAsset(assetID, kAssetType_WaypointData, waypointData);
    assetList->AddAsset(asset);
}

/// Removes a waypoint data entry's asset.
// 0x828935E0
#line 601
void cProcessArenaAsset::UnprocessWaypointData(const pegasus::tTOCEntry &entry, void *userdata)
{

    GameAssetManagerHolder::Get().RemRegistryAsset(entry.m_uiGuid);
}

/// Registers a depth map entry.
// 0x828B16E0
#line 607
void cProcessArenaAsset::ProcessDepthMapData(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata)
{

    void *depthMapData = entry.m_pObject;
    assman::cAssetID assetID = entry.m_uiGuid;
    CHECK_DUPLICATE_ASSET(kAssetType_DepthMapData, assetID);
    assman::cAsset *asset = GameAssetManagerHolder::Get().AddRegistryAsset(assetID, kAssetType_DepthMapData, depthMapData);
    assetList->AddAsset(asset);
}

/// Removes a depth map entry's asset.
// 0x82893690
#line 617
void cProcessArenaAsset::UnprocessDepthMapData(const pegasus::tTOCEntry &entry, void *userdata)
{

    GameAssetManagerHolder::Get().RemRegistryAsset(entry.m_uiGuid);
}

/// Registers an AI path data entry.
// 0x828B1840


void cProcessArenaAsset::ProcessAIPathData(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata)
{

    void *aiPathData = entry.m_pObject;
    assman::cAssetID assetID = entry.m_uiGuid;
    CHECK_DUPLICATE_ASSET(kAssetType_AIPathData, assetID);
    assman::cAsset *asset = GameAssetManagerHolder::Get().AddRegistryAsset(assetID, kAssetType_AIPathData, aiPathData);
    assetList->AddAsset(asset);
}

/// Removes an AI path data entry's asset.
// 0x82893740
#line 637
void cProcessArenaAsset::UnprocessAIPathData(const pegasus::tTOCEntry &entry, void *userdata)
{

    GameAssetManagerHolder::Get().RemRegistryAsset(entry.m_uiGuid);
}

#undef CHECK_DUPLICATE_ASSET

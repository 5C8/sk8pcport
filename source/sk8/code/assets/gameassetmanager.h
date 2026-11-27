// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cGameAssetManager: the game's asset manager singleton (asset loading and registry, world
/// streaming around the stream focus, per-type asset callbacks and deferred garbage collection).

#ifndef ASSETS_GAMEASSETMANAGER_H
#define ASSETS_GAMEASSETMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assetstreamsystem.h"
#include "assettocloader.h"
#include "assman/asset.h"
#include "assman/assetmanager.h"
#include "scaffold/util/singletonholder.h"
#include "assman/assetloader.h"
#include "assman/assetregistry.h"

namespace assman {

class cAsset;

} // namespace assman

namespace rw { namespace core { namespace arena { class Arena; } } }

/// Request callbacks for an arena being deregistered from the presentation (Pres) or simulation
/// (Sim) side: on completion the asset is passed to cGameAssetManager::GarbageCollectAsset and
/// cAssetManager::DownLoadedCount.
class cPresDRegArenaRequestCallback : public assman::cAssetRequestCallback
{
    virtual void OnComplete(assman::cAssetID assetID);
};

class cSimDRegArenaRequestCallback : public assman::cAssetRequestCallback
{
    virtual void OnComplete(assman::cAssetID assetID);
};

/// The game's asset manager (SingletonHolder with DynamicMemorySingletonTypeTraits): an assman asset
/// manager and loader plus the world stream system and TOC loader. Assets released by the game are
/// queued on rotating garbage lists and freed a few collector cycles later; arenas likewise.
class cGameAssetManager : public assman::cAssetManager, public assman::cAssetLoader, public cAssetStreamSystem, public cAssetTocLoader
{
public:
    /// Garbage collector sizes: number of rotating garbage lists and capacity of each.
    enum
    {
        kMaxGarbageLists = 3,
        kMaxGarbageAssets = 5000,
    };

    /// Load state of the stream XML focus (LoadStreamXMLFocus / UnloadStreamXMLFocus).
    enum eStreamXMLState
    {
        kStreamXMLState_Unloaded = 0,
        kStreamXMLState_UnloadCollectionsWait = 1,
        kStreamXMLState_UnloadGarabageWait = 2,
        kStreamXMLState_Loading = 3,
        kStreamXMLState_Loaded = 4,
        kStreamXMLState_Error = 5,
    };

    /// Process/unprocess functions registered for one asset type (RegisterAssetCallbacks).
    struct tAssetCallback
    {
        assman::cAsset *(*mProcessAsset)(assman::cAssetID, rw::Resource, void *);
        rw::Resource (*mUnprocessAsset)(assman::cAsset *, void *);
        void *mUserData;
    };

    typedef eastl::fixed_hash_map<assman::cAssetType,cGameAssetManager::tAssetCallback,32,32,1,eastl::hash<assman::cAssetType>,eastl::equal_to<assman::cAssetType>,0,eastl::allocator> cAssetCallbackMap;
    typedef eastl::vector<assman::cAssetID,eastl::allocator> cGarbageAssetVector;
    typedef eastl::vector<rw::core::arena::Arena *,eastl::allocator> cReleaseArenaVector;
private:
    unsigned int mAddGarbageIndex;
    EA::Thread::Mutex mGarbageListMutex;
    EA::Thread::Mutex mReleaseArenaMutex;
    EA::Thread::Mutex mStreamFocusMutex;
    eastl::fixed_hash_map<assman::cAssetType,cGameAssetManager::tAssetCallback,32,32,1,eastl::hash<assman::cAssetType>,eastl::equal_to<assman::cAssetType>,0,eastl::allocator> mAssetCallbackMap;
    eastl::vector<assman::cAssetID,eastl::allocator> mAssetGarbageVectors[3];
    eastl::vector<rw::core::arena::Arena *,eastl::allocator> mReleaseArenaVector;
    tStreamFocus *mStreamFocus;
    unsigned int mSimHasBeenPaused;
    cPresDRegArenaRequestCallback mPresDRegArenaRequestCallback;
    cSimDRegArenaRequestCallback mSimDRegArenaRequestCallback;
    EA::Thread::AtomicInt<unsigned int> mGarbageCollectIndex;
    EA::Thread::AtomicInt<unsigned int> mGarbageReleaseIndex;
    EA::Thread::AtomicInt<unsigned int> mStreamXMLState;
    xcore::ASyncLoadOp *mStreamXMLAsyncOp;
    unsigned int mXMLFocusGarbageStamp;
    eastl::vector<cAssetStreamSystem::tXMLCollection,eastl::allocator> mStreamXMLCollections;
    bool mbStreamActivty;

public:
    cGameAssetManager();

    virtual ~cGameAssetManager();

    void Render();

    void RenderText();

    void Update();

    void UpdateGarbageCollector();

    void UpdateArenaRelease();

    void RegisterAssetCallbacks(assman::cAssetType assetType, assman::cAsset *(*processAsset)(assman::cAssetID, rw::Resource, void *), rw::Resource (*unprocessAsset)(assman::cAsset *, void *), void *userdata);

    void UnregisterAssetCallbacks(assman::cAssetType assetType);

    assman::cAsset *AddRegistryAsset(assman::cAssetID assetID, assman::cAssetType assetType, void *data);

    void *RemRegistryAsset(assman::cAsset *asset);

    void *RemRegistryAsset(assman::cAssetID assetID);

    /**
      \brief Looks an asset up in the asset registry.
      \param assetID  ID of the asset.
      \return         The registered asset, or NULL if it is not registered.
    */
    // 0x82890C20
    assman::cAsset *GetRegistryAsset(assman::cAssetID assetID)
    {
        return SingletonHolder<assman::cAssetRegistry, DynamicMemorySingletonTypeTraits<assman::cAssetRegistry> >::Get().GetAsset(assetID);
    }

    template <typename T>
    T *GetRegistryObject(assman::cAssetID assetID);

    void DeferArenaRelease(rw::core::arena::Arena *fixedArena);

    /**
      \brief Stamp for something released now: it is garbage collected once the collector has
             cycled through every garbage list (see IsGargageCollected).
      \return  The current garbage collect index plus kMaxGarbageLists.
    */
    // 0x82888E00
    unsigned int GetGarbageCollectStamp() const
    {
        return mGarbageCollectIndex.GetValue() + kMaxGarbageLists;
    }

    /**
      \brief Tells whether everything stamped with GetGarbageCollectStamp() has been released.
      \param stamp  Stamp from GetGarbageCollectStamp().
      \return       true once the garbage release index has passed the stamp.
    */
    // 0x82888E48
    bool IsGargageCollected(unsigned int stamp) const
    {
        return stamp < mGarbageReleaseIndex.GetValue();
    }

    void PresDRegCollectionComplete(assman::cAssetID collectionID);

    void SimDRegCollectionComplete(assman::cAssetID collectionID);

    void SendPresRegArenaMsg(assman::cAssetID assetID);

    void SendSimRegArenaMsg(assman::cAssetID assetID);

    void SendPresDRegArenaMsg(assman::cAssetID assetID);

    void SendSimDRegArenaMsg(assman::cAssetID assetID);

    virtual void GarbageCollectAsset(assman::cAssetID assetID);

private:
    static assman::cAsset *ProcessLooseTexture(assman::cAssetID, rw::Resource, void *);

    static rw::Resource UnprocessLooseTexture(assman::cAsset *, void *);

    void UpdateStreamXMLFocus();

    rw::math::vpu::Vector3 GetStreamXMLFocusPos(unsigned int index);

public:
    void LoadStreamXMLFocus(const char *filename);

    bool IsStreamXMLFocusLoaded();

    bool IsStreamXMLFocusError();

    void ClearStreamXMLFocusError();

    void UnloadStreamXMLFocus();

    bool IsStreamXMLFocusUnloaded();

    // 0x82880058
    bool IsStreamFocusValid() const
    {
        return mStreamFocus != 0;
    }

    // 0x82C1CF28
    bool HasPendingRequests()
    {
        return PendingRequests();
    }

    void InitStreamFocus(const rw::math::vpu::Vector3 &pos, bool locked);

    void MoveStreamFocus(const rw::math::vpu::Vector3 &pos);

    void GetStreamFocus(rw::math::vpu::Vector3 &pos) const;

    bool GetStreamFocusCell(int &x, int &z);

    void GetStreamFocusHiLodAABBox(AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &aabbox);

    bool IsStreamFocusLoaded();

    bool IsStreamFocusDirty();

    bool IsStreamFocusStalled();

    unsigned int StreamFocusRequiresLoading(const rw::math::vpu::Vector3 &pos);

    unsigned int GetStreamFocusLoadTicks() const;

    tStreamFocusInfo::tFocusStatus::tFocusTickInfo GetStreamFocusLoadInfo() const;

    void PurgeStreamFocus();

    void PurgeStreamRequests();

    void PurgeGarbageCollector();

protected:
    virtual assman::cAsset *ProcessAsset(assman::cAssetID assetID, assman::cAssetType assetType, rw::Resource assetResource);

    virtual rw::Resource UnprocessAsset(assman::cAsset *asset);

private:
    void ReduceStreamFocus();

    void RestoreStreamFocus();
};

void RefreshLoadedWorld();

/**
  \brief Looks an asset up in the asset registry and returns its data as a T.
  \param assetID  ID of the asset.
  \return         The asset's object, or NULL if the asset is not registered.
*/
// 0x82809A98: GetRegistryObject<pegasus::tAIPathData>
// 0x82809EE8: GetRegistryObject<Schema::CharacterSchema>
// 0x8288C558: GetRegistryObject<cCollection>
// 0x8288CBC8: GetRegistryObject<tGameTextureAsset>
// 0x829BB0C0: GetRegistryObject<const pegasus::tLocationDescData>
// 0x82ADA250: GetRegistryObject<pegasus::tRAINData>
// 0x82ADA2F0: GetRegistryObject<pegasus::tWayPointData>
// 0x82B547B0: GetRegistryObject<pegasus::tInstance>
// 0x82B918A8: GetRegistryObject<pegasus::tNavMeshData>
// 0x82B91948: GetRegistryObject<cArena>
// 0x82CD2BF0: GetRegistryObject<pegasus::tMassiveData>
// 0x82D4B058: GetRegistryObject<pegasus::tSplineData>
// 0x82E4F9C8: GetRegistryObject<pegasus::tDepthMapCPUData>
// 0x83090B60: GetRegistryObject<pegasus::tTriggerInstance>
// 0x830B4828: GetRegistryObject<pegasus::tWorldPainterLayerData>
// 0x838434B0: GetRegistryObject<JPEG::tImageData>
template <typename T>
inline T *cGameAssetManager::GetRegistryObject(assman::cAssetID assetID)
{
    assman::cAsset *asset = SingletonHolder<assman::cAssetRegistry, DynamicMemorySingletonTypeTraits<assman::cAssetRegistry> >::Get().GetAsset(assetID);

    if (asset != NULL)
        return asset->AssetObject<T>();
    else
        return NULL;
}

#endif // ASSETS_GAMEASSETMANAGER_H

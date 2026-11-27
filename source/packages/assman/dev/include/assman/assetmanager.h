// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cAssetManager: the asset infos and the loaded assets of assman, with their reference counts.

#ifndef ASSMAN_ASSETMANAGER_H
#define ASSMAN_ASSETMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assetid.h"
#include "assetinfo.h"
#include "EASTL/hash_map.h"
#include "eathread/eathread_mutex.h"
#include "rw/core/resource/resourceallocatorregistry.h"

namespace assman {

class cAsset;

/// Keeps the infos of the known assets and the loaded assets, both reference counted and behind a
/// mutex each; a derived manager turns loaded data into assets (ProcessAsset) and back
/// (UnprocessAsset).
class cAssetManager
{
public:
    /// A loaded asset and the number of its users.
    struct cLoadedAsset
    {
        cAsset *mAsset;
        int mRefCount;
    };

    /// An asset info and the number of its users.
    struct cLoadedAssetInfo
    {
        cAssetInfo mAssetInfo;
        int mRefCount;
    };

    typedef eastl::hash_map<cAssetID,cAssetManager::cLoadedAssetInfo,eastl::hash<cAssetID>,eastl::equal_to<cAssetID>,eastl::allocator,0> cAssetInfoMap;
    typedef eastl::hash_map<cAssetID,cAssetManager::cLoadedAsset,eastl::hash<cAssetID>,eastl::equal_to<cAssetID>,eastl::allocator,0> cLoadedAssetMap;
private:
    eastl::hash_map<cAssetID,cAssetManager::cLoadedAssetInfo,eastl::hash<cAssetID>,eastl::equal_to<cAssetID>,eastl::allocator,0> mAssetInfoMap;
    eastl::hash_map<cAssetID,cAssetManager::cLoadedAsset,eastl::hash<cAssetID>,eastl::equal_to<cAssetID>,eastl::allocator,0> mLoadedAssetMap;
    EA::Thread::Mutex mAssetInfoMutex;
    EA::Thread::Mutex mLoadedAssetMapMutex;
    bool mRefreshAssetInfo;
    unsigned char *mBuffer;

public:
    cAssetManager();

    virtual ~cAssetManager();

    virtual cAsset *ProcessAsset(cAssetID, cAssetType, rw::Resource) = 0;

    virtual rw::Resource UnprocessAsset(cAsset *) = 0;

    // 0x831FCC78
    virtual void GarbageCollectAsset(cAssetID assetID)
    {
    }

    rw::Resource CreateAssetData(const cAssetInfo &assetInfo, const signed char *data, rw::IResourceAllocator *resourceAllocator);

    rw::Resource CreateCompressedAssetData(const cAssetInfo &assetInfo, const signed char *data, unsigned int size, rw::IResourceAllocator *resourceAllocator);

    /**
      \brief Frees asset data through the default resource allocator.
      \param assetResource  The data.
    */
    // 0x82888908
    void DestroyAssetData(rw::Resource assetResource)
    {
        rw::ResourceAllocatorRegistry::GetDefaultAllocator().Free(assetResource);
    }

    // 0x82BE9018
    void EnableRefreshAssetInfo()
    {
        mRefreshAssetInfo = true;
    }

    void AddAssetInfo(cAssetID assetID, const cAssetInfo &info);

    const cAssetInfo *GetAssetInfo(cAssetID assetID);

    const cAssetInfo *AddAssetInfoRef(cAssetID assetID);

    void RemoveAssetInfoRef(cAssetID assetID);

    cAsset *AddAsset(cAssetID assetID, const cAssetInfo &assetInfo, rw::Resource assetResource);

    cAsset *AddAsset(cAssetID assetID, const cAssetInfo &assetInfo, const signed char *data, rw::IResourceAllocator *resourceAllocator);

    cAsset *AddCompressedAsset(cAssetID assetID, const cAssetInfo &assetInfo, const signed char *data, unsigned int size, rw::IResourceAllocator *resourceAllocator);

    void RemAsset(cAssetID assetID);

    cAsset *GetAsset(cAssetID assetID);

    // 0x831F8110
    bool GetRefreshAssetInfo() const
    {
        return mRefreshAssetInfo;
    }

    cAsset *UpLoadedCount(cAssetID assetID);

    void DownLoadedCount(cAssetID assetID);

    bool IsAssetLoaded(cAssetID);

private:
    void AssetFlushCache(signed char *data, int size);
};

} // namespace assman

#endif // ASSMAN_ASSETMANAGER_H

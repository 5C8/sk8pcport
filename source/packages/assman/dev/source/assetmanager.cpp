// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cAssetManager: the reference-counted asset infos and loaded assets, and the making of an asset's resource from its loaded data.

#include "assman/assetmanager.h"
#include "rw/core/codec/scatter_refpack.h"  // rw::core::codec::ScatterDst (RefpackJobInput, below)
#include <string.h>

namespace assman {

/// Input of a scatter Refpack decompression: the compressed source and up to maxNumScatters
/// destination ranges (rw::core::codec). Its one instance, assman::input (assetmanager.cpp), is only
/// constructed. The default constructor is compiler-generated (PDB attr 0x103, 0x831F8490).
struct RefpackJobInput
{
    const unsigned char *src;
    // A COMDAT in .rdata (0x822B0514), so initialized here.
    static const int maxNumScatters = 16;
    rw::core::codec::ScatterDst scatters[16];
};

} // namespace assman
#include "assman/asset.h"
#include "assmanex/assettypes.h"
#include "rw/core/arena/arena.h"
#include "rw/core/codec/scatter_refpack.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/core/string.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/memory.h"

namespace assman {

/// The work buffer of ScatterRefpack (the ring buffer it decodes through), cache line aligned.
enum
{
    kRefpackBufferSize = 0x20000,
    kRefpackBufferAlignment = 128
};

/// Data cache block size: AssetFlushCache flushes this many bytes at a time.
enum { kCacheLineSize = 128 };

// Constructed at start-up, used nowhere.
RefpackJobInput input;

/**
  \brief Makes an empty manager with its Refpack work buffer.
*/
// 0x831FD120
cAssetManager::cAssetManager()
{
    mBuffer = new ("AssMan", "buffer", EA::Allocator::MEM_PERM, kRefpackBufferAlignment, 0)
                  unsigned char[kRefpackBufferSize];
    mRefreshAssetInfo = false;
}

/**
  \brief Frees the work buffer; the infos and loaded assets left are forgotten, not freed.
*/
// 0x831FCBE0
cAssetManager::~cAssetManager()
{
    // The buffer came from new[]; the shipped code frees it with the scalar delete.
    delete mBuffer;
}

/**
  \brief Registers an asset's info, or takes one more reference to it when it is known already.
  \param assetID  The asset's ID.
  \param info     Its info (type and resource descriptor).
*/
// 0x831FC690
void cAssetManager::AddAssetInfo(cAssetID assetID, const cAssetInfo &info)
{
    mAssetInfoMutex.Lock();

    cAssetInfoMap::iterator existing = mAssetInfoMap.find(assetID);
    if (existing != mAssetInfoMap.end())
    {
        ++existing->second.mRefCount;
    }
    else
    {
        cLoadedAssetInfo newInfo;
        newInfo.mAssetInfo = info;
        newInfo.mRefCount = 1;
        mAssetInfoMap.insert(eastl::make_pair(assetID, newInfo));
    }

    mAssetInfoMutex.Unlock();
}

/**
  \brief Takes one more reference to a known asset info.
  \param assetID  The asset's ID (its info must be registered).
  \return         The info.
*/
#line 61
// 0x831FB500
const cAssetInfo *cAssetManager::AddAssetInfoRef(cAssetID assetID)
{
    mAssetInfoMutex.Lock();

    cAssetInfoMap::iterator existing = mAssetInfoMap.find(assetID);
    XCORE_ASSERT(existing != mAssetInfoMap.end());
    ++existing->second.mRefCount;

    mAssetInfoMutex.Unlock();
    return &existing->second.mAssetInfo;
}

/**
  \brief Drops a reference to an asset info; the info goes with its last reference.
  \param assetID  The asset's ID (its info must be registered).
*/
#line 72
// 0x831FC7B8
void cAssetManager::RemoveAssetInfoRef(cAssetID assetID)
{
    mAssetInfoMutex.Lock();

    cAssetInfoMap::iterator existing = mAssetInfoMap.find(assetID);
    XCORE_ASSERT(existing != mAssetInfoMap.end());
    XCORE_ASSERT(existing->second.mRefCount > 0);

    --existing->second.mRefCount;
    if (existing->second.mRefCount == 0)
        mAssetInfoMap.erase(existing);

    mAssetInfoMutex.Unlock();
}

/**
  \brief Finds an asset's info.
  \param assetID  The asset's ID.
  \return         The info, or NULL when the asset is not known.
*/
// 0x831FB590
const cAssetInfo *cAssetManager::GetAssetInfo(cAssetID assetID)
{
    mAssetInfoMutex.Lock();

    cAssetInfoMap::iterator it = mAssetInfoMap.find(assetID);
    if (it != mAssetInfoMap.end())
    {
        mAssetInfoMutex.Unlock();
        return &it->second.mAssetInfo;
    }

    mAssetInfoMutex.Unlock();
    return NULL;
}

/**
  \brief Takes one more user of an asset, if it is loaded.
  \param assetID  The asset's ID.
  \return         The asset, or NULL when it is not loaded (nothing counted then).
*/
// 0x831FB620
cAsset *cAssetManager::UpLoadedCount(cAssetID assetID)
{
    mLoadedAssetMapMutex.Lock();

    cLoadedAssetMap::iterator it = mLoadedAssetMap.find(assetID);
    if (it != mLoadedAssetMap.end())
    {
        cLoadedAsset &loadedAsset = it->second;
        ++loadedAsset.mRefCount;
        cAsset *asset = loadedAsset.mAsset;
        mLoadedAssetMapMutex.Unlock();
        return asset;
    }

    mLoadedAssetMapMutex.Unlock();
    return NULL;
}

/**
  \brief Drops a user of a loaded asset. With its last user the asset is unprocessed, its data
         freed and the asset forgotten.
  \param assetID  The asset's ID (nothing happens when it is not loaded).
*/
#line 116
// 0x831FB6C8
void cAssetManager::DownLoadedCount(cAssetID assetID)
{
    mLoadedAssetMapMutex.Lock();

    cLoadedAssetMap::iterator it = mLoadedAssetMap.find(assetID);
    if (it != mLoadedAssetMap.end())
    {
        cLoadedAsset &loadedAsset = it->second;
        --loadedAsset.mRefCount;

        XCORE_ASSERT(loadedAsset.mRefCount >= 0);
        if (loadedAsset.mRefCount == 0)
        {
            // UnprocessAsset gives back the resource the asset was made in, if it has one.
            rw::Resource assetResource = UnprocessAsset(loadedAsset.mAsset);
            if (assetResource)
                DestroyAssetData(assetResource);
            mLoadedAssetMap.erase(it);
        }
    }

    mLoadedAssetMapMutex.Unlock();
}

/**
  \brief Finds a loaded asset (without counting a user).
  \param assetID  The asset's ID.
  \return         The asset, or NULL when it is not loaded.
*/
// 0x831FB818
cAsset *cAssetManager::GetAsset(cAssetID assetID)
{
    mLoadedAssetMapMutex.Lock();

    cLoadedAssetMap::iterator it = mLoadedAssetMap.find(assetID);
    if (it != mLoadedAssetMap.end())
    {
        cAsset *asset = it->second.mAsset;
        mLoadedAssetMapMutex.Unlock();
        return asset;
    }

    mLoadedAssetMapMutex.Unlock();
    return NULL;
}

/**
  \brief Copies an asset's loaded data into a new resource.

  The data holds the resource's blocks one after the other: main memory first, then the other
  blocks that are not empty and need initializing.
  \param assetInfo          The asset's info, whose descriptor sizes the resource (when asset
                            infos are refreshed, an arena's own descriptor is used instead).
  \param data               The loaded data.
  \param resourceAllocator  The allocator of the resource; NULL for the default one.
  \return                   The resource.
*/
#line 157
// 0x831F9F70
rw::Resource cAssetManager::CreateAssetData(const cAssetInfo &assetInfo, const signed char *data, rw::IResourceAllocator *resourceAllocator)
{
    rw::ResourceDescriptor descriptor = assetInfo.AssetResourceDescriptor();

    // An arena's data starts with the arena itself, which knows the resource it needs.
    if (mRefreshAssetInfo && assetInfo.AssetType() == kAssetType_Arena)
        descriptor = reinterpret_cast<const rw::core::arena::Arena *>(data)->GetResourceDescriptor();

    rw::Resource assetResource = resourceAllocator != NULL
                               ? resourceAllocator->Allocate(descriptor)
                               : rw::GetDefaultAllocator().Allocate(descriptor);

    // Main memory comes first in the data (RwMemcpy asserts that the copy does not overlap).
    RwMemcpy(assetResource.GetMemoryResource(), data, descriptor.GetMemoryResourceDescriptor().GetSize());

    // The other blocks follow in base resource order; blocks that are empty or need no
    // initializing are not in the data.
    const signed char *ptr = data + descriptor.GetMemoryResourceDescriptor().GetSize();
    for (unsigned int i = rw::BASERESOURCE_MAINMEMORY + 1; i < rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES; ++i)
    {
        if (!rw::Resource::IsBaseResourceTypeUninitialized(i) && descriptor.GetBaseResourceDescriptor(i).GetSize() != 0)
        {
            RwMemcpy(assetResource.GetBaseResource(i), ptr, descriptor.GetBaseResourceDescriptor(i).GetSize());
            ptr += descriptor.GetBaseResourceDescriptor(i).GetSize();
        }
    }

    return assetResource;
}

/**
  \brief Decompresses an asset's loaded Refpack data into a new resource: its main memory block,
         then its disposable and physical blocks when it has them.
  \param assetInfo          The asset's info, whose descriptor sizes the resource.
  \param data               The compressed data.
  \param size               Its size (not used: the Refpack stream ends itself).
  \param resourceAllocator  The allocator of the resource; NULL for the default one.
  \return                   The resource.
*/
// 0x831FA180
rw::Resource cAssetManager::CreateCompressedAssetData(const cAssetInfo &assetInfo, const signed char *data, unsigned int size, rw::IResourceAllocator *resourceAllocator)
{
    rw::ResourceDescriptor descriptor = assetInfo.AssetResourceDescriptor();
    rw::IResourceAllocator *allocator = resourceAllocator != NULL ? resourceAllocator : &rw::ResourceAllocatorRegistry::GetDefaultAllocator();
    rw::Resource assetResource = allocator->Allocate(descriptor);

    // The destinations of the decompression, in file order; the list ends with an empty one.
    rw::core::codec::ScatterDst scatters[RefpackJobInput::maxNumScatters];
    rw::core::codec::ScatterDst *scatter = scatters;
    scatter->ptr = static_cast<unsigned char *>(assetResource.GetMemoryResource());
    scatter->size = descriptor.GetMemoryResourceDescriptor().GetSize();
    if (descriptor.GetDisposableResourceDescriptor().GetSize() != 0)
    {
        ++scatter;
        scatter->ptr = static_cast<unsigned char *>(assetResource.GetDisposableResource());
        scatter->size = descriptor.GetDisposableResourceDescriptor().GetSize();
    }
    if (rw::BASERESOURCE_PHYSICAL_IS_SEPARATE && descriptor.Xbox2GetPhysicalResourceDescriptor().GetSize() != 0)
    {
        ++scatter;
        scatter->ptr = static_cast<unsigned char *>(assetResource.Xbox2GetPhysicalResource());
        scatter->size = descriptor.Xbox2GetPhysicalResourceDescriptor().GetSize();
    }

    rw::core::codec::ScatterRefpack(mBuffer, scatters, reinterpret_cast<const unsigned char *>(data));
    return assetResource;
}

/**
  \brief Makes a loaded asset from a copy of its data, or takes one more user of it when it is
         loaded already.
  \param assetID            The asset's ID.
  \param assetInfo          Its info.
  \param data               Its loaded data (copied; the caller keeps it).
  \param resourceAllocator  The allocator of its resource; NULL for the default one.
  \return                   The asset.
*/
#line 273
// 0x831FBD78
cAsset *cAssetManager::AddAsset(cAssetID assetID, const cAssetInfo &assetInfo, const signed char *data, rw::IResourceAllocator *resourceAllocator)
{
    mLoadedAssetMapMutex.Lock();

    cLoadedAssetMap::iterator it = mLoadedAssetMap.find(assetID);
    if (it == mLoadedAssetMap.end())
    {
        // Not loaded yet: the data is copied into a resource of its own, which the derived
        // manager makes the asset from.
        rw::Resource assetResource = CreateAssetData(assetInfo, data, resourceAllocator);
        cAsset *asset = ProcessAsset(assetID, assetInfo.AssetType(), assetResource);

        // ProcessAsset runs with the map locked (the mutex is recursive): it must not have
        // added the asset itself.
        XCORE_ASSERT(mLoadedAssetMap.find(assetID) == mLoadedAssetMap.end());

        cLoadedAsset loadedAsset;
        loadedAsset.mAsset = asset;
        loadedAsset.mRefCount = 1;
        mLoadedAssetMap.insert(eastl::make_pair(asset->AssetID(), loadedAsset));

        mLoadedAssetMapMutex.Unlock();
        return asset;
    }

    // Loaded already: one more user.
    cLoadedAsset &loadedAsset = it->second;
    ++loadedAsset.mRefCount;
    cAsset *asset = loadedAsset.mAsset;
    mLoadedAssetMapMutex.Unlock();
    return asset;
}

/**
  \brief Makes a loaded asset from its data already in a resource, or takes one more user of it
         when it is loaded already (the resource is freed then).
  \param assetID        The asset's ID.
  \param assetInfo      Its info.
  \param assetResource  Its data (the manager takes it over).
  \return               The asset.
*/
#line 305
// 0x831FBEE8
cAsset *cAssetManager::AddAsset(cAssetID assetID, const cAssetInfo &assetInfo, rw::Resource assetResource)
{
    mLoadedAssetMapMutex.Lock();

    cLoadedAssetMap::iterator it = mLoadedAssetMap.find(assetID);
    if (it == mLoadedAssetMap.end())
    {
        // Not loaded yet: the derived manager makes the asset from the resource.
        cAsset *asset = ProcessAsset(assetID, assetInfo.AssetType(), assetResource);

        // ProcessAsset runs with the map locked (the mutex is recursive): it must not have
        // added the asset itself.
        XCORE_ASSERT(mLoadedAssetMap.find(assetID) == mLoadedAssetMap.end());

        cLoadedAsset loadedAsset;
        loadedAsset.mAsset = asset;
        loadedAsset.mRefCount = 1;
        mLoadedAssetMap.insert(eastl::make_pair(asset->AssetID(), loadedAsset));

        mLoadedAssetMapMutex.Unlock();
        return asset;
    }

    // Loaded already: the new resource is not needed.
    rw::ResourceAllocatorRegistry::GetDefaultAllocator().Free(assetResource);
    cLoadedAsset &loadedAsset = it->second;
    ++loadedAsset.mRefCount;
    cAsset *asset = loadedAsset.mAsset;
    mLoadedAssetMapMutex.Unlock();
    return asset;
}

/**
  \brief Makes a loaded asset from its compressed data, or takes one more user of it when it is
         loaded already.
  \param assetID            The asset's ID.
  \param assetInfo          Its info.
  \param data               Its compressed data (the caller keeps it).
  \param size               The size of the data.
  \param resourceAllocator  The allocator of its resource; NULL for the default one.
  \return                   The asset.
*/
#line 345
// 0x831FC058
cAsset *cAssetManager::AddCompressedAsset(cAssetID assetID, const cAssetInfo &assetInfo, const signed char *data, unsigned int size, rw::IResourceAllocator *resourceAllocator)
{
    mLoadedAssetMapMutex.Lock();

    cLoadedAssetMap::iterator it = mLoadedAssetMap.find(assetID);
    if (it == mLoadedAssetMap.end())
    {
        // Not loaded yet: the data is decompressed into a resource of its own, which the
        // derived manager makes the asset from. The decompression goes through mBuffer, which
        // the map's lock keeps to one user at a time.
        rw::Resource assetResource = CreateCompressedAssetData(assetInfo, data, size, resourceAllocator);
        cAsset *asset = ProcessAsset(assetID, assetInfo.AssetType(), assetResource);

        // ProcessAsset runs with the map locked (the mutex is recursive): it must not have
        // added the asset itself.
        XCORE_ASSERT(mLoadedAssetMap.find(assetID) == mLoadedAssetMap.end());

        cLoadedAsset loadedAsset;
        loadedAsset.mAsset = asset;
        loadedAsset.mRefCount = 1;
        mLoadedAssetMap.insert(eastl::make_pair(asset->AssetID(), loadedAsset));

        mLoadedAssetMapMutex.Unlock();
        return asset;
    }

    // Loaded already: one more user.
    cLoadedAsset &loadedAsset = it->second;
    ++loadedAsset.mRefCount;
    cAsset *asset = loadedAsset.mAsset;
    mLoadedAssetMapMutex.Unlock();
    return asset;
}

/**
  \brief Drops a user of a loaded asset (DownLoadedCount).
  \param assetID  The asset's ID.
*/
// 0x831FB8B0
void cAssetManager::RemAsset(cAssetID assetID)
{
    DownLoadedCount(assetID);
}

/**
  \brief Writes a buffer's data cache lines back to memory.
  \param data  The buffer.
  \param size  Its size in bytes.
*/
// 0x831F84B8
void cAssetManager::AssetFlushCache(signed char *data, int size)
{
    for (int iOffset = 0; iOffset < size; iOffset += kCacheLineSize)
        __dcbf(iOffset, data);
}

} // namespace assman

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cAssetRegistry: the map from asset ID to loaded asset.

#ifndef ASSMAN_ASSETREGISTRY_H
#define ASSMAN_ASSETREGISTRY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/hash_map.h"
#include "assman/assetid.h"
#include "eathread/eathread_rwmutex.h"

namespace assman {

class cAsset;

/// Registry of the loaded assets by cAssetID (a hash_map guarded by a reader/writer mutex); a
/// singleton through SingletonHolder<cAssetRegistry>.
class cAssetRegistry
{
    typedef eastl::hash_map<cAssetID,cAsset *,eastl::hash<cAssetID>,eastl::equal_to<cAssetID>,eastl::allocator,0> cAssetMap;
    eastl::hash_map<cAssetID,cAsset *,eastl::hash<cAssetID>,eastl::equal_to<cAssetID>,eastl::allocator,0> mAssetMap;
    EA::Thread::RWMutex mRegistryRWMutex;

public:
    cAssetRegistry();

    virtual ~cAssetRegistry();

    cAsset *GetAsset(cAssetID assetID);

    void AddAsset(cAsset *asset);

    void RemoveAsset(cAsset *asset);
};

} // namespace assman

#endif // ASSMAN_ASSETREGISTRY_H

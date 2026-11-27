// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cAssetRegistry: the map from asset ID to loaded asset, guarded by a reader/writer mutex.

#include "assman/assetregistry.h"

#include "assman/asset.h"
#include "xcore/impl/memory.h"

namespace assman {

/**
  \brief Makes an empty registry.
*/
// 0x831FB8B8
cAssetRegistry::cAssetRegistry()
{
}

/**
  \brief Destroys the registry (not the assets in it).
*/
// 0x831FAC60
cAssetRegistry::~cAssetRegistry()
{
}

/**
  \brief Finds a loaded asset.
  \param assetID  The asset's ID.
  \return         The asset, or NULL when it is not in the registry.
*/
// 0x831FACD0
cAsset *cAssetRegistry::GetAsset(cAssetID assetID)
{
    mRegistryRWMutex.Lock(EA::Thread::RWMutex::kLockTypeRead);

    cAsset *asset = NULL;
    cAssetMap::iterator it = mAssetMap.find(assetID);
    if (it != mAssetMap.end())
        asset = it->second;

    mRegistryRWMutex.Unlock();
    return asset;
}

/**
  \brief Adds a loaded asset, unless an asset with its ID is in the registry already.
  \param asset  The asset.
*/
// 0x831FB9C8
void cAssetRegistry::AddAsset(cAsset *asset)
{
    mRegistryRWMutex.Lock(EA::Thread::RWMutex::kLockTypeWrite);

    const unsigned __int64 assetID = asset->AssetID();
    cAssetMap::iterator it = mAssetMap.find(assetID);
    if (it == mAssetMap.end())
        mAssetMap.insert(cAssetMap::value_type(assetID, asset));

    mRegistryRWMutex.Unlock();
}

/**
  \brief Removes an asset, if the registry holds this very asset under its ID.
  \param asset  The asset (NULL: nothing to do).
*/
// 0x831FAD48
void cAssetRegistry::RemoveAsset(cAsset *asset)
{
    if (asset != NULL)
    {
        mRegistryRWMutex.Lock(EA::Thread::RWMutex::kLockTypeWrite);

        const unsigned __int64 assetID = asset->AssetID();
        cAssetMap::iterator it = mAssetMap.find(assetID);
        if (it != mAssetMap.end() && it->second == asset)
            mAssetMap.erase(assetID);

        mRegistryRWMutex.Unlock();
    }
}

} // namespace assman

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The presentation asset loader: an asset activation manager for presentation assets, and the
/// request callbacks it chains through arena registration and deregistration.

#ifndef ASSETS_PRESASSETLOADER_H
#define ASSETS_PRESASSETLOADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assetactivationmanager.h"
#include "singletons/theschemamanager.h"
/// Activation manager for presentation assets (33360 bytes): activating or deactivating an asset asks
/// the presentation thread to register or deregister its arena (with the callbacks below); the asset
/// notifications are ignored.
class cPresAssetLoader : public cAssetActivationManager
{
public:
    // 0x82ECC7A0
    cPresAssetLoader(int maxRequests)
        : cAssetActivationManager(maxRequests)
    {
    }

    // 0x82ECC818
    virtual ~cPresAssetLoader()
    {
    }

protected:
    // 0x82ECC7F0
    virtual void AssetMissing(assman::cAssetID assetID)
    {
    }

    // 0x82ECC7F8
    virtual void AssetLoaded(assman::cAssetID assetID)
    {
    }

    // 0x82ECC800
    virtual void AssetAdded(assman::cAssetID assetID)
    {
    }

    // 0x82ECC808
    virtual void AssetRemoved(assman::cAssetID assetID)
    {
    }

    // 0x82ECC810
    virtual void AssetUnloaded(assman::cAssetID assetID)
    {
    }

private:
    virtual void AssetAct(assman::cAssetID assetID, assman::cAssetRequestCallback *callback);

    virtual void AssetDAct(assman::cAssetID assetID, assman::cAssetRequestCallback *callback);
};

/// Callback for an arena deregistration (12 bytes): on completion it garbage-collects the asset in the
/// game asset manager, updates its download count, calls the original callback and deletes itself.
class cPresAssetLoaderArenaDRegRequestCallback : public assman::cAssetRequestCallback
{
    cPresAssetLoader *mManager;
    assman::cAssetRequestCallback *mCallback;

public:
    // 0x82880450
    cPresAssetLoaderArenaDRegRequestCallback(cPresAssetLoader *manager, assman::cAssetRequestCallback *callback)
        : mManager(manager),
          mCallback(callback)
    {
    }

    virtual void OnComplete(assman::cAssetID assetID);
};

/// Callback for an arena registration (12 bytes): on completion it calls the original callback and
/// deletes itself.
class cPresAssetLoaderArenaRegRequestCallback : public assman::cAssetRequestCallback
{
    cPresAssetLoader *mManager;
    assman::cAssetRequestCallback *mCallback;

public:
    // 0x82880418
    cPresAssetLoaderArenaRegRequestCallback(cPresAssetLoader *manager, assman::cAssetRequestCallback *callback)
        : mManager(manager),
          mCallback(callback)
    {
    }

    virtual void OnComplete(assman::cAssetID assetID);
};

#endif // ASSETS_PRESASSETLOADER_H

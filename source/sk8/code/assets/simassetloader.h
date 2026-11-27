// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The simulation asset loader: an asset activation manager for simulation assets, and the request
/// callbacks it chains through arena registration and deregistration on the simulation thread.

#ifndef ASSETS_SIMASSETLOADER_H
#define ASSETS_SIMASSETLOADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assetactivationmanager.h"

/// Activation manager for simulation assets (33360 bytes): activating or deactivating an asset asks
/// the simulation thread (SimThreadBroadcaster) to register or deregister its arena, with the callbacks
/// below; the asset notifications are ignored.
class cSimAssetLoader : public cAssetActivationManager
{
public:
    // 0x82834C68
    cSimAssetLoader(int maxRequests)
        : cAssetActivationManager(maxRequests)
    {
    }

    // 0x82834CE0
    virtual ~cSimAssetLoader()
    {
    }

protected:
    // 0x82834CB8
    virtual void AssetMissing(assman::cAssetID assetID)
    {
    }

    // 0x82834CC0
    virtual void AssetLoaded(assman::cAssetID assetID)
    {
    }

    // 0x82834CC8
    virtual void AssetAdded(assman::cAssetID assetID)
    {
    }

    // 0x82834CD0
    virtual void AssetRemoved(assman::cAssetID assetID)
    {
    }

    // 0x82834CD8
    virtual void AssetUnloaded(assman::cAssetID assetID)
    {
    }

private:
    virtual void AssetAct(assman::cAssetID assetID, assman::cAssetRequestCallback *callback);

    virtual void AssetDAct(assman::cAssetID assetID, assman::cAssetRequestCallback *callback);
};

/// Callback for an arena deregistration (12 bytes): on completion it garbage-collects the asset in the
/// game asset manager, calls the original callback and deletes itself.
class cSimAssetLoaderArenaDRegRequestCallback : public assman::cAssetRequestCallback
{
    cSimAssetLoader *mManager;
    assman::cAssetRequestCallback *mCallback;

public:
    // 0x82880138
    cSimAssetLoaderArenaDRegRequestCallback(cSimAssetLoader *manager, assman::cAssetRequestCallback *callback)
        : mManager(manager),
          mCallback(callback)
    {
    }

    virtual void OnComplete(assman::cAssetID assetID);
};

/// Callback for an arena registration (12 bytes): on completion it calls the original callback and
/// deletes itself.
class cSimAssetLoaderArenaRegRequestCallback : public assman::cAssetRequestCallback
{
    cSimAssetLoader *mManager;
    assman::cAssetRequestCallback *mCallback;

public:
    // 0x82880100
    cSimAssetLoaderArenaRegRequestCallback(cSimAssetLoader *manager, assman::cAssetRequestCallback *callback)
        : mManager(manager),
          mCallback(callback)
    {
    }

    virtual void OnComplete(assman::cAssetID assetID);
};

#endif // ASSETS_SIMASSETLOADER_H

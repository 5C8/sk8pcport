// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The sim/presentation asset loader: an asset activation manager for assets both threads use, and
/// the request callbacks that wait for both to register or deregister an arena.

#ifndef ASSETS_SIMPRESASSETLOADER_H
#define ASSETS_SIMPRESASSETLOADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assetactivationmanager.h"

/// Activation manager for assets the simulation and the presentation both use (33360 bytes):
/// activating or deactivating an asset registers or deregisters its arena with both threads, with a
/// callback below that completes once both are done; the asset notifications are ignored.
class cSimPresAssetLoader : public cAssetActivationManager
{
public:
    // 0x829D77C8
    cSimPresAssetLoader(int maxRequests)
        : cAssetActivationManager(maxRequests)
    {
    }

    // 0x829D7840
    virtual ~cSimPresAssetLoader()
    {
    }

protected:
    // 0x829D7818
    virtual void AssetMissing(assman::cAssetID assetID)
    {
    }

    // 0x829D7820
    virtual void AssetLoaded(assman::cAssetID assetID)
    {
    }

    // 0x829D7828
    virtual void AssetAdded(assman::cAssetID assetID)
    {
    }

    // 0x829D7830
    virtual void AssetRemoved(assman::cAssetID assetID)
    {
    }

    // 0x829D7838
    virtual void AssetUnloaded(assman::cAssetID assetID)
    {
    }

private:
    virtual void AssetAct(assman::cAssetID assetID, assman::cAssetRequestCallback *callback);

    virtual void AssetDAct(assman::cAssetID assetID, assman::cAssetRequestCallback *callback);
};

/// Callback for an arena deregistration from both threads (12 bytes): each completion counts
/// mRemainingCallbacks down; the last garbage-collects the asset in the game asset manager, calls the
/// original callback and deletes this.
class cSimPresAssetLoaderArenaDRegRequestCallback : public assman::cAssetRequestCallback
{
public:
    enum
    {
        kSimPresAssetArenaDReqRequestCallbackCount = 2,
    };

private:
    EA::Thread::AtomicInt<int> mRemainingCallbacks;
    assman::cAssetRequestCallback *mCallback;

public:
    // 0x82889640
    cSimPresAssetLoaderArenaDRegRequestCallback(assman::cAssetRequestCallback *callback)
        : mRemainingCallbacks(kSimPresAssetArenaDReqRequestCallbackCount),
          mCallback(callback)
    {
    }

    virtual void OnComplete(assman::cAssetID assetID);
};

/// Callback for an arena registration with both threads (12 bytes): each completion counts
/// mRemainingCallbacks down; the last calls the original callback and deletes this.
class cSimPresAssetLoaderArenaRegRequestCallback : public assman::cAssetRequestCallback
{
public:
    enum
    {
        kSimPresAssetArenaReqRequestCallbackCount = 2,
    };

private:
    EA::Thread::AtomicInt<int> mRemainingCallbacks;
    assman::cAssetRequestCallback *mCallback;

public:
    // 0x82889580
    cSimPresAssetLoaderArenaRegRequestCallback(assman::cAssetRequestCallback *callback)
        : mRemainingCallbacks(kSimPresAssetArenaReqRequestCallbackCount),
          mCallback(callback)
    {
    }

    virtual void OnComplete(assman::cAssetID assetID);
};

#endif // ASSETS_SIMPRESASSETLOADER_H

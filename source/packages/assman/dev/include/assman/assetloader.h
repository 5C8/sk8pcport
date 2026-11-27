// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Asset request callbacks (what the asset manager calls when a requested asset has loaded or
/// failed to load, a callback that records the result for polling) and cAssetLoader, which
/// loads and unloads assets through the asynchronous file system, one request at a time.

#ifndef ASSMAN_ASSETLOADER_H
#define ASSMAN_ASSETLOADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assetid.h"
#include "assettype.h"
#include "EASTL/array.h"
#include "EASTL/intrusive_list.h"
#include "EASTL/vector.h"
#include "eathread/eathread_mutex.h"
#include "rw/core/filesys/async.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/core/resource/resourcetarget.h"
#include "eathread/eathread_semaphore.h"
#include "xcore/impl/assert.h"

namespace assman {

/// Receives the result of an asset request: OnComplete once the asset has loaded, OnFail when it
/// could not be (which asserts unless a derived class handles it).
class cAssetRequestCallback
{
public:
    // 0x8287F290
    cAssetRequestCallback()
    {
    }

    // 0x827EE570
    virtual ~cAssetRequestCallback()
    {
    }

    virtual void OnComplete(cAssetID) = 0;

    // 0x827EE588 (#line: the shipped header has this assert on line 31)
    virtual void OnFail(cAssetID assetID)
    {
#line 31
        XCORE_ASSERT(0);
    }
};

/// A request callback to poll: OnComplete records the loaded asset and then sets the complete
/// flag (volatile: the loader sets it while the requester polls).
class cAssetRequestPollCallback : public cAssetRequestCallback
{
    volatile bool mComplete;
    cAssetID mAssetID;

public:
    // 0x82EF2108
    cAssetRequestPollCallback()
        : mComplete(false)
    {
    }

    // 0x82EDD6E8
    virtual ~cAssetRequestPollCallback()
    {
    }

    // 0x82EDD700
    void Reset()
    {
        mComplete = false;
    }

    volatile bool IsComplete() const;

    cAssetID GetAssetID() const;

    // 0x82EF2138
    virtual void OnComplete(cAssetID assetID)
    {
        mAssetID = assetID;
        mComplete = true;
    }
};

class cAsset;
class cAssetInfo;
class cAssetManager;
class cAssetRegistry;

/// Loads and unloads assets for the asset manager: requests (a pool of 128 cAssetRequest) are queued
/// and started one at a time through the asynchronous file system (open, load and close callbacks),
/// and the request callback is told when an asset is done.
class cAssetLoader
{
public:
    /// What a request does with its asset.
    enum eRequestType
    {
        kRequestType_Null = 0,
        kRequestType_Load = 1,
        kRequestType_Unload = 2,
    };

    /// One load or unload request: type, file operation, asset id, destination resource, file name and
    /// the callback to call when it is done.
    struct cAssetRequest : public eastl::intrusive_list_node
    {
        cAssetLoader::eRequestType mType;
        rw::core::filesys::AsyncOp mAsyncOp;
        cAssetID mAssetID;
        cAssetRequestCallback *mCallback;
        cAssetLoader *mAssetLoader;
        cAssetManager *mAssetManager;
        signed char *mAssetData;
        unsigned int mFileSize;
        cAsset *mAsset;
        rw::IResourceAllocator *mResourceAllocator;
        unsigned int mResourceIndex;
        rw::Resource mAssetResource;
        unsigned __int64 mOffset;
        cAssetType mAssetType;
        const cAssetInfo *mAssetInfo;
        char mFilename[256];
    };

    typedef eastl::array<cAssetLoader::cAssetRequest,128> cAssetRequestArray;
    typedef eastl::vector<cAssetLoader::cAssetRequest *,eastl::allocator> cAssetRequestBuffer;
    typedef eastl::intrusive_list<cAssetLoader::cAssetRequest> cAssetRequestList;
private:
    cAssetManager *mAssetManager;
    cAssetRegistry *mAssetRegistry;
    eastl::array<cAssetLoader::cAssetRequest,128> mRequestBuffer;
    eastl::vector<cAssetLoader::cAssetRequest *,eastl::allocator> mFreeRequestBuffer;
    eastl::intrusive_list<cAssetLoader::cAssetRequest> mRequestList;
    cAssetLoader::cAssetRequest *mActiveRequest;
    rw::IResourceAllocator *mDefaultResourceAllocator;
    EA::Thread::Semaphore mFreeListSema;
    EA::Thread::Mutex mFreeListMutex;
    EA::Thread::Mutex mRequestListMutex;
    EA::Thread::Mutex mActiveRequestMutex;

public:
    cAssetLoader(cAssetManager *manager, cAssetRegistry *registry, rw::IResourceAllocator *allocator);

    virtual ~cAssetLoader();

    void LoadAsset(const char *filename, cAssetID assetID, cAssetType assetType, cAssetRequestCallback *callback, rw::IResourceAllocator *resource_allocator);

    void UnloadAsset(cAssetID assetID, cAssetRequestCallback *callback);

private:
    cAssetLoader::cAssetRequest *AllocRequest();

    void FreeRequest(cAssetLoader::cAssetRequest *req);

    void StartNextRequest();

    static void AssetOpenedCallback(rw::core::filesys::AsyncOp *asyncOp);

    static void AssetLoadedCallback(rw::core::filesys::AsyncOp *asyncOp);

    static void AssetClosedCallback(rw::core::filesys::AsyncOp *asyncOp);
};

/// Request callback for callers that wait: OnComplete signals the semaphore WaitOnComplete blocks on.
class cSyncAssetRequestCallback : public cAssetRequestCallback
{
    EA::Thread::Semaphore mSemaphore;

public:
    cSyncAssetRequestCallback();

    virtual ~cSyncAssetRequestCallback();

    void WaitOnComplete();

    virtual void OnComplete(cAssetID assetID);
};

} // namespace assman

#endif // ASSMAN_ASSETLOADER_H

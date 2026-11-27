// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cAssetLoader: queues asset load and unload requests and runs them, one at a time, through the asynchronous file system.

#include "assman/assetloader.h"

#include <string.h>
#include "assman/assetmanager.h"
#include "rw/core/filesys/directory.h"
#include "rw/core/resource/resourceallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/memory.h"
#include "xcore/impl/print.h"

namespace assman {

/// The number of requests in the loader's pool (the size of cAssetLoader::cAssetRequestArray).
enum { kRequestPoolSize = 128 };

// The callback LoadAsset and UnloadAsset wait on when the caller passes none.
// 0x831F84E0
cSyncAssetRequestCallback::cSyncAssetRequestCallback() : mSemaphore(NULL, true) {}
// 0x831F8528
cSyncAssetRequestCallback::~cSyncAssetRequestCallback() {}

// 0x831F8570
void cSyncAssetRequestCallback::WaitOnComplete() { mSemaphore.Wait(); }
// 0x831F8580
void cSyncAssetRequestCallback::OnComplete(cAssetID /*assetID*/) { mSemaphore.Post(); }

/**
  \brief Makes a loader with all its requests free.
  \param manager    The asset manager the loaded assets go to.
  \param registry   The registry of loaded assets.
  \param allocator  The allocator of the assets' resources, when a request names none (NULL: the
                    default resource allocator).
*/
// 0x831FD268
cAssetLoader::cAssetLoader(cAssetManager *manager, cAssetRegistry *registry, rw::IResourceAllocator *allocator)
    : mFreeListSema(kRequestPoolSize)
{
    mAssetRegistry = registry;
    mAssetManager = manager;

    if (allocator != NULL)
        mDefaultResourceAllocator = allocator;
    else
        mDefaultResourceAllocator = &rw::ResourceAllocatorRegistry::GetDefaultAllocator();

    // Every request of the pool starts out empty and on the free list.
    mFreeRequestBuffer.resize(kRequestPoolSize);
    for (int i = 0; i < kRequestPoolSize; ++i)
    {
        cAssetRequest &request = mRequestBuffer[i];
        request.mType = kRequestType_Null;
        request.mAssetLoader = this;
        request.mAssetManager = mAssetManager;
        request.mAssetID = kNullAssetID;
        request.mAssetData = NULL;
        request.mCallback = NULL;
        request.mAsset = NULL;
        request.mFileSize = 0;
        request.mResourceAllocator = NULL;
        request.mResourceIndex = 0;
        request.mOffset = 0;
        mFreeRequestBuffer.at(i) = &request;
    }

    mActiveRequest = NULL;
}

/**
  \brief Destroys the loader, which must be idle: nothing queued, every request back on the free list.
*/
#line 56
// 0x831FA2E8
cAssetLoader::~cAssetLoader()
{
    XCORE_ASSERT(mRequestList.empty());
    XCORE_ASSERT(mFreeRequestBuffer.size() == mFreeRequestBuffer.capacity());
}

/**
  \brief Takes a request from the free list, waiting until one is free.
  \return  The request.
*/
// 0x831F91D0
cAssetLoader::cAssetRequest *cAssetLoader::AllocRequest()
{
    mFreeListSema.Wait();

    mFreeListMutex.Lock();
    cAssetRequest *req = mFreeRequestBuffer.back();
    mFreeRequestBuffer.pop_back();
    mFreeListMutex.Unlock();

    return req;
}

/**
  \brief Empties a finished request and puts it back on the free list.
  \param req  The request (its temporary buffer, if any, already freed).
*/
#line 78
// 0x831FCC80
void cAssetLoader::FreeRequest(cAssetLoader::cAssetRequest *req)
{
    XCORE_ASSERT(req->mAssetData == 0);

    mActiveRequestMutex.Lock();
    if (req == mActiveRequest)
        mActiveRequest = NULL;
    mActiveRequestMutex.Unlock();

    // Unloading releases the reference to the asset's info that loading the asset took.
    if (req->mType == kRequestType_Unload)
        mAssetManager->RemoveAssetInfoRef(req->mAssetID);

    req->mType = kRequestType_Null;
    req->mAssetID = kNullAssetID;
    req->mAssetData = NULL;
    req->mCallback = NULL;
    req->mAsset = NULL;
    req->mFileSize = 0;
    req->mResourceIndex = 0;
    req->mOffset = 0;

    mFreeListMutex.Lock();
    mFreeRequestBuffer.push_back(req);
    mFreeListMutex.Unlock();

    mFreeListSema.Post();
}

/**
  \brief Queues the loading of an asset from its file.

  Without a callback the call blocks until the asset is loaded.
  \param filename            The asset's file.
  \param assetID             The asset's ID.
  \param assetType           The asset's type.
  \param callback            Told when the asset is loaded (or failed to load); NULL to wait.
  \param resource_allocator  The allocator of the asset's resource; NULL for the loader's default.
*/
// 0x831FD3F8
void cAssetLoader::LoadAsset(const char *filename, cAssetID assetID, cAssetType assetType, cAssetRequestCallback *callback, rw::IResourceAllocator *resource_allocator)
{
    cAssetRequest *req = AllocRequest();
    strcpy(req->mFilename, filename);
    req->mAssetID = assetID;
    req->mCallback = callback;
    req->mType = kRequestType_Load;
    req->mResourceAllocator = resource_allocator ? resource_allocator : mDefaultResourceAllocator;
    req->mAssetType = assetType;

    // The asset's info (sizes of its resource) is known once the asset has been loaded before;
    // otherwise AssetOpenedCallback makes it from the file's size.
    req->mAssetInfo = mAssetManager->GetAssetInfo(assetID);
    if (req->mAssetInfo != NULL)
        mAssetManager->AddAssetInfoRef(assetID);

    cSyncAssetRequestCallback *syncCallback = NULL;
    if (callback == NULL)
    {
        syncCallback = new ("AssMan", "callback", EA::Allocator::MEM_PERM) cSyncAssetRequestCallback;
        req->mCallback = syncCallback;
    }

    mRequestListMutex.Lock();
    mRequestList.push_back(*req);
    mRequestListMutex.Unlock();

    StartNextRequest();

    if (syncCallback != NULL)
    {
        syncCallback->WaitOnComplete();
        delete syncCallback;
    }
}

/**
  \brief Queues the unloading of an asset.

  Without a callback the call blocks until the request has run.
  \param assetID   The asset's ID.
  \param callback  Told when the asset is unloaded; NULL to wait.
*/
// 0x831FD580
void cAssetLoader::UnloadAsset(cAssetID assetID, cAssetRequestCallback *callback)
{
    cAssetRequest *req = AllocRequest();
    req->mAssetID = assetID;
    req->mType = kRequestType_Unload;
    req->mCallback = callback;
    req->mAssetInfo = mAssetManager->GetAssetInfo(assetID);

    cSyncAssetRequestCallback *syncCallback = NULL;
    if (callback == NULL)
    {
        syncCallback = new ("AssMan", "callback", EA::Allocator::MEM_PERM) cSyncAssetRequestCallback;
        req->mCallback = syncCallback;
    }

    mRequestListMutex.Lock();
    mRequestList.push_back(*req);
    mRequestListMutex.Unlock();

    StartNextRequest();

    if (syncCallback != NULL)
    {
        syncCallback->WaitOnComplete();
        delete syncCallback;
    }
}

/**
  \brief Starts the next queued request, unless one is already running.

  Requests that need no file (unloads, loads of assets that are already loaded) are finished
  here, one after the other, until a load has to read its file or the queue is empty. A load's
  file operations go on in AssetOpenedCallback, AssetLoadedCallback and AssetClosedCallback,
  and the last of these calls StartNextRequest again.
*/
#line 186
// 0x831FCDA8
void cAssetLoader::StartNextRequest()
{
    // mActiveRequest is set here and cleared by FreeRequest, both under mActiveRequestMutex: the
    // callbacks of the active load's file operations run on the file system's thread.
    mActiveRequestMutex.Lock();

    if (mActiveRequest == NULL)
    {
        // Run the queued requests in order until one has to read its file (its file operations
        // go on asynchronously) or the queue is empty. Requests that need no file are finished
        // here.
        for (;;)
        {
            // Take the oldest queued request, if any, as the active one.
            mRequestListMutex.Lock();
            if (mRequestList.begin() != mRequestList.end())
            {
                cAssetRequest &oldest = mRequestList.front();
                mRequestList.pop_front();
                mActiveRequest = &oldest;
            }
            mRequestListMutex.Unlock();

            // Nothing queued: the next LoadAsset or UnloadAsset starts it.
            cAssetRequest *req = mActiveRequest;
            if (req == NULL)
                break;

            switch (req->mType)
            {
            case kRequestType_Load:
                // An asset that is loaded already only has its load count raised (UpLoadedCount
                // returns the asset, NULL when it is not loaded): the request is done without
                // reading the file.
                if (mAssetManager->UpLoadedCount(req->mAssetID) != NULL)
                {
                    req->mCallback->OnComplete(req->mAssetID);
                    FreeRequest(req);
                    continue;
                }
                break;

            case kRequestType_Unload:
                // The callback is told first, while the asset is still loaded; DownLoadedCount
                // lowers the load count and unloads the asset with its last load.
                req->mCallback->OnComplete(req->mAssetID);
                mAssetManager->DownLoadedCount(req->mAssetID);
                FreeRequest(req);
                continue;

            default:
                // Only loads and unloads are queued; anything else is a bug, and is opened as a
                // load once the assert is ignored.
                XCORE_ASSERT(0);
                break;
            }

            // Load the asset from its file, starting with the file's opening.
            XCORE_PRINT("Asset", "LoadAsset '%s'\n", req->mFilename);
            req->mAsyncOp.Open(req->mFilename, rw::core::filesys::AsyncOp::FOPEN_READONLY, AssetOpenedCallback, req, 0);
            break;
        }
    }

    mActiveRequestMutex.Unlock();
}

/**
  \brief File system callback: the active load's file is open. Makes the asset's info (the
         first time the asset is loaded) and starts reading the file.

  With the asset manager refreshing asset infos, the whole file goes into a temporary buffer.
  Otherwise the asset's resource is allocated as its info describes it, and the file, the
  resource's non-empty initialized blocks one after the other, is read block by block straight
  into it: this callback reads the main memory block, AssetLoadedCallback the others.
  \param asyncOp  The request's file operation.
*/
#line 250
// 0x831FC890
void cAssetLoader::AssetOpenedCallback(rw::core::filesys::AsyncOp *asyncOp)
{
    __lwsync();     // see the request as the thread that started the operation left it
    cAssetRequest *req = static_cast<cAssetRequest *>(asyncOp->GetContext());

    XCORE_ASSERT(&req->mAsyncOp == asyncOp);
    XCORE_ASSERT(req == req->mAssetLoader->mActiveRequest);

    if (asyncOp->GetStatus(EA::Thread::kTimeoutImmediate) == rw::core::filesys::AsyncOp::OPSTATUS_COMPLETE)
    {
        const unsigned int fileSize = (unsigned int)rw::core::filesys::GetSize(asyncOp->GetResultHandle());
        req->mFileSize = fileSize;

        // First load of the asset: its resource is the file's size of main memory.
        if (req->mAssetInfo == NULL)
        {
            const cAssetInfo assetInfo(req->mAssetType, rw::ResourceDescriptor(fileSize, 16));
            req->mAssetManager->AddAssetInfo(req->mAssetID, assetInfo);
            req->mAssetInfo = req->mAssetManager->GetAssetInfo(req->mAssetID);
        }

        if (req->mAssetManager->GetRefreshAssetInfo())
        {
            req->mAssetData = new ("Asset", "buffer", EA::Allocator::MEM_PERM) signed char[fileSize];
            __lwsync();
            asyncOp->Read(asyncOp->GetResultHandle(), req->mAssetData, 0, req->mFileSize, AssetLoadedCallback, req, 0);
        }
        else
        {
            rw::ResourceDescriptor rd = req->mAssetInfo->AssetResourceDescriptor();
            req->mAssetResource = req->mResourceAllocator != NULL
                                ? req->mResourceAllocator->Allocate(rd)
                                : rw::GetDefaultAllocator().Allocate(rd);
            // The main memory block is at the start of the file; the next block follows it.
            XCORE_ASSERT(req->mOffset==0);
            req->mOffset = rd.GetMemoryResourceDescriptor().GetSize();
            req->mResourceIndex = rw::BASERESOURCE_MAINMEMORY + 1;
            __lwsync();
            asyncOp->Read(asyncOp->GetResultHandle(), req->mAssetResource.GetMemoryResource(), 0,
                          rd.GetMemoryResourceDescriptor().GetSize(), AssetLoadedCallback, req, 0);
        }
    }
    else
    {
        XCORE_ASSERT(false);
    }
}

/**
  \brief File system callback: a read of the active load is done. Reads the asset's next
         non-empty initialized resource block, or closes the file when all are read.
  \param asyncOp  The request's file operation.
*/
#line 298
// 0x831F9278
void cAssetLoader::AssetLoadedCallback(rw::core::filesys::AsyncOp *asyncOp)
{
    __lwsync();     // see the request as the thread that started the read left it
    cAssetRequest *req = static_cast<cAssetRequest *>(asyncOp->GetContext());

    XCORE_ASSERT(&req->mAsyncOp == asyncOp);
    XCORE_ASSERT(req == req->mAssetLoader->mActiveRequest);

    if (asyncOp->GetStatus(EA::Thread::kTimeoutImmediate) == rw::core::filesys::AsyncOp::OPSTATUS_COMPLETE)
    {
        // A refreshing load read the whole file at once; otherwise go on block by block.
        if (!req->mAssetManager->GetRefreshAssetInfo())
        {
            rw::ResourceDescriptor descriptor = req->mAssetInfo->AssetResourceDescriptor();

            // The file has no data for empty blocks nor for uninitialized memory: skip them.
            for (unsigned int i = req->mResourceIndex; i < rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES; ++i)
            {
                if (!rw::Resource::IsBaseResourceTypeUninitialized(i) && descriptor.GetBaseResourceDescriptor(i).GetSize() > 0)
                    break;
                ++req->mResourceIndex;
            }

            const unsigned int index = req->mResourceIndex++;
            if (index < rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES)
            {
                // The block follows the ones read before it in the file.
                const unsigned __int64 offset = req->mOffset;
                req->mOffset += descriptor.GetBaseResourceDescriptor(index).GetSize();
                __lwsync();
                asyncOp->Read(asyncOp->GetResultHandle(), req->mAssetResource.GetBaseResource(index), offset,
                              descriptor.GetBaseResourceDescriptor(index).GetSize(), AssetLoadedCallback, req, 0);
                return;
            }

            __lwsync();
        }

        // All read: close the file; AssetClosedCallback hands the asset to the asset manager.
        asyncOp->Close(asyncOp->GetResultHandle(), AssetClosedCallback, req, 0);
    }
    else
    {
        req->mCallback->OnFail(req->mAssetID);
    }
}

/**
  \brief File system callback: the active load's file is closed. Gives the loaded data to the
         asset manager, tells the request's callback, frees the request and starts the next one.
  \param asyncOp  The request's file operation.
*/
#line 350
// 0x831FCF38
void cAssetLoader::AssetClosedCallback(rw::core::filesys::AsyncOp *asyncOp)
{
    __lwsync();     // see the request as the thread that started the close left it
    cAssetRequest *req = static_cast<cAssetRequest *>(asyncOp->GetContext());

    XCORE_ASSERT(&req->mAsyncOp == asyncOp);
    XCORE_ASSERT(req == req->mAssetLoader->mActiveRequest);
    XCORE_ASSERT(req->mAssetLoader->mActiveRequest->mType == kRequestType_Load);

    cAssetLoader *assetLoader = req->mAssetLoader;
    if (req->mAssetManager->GetRefreshAssetInfo())
    {
        // The asset manager makes the asset (and its info) from the temporary buffer.
        req->mAssetManager->AddAsset(req->mAssetID, *req->mAssetInfo, req->mAssetData, req->mResourceAllocator);
        delete[] req->mAssetData;
        req->mAssetData = NULL;
    }
    else
    {
        req->mAssetManager->AddAsset(req->mAssetID, *req->mAssetInfo, req->mAssetResource);
    }

    __lwsync();
    req->mCallback->OnComplete(req->mAssetID);
    assetLoader->FreeRequest(req);
    assetLoader->StartNextRequest();
}

} // namespace assman

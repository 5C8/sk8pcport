// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The asset activation manager: queues arena asset load/unload requests and steps them through loading and activation.
#include "assetactivationmanager.h"

#include "gameassetmanager.h"
#include "assmanex/assettypes.h"
#include "rw/core/resource/resourceallocator.h"

#include <string.h>

namespace {

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerHolder;

/// Most requests worked on at once (the size of mRequestBuffer).
enum { kMaxActiveRequests = 8 };

} // namespace

/**
  \brief Sets up the request queues and the pool of active requests.
  \param maxRequests  Number of queued requests to reserve room for.
*/
// 0x828AEB38
cAssetActivationManager::cAssetActivationManager(int maxRequests)
: mRequestMutex(NULL, true)
{
    mRequestVector.reserve(maxRequests);
    mActiveRequestVector.reserve(kMaxActiveRequests);

    // Every active request starts out free.
    mFreeRequestBuffer.resize(kMaxActiveRequests);
    for (unsigned int i = 0; i < kMaxActiveRequests; ++i)
        mFreeRequestBuffer.at(i) = &mRequestBuffer[i];
}

/**
  \brief Queues the load of the arena asset in a file; its asset ID is the hash of the file name.
  \param filename            Arena file.
  \param allocator           Allocator for the asset.
  \param assetAddedCallback  Called when the asset is loaded and activated (may be NULL).
  \return                    The asset ID.
*/
// 0x828A8C88
assman::cAssetID cAssetActivationManager::LoadArenaAsset(const char *filename, rw::IResourceAllocator *allocator, assman::cAssetRequestCallback *assetAddedCallback)
{
    cAssetActivationManager::tRequest newRequest(filename, kLoad, allocator, assetAddedCallback);
    EA::Thread::AutoMutex lock(mRequestMutex);
    mRequestVector.push_back(newRequest);
    return newRequest.mAssetID;
}

/**
  \brief Queues the load of the arena asset in a file under a given asset ID.
  \param filename            Arena file.
  \param assetID             ID to load the asset as.
  \param allocator           Allocator for the asset.
  \param assetAddedCallback  Called when the asset is loaded and activated (may be NULL).
*/
// 0x828A8D50
void cAssetActivationManager::LoadArenaAsset(const char *filename, assman::cAssetID assetID, rw::IResourceAllocator *allocator, assman::cAssetRequestCallback *assetAddedCallback)
{
    cAssetActivationManager::tRequest newRequest(filename, assetID, kLoad, allocator, assetAddedCallback);
    EA::Thread::AutoMutex lock(mRequestMutex);
    mRequestVector.push_back(newRequest);
}

/**
  \brief Queues the load of an arena asset whose asset info the asset manager already has (no file name).
  \param assetID             The asset.
  \param allocator           Allocator for the asset.
  \param assetAddedCallback  Called when the asset is loaded and activated (may be NULL).
*/
// 0x828A8E70
void cAssetActivationManager::LoadArenaAsset(assman::cAssetID assetID, rw::IResourceAllocator *allocator, assman::cAssetRequestCallback *assetAddedCallback)
{
    cAssetActivationManager::tRequest newRequest(assetID, kLoad, allocator, assetAddedCallback);
    EA::Thread::AutoMutex lock(mRequestMutex);
    mRequestVector.push_back(newRequest);
}

/**
  \brief Queues the unload of an arena asset.
  \param assetID               The asset.
  \param assetRemovedCallback  Called when the asset is deactivated and unloaded (may be NULL).
*/
// 0x828A8F70
void cAssetActivationManager::UnloadArenaAsset(assman::cAssetID assetID, assman::cAssetRequestCallback *assetRemovedCallback)
{
    cAssetActivationManager::tRequest newRequest(assetID, kUnload, NULL, assetRemovedCallback);
    EA::Thread::AutoMutex lock(mRequestMutex);
    mRequestVector.push_back(newRequest);
}

/**
  \brief Takes an active request from the free pool (one must be free).
  \return  The active request.
*/
// 0x828897C8
#line 53
cAssetActivationManager::tActiveRequest *cAssetActivationManager::AllocActiveRequest()
{
    XCORE_ASSERT(!mFreeRequestBuffer.empty());
    cAssetActivationManager::tActiveRequest *activeRequest = mFreeRequestBuffer.back();
    mFreeRequestBuffer.pop_back();
    return activeRequest;
}

/**
  \brief Returns an active request to the free pool.
  \param req  The active request.
*/
// 0x828AC090
void cAssetActivationManager::FreeActiveRequest(cAssetActivationManager::tActiveRequest *req)
{
    mFreeRequestBuffer.push_back(req);
}

/**
  \brief Moves every active request one step on (see eRequestState) and retires the finished ones.

  Load: kLoad either finds the asset already loaded (the reference counter only counts it) and
  finishes, or loads the arena asset directly when the asset manager has its asset info, or first
  reads the arena header from the file to make that info (kLoadingArenaHeader). Once loaded, the
  subclass activates it (AssetAct). Unload: the last reference unloads the asset, the subclass
  deactivates it (AssetDAct), and the request waits for the game asset manager's garbage collector
  to release it.

  \return  true if a request finished (so a queued one can take its place).
*/
// 0x828AC118
bool cAssetActivationManager::UpdateRequests()
{
    bool requestFinished = false;

    for (ActiveRequestVector::iterator it = mActiveRequestVector.begin(); it != mActiveRequestVector.end(); ++it)
    {
        cAssetActivationManager::tActiveRequest *activeRequest = *it;
        cAssetActivationManager::tRequest &request = activeRequest->mRequest;
        bool finished = false;

        switch (request.mState.GetValue())
        {
            case kLoad:
                if (mAssetRefCounter.AddAsset(request.mAssetID) != 0)
                {
                    if (GameAssetManagerHolder::Get().GetAssetInfo(request.mAssetID) != NULL)
                    {
                        request.mState = kLoadingArenaAsset;
                        GameAssetManagerHolder::Get().LoadAsset(request.mFilename, request.mAssetID, assman::kAssetType_Arena, &activeRequest->mArenaLoadedCallback, request.mAllocator);
                    }
                    else
                    {
                        // No asset info yet: read the arena header first (OpenedCallback, ReadCallback, ClosedCallback).
                        request.mState = kLoadingArenaHeader;
                        activeRequest->mASyncOp.Open(request.mFilename, 0, cAssetActivationManager::tActiveRequest::OpenedCallback, activeRequest, 0);
                    }
                }
                else
                {
                    // Already loaded by an earlier request: it only gained a reference.
                    if (request.mRequestCallback != NULL)
                        request.mRequestCallback->OnComplete(request.mAssetID);
                    AssetAdded(request.mAssetID);
                    finished = true;
                }
                break;

            case kLoadingArenaHeaderComplete:
            {
                __lwsync();     // see the header as the file system thread wrote it
                rw::ResourceDescriptor rd = activeRequest->mHeader.GetResourceDescriptor();
                assman::cAssetInfo assetInfo(assman::kAssetType_Arena, rd);
                GameAssetManagerHolder::Get().AddAssetInfo(request.mAssetID, assetInfo);
                request.mState = kLoadingArenaAsset;
                GameAssetManagerHolder::Get().LoadAsset(request.mFilename, request.mAssetID, assman::kAssetType_Arena, &activeRequest->mArenaLoadedCallback, request.mAllocator);
                break;
            }

            case kLoadingArenaFailed:
                mAssetRefCounter.RemAsset(request.mAssetID);
                AssetMissing(request.mAssetID);
                finished = true;
                break;

            case kLoadingArenaAssetComplete:
                request.mState = kActArenaAsset;
                AssetAct(request.mAssetID, &activeRequest->mRegArenaCallback);
                break;

            case kActArenaAssetComplete:
                AssetLoaded(request.mAssetID);
                if (request.mRequestCallback != NULL)
                    request.mRequestCallback->OnComplete(request.mAssetID);
                AssetAdded(request.mAssetID);
                finished = true;
                break;

            case kUnload:
                if (mAssetRefCounter.RemAsset(request.mAssetID) != 0)
                {
                    request.mState = kUnloadingArenaAsset;
                    GameAssetManagerHolder::Get().UnloadAsset(request.mAssetID, &activeRequest->mArenaUnloadedCallback);
                }
                else
                {
                    // Other references remain: the asset stays loaded.
                    if (request.mRequestCallback != NULL)
                        request.mRequestCallback->OnComplete(request.mAssetID);
                    AssetRemoved(request.mAssetID);
                    finished = true;
                }
                break;

            case kUnloadingArenaAssetComplete:
                request.mState = kDActArenaAsset;
                AssetDAct(request.mAssetID, &activeRequest->mDRegArenaCallback);
                break;

            case kDActArenaAssetGarbageCollect:
                request.mGarbageStamp = GameAssetManagerHolder::Get().GetGarbageCollectStamp();
                request.mState = kDActArenaAssetGarbageCollectWait;
                break;

            case kDActArenaAssetGarbageCollectWait:
                if (GameAssetManagerHolder::Get().IsGargageCollected(request.mGarbageStamp))
                    request.mState = kDActArenaAssetComplete;
                break;

            case kDActArenaAssetComplete:
                if (request.mRequestCallback != NULL)
                    request.mRequestCallback->OnComplete(request.mAssetID);
                AssetRemoved(request.mAssetID);
                AssetUnloaded(request.mAssetID);
                finished = true;
                break;

            default:
                // Waiting for an asynchronous step (file, asset loader or subclass callback).
                break;
        }

        if (finished)
        {
            it = mActiveRequestVector.erase(it);
            --it;
            FreeActiveRequest(activeRequest);
            requestFinished = true;
        }
    }

    return requestFinished;
}

/**
  \brief Starts queued requests while active ones are free and steps the active requests until none
         finishes any more. A queued request for an asset that has an active request waits for it.
*/
// 0x828AC7B8
void cAssetActivationManager::Update()
{
    do
    {
        if (mActiveRequestVector.size() < kMaxActiveRequests)
        {
            EA::Thread::AutoMutex lock(mRequestMutex);

            for (RequestVector::iterator it = mRequestVector.begin(); it != mRequestVector.end(); ++it)
            {
                ActiveRequestVector::iterator activeIt;
                for (activeIt = mActiveRequestVector.begin(); activeIt != mActiveRequestVector.end(); ++activeIt)
                {
                    if (it->mAssetID == (*activeIt)->mRequest.mAssetID)
                        break;
                }

                if (activeIt == mActiveRequestVector.end())
                {
                    cAssetActivationManager::tActiveRequest *activeRequest = AllocActiveRequest();
                    activeRequest->mRequest = *it;
                    mActiveRequestVector.push_back(activeRequest);

                    it = mRequestVector.erase(it);
                    --it;

                    if (mActiveRequestVector.size() >= kMaxActiveRequests)
                        break;
                }
            }
        }
    }
    while (UpdateRequests());
}

/**
  \brief Tells whether any request is queued or active.
  \return  true if there is work left.
*/
// 0x828898A0
bool cAssetActivationManager::IsPendingRequests()
{
    mRequestMutex.Lock();

    if (!mActiveRequestVector.empty())
    {
        mRequestMutex.Unlock();
        return true;
    }

    const bool requestsQueued = !mRequestVector.empty();
    mRequestMutex.Unlock();
    return requestsQueued;
}

/**
  \brief File opened: reads the arena header, or fails the request when the file could not be opened.
  \param asyncOp  The active request's file operation.
*/
// 0x82899658
#line 246
void cAssetActivationManager::tActiveRequest::OpenedCallback(rw::core::filesys::AsyncOp *asyncOp)
{
    cAssetActivationManager::tActiveRequest *activeRequest = static_cast<cAssetActivationManager::tActiveRequest *>(asyncOp->GetContext());
    XCORE_ASSERT(&activeRequest->mASyncOp == asyncOp);

    if (asyncOp->GetStatus() == rw::core::filesys::AsyncOp::OPSTATUS_COMPLETE)
        asyncOp->Read(asyncOp->GetResultHandle(), &activeRequest->mHeader, 0, sizeof(rw::core::arena::Arena), ReadCallback, activeRequest, 0);
    else
        activeRequest->mRequest.mState = kLoadingArenaFailed;
}

/**
  \brief Arena header read: closes the file.
  \param asyncOp  The active request's file operation.
*/
// 0x82890EF8
#line 260
void cAssetActivationManager::tActiveRequest::ReadCallback(rw::core::filesys::AsyncOp *asyncOp)
{
    cAssetActivationManager::tActiveRequest *activeRequest = static_cast<cAssetActivationManager::tActiveRequest *>(asyncOp->GetContext());
    XCORE_ASSERT(&activeRequest->mASyncOp == asyncOp);
    if (asyncOp->GetStatus() == rw::core::filesys::AsyncOp::OPSTATUS_COMPLETE)
    {
        rw::core::filesys::AsyncOp &fileOp = activeRequest->mASyncOp;
        fileOp.Close(fileOp.GetResultHandle(), ClosedCallback, activeRequest, 0);
    }
    else
    {
        XCORE_ASSERT(0);
    }
}

/**
  \brief File closed: the header is complete; UpdateRequests makes the asset info from it.
  \param asyncOp  The active request's file operation.
*/
// 0x82889950
#line 274
void cAssetActivationManager::tActiveRequest::ClosedCallback(rw::core::filesys::AsyncOp *asyncOp)
{
    cAssetActivationManager::tActiveRequest *activeRequest = static_cast<cAssetActivationManager::tActiveRequest *>(asyncOp->GetContext());
    XCORE_ASSERT(&activeRequest->mASyncOp == asyncOp);

    XCORE_ASSERT(asyncOp->GetStatus() != rw::core::filesys::AsyncOp::OPSTATUS_FAILED);
    activeRequest->mRequest.mState = kLoadingArenaHeaderComplete;
}

/**
  \brief The arena asset is loaded.
  \param assetID  The asset.
*/
// 0x82889A00
void cAssetActivationManager::cArenaLoadedCallback::OnComplete(assman::cAssetID assetID)
{
    mActiveRequest->mRequest.mState = kLoadingArenaAssetComplete;
}

/**
  \brief The arena asset failed to load.
  \param assetID  The asset.
*/
// 0x82889A38
void cAssetActivationManager::cArenaLoadedCallback::OnFail(assman::cAssetID assetID)
{
    mActiveRequest->mRequest.mState = kLoadingArenaFailed;
}

/**
  \brief The arena asset is unloaded.
  \param assetID  The asset.
*/
// 0x82889A70
void cAssetActivationManager::cArenaUnloadedCallback::OnComplete(assman::cAssetID assetID)
{
    mActiveRequest->mRequest.mState = kUnloadingArenaAssetComplete;
}

/**
  \brief The subclass has activated the asset.
  \param assetID  The asset.
*/
// 0x82889AA8
void cAssetActivationManager::cRegArenaCallback::OnComplete(assman::cAssetID assetID)
{
    mActiveRequest->mRequest.mState = kActArenaAssetComplete;
}

/**
  \brief The subclass has deactivated the asset; it goes to the garbage collector next.
  \param assetID  The asset.
*/
// 0x82889AE0
void cAssetActivationManager::cDRegArenaCallback::OnComplete(assman::cAssetID assetID)
{
    mActiveRequest->mRequest.mState = kDActArenaAssetGarbageCollect;
}

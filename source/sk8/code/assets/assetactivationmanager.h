// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The asset activation manager: loads arena assets asynchronously and has a subclass activate them.

#ifndef ASSETS_ASSETACTIVATIONMANAGER_H
#define ASSETS_ASSETACTIVATIONMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetloader.h"
#include "assman/assetrefcounter.h"
#include "EASTL/array.h"
#include "EASTL/vector.h"
#include "eathread/eathread_mutex.h"
#include "eathread/eathread_atomic.h"
#include "eathread/eathread_mutex.h"
#include "rw/core/arena/arena.h"
#include "rw/core/filesys/async.h"
#include "xcore/impl/memory.h"
#include <string.h>
#include "sk8extern/be/trickgestures.h"
#include "be/beMemoryCard/dev/include/memcarduserinclude.h"
#include "interfaces/ianimremap.h"
namespace assman {

class cAssetLoader;
class cAssetManager;

} // namespace assman

namespace rw {

class IResourceAllocator;

} // namespace rw

/// Loads and unloads arena assets (33360 bytes). Load requests queue up in mRequestVector; up to 8 run
/// at once in mRequestBuffer, each reading the arena header and then the arena asset asynchronously
/// through the asset loader (eRequestState gives the steps). A loaded asset is handed to the subclass
/// (AssetAct) to be activated, and on unload deactivated (AssetDAct) and garbage collected; the asset
/// reference counter keeps assets requested several times loaded once.
class cAssetActivationManager
{
public:
    struct tActiveRequest;

    /// Asset request callback of an active request: the arena asset was loaded (or failed to).
    class cArenaLoadedCallback : public assman::cAssetRequestCallback
    {
        cAssetActivationManager::tActiveRequest *mActiveRequest;

    public:
        // 0x82880080
        cArenaLoadedCallback(cAssetActivationManager::tActiveRequest *activeRequest)
        : mActiveRequest(activeRequest)
        {
        }

        virtual void OnComplete(assman::cAssetID assetID);

        virtual void OnFail(assman::cAssetID assetID);
    };

    /// Asset request callback of an active request: the arena asset was unloaded.
    class cArenaUnloadedCallback : public assman::cAssetRequestCallback
    {
        cAssetActivationManager::tActiveRequest *mActiveRequest;

    public:
        // 0x828800A0
        cArenaUnloadedCallback(cAssetActivationManager::tActiveRequest *activeRequest)
        : mActiveRequest(activeRequest)
        {
        }

        virtual void OnComplete(assman::cAssetID assetID);
    };

    /// Asset request callback of an active request: the subclass finished activating the asset.
    class cRegArenaCallback : public assman::cAssetRequestCallback
    {
        cAssetActivationManager::tActiveRequest *mActiveRequest;

    public:
        // 0x828800C0
        cRegArenaCallback(cAssetActivationManager::tActiveRequest *activeRequest)
        : mActiveRequest(activeRequest)
        {
        }

        virtual void OnComplete(assman::cAssetID assetID);
    };

    /// Asset request callback of an active request: the subclass finished deactivating the asset.
    class cDRegArenaCallback : public assman::cAssetRequestCallback
    {
        cAssetActivationManager::tActiveRequest *mActiveRequest;

    public:
        // 0x828800E0
        cDRegArenaCallback(cAssetActivationManager::tActiveRequest *activeRequest)
        : mActiveRequest(activeRequest)
        {
        }

        virtual void OnComplete(assman::cAssetID assetID);
    };

    /// The steps of a load or unload request.
    enum eRequestState
    {
        kLoad = 0,
        kLoadingArenaHeader = 1,
        kLoadingArenaHeaderComplete = 2,
        kLoadingArenaFailed = 3,
        kLoadingArenaAsset = 4,
        kLoadingArenaAssetComplete = 5,
        kActArenaAsset = 6,
        kActArenaAssetComplete = 7,
        kUnload = 8,
        kUnloadingArenaAsset = 9,
        kUnloadingArenaAssetComplete = 10,
        kDActArenaAsset = 11,
        kDActArenaAssetGarbageCollect = 12,
        kDActArenaAssetGarbageCollectWait = 13,
        kDActArenaAssetComplete = 14,
    };

    /// A load or unload request (280 bytes): the arena file and asset ID, the state, the allocator
    /// for the asset and the callback to call when it is done.
    struct tRequest
    {
        char mFilename[256];
        assman::cAssetID mAssetID;
        assman::cAssetRequestCallback *mRequestCallback;
        EA::Thread::AtomicInt<int> mState;
        unsigned int mGarbageStamp;
        rw::IResourceAllocator *mAllocator;

        // 0x82889000
        tRequest(assman::cAssetID assetID, cAssetActivationManager::eRequestState state, rw::IResourceAllocator *allocator, assman::cAssetRequestCallback *callback)
        {
            mFilename[0] = 0;
            mAssetID = assetID;
            mState = state;
            mAllocator = allocator;
            mRequestCallback = callback;
            mGarbageStamp = 0;
        }

        // 0x82888F88
        tRequest(const char *filename, assman::cAssetID assetID, cAssetActivationManager::eRequestState state, rw::IResourceAllocator *allocator, assman::cAssetRequestCallback *callback)
        {
            strcpy(mFilename, filename);
            mAssetID = assetID;
            mState = state;
            mAllocator = allocator;
            mRequestCallback = callback;
            mGarbageStamp = 0;
        }

        // 0x82888ED0
        tRequest(const char *filename, cAssetActivationManager::eRequestState state, rw::IResourceAllocator *allocator, assman::cAssetRequestCallback *callback)
        {
            // The asset ID is the hash of the file name.
            strcpy(mFilename, filename);
            mAssetID = assman::cAssetID(filename);
            mState = state;
            mAllocator = allocator;
            mRequestCallback = callback;
            mGarbageStamp = 0;
        }

        // 0x82888E98
        tRequest()
        {
            mFilename[0] = 0;
            mAssetID = assman::kInvalidAssetID;
            mAllocator = NULL;
            mRequestCallback = NULL;
            mGarbageStamp = 0;
        }
    };

    /// A request being worked on (560 bytes): the arena header read from the file, the request, the
    /// asynchronous file operation reading it, and the asset request callbacks pointing back here.
    struct tActiveRequest
    {
        rw::core::arena::Arena mHeader;
        cAssetActivationManager::tRequest mRequest;
        rw::core::filesys::AsyncOp mASyncOp;
        cAssetActivationManager::cArenaLoadedCallback mArenaLoadedCallback;
        cAssetActivationManager::cArenaUnloadedCallback mArenaUnloadedCallback;
        cAssetActivationManager::cRegArenaCallback mRegArenaCallback;
        cAssetActivationManager::cDRegArenaCallback mDRegArenaCallback;

#pragma warning(push)
#pragma warning(disable: 4355) // 'this' used in base member initializer list
        // 0x8289FC68
        tActiveRequest()
        : mArenaLoadedCallback(this),
              mArenaUnloadedCallback(this),
              mRegArenaCallback(this),
              mDRegArenaCallback(this)
        {
        }
#pragma warning(pop)

        static void OpenedCallback(rw::core::filesys::AsyncOp *asyncOp);

        static void ReadCallback(rw::core::filesys::AsyncOp *asyncOp);

        static void ClosedCallback(rw::core::filesys::AsyncOp *asyncOp);
    };

    typedef eastl::vector<cAssetActivationManager::tRequest,eastl::allocator> RequestVector;
    typedef eastl::vector<cAssetActivationManager::tActiveRequest *,eastl::allocator> ActiveRequestVector;
    typedef eastl::array<cAssetActivationManager::tActiveRequest,8> RequestBuffer;
    typedef eastl::vector<cAssetActivationManager::tActiveRequest *,eastl::allocator> FreeRequestBuffer;
protected:
    assman::cAssetRefCounter<1024,512> mAssetRefCounter;
    eastl::vector<cAssetActivationManager::tRequest,eastl::allocator> mRequestVector;
    eastl::vector<cAssetActivationManager::tActiveRequest *,eastl::allocator> mActiveRequestVector;
    eastl::array<cAssetActivationManager::tActiveRequest,8> mRequestBuffer;
    eastl::vector<cAssetActivationManager::tActiveRequest *,eastl::allocator> mFreeRequestBuffer;
    EA::Thread::Mutex mRequestMutex;
    assman::cAssetManager *mAssetManager;
    assman::cAssetLoader *mAssetLoader;

public:
    cAssetActivationManager(int maxRequests);

    // 0x82834AF0
    virtual ~cAssetActivationManager()
    {
    }

    void Update();

    bool IsPendingRequests();

    void LoadArenaAsset(assman::cAssetID assetID, rw::IResourceAllocator *allocator, assman::cAssetRequestCallback *assetAddedCallback);

    void LoadArenaAsset(const char *filename, assman::cAssetID assetID, rw::IResourceAllocator *allocator, assman::cAssetRequestCallback *assetAddedCallback);

    assman::cAssetID LoadArenaAsset(const char *filename, rw::IResourceAllocator *allocator, assman::cAssetRequestCallback *assetAddedCallback);

    void UnloadArenaAsset(assman::cAssetID assetID, assman::cAssetRequestCallback *assetRemovedCallback);

protected:
    // 0x82834BD8
    virtual void AssetMissing(assman::cAssetID assetID)
    {
    }

    // 0x82834BE0
    virtual void AssetLoaded(assman::cAssetID assetID)
    {
    }

    // 0x82834BE8
    virtual void AssetAdded(assman::cAssetID assetID)
    {
    }

    // 0x82834BF0
    virtual void AssetRemoved(assman::cAssetID assetID)
    {
    }

    // 0x82834BF8
    virtual void AssetUnloaded(assman::cAssetID assetID)
    {
    }

    virtual void AssetAct(assman::cAssetID assetID, assman::cAssetRequestCallback *callback) = 0;

    virtual void AssetDAct(assman::cAssetID assetID, assman::cAssetRequestCallback *callback) = 0;

private:
    bool UpdateRequests();

    cAssetActivationManager::tActiveRequest *AllocActiveRequest();

    void FreeActiveRequest(cAssetActivationManager::tActiveRequest *req);
};

#endif // ASSETS_ASSETACTIVATIONMANAGER_H

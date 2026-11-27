// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The asset streamer: maps collections to streams, runs the collection load/unload requests and the decompression thread.
#ifndef ASSETS_ASSETSTREAMER_H
#define ASSETS_ASSETSTREAMER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assetstreamid.h"
#include "collectionmapinfo.h"
#include "eathread/eathread_rwmutex.h"
#include "eathread/eathread_thread.h"
#include "EASTL/fixed_hash_map.h"
#include "xcore/impl/thread.h"   // xcore::StopWatch
#include "assets/gameassettypes.h"
namespace Sk8 {
namespace Job {

class cJobCodeHandle;

} // namespace Job
} // namespace Sk8

namespace assman {

class cAsset;
class cAssetInfo;
class cAssetManager;
class cAssetRequestCallback;

} // namespace assman

class cCollection;
namespace rw {

class IResourceAllocator;

} // namespace rw

namespace assman {

/// Streams asset collections from their archive streams and decompresses (refpack) them on a worker thread.
class cAssetStreamer
{
public:
    /// A loaded collection with its asset and reference count.
    struct tLoadedCollection
    {
        cCollection *mCollection;
        cAsset *mAsset;
        unsigned int mRefCount;
    };

    /// An asset waiting for the decompression thread, with the callback to run when it is done.
    struct tDecompressRequest
    {
        cAssetID mAssetID;
        const cAssetInfo *mAssetInfo;
        void *mSrc;
        unsigned int mSrcSize;
        rw::IResourceAllocator *mResourceAllocator;
        eStreamFormat mFormat;
        void (*mCallback)(void *, cAsset *);
        void *mUserData;
    };

    typedef eastl::fixed_hash_map<cHashedID,cAssetStream,16,8,0,eastl::hash<cHashedID>,eastl::equal_to<cHashedID>,0,eastl::allocator> cAssetStreamMap;
    typedef eastl::fixed_hash_map<cAssetID,cCollectionMapInfo,1024,256,0,eastl::hash<cAssetID>,eastl::equal_to<cAssetID>,0,eastl::allocator> cCollectionMap;
    typedef eastl::intrusive_list<tCollectionRequest> cCollectionRequestList;
    typedef eastl::fixed_hash_map<cAssetID,cAssetStreamer::tLoadedCollection,512,512,0,eastl::hash<cAssetID>,eastl::equal_to<cAssetID>,0,eastl::allocator> cLoadedCollectionMap;
    typedef eastl::vector<cAssetStreamer::tDecompressRequest,eastl::allocator> RequestVector;
private:
    cAssetManager *mAssetManager;
    eastl::fixed_hash_map<cHashedID,cAssetStream,16,8,0,eastl::hash<cHashedID>,eastl::equal_to<cHashedID>,0,eastl::allocator> mAssetStreamMap;
    eastl::fixed_hash_map<cAssetID,cCollectionMapInfo,1024,256,0,eastl::hash<cAssetID>,eastl::equal_to<cAssetID>,0,eastl::allocator> mCollectionMap;
    eastl::intrusive_list<tCollectionRequest> mCollectionRequestList;
    eastl::fixed_hash_map<cAssetID,cAssetStreamer::tLoadedCollection,512,512,0,eastl::hash<cAssetID>,eastl::equal_to<cAssetID>,0,eastl::allocator> mLoadedCollectionMap;
    static Sk8::Job::cJobCodeHandle *sRefpackJobCode;
    EA::Thread::RWMutex mCollectionRWMutex;
    EA::Thread::RWMutex mCollectionRequestListRWMutex;
    EA::Thread::Mutex mAssetStreamMutex;
    tCollectionRequest *mActiveCollectionRequest;
    rw::core::filesys::Stream *mStream;
    unsigned int mUpdateTick;
    unsigned int mHighestStreamBlockSize;
    eastl::vector<cAssetStreamer::tDecompressRequest,eastl::allocator> mRequestVector;
    EA::Thread::RWMutex mRequestRWMutex;
    EA::Thread::Semaphore mSemaphore;
    EA::Thread::Thread mThread;
    static EA::Thread::AtomicInt<unsigned int> mTerminateThread;
    xcore::StopWatch mStreamReadTimer;
    EA::Thread::AtomicInt<unsigned __int64> mStreamReadBytes;
    unsigned int mStreamReadBytesPerSecond;

public:
    cAssetStreamer(cAssetManager *assetManager, int streamBufferSize, int streamReadSize);

    virtual ~cAssetStreamer();

    cHashedID AddAssetStream(const char *filename);

    void RemAssetStream(cHashedID streamID);

    void AddCollection(cAssetID collectionID, cHashedID streamID, unsigned __int64 offset, int numAssets, int size, eStreamFormat format);

    bool RemCollection(cAssetID collectionID, cHashedID streamID);

    void GetCollectionInfo(cAssetID collectionID, cCollectionMapInfo &info);

    void LoadCollection(cAssetID collectionID, cAssetRequestCallback *callback);

    void UnloadCollection(cAssetID collectionID, cAssetRequestCallback *callback);

    unsigned __int64 GetStreamOffset(cAssetID collectionID);

    unsigned int GetStreamSize(cAssetID collectionID);

    cCollection *UpCollectionLoadedCount(cAssetID collectionID);

    void DownCollectionLoadedCount(cAssetID collectionID);

    bool PendingRequests();

    void AddDecompressRequest(cAssetID assetID, const cAssetInfo *assetInfo, void *src, unsigned int srcSize, eStreamFormat format, rw::IResourceAllocator *resourceAllocator, void (*callback)(void *, cAsset *), void *userdata);

    void StartDecompress();

    cAssetManager *GetAssetManager() const
    {
        return mAssetManager;
    }

    void Update();

private:
    static int DecompressThread(void *context);

public:
    void AddStreamReadBytes(unsigned __int64 bytes)
    {
        mStreamReadBytes += bytes;
    }

    unsigned int GetStreamReadBytesPerSecond()
    {
        return mStreamReadBytesPerSecond;
    }
};

} // namespace assman

#endif // ASSETS_ASSETSTREAMER_H

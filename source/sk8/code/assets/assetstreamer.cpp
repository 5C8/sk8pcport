// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The asset streamer: collection map, collection load/unload requests and the decompression thread.
#include "assetstreamer.h"

#include "gameassets.h"
#include "assman/asset.h"
#include "assman/assetloader.h"
#include "assman/assetmanager.h"
#include "assman/assetregistry.h"
#include "assmanex/assettypes.h"
#include "job/jobloader.h"
#include "job/jobmanager.h"
#include "rw/core/timer/detail/inlines.h"
#include "scaffold/singletons/thexallocator.h"
#include "scaffold/util/singletonholder.h"

#include <string.h>
#include <xtl.h>

namespace {

typedef SingletonHolder<Sk8::Job::cJobManager, DynamicMemorySingletonTypeTraits<Sk8::Job::cJobManager> > JobManagerHolder;
typedef SingletonHolder<assman::cAssetRegistry, DynamicMemorySingletonTypeTraits<assman::cAssetRegistry> > AssetRegistryHolder;

/// Stream requests the streamer's file stream can have in flight.
enum { kNumStreamRequests = 2 };

/// Decompression requests the decompression thread takes from the queue at a time.
enum { kMaxDecompressBatch = 4 };

/// Processor (hardware thread) the decompression thread runs on.
enum { kDecompressThreadProcessor = 5 };

/// Interval (milliseconds) over which the stream read rate is measured.
enum { kReadRateInterval = 1000 };

} // namespace

namespace assman {

Sk8::Job::cJobCodeHandle *cAssetStreamer::sRefpackJobCode;

/**
  \brief Creates the streamer: its file stream and stream buffer, and starts the decompression thread.
  \param assetManager      Asset manager the loaded assets go to.
  \param streamBufferSize  Size of the stream buffer.
  \param streamReadSize    Size of each stream read.
*/
// 0x828ACBD0
#line 11
cAssetStreamer::cAssetStreamer(cAssetManager *assetManager, int streamBufferSize, int streamReadSize)
: mAssetManager(assetManager),
  mCollectionRWMutex(NULL, true),
  mCollectionRequestListRWMutex(NULL, true),
  mAssetStreamMutex(NULL, true),
  mRequestRWMutex(NULL, true),
  mSemaphore(NULL, true),
  mStreamReadTimer(rw::core::timer::Stopwatch::UnitsMilliseconds)
{
    void *streamBuffer = new (kMemCategory_AssMan, "Streambuffer", EA::Allocator::MEM_PERM, 16, 0) char[streamBufferSize];
    mStream = rw::core::filesys::Stream::Create(kNumStreamRequests, streamBuffer, streamBufferSize, streamReadSize, NULL, NULL);
    mActiveCollectionRequest = NULL;
    mUpdateTick = 0;
    mHighestStreamBlockSize = 0;
    mRequestVector.reserve(128);

    EA::Thread::ThreadParameters threadParms;
    threadParms.mpName = "decompress_thread";
    threadParms.mnPriority = EA::Thread::kThreadPriorityDefault;
    threadParms.mnProcessor = kDecompressThreadProcessor;
    mThread.Begin(cAssetStreamer::DecompressThread, this, &threadParms);

    mStreamReadBytes = 0;
    mStreamReadBytesPerSecond = 0;
    mStreamReadTimer.Start();
}

/**
  \brief Unloads the refpack job code and stops the decompression thread (waits until it has finished).
*/
// 0x828A91A8
#line 36
cAssetStreamer::~cAssetStreamer()
{
    if (sRefpackJobCode != NULL)
    {
        JobManagerHolder::Get().UnLoadJobCode(sRefpackJobCode);
        sRefpackJobCode = NULL;
    }

    // Ask the thread to stop, wake it, and wait until it acknowledges by clearing the flag.
    mTerminateThread = 1;
    mSemaphore.Post(1);
    while (mTerminateThread == 1)
        EA::Thread::ThreadSleep(1);
}

/**
  \brief Adds an asset stream (archive file); its ID is the hash of the file name.
  \param filename  Stream file.
  \return          The stream ID.
*/
// 0x828A5410
#line 52
cHashedID cAssetStreamer::AddAssetStream(const char *filename)
{
    EA::Thread::AutoMutex lock(mAssetStreamMutex);
    cHashedID streamID(filename);
    cAssetStream stream(filename);
    mAssetStreamMap.insert(cAssetStreamMap::value_type(streamID, stream));
    return streamID;
}

/**
  \brief Removes an asset stream (nothing happens if it is not there).
  \param streamID  The stream.
*/
// 0x8289FFA0
#line 64
void cAssetStreamer::RemAssetStream(cHashedID streamID)
{
    EA::Thread::AutoMutex lock(mAssetStreamMutex);
    cAssetStreamMap::iterator ic = mAssetStreamMap.find(streamID);
    if (ic != mAssetStreamMap.end())
        mAssetStreamMap.erase(ic);
}

/**
  \brief Records where a collection is stored (or updates the record of a known one).
  \param collectionID  The collection.
  \param streamID      Stream it is stored in.
  \param offset        Offset in the stream.
  \param numAssets     Number of assets in it.
  \param size          Size in the stream.
  \param format        Raw or compressed.
*/
// 0x828A54D8
#line 73
void cAssetStreamer::AddCollection(cAssetID collectionID, cHashedID streamID, unsigned __int64 offset, int numAssets, int size, eStreamFormat format)
{
    XCORE_PRINT("Asset", "cAssetStreamer::AddCollection() 0x%I64x\n", collectionID);
    EA::Thread::AutoRWMutex lock(mCollectionRWMutex, EA::Thread::RWMutex::kLockTypeWrite);
    cCollectionMap::iterator imap = mCollectionMap.find(collectionID);
    if (imap != mCollectionMap.end())
    {
        cCollectionMapInfo &collectionMapInfo = imap->second;
        collectionMapInfo.SetStreamID(streamID);
        collectionMapInfo.SetOffset(offset);
        collectionMapInfo.SetNumAssets(numAssets);
        collectionMapInfo.SetSize(size);
        collectionMapInfo.SetFormat(format);
    }
    else
    {
        cCollectionMapInfo collectionMapInfo(collectionID, streamID, offset, numAssets, size, format);
        mCollectionMap.insert(cCollectionMap::value_type(collectionID, collectionMapInfo));
    }
}

/**
  \brief Removes a collection's record if it is stored in the given stream (the record must exist).
  \param collectionID  The collection.
  \param streamID      Stream the caller expects it in.
  \return              Whether the record was removed.
*/
// 0x828A0068
#line 97
bool cAssetStreamer::RemCollection(cAssetID collectionID, cHashedID streamID)
{
    EA::Thread::AutoRWMutex lock(mCollectionRWMutex, EA::Thread::RWMutex::kLockTypeWrite);
    cCollectionMap::iterator imap = mCollectionMap.find(collectionID);

#line 103
    XCORE_ASSERT(imap != mCollectionMap.end());
    if (imap->second.getStreamID() == streamID)
    {
        mCollectionMap.erase(imap);
        return true;
    }

    return false;
}

/**
  \brief Copies a collection's record (the record must exist).
  \param collectionID  The collection.
  \param info          Receives the record.
*/
// 0x828A0168
#line 114
void cAssetStreamer::GetCollectionInfo(cAssetID collectionID, cCollectionMapInfo &info)
{
    EA::Thread::AutoRWMutex lock(mCollectionRWMutex, EA::Thread::RWMutex::kLockTypeRead);
    cCollectionMap::iterator imap = mCollectionMap.find(collectionID);

    XCORE_ASSERT(imap != mCollectionMap.end());
    info = imap->second;
}

/**
  \brief Queues the load of a collection.
  \param collectionID  The collection.
  \param callback      Told when the collection is loaded (may be NULL).
*/
// 0x828A0248
#line 125
void cAssetStreamer::LoadCollection(cAssetID collectionID, cAssetRequestCallback *callback)
{
    tLoadCollectionRequest *request = new (kMemCategory_AssMan, "tLoadCollectionRequest", EA::Allocator::MEM_PERM)
        tLoadCollectionRequest(collectionID, callback, mAssetManager, this, &TheXAllocator::Get().GetResourceAllocator(kMemCategory_WorldStream));
    EA::Thread::AutoRWMutex lock(mCollectionRequestListRWMutex, EA::Thread::RWMutex::kLockTypeWrite);
    mCollectionRequestList.push_back(*request);
}

/**
  \brief Queues the unload of a collection.
  \param collectionID  The collection.
  \param callback      Told when the collection is unloaded (may be NULL).
*/
// 0x82892288
#line 133
void cAssetStreamer::UnloadCollection(cAssetID collectionID, cAssetRequestCallback *callback)
{
    // The original names this allocation "tLoadCollectionRequest" too.
    tUnloadCollectionRequest *request = new (kMemCategory_AssMan, "tLoadCollectionRequest", EA::Allocator::MEM_PERM)
        tUnloadCollectionRequest(collectionID, callback, mAssetManager, this, &TheXAllocator::Get().GetResourceAllocator(kMemCategory_WorldStream));
    EA::Thread::AutoRWMutex lock(mCollectionRequestListRWMutex, EA::Thread::RWMutex::kLockTypeWrite);
    mCollectionRequestList.push_back(*request);
}

/**
  \brief Offset of a collection in its stream (the record must exist; read without the lock).
  \param collectionID  The collection.
  \return              The offset.
*/
// 0x828A0378
#line 141
unsigned __int64 cAssetStreamer::GetStreamOffset(cAssetID collectionID)
{
    cCollectionMap::iterator cmap = mCollectionMap.find(collectionID);
    XCORE_ASSERT(cmap != mCollectionMap.end());
    return cmap->second.GetOffset();
}

/**
  \brief Size of a collection in its stream (the record must exist; read without the lock).
  \param collectionID  The collection.
  \return              The size.
*/
// 0x828A0410
#line 149
unsigned int cAssetStreamer::GetStreamSize(cAssetID collectionID)
{
    cCollectionMap::iterator cmap = mCollectionMap.find(collectionID);
    XCORE_ASSERT(cmap != mCollectionMap.end());
    return cmap->second.GetSize();
}

/**
  \brief Whether a collection request is queued or being worked on.
  \return  true if there is work left.
*/
// 0x828923D0
#line 157
bool cAssetStreamer::PendingRequests()
{
    EA::Thread::AutoRWMutex lock(mCollectionRequestListRWMutex, EA::Thread::RWMutex::kLockTypeRead);
    if (mCollectionRequestList.begin() != mCollectionRequestList.end())
        return true;

    return mActiveCollectionRequest != NULL;
}

/**
  \brief Measures the stream read rate, then steps the collection requests on, one at a time.

  A finished load gets its collection asset made and registered; a new load either finds the
  collection already loaded (counts a reference) or records it as loaded and starts reading it
  from its stream; an unload drops a reference (see DownCollectionLoadedCount).
*/
// 0x828B3668
#line 167
void cAssetStreamer::Update()
{
    unsigned __int64 elapsedTime = mStreamReadTimer.GetElapsedTime();
    if (elapsedTime >= kReadRateInterval)
    {
        unsigned __int64 bytesRead = mStreamReadBytes.SetValue(0);
        mStreamReadTimer.Restart();
        unsigned int bytesPerSecond = static_cast<unsigned int>(bytesRead * 1000 / elapsedTime);
        if (bytesPerSecond != 0)
            mStreamReadBytesPerSecond = bytesPerSecond;
    }

    if (mActiveCollectionRequest != NULL)
    {
        if (mActiveCollectionRequest->IsLoad())
            static_cast<tLoadCollectionRequest *>(mActiveCollectionRequest)->Update();

        if (mActiveCollectionRequest->IsComplete())
        {
            // Only loads take more than one update.

#line 190
            XCORE_ASSERT(mActiveCollectionRequest->IsLoad());
            tLoadCollectionRequest *loadRequest = static_cast<tLoadCollectionRequest *>(mActiveCollectionRequest);
            if (loadRequest->GetHighestStreamBlockSize() > mHighestStreamBlockSize)
                mHighestStreamBlockSize = loadRequest->GetHighestStreamBlockSize();

            cAssetID collectionID = mActiveCollectionRequest->mCollectionID;
            mCollectionRWMutex.Lock(EA::Thread::RWMutex::kLockTypeRead);
            cLoadedCollectionMap::iterator imap = mLoadedCollectionMap.find(collectionID);

#line 201
            XCORE_ASSERT(imap != mLoadedCollectionMap.end());
            cAsset *asset = new (kMemCategory_AssMan, "assman::cAsset", EA::Allocator::MEM_PERM)
                cAsset(collectionID, kAssetType_Collection, imap->second.mCollection);
            imap->second.mAsset = asset;
            mCollectionRWMutex.Unlock();

            AssetRegistryHolder::Get().AddAsset(asset);
            if (mActiveCollectionRequest->mCallback != NULL)
                mActiveCollectionRequest->mCallback->OnComplete(collectionID);

            delete mActiveCollectionRequest;
            mActiveCollectionRequest = NULL;
        }

        // Wake the decompression thread for the assets the request has read.
        mSemaphore.Post(1);
        return;
    }

    // No request active: take the next one from the queue.
    mCollectionRequestListRWMutex.Lock(EA::Thread::RWMutex::kLockTypeWrite);
    if (mCollectionRequestList.begin() != mCollectionRequestList.end())
    {
        tCollectionRequest *request = &mCollectionRequestList.front();
        mCollectionRequestList.pop_front();
        mActiveCollectionRequest = request;
    }
    mCollectionRequestListRWMutex.Unlock();

    if (mActiveCollectionRequest != NULL)
    {
        cAssetID collectionID = mActiveCollectionRequest->mCollectionID;
        if (mActiveCollectionRequest->IsLoad())
        {
            mCollectionRWMutex.Lock(EA::Thread::RWMutex::kLockTypeWrite);
            cLoadedCollectionMap::iterator imap = mLoadedCollectionMap.find(collectionID);
            tLoadCollectionRequest *loadRequest = static_cast<tLoadCollectionRequest *>(mActiveCollectionRequest);
            if (imap == mLoadedCollectionMap.end())
            {
                // Not loaded yet: record it as loaded (one reference) and start reading it.
                cCollection *collection = new (kMemCategory_AssMan, "cCollection", EA::Allocator::MEM_PERM)
                    cCollection(loadRequest->mNumAssetsToLoad);
                cCollectionMap::iterator cmap = mCollectionMap.find(collectionID);

#line 253
                XCORE_ASSERT(cmap != mCollectionMap.end());
                cAssetStreamMap::iterator istream = mAssetStreamMap.find(cmap->second.getStreamID());

#line 257
                XCORE_ASSERT(istream != mAssetStreamMap.end());
                unsigned __int64 offset = cmap->second.GetOffset();
                eStreamFormat format = cmap->second.GetFormat();
                int numAssets = cmap->second.GetNumAssets();

                tLoadedCollection loadedCollection;
                loadedCollection.mCollection = collection;
                loadedCollection.mAsset = NULL;
                loadedCollection.mRefCount = 1;
                mLoadedCollectionMap.insert(cLoadedCollectionMap::value_type(collectionID, loadedCollection));
                mCollectionRWMutex.Unlock();

                // The request stays active until Update sees it complete.
                loadRequest->Load(mStream, istream->second.GetFilename(), format, offset, numAssets, collection);
                return;
            }

            // Already loaded: count the reference; the request is done.
            tLoadedCollection &loadedCollection = imap->second;
            ++loadedCollection.mRefCount;
            mCollectionRWMutex.Unlock();
            if (mActiveCollectionRequest->mCallback != NULL)
                mActiveCollectionRequest->mCallback->OnComplete(collectionID);
        }
        else
        {
            if (mActiveCollectionRequest->mCallback != NULL)
                mActiveCollectionRequest->mCallback->OnComplete(collectionID);
            DownCollectionLoadedCount(collectionID);
        }

        delete mActiveCollectionRequest;
        mActiveCollectionRequest = NULL;
    }
}

/**
  \brief Adds a reference to a loaded collection.
  \param collectionID  The collection.
  \return              The collection, or NULL if it is not loaded.
*/
// 0x8289A528
#line 298
cCollection *cAssetStreamer::UpCollectionLoadedCount(cAssetID collectionID)
{
    mCollectionRWMutex.Lock(EA::Thread::RWMutex::kLockTypeWrite);
    cCollection *collection = NULL;
    cLoadedCollectionMap::iterator imap = mLoadedCollectionMap.find(collectionID);
    if (imap != mLoadedCollectionMap.end())
    {
        tLoadedCollection &loadedCollection = imap->second;
        collection = loadedCollection.mCollection;
        ++loadedCollection.mRefCount;
    }
    mCollectionRWMutex.Unlock();

    return collection;
}

/**
  \brief Drops a reference to a loaded collection (it must be loaded); the last one unloads every asset
         in it and deletes the collection and its asset.
  \param collectionID  The collection.
*/
// 0x8289A5E0
#line 314
void cAssetStreamer::DownCollectionLoadedCount(cAssetID collectionID)
{
    mCollectionRWMutex.Lock(EA::Thread::RWMutex::kLockTypeWrite);
    cLoadedCollectionMap::iterator imap = mLoadedCollectionMap.find(collectionID);

    XCORE_ASSERT(imap != mLoadedCollectionMap.end());
    tLoadedCollection &loadedCollection = imap->second;
    if (--loadedCollection.mRefCount == 0)
    {
        // Last reference: unload every asset of the collection, then the collection itself.
        cAsset *asset = loadedCollection.mAsset;
        cCollection *collection = loadedCollection.mCollection;
        mLoadedCollectionMap.erase(collectionID);
        mCollectionRWMutex.Unlock();

        for (unsigned int i = 0; i < collection->size(); ++i)
        {
            GetAssetManager()->GarbageCollectAsset((*collection)[i]->AssetID());
            mAssetManager->RemAsset((*collection)[i]->AssetID());
        }

        AssetRegistryHolder::Get().RemoveAsset(asset);
        delete asset;
        delete collection;
    }
    else
    {
        mCollectionRWMutex.Unlock();
    }
}

/**
  \brief Queues an asset for the decompression thread (StartDecompress wakes it).
  \param assetID            The asset.
  \param assetInfo          Its asset info.
  \param src                Its data as read from the stream.
  \param srcSize            Size of the data.
  \param format             Raw or compressed.
  \param resourceAllocator  Allocator for the asset's resource.
  \param callback           Called with userdata and the new asset once it is added.
  \param userdata           Passed to the callback.
*/
// 0x828A93B8
#line 348
void cAssetStreamer::AddDecompressRequest(cAssetID assetID, const cAssetInfo *assetInfo, void *src, unsigned int srcSize, eStreamFormat format, rw::IResourceAllocator *resourceAllocator, void (*callback)(void *, cAsset *), void *userdata)
{
    tDecompressRequest request;
    request.mAssetID = assetID;
    request.mAssetInfo = assetInfo;
    request.mSrc = src;
    request.mSrcSize = srcSize;
    request.mResourceAllocator = resourceAllocator;
    request.mFormat = format;
    request.mCallback = callback;
    request.mUserData = userdata;

    EA::Thread::AutoRWMutex lock(mRequestRWMutex, EA::Thread::RWMutex::kLockTypeWrite);
    mRequestVector.push_back(request);
}

/// Wakes the decompression thread.
// 0x82881638
#line 368
void cAssetStreamer::StartDecompress()
{
    mSemaphore.Post(1);
}

// 0x84136E88: dynamic initializer
#line 373
EA::Thread::AtomicInt<unsigned int> cAssetStreamer::mTerminateThread(0);

/**
  \brief The decompression thread: each time it is woken, adds the queued assets to the asset manager
         (decompressing the compressed ones), up to kMaxDecompressBatch at a time, until the queue is
         empty; stops when the destructor sets mTerminateThread, and acknowledges by clearing it.
  \param context  The streamer.
  \return         0.
*/
// 0x828A5660
#line 375
int cAssetStreamer::DecompressThread(void *context)
{
    cAssetStreamer *assetStreamer = static_cast<cAssetStreamer *>(context);
    tDecompressRequest requests[kMaxDecompressBatch];

    mTerminateThread = 0;
    while (mTerminateThread == 0)
    {
        assetStreamer->mSemaphore.Wait();
        if (mTerminateThread != 0)
            break;

        for (;;)
        {
            // Take a batch off the queue.
            unsigned int requestCount;
            {
                EA::Thread::AutoRWMutex lock(assetStreamer->mRequestRWMutex, EA::Thread::RWMutex::kLockTypeWrite);
                requestCount = 0;
                do
                {
                    if (assetStreamer->mRequestVector.begin() == assetStreamer->mRequestVector.end())
                        break;

                    requests[requestCount] = *assetStreamer->mRequestVector.begin();
                    assetStreamer->mRequestVector.erase(assetStreamer->mRequestVector.begin());
                    ++requestCount;
                }
                while (requestCount < kMaxDecompressBatch);
            }

            if (requestCount == 0)
                break;

            for (unsigned int i = 0; i < requestCount; ++i)
            {
                cAsset *asset;
                if (requests[i].mFormat == kStreamFormat_Compressed)
                    asset = assetStreamer->mAssetManager->AddCompressedAsset(requests[i].mAssetID, *requests[i].mAssetInfo, static_cast<const signed char *>(requests[i].mSrc), requests[i].mSrcSize, requests[i].mResourceAllocator);
                else
                    asset = assetStreamer->mAssetManager->AddAsset(requests[i].mAssetID, *requests[i].mAssetInfo, static_cast<const signed char *>(requests[i].mSrc), requests[i].mResourceAllocator);
                requests[i].mCallback(requests[i].mUserData, asset);
            }

            EA::Thread::ThreadSleep(1);
        }
    }

    mTerminateThread = 0;
    return 0;
}

} // namespace assman

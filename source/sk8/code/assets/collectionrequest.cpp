// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Collection requests: streaming one collection's assets in (load) or out (unload) through the asset streamer.
#include "collectionrequest.h"

#include "assetstreamer.h"
#include "gameassets.h"
#include "assman/asset.h"
#include "assman/assetmanager.h"
#include "eathread/eathread_atomic.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/memory/memcategories.h"

/// Front-end loads in flight (defined in fe_lib; the assets module never included fe/fe.h, which declares it).
extern EA::Thread::AtomicInt<int> bobhack;

#line 8
static cVarBoolRef kbUnloadStreamedTextures("Render_Settings", "kbUnloadStreamedTextures", "Don't stream world textures", false, NULL);

namespace {

/// Size of a load request's block queue (one entry per asset of the collection).
enum { kMaxCollectionBlocks = 1024 };

/// Stream chunks one Update hands to the decompressor at most.
enum { kMaxChunksPerUpdate = 16 };

/// Bytes of asset data one Update queues for decompression before it stops (4 MB).
enum { kMaxBytesPerUpdate = 0x400000 };

} // namespace

namespace assman {

/**
  \brief Creates a request; it is not complete until it has been processed.
  \param type           Load or unload.
  \param collectionID   The collection to load or unload.
  \param callback       Told when the request completes.
  \param assetManager   Manager the collection's assets are registered with.
  \param assetStreamer  Streamer that processes the request.
  \param allocator      Allocator the assets' resources come from.
*/
// 0x82881F18
#line 23
tCollectionRequest::tCollectionRequest(eCollectionRequestType type, cAssetID collectionID, cAssetRequestCallback *callback, cAssetManager *assetManager, cAssetStreamer *assetStreamer, rw::IResourceAllocator *allocator)
{
    mType = type;
    mAssetManager = assetManager;
    mAssetStreamer = assetStreamer;
    mCollectionID = collectionID;
    mCallback = callback;
    mComplete = false;
    mAllocator = allocator;
}

/// Processes the request: a load streams more of its collection in; an unload has nothing to do here.
// 0x828B2F80
#line 33
void tCollectionRequest::Update()
{
    if (mType == kLoad)
        static_cast<tLoadCollectionRequest *>(this)->Update();
}

/**
  \brief Creates a load request with no stream queued yet.
  \param collectionID   The collection to load.
  \param callback       Told when the load completes.
  \param assetManager   Manager the collection's assets are registered with.
  \param assetStreamer  Streamer that decompresses the assets.
  \param allocator      Allocator the assets' resources come from.
*/
// 0x8289B318
#line 43
tLoadCollectionRequest::tLoadCollectionRequest(cAssetID collectionID, cAssetRequestCallback *callback, cAssetManager *assetManager, cAssetStreamer *assetStreamer, rw::IResourceAllocator *allocator)
: tCollectionRequest(kLoad, collectionID, callback, assetManager, assetStreamer, allocator)
{
    mBlockQueueHead = 0;
    mStream = NULL;
    mFilename = NULL;
    mFormat = kStreamFormat_Raw;
    mOffset = 0;
    mRequest = -1;
    mNumAssetsToLoad = 0;
    mNumAssetsLoaded = 0;
    mNextAsset = false;
    mAssetData = NULL;
    mBlockQueue = NULL;
    mBlockQueueTail = 0;
    mHighestStreamBlockSize = 0;
    mCollection = NULL;
}

/**
  \brief Starts loading the collection: queues its part of the stream file.
  \param stream      Stream the file is read through.
  \param filename    The stream file.
  \param format      How the collection is stored (raw or compressed).
  \param offset      Where the collection starts in the file.
  \param numAssets   Assets in the collection.
  \param collection  Collection the loaded assets are added to.
*/
// 0x8288BC80
#line 65
void tLoadCollectionRequest::Load(rw::core::filesys::Stream *stream, const char *filename, eStreamFormat format, unsigned __int64 offset, int numAssets, cCollection *collection)
{
    XCORE_ASSERT(mType == kLoad);
    XCORE_ASSERT(mComplete == false);

    mStream = stream;
    mFilename = filename;
    mOffset = offset;
    mFormat = format;
    mNumAssetsToLoad = numAssets;
    mCollection = collection;

    mBlockQueueHead = 0;
    mNumAssetsLoaded = 0;
    mNextAsset = true;
    mAssetHdrBytes = sizeof(tCollectionAsset);
    mAsset = NULL;
    mAssetData = NULL;
    mAssetTotalBytes = 0;
    mBlockQueueTail = 0;
    mHighestStreamBlockSize = 0;


    XCORE_ASSERT(mNumAssetsToLoad < kMaxCollectionBlocks);

    mBlockQueue = new (kMemCategory_AssMan, "tQueueEntry", EA::Allocator::MEM_TEMP) tQueueEntry[kMaxCollectionBlocks];
    mRequest = mStream->QueueFile(mFilename, mOffset, ParseRawFunction, this);
}

/**
  \brief Hands the chunks the stream has read to the decompressor, a bounded number per call, and completes
         the request once the stream is finished and every queued chunk has been processed.
*/
// 0x828B28F8
#line 94
void tLoadCollectionRequest::Update()
{
    if (mComplete)
        return;

    if (mRequest != -1)
    {
        // Every chunk of the file has been handed out: the request is finished.
        if (mStream->IsEndOfStream())
        {

            XCORE_ASSERT(mStream->GetChunk() == NULL);
            mRequest = -1;
        }
        else
        {
            for (unsigned int numChunks = 0, bytesQueued = 0; numChunks < kMaxChunksPerUpdate; )    // chunks handed out, bytes their assets need
            {
                rw::core::filesys::Stream::ChunkInfo *chunkInfo = mStream->GetChunk();
                if (chunkInfo == NULL)
                    break;

                XCORE_ASSERT_MSG(chunkInfo->reqId == mRequest, "%d, %d, %08x, %d", chunkInfo->reqId, mRequest, chunkInfo->pData, chunkInfo->size);

                const tCollectionAsset *collectionAsset = static_cast<const tCollectionAsset *>(chunkInfo->pData);
                const cAssetInfo *assetInfo = mAssetManager->GetAssetInfo(collectionAsset->m_Id);

                // The chunk stays in the queue until its asset has been decompressed (DecompressCallback).
                tQueueEntry *queueEntry = &mBlockQueue[mBlockQueueHead];
                mBlockQueueHead++;
                queueEntry->mManager = this;
                queueEntry->mChunkInfo = chunkInfo;

                void *assetData = (char *)collectionAsset + collectionAsset->m_uiOffset;
                if (collectionAsset->m_uiSize > mHighestStreamBlockSize)
                    mHighestStreamBlockSize = collectionAsset->m_uiSize;

                mAssetStreamer->AddDecompressRequest(collectionAsset->m_Id, assetInfo, assetData, collectionAsset->m_uiSize, mFormat, mAllocator, DecompressCallback, queueEntry);

                const rw::ResourceDescriptor &descriptor = assetInfo->AssetResourceDescriptor();
                bytesQueued += descriptor.GetBaseResourceDescriptor(rw::BASERESOURCE_MAINMEMORY).GetSize()
                             + descriptor.GetBaseResourceDescriptor(rw::BASERESOURCE_DISPOSABLE).GetSize()
                             + (rw::BASERESOURCE_PHYSICAL_IS_SEPARATE ? descriptor.GetBaseResourceDescriptor(rw::BASERESOURCE_PHYSICAL).GetSize() : 0);

                if (mStream->IsEndOfStream())
                {
                    mRequest = -1;
                    break;
                }

                // Go on unless the front end is loading (its loads get the disc) or enough data is queued.
                if (bobhack == 0)
                {
                    ++numChunks;
                    if (bytesQueued < kMaxBytesPerUpdate)
                        continue;
                }
                break;
            }
        }
    }

    __lwsync();     // see the queue tail the decompressor thread advanced

    if (mRequest == -1 && mBlockQueueTail == mBlockQueueHead)
    {
        delete mBlockQueue;
        mBlockQueue = NULL;

        mComplete = true;
    }
}

/**
  \brief Retires the oldest queue entry once its asset is ready: adds the asset to the collection and
         gives the chunkInfo back to the stream.
  \param queueEntry  The entry; must be the oldest one (assets complete in queue order).
  \param asset       The asset made from the entry's chunkInfo.
*/
// 0x828B19A0
#line 158
void tLoadCollectionRequest::EntryComplete(tLoadCollectionRequest::tQueueEntry *queueEntry, cAsset *asset)
{
    XCORE_ASSERT(queueEntry == &mBlockQueue[mBlockQueueTail]);

    mCollection->AddAsset(asset);
    mStream->ReleaseChunk(queueEntry->mChunkInfo);
    ++mBlockQueueTail;
}

/**
  \brief Called by the streamer's decompressor thread when an asset of the collection is ready.
  \param userdata  The asset's queue entry.
  \param asset     The decompressed asset.
*/
// 0x828B1A38
#line 167
void tLoadCollectionRequest::DecompressCallback(void *userdata, cAsset *asset)
{
    __lwsync();     // see the queue as the streaming thread wrote it

    tQueueEntry *queueEntry = static_cast<tQueueEntry *>(userdata);
    queueEntry->mManager->EntryComplete(queueEntry, asset);

    __lwsync();     // publish the new queue tail before Update reads it
}

/**
  \brief Creates an unload request.
  \param collectionID   The collection to unload.
  \param callback       Told when the unload completes.
  \param assetManager   Manager the collection's assets are registered with.
  \param assetStreamer  Streamer that processes the request.
  \param allocator      Allocator the assets' resources came from.
*/
// 0x82881F58
#line 179
tUnloadCollectionRequest::tUnloadCollectionRequest(cAssetID collectionID, cAssetRequestCallback *callback, cAssetManager *assetManager, cAssetStreamer *assetStreamer, rw::IResourceAllocator *allocator)
: tCollectionRequest(kUnload, collectionID, callback, assetManager, assetStreamer, allocator)
{
}

} // namespace assman

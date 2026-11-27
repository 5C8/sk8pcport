// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Collection load/unload requests the asset streamer processes, and the on-disc map and header records.
#ifndef ASSETS_COLLECTIONREQUEST_H
#define ASSETS_COLLECTIONREQUEST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetid.h"
#include "assman/assetinfo.h"
#include "EASTL/internal/hashtable.h"
#include "EASTL/intrusive_list.h"
#include "rw/math/fpu/vector4.h"
#include "rw/core/filesys/stream.h"

namespace assman {

class cAsset;
class cAssetManager;
class cAssetRequestCallback;
class cAssetStreamer;

} // namespace assman

class cCollection;
namespace rw {

class IResourceAllocator;

} // namespace rw

namespace assman {

/// Which memory an asset is allocated from.
enum eAssetMemory
{
    kAssetMemory_Heap = 0,
    kAssetMemory_Physical = 1,
};

/// Level of detail a collection belongs to.
enum eCollectionLOD
{
    kCollectionLOD_High = 0,
    kCollectionLOD_Low = 1,
    kCollectionLOD_Global = 2,
};

/// Kind of collection request (load or unload).
enum eCollectionRequestType
{
    kLoad = 0,
    kUnload = 1,
};

/// How a collection is stored in its stream (raw or compressed).
enum eStreamFormat
{
    kStreamFormat_Raw = 0,
    kStreamFormat_Compressed = 1,
};

/// A string field of an on-disc table: an offset in the file, a pointer once resolved after loading.
union tResolveString
{
    char *Ptr;
    unsigned int Offset;
};

/// On-disc asset map records: header, then one entry per asset.
struct tAssetMapEntry
{
    unsigned __int64 m_Id;
    unsigned int m_Type;
    unsigned int m_uiSize;
    rw::ResourceDescriptor m_ResourceDescriptor;
    tResolveString m_Name;
    unsigned int m_uiUnused1;

    tAssetMapEntry();

    ~tAssetMapEntry();
};

struct tAssetMapHeader
{
    unsigned char m_id[4];
    unsigned int m_uiVersion;
    unsigned __int64 m_uiStamp;
    unsigned int m_uiNumAssets;
    tResolveString m_Names;
};

/// Header of one asset inside a collection stream.
struct tCollectionAsset
{
    unsigned __int64 m_Id;
    unsigned int m_uiSize;
    unsigned int m_uiOffset;
    unsigned int m_uiStride;
};

/// Version of the stream map files (collection map .xsm, asset table of contents .xst) the game reads.
enum { STREAM_VERSION = 2 };

/// On-disc collection map records: header, then one entry per collection.
struct tCollectionMapEntry
{
    unsigned __int64 m_Id;
    unsigned __int64 m_ParentId;
    unsigned int m_uiOffset;
    unsigned int m_uiSize;
    unsigned int m_uiNumAssets;
    tResolveString m_Name;
    int m_BigFatAlignmentPad;
};

struct tCollectionMapHeader
{
    unsigned char m_id[4];
    unsigned int m_uiVersion;
    unsigned __int64 m_uiStamp;
    unsigned int m_uiNumCollections;
    eStreamFormat m_StreamFormat;
    tResolveString m_NameTable;
};

/// A queued request to load or unload one collection; base of the load and unload requests.
struct tCollectionRequest : public eastl::intrusive_list_node
{
    eCollectionRequestType mType;
    cAssetManager *mAssetManager;
    cAssetStreamer *mAssetStreamer;
    cAssetID mCollectionID;
    bool mComplete;
    cAssetRequestCallback *mCallback;
    rw::IResourceAllocator *mAllocator;

    tCollectionRequest(eCollectionRequestType type, cAssetID collectionID, cAssetRequestCallback *callback, cAssetManager *assetManager, cAssetStreamer *assetStreamer, rw::IResourceAllocator *allocator);

    ~tCollectionRequest()
    {
    }

    void Update();

    bool IsComplete() const
    {
        return mComplete;
    }

    bool IsLoad() const
    {
        return mType == kLoad;
    }
};

/// On-disc collection space records (per-collection LOD and bounding boxes): header, then one entry per collection.
struct tCollectionSpaceEntry
{
    unsigned __int64 m_Id;
    unsigned char m_LOD;
    unsigned char m_Pad[7];
    rw::math::fpu::Vector4Template<float> m_HullAABBMin;
    rw::math::fpu::Vector4Template<float> m_HullAABBMax;
    rw::math::fpu::Vector4Template<float> m_GeoAABBMin;
    rw::math::fpu::Vector4Template<float> m_GeoAABBMax;

    tCollectionSpaceEntry();
};

struct tCollectionSpaceHeader
{
    unsigned char m_id[4];
    unsigned int m_uiVersion;
    unsigned __int64 m_uiStamp;
    unsigned int m_uiNumCollections;
};

/// Streams one collection's assets in from its stream and hands each finished asset to the asset manager.
struct tLoadCollectionRequest : public tCollectionRequest
{
    /// A stream chunk waiting to be processed, with the request it belongs to.
    struct tQueueEntry
    {
        rw::core::filesys::Stream::ChunkInfo *mChunkInfo;
        tLoadCollectionRequest *mManager;
    };

    rw::core::filesys::Stream *mStream;
    const char *mFilename;
    unsigned __int64 mOffset;
    eStreamFormat mFormat;
    int mRequest;
    int mNumAssetsToLoad;
    int mNumAssetsLoaded;
    bool mNextAsset;
    cCollection *mCollection;
    tLoadCollectionRequest::tQueueEntry *mBlockQueue;
    volatile unsigned int mBlockQueueTail;
    volatile unsigned int mBlockQueueHead;
    unsigned int mHighestStreamBlockSize;
    tCollectionAsset mAssetHdr;
    cAssetInfo mAssetInfo;
    int mAssetHdrBytes;
    signed char *mAsset;
    signed char *mAssetData;
    unsigned int mAssetTotalBytes;

    tLoadCollectionRequest(cAssetID collectionID, cAssetRequestCallback *callback, cAssetManager *assetManager, cAssetStreamer *assetStreamer, rw::IResourceAllocator *allocator);

    ~tLoadCollectionRequest();

    void Load(rw::core::filesys::Stream *stream, const char *filename, eStreamFormat format, unsigned __int64 offset, int numAssets, cCollection *collection);

    void Update();

    static rw::core::filesys::Stream::ParseReturnValue ParseRawFunction(void *data, unsigned int datasize, int requestId, void *request, bool (*filter)(void *, void *), void *filterContext, unsigned int *chunkSize);

    static void DecompressCallback(void *userdata, cAsset *asset);

    void EntryComplete(tLoadCollectionRequest::tQueueEntry *queueEntry, cAsset *asset);

    unsigned int GetHighestStreamBlockSize() const
    {
        return mHighestStreamBlockSize;
    }
};

/// On-disc minimap records: header, then one entry (position) per collection.
struct tMiniMapEntry
{
    unsigned __int64 m_Id;
    float m_fX;
    float m_fY;
};

struct tMiniMapHeader
{
    unsigned char m_id[4];
    unsigned int m_uiVersion;
    unsigned __int64 m_uiStamp;
    unsigned int m_uiNumMiniMaps;
};

/// A queued request to unload one collection.
struct tUnloadCollectionRequest : public tCollectionRequest
{
    tUnloadCollectionRequest(cAssetID collectionID, cAssetRequestCallback *callback, cAssetManager *assetManager, cAssetStreamer *assetStreamer, rw::IResourceAllocator *allocator);

    ~tUnloadCollectionRequest();

    void Update()
    {
    }
};

} // namespace assman

#endif // ASSETS_COLLECTIONREQUEST_H

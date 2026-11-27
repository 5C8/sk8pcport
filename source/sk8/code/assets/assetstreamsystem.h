// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The asset stream system: streams the world's collections in and out around the stream foci, from the world stream file's octree.

#ifndef ASSETS_ASSETSTREAMSYSTEM_H
#define ASSETS_ASSETSTREAMSYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetloader.h"
#include "assman/assetutils.h"
#include "assmanex/assetstream.h"
#include "EASTL/fixed_hash_map.h"
#include "EASTL/fixed_vector.h"
#include "EASTL/intrusive_list.h"
#include "EASTL/vector.h"
#include "eathread/eathread_mutex.h"
#include "eathread/eathread_atomic.h"
#include "eathread/eathread_mutex.h"
#include "rw/collision/aabbox.h"
#include "rw/math/vpu/vector3.h"
#include "util/sk8xmlparser.h"
#include "xcore/impl/assert.h"
#include "assets/assetstreammanager.h"
namespace assman {

class cAssetManager;
class cAssetStreamer;

} // namespace assman

class cAssetStreamManager;
class cAssetStreamSystem;
namespace rw {
namespace collision {

class Octree;

} // namespace collision

namespace core {
namespace xml {

struct Attribute;

} // namespace xml
} // namespace core
} // namespace rw

namespace xcore {

class FileLoader;

} // namespace xcore

// Stream geometry (PDB: per-module constants of the 44 units that include this header).
const float kCollectionBoxSize = 200.0f;    ///< Width of one stream collection cell.
const float kFocusBoxRadius = 5.0f;         ///< Half width of the box a focus looks for its collection in.
const float kStallBoxRadius = 25.0f;        ///< Half width of the box a stalled focus must stay in.
const float kFocusBoxHeight = 1000.0f;      ///< Half height of the focus box.
const float kStallBoxHeight = 1000.0f;      ///< Half height of the stall box.

const unsigned int kMaxGameOctreeEntries = 512; ///< Octree infos (collection cells) the world may have.
const int kMaxHighFocusEntries = 9;             ///< High LOD collections one focus may want.
const int kMaxLowFocusEntries = 25;             ///< Low LOD collections one focus may want.

/// One collection a stream focus wants (a focus LOD entry): its offset, low and high LOD collection
/// IDs, LOD, position, octree info index and distance from the focus.
struct tFocusLOD
{
    unsigned __int64 mOffset;
    unsigned __int64 mLowID;
    unsigned __int64 mHighID;
    unsigned char mLOD;
    rw::math::vpu::Vector3 mPos;
    unsigned int mInfoIndex;
    float mDist;

    /// Orders entries by octree info index (equal indices compare true as well, as the binary does).
    // 0x8287FA58
    bool operator<(const tFocusLOD &b) const
    {
        return mInfoIndex < b.mInfoIndex || mInfoIndex == b.mInfoIndex;
    }
};

bool FocusLODDistanceCompare(const tFocusLOD &a, const tFocusLOD &b);

/// One streamed collection in cAssetStreamSystem's octree (160 bytes, hash map by asset ID): its bounding
/// and geometry boxes, the low and high LOD asset IDs, proxy ID and offsets, position and box index, and
/// the tick, loaded and activation counters of both LODs.
struct tOctreeInfo
{
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> mBBox;
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> mGeoBBox;
    unsigned __int64 mLowID;
    unsigned __int64 mHighID;
    unsigned __int64 mProxyID;
    unsigned __int64 mLowOffset;
    unsigned __int64 mHighOffset;
    rw::math::vpu::Vector3 mPos;
    int mBBoxIndex;
    int mHighTicks;
    int mLowTicks;
    unsigned char mHighLoadedCount;
    unsigned char mLowLoadedCount;
    unsigned char mHighActivated;
    unsigned char mLowActivated;
    unsigned char mHighActivation;
    unsigned char mLowActivation;
};

/// A stream focus of cAssetStreamSystem (3360 bytes): position, lock, dirty, stall, bounding box and
/// reduce flags, the current high LOD collection, its status and the high and low LOD entries that
/// FindCollections fills.
struct tStreamFocusInfo
{
    /// Load status of a focus (64 bytes): position, low and high LOD counts and loaded counts, stall count
    /// and tick info.
    struct tFocusStatus
    {
        /// Ticks of a focus's loads (16 bytes): load, load all high, load closest high, last update.
        struct tFocusTickInfo
        {
            unsigned int mLoadTicks;
            unsigned int mLoadAllHighTicks;
            unsigned int mLoadClosestHighTicks;
            unsigned int mLastUpdateTick;
        };

        rw::math::vpu::Vector3 mPos;
        int mLowCount;
        int mLowLoaded;
        int mHighCount;
        int mHighLoaded;
        int mStalled;
        tStreamFocusInfo::tFocusStatus::tFocusTickInfo mLoadInfo;
    };

    /// Up to 25 collections (tFocusLOD) of one LOD for a focus (1616 bytes).
    struct tFocusEntries
    {
        unsigned int mNumEntries;
        tFocusLOD mEntries[25];
    };

    rw::math::vpu::Vector3 mPos;
    unsigned int mLocked;
    unsigned int mDirty;
    unsigned int mStalled;
    unsigned int mUseBoundingBox;
    unsigned int mReduceStreamFocus;
    assman::cAssetID mCurrentHighID;
    unsigned int mCollectionIndex;
    unsigned int mLocalTick;
    tStreamFocusInfo::tFocusStatus mStatus;
    tStreamFocusInfo::tFocusEntries mEntries[2];
};

/// A stream focus in cAssetStreamSystem's intrusive list (mStreamFocusList), with its mutex.
struct tStreamFocus : public tStreamFocusInfo, public eastl::intrusive_list_node
{
    EA::Thread::Mutex mMutex;
};

/// Base of the asset stream system's collection request callbacks: keeps the stream system that issued
/// the request. A request completing on the base class is an error.
class cCollectionRequestCallback : public assman::cAssetRequestCallback
{
    cAssetStreamSystem *mAssetStreamSystem;

public:
    // 0x8287FA88
    cCollectionRequestCallback(cAssetStreamSystem *assetStreamSystem)
    : mAssetStreamSystem(assetStreamSystem)
    {
    }

    // 0x8287FAA8
    virtual ~cCollectionRequestCallback()
    {
    }

    // 0x8287FAC0
    cAssetStreamSystem *GetAssetStreamSystem() const
    {
        return mAssetStreamSystem;
    }

    // 0x8287FAD0: one line, as the assert reports line 137.
#line 137
    virtual void OnComplete(assman::cAssetID assetID) { XCORE_ASSERT(0); }
#line 186
};

/// Completes a deferred presentation arena registration.
class cDeferPresArenaRegCallback : public cCollectionRequestCallback
{
public:
    // 0x8287FF08
    cDeferPresArenaRegCallback(cAssetStreamSystem *assetStreamSystem)
    : cCollectionRequestCallback(assetStreamSystem)
    {
    }

    // 0x8287FF28
    virtual ~cDeferPresArenaRegCallback()
    {
    }

    virtual void OnComplete(assman::cAssetID assetID);
};

/// Reports a requested collection load to the stream system.
class cLoadCollectionRequestCallback : public cCollectionRequestCallback
{
public:
    // 0x8287FB78
    cLoadCollectionRequestCallback(cAssetStreamSystem *assetStreamSystem)
    : cCollectionRequestCallback(assetStreamSystem)
    {
    }

    // 0x8287FB98
    virtual ~cLoadCollectionRequestCallback()
    {
    }

    virtual void OnComplete(assman::cAssetID assetID);
};

/// Reports a requested collection unload to the stream system.
class cUnloadCollectionRequestCallback : public cCollectionRequestCallback
{
public:
    // 0x8287FC10
    cUnloadCollectionRequestCallback(cAssetStreamSystem *assetStreamSystem)
    : cCollectionRequestCallback(assetStreamSystem)
    {
    }

    // 0x8287FC30
    virtual ~cUnloadCollectionRequestCallback()
    {
    }

    virtual void OnComplete(assman::cAssetID assetID);
};

/// Streams the world's collections: reads the world (and proxy world) stream file's octree of
/// collections, keeps the stream foci, and queues high and low LOD loads and unloads around them
/// through cAssetStreamManager; also parses the stream XML collection maps (Sk8::XmlParser).
class cAssetStreamSystem : public Sk8::XmlParser
{
    // The request callbacks queue finished loads and unloads (OnLoadComplete/OnUnloadComplete, private).
    friend class cLoadCollectionRequestCallback;
    friend class cUnloadCollectionRequestCallback;

public:
    /// mLoading states.
    enum
    {
        kLoading_Complete = 0,
        kLoading_DisableStreamManager = 1,
        kLoading_LoadHighCollections = 2,
    };

    /// A queued load or unload of one collection: high and low LOD IDs, file offset, LOD, load flag
    /// and distance.
    struct tRequest
    {
        assman::cAssetID mHighID;
        assman::cAssetID mLowID;
        unsigned __int64 mOffset;
        int mLOD;
        int mLoad;
        float mDist;

        // 0x82880008
        tRequest(assman::cAssetID highID, assman::cAssetID lowID, int lod, int load, float dist, unsigned __int64 offset)
        : mHighID(highID)
        , mLowID(lowID)
        , mOffset(offset)
        , mLOD(lod)
        , mLoad(load)
        , mDist(dist)
        {
        }

        // 0x8287FFC0
        tRequest()
        : mHighID(assman::kInvalidCollectionID)
        , mLowID(assman::kInvalidCollectionID)
        , mOffset(0)
        , mLOD(0)
        , mLoad(0)
        , mDist(0.0f)
        {
        }
    };

    /// A collection's position on the minimap.
    struct tMinimapPosition
    {
        float mX;
        float mY;

        // 0x82880030
        tMinimapPosition(float x, float y)
        : mX(x)
        , mY(y)
        {
        }
    };

    /// A proxy collection: its octree info and whether it is activated.
    struct tProxyInfo
    {
        tOctreeInfo *mOctreeInfo;
        unsigned char mActivated;

        // 0x82880040
        tProxyInfo()
        : mOctreeInfo(NULL)
        , mActivated(0)
        {
        }
    };

    typedef eastl::intrusive_list<tStreamFocus> StreamFocusList;
    typedef eastl::vector<cAssetStreamSystem::tRequest,eastl::allocator> RequestVector;
    typedef eastl::fixed_hash_map<assman::cAssetID,tOctreeInfo *,512,256,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator> CollectionOctreeMap;
    typedef eastl::fixed_hash_map<assman::cAssetID,cAssetStreamSystem::tMinimapPosition,512,128,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator> MinimapMap;
    typedef eastl::fixed_hash_map<assman::cAssetID,cAssetStreamSystem::tProxyInfo,512,256,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator> ProxyMap;
    typedef eastl::fixed_hash_map<assman::cAssetID,unsigned char,64,96,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator> ActiveProxyMap;
    typedef eastl::fixed_vector<assman::cAssetID,32,0,eastl::allocator> CompleteVector;

    /// One collection of the stream XML: its ID, high and low LOD collection IDs and name.
    struct tXMLCollection
    {
        assman::cAssetID mCollectionID;
        assman::cAssetID mHighCollectionID[9];
        assman::cAssetID mLowCollectionID[25];
        int mHighCount;
        int mLowCount;
        char mCollectionName[32];
    };

    typedef eastl::vector<cAssetStreamSystem::tXMLCollection,eastl::allocator> XMLCollection;

    /// What the XML parser is reading.
    enum eMode
    {
        MODE_NONE = 0,
        MODE_CENTER = 1,
        MODE_COLLECTION = 2,
    };

    typedef eastl::fixed_hash_map<assman::cAssetID,cAssetStreamSystem::tXMLCollection,512,256,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator> XMLCollectionMap;

private:
    EA::Thread::AtomicInt<unsigned int> mLoading;
    cAssetStreamManager *mAssetStreamManager;
    assman::cAssetManager *mAssetManager;
    assman::cAssetStreamer *mAssetStreamer;
    xcore::FileLoader *mFileLoader;
    rw::collision::Octree *mOctree;
    assman::cHashedID mWorldStreamID;
    assman::cHashedID mProxyWorldStreamID;
    eastl::intrusive_list<tStreamFocus> mStreamFocusList;
    eastl::vector<cAssetStreamSystem::tRequest,eastl::allocator> mRequestVector[4];
    unsigned int mProxyActive;
    eastl::fixed_hash_map<assman::cAssetID,cAssetStreamSystem::tProxyInfo,512,256,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator> mProxyMap;
    eastl::fixed_hash_map<assman::cAssetID,unsigned char,64,96,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator> mActiveProxyMap;
    eastl::fixed_hash_map<assman::cAssetID,tOctreeInfo *,512,256,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator> mCollectionOctreeMap;
    eastl::fixed_hash_map<assman::cAssetID,cAssetStreamSystem::tMinimapPosition,512,128,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator> mMinimapMap;
    eastl::fixed_vector<assman::cAssetID,32,0,eastl::allocator> mLoadCompleteVector;
    eastl::fixed_vector<assman::cAssetID,32,0,eastl::allocator> mUnloadCompleteVector;
    EA::Thread::Mutex mCollectionLoadedMutex;
    EA::Thread::Mutex mRequestMutex;
    EA::Thread::Mutex mFocusListMutex;
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> mWorldBBox;
    unsigned int mProxyDirty;
    rw::math::vpu::Vector3 mProxyPos;
    EA::Thread::AtomicInt<unsigned __int64> mActiveCollectionID;
    assman::cAssetID mDeferActiveCollectionID;
    unsigned int mNumOctreeInfo;
    eastl::vector<tOctreeInfo,eastl::allocator> mOctreeInfoVector;
    EA::Thread::AtomicInt<unsigned int> mDeferState;
    eastl::vector<assman::cAssetID,eastl::allocator> mDeferArenaActivateVector;
    cLoadCollectionRequestCallback mLoadCollectionCallback;
    cUnloadCollectionRequestCallback mUnloadCollectionCallback;
    cDeferPresArenaRegCallback mDeferPresArenaRegCallback;
    bool mLimitMemory;
    bool mEnableMemoryLimiting;
    unsigned int mLoadDelay;
    EA::Thread::Mutex mXMLCollectionMapMutex;
    EA::Thread::AtomicInt<unsigned int> mLockStreamManagerUpdate;
    EA::Thread::AtomicInt<unsigned int> mLockProxyUpdate;
    cAssetStreamSystem::eMode mMode;
    char mCollectionName[32];
    eastl::fixed_hash_map<assman::cAssetID,cAssetStreamSystem::tXMLCollection,512,256,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator> mXMLCollectionMap;
    cAssetStreamSystem::tXMLCollection mXMLCollection;
    eastl::vector<cAssetStreamSystem::tXMLCollection,eastl::allocator> *mXMLCollections;

public:
    cAssetStreamSystem(assman::cAssetManager *manager, assman::cAssetStreamer *assetStreamer, xcore::FileLoader *fileLoader);

    virtual ~cAssetStreamSystem();

    // 0x828AF198
    virtual void CollectionLoaded(assman::cAssetID collectionID)
    {
    }

    // 0x828AF1A0
    virtual void CollectionUnloaded(assman::cAssetID collectionID)
    {
    }

    void UpdateAssetStreamManager();

    void UpdateAssetStreamSystem();

    void DrawStreamBoxes();

    void LoadWorldStreamFile(const char *filename);

    void UnloadWorldStreamFile();

    void LoadProxyWorldStreamFile(const char *filename);

    void UnloadProxyWorldStreamFile();

    void InitProxyStreamCollections();

    void PurgeProxyStreamCollections();

    // 0x8287FFA0
    cAssetStreamManager *GetAssetStreamManager() const
    {
        return mAssetStreamManager;
    }

    // 0x8287FFB0
    assman::cAssetStreamer *GetAssetStreamer() const
    {
        return mAssetStreamer;
    }

    bool GetMinimapAssetPosition(assman::cAssetID assetID, float &x, float &y);

    rw::math::vpu::Vector3 GetCollectionPos(assman::cAssetID collectionID);

    tStreamFocus *AddStreamFocus(const rw::math::vpu::Vector3 &pos, bool locked);

    void RemStreamFocus(tStreamFocus *focus);

    void MoveStreamFocus(tStreamFocus *focus, const rw::math::vpu::Vector3 &pos);

    void ReduceStreamFocus(tStreamFocus *focus);

    void RestoreStreamFocus(tStreamFocus *focus);

    void GetStreamFocus(const tStreamFocus *focus, rw::math::vpu::Vector3 &pos) const;

    bool GetStreamFocusCell(tStreamFocus *focus, int &x, int &z);

    bool GetStreamFocusCenter(tStreamFocus *focus, rw::math::vpu::Vector3 &pos);

    void GetStreamFocusHiLodAABBox(tStreamFocus *focus, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &aabbox);

    bool IsStreamFocusLoaded(tStreamFocus *focus);

    bool IsStreamFocusDirty(tStreamFocus *focus);

    /// The focus's load ticks, read under its mutex.
    // 0x82888C70
    unsigned int GetStreamFocusLoadTicks(tStreamFocus *focus) const
    {
        EA::Thread::AutoMutex lock(focus->mMutex);
        return focus->mStatus.mLoadInfo.mLoadTicks;
    }

    /// The focus's load tick info, copied under its mutex.
    // 0x82888CE0
    tStreamFocusInfo::tFocusStatus::tFocusTickInfo GetStreamFocusLoadInfo(tStreamFocus *focus) const
    {
        EA::Thread::AutoMutex lock(focus->mMutex);
        return focus->mStatus.mLoadInfo;
    }

    unsigned int StreamFocusRequiresLoading(const tStreamFocus *focus, const rw::math::vpu::Vector3 &pos);

    // 0x828BD748
    const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &GetWorldBBox() const
    {
        return mWorldBBox;
    }

    // 0x830A2B78
    bool GetLimitMemory() const
    {
        return mLimitMemory;
    }

    // 0x82BE97E0
    void SetMemoryLimiting(bool enableMemoryLimiting)
    {
        mEnableMemoryLimiting = enableMemoryLimiting;
    }

    /// Moves the proxy position; the proxies are updated when it changed.
    // 0x82888D58
    void SetProxyPos(const rw::math::vpu::Vector3 &pos)
    {
        if (mProxyPos != pos)
        {
            mProxyDirty = 1;
            mProxyPos = pos;
        }
    }

    // 0x82BF2DD0
    void QueueCollectionLoads()
    {
        mLoading = kLoading_DisableStreamManager;
    }

    // 0x82BF2E00
    void EnableCollectionLoads()
    {
        UpdateAssetStreamSystem();
        mLoading = kLoading_LoadHighCollections;
    }

    // 0x82BF2E60
    void CompleteCollectionLoads()
    {
        mLoading = kLoading_Complete;
    }

    void RefreshWorldLoad();

private:
    void UpdateProxy(tOctreeInfo *octreeInfo);

    void UpdateProxyMap();

    void ActivateProxy(assman::cAssetID proxyID);

    void DeactivateProxy(assman::cAssetID proxyID);

public:
    void UpLowActivation(assman::cAssetID collectionID);

    void DownLowActivation(assman::cAssetID collectionID);

    void UpHighActivation(assman::cAssetID collectionID);

    void DownHighActivation(assman::cAssetID collectionID);

protected:
    bool PendingRequests();

private:
    void OnLoadComplete(assman::cAssetID collectionID);

    void OnUnloadComplete(assman::cAssetID collectionID);

    void LoadComplete(assman::cAssetID collectionID, bool deferred);

    void UnloadComplete(assman::cAssetID collectionID);

    assman::cHashedID LoadStreamFile(const char *filename);

    void UnloadStreamFile(assman::cHashedID streamID);

    void AddHighLoadRequest(assman::cAssetID highID, assman::cAssetID lowID, float dist, unsigned __int64 offset);

    void AddLowLoadRequest(assman::cAssetID highID, assman::cAssetID lowID, float dist, unsigned __int64 offset);

    void AddHighUnloadRequest(assman::cAssetID highID, assman::cAssetID lowID);

    void AddLowUnloadRequest(assman::cAssetID highID, assman::cAssetID lowID);

    void ProcessEntries(tStreamFocus *focus, tStreamFocusInfo::tFocusEntries &focusEntries, tStreamFocusInfo::tFocusEntries &newEntries);

    void FindCollections(tStreamFocusInfo *focus, tStreamFocusInfo::tFocusEntries &highEntries, tStreamFocusInfo::tFocusEntries &lowEntries);

    void CalcStreamLoadTicks(const tStreamFocusInfo::tFocusEntries &highEntries, const tStreamFocusInfo::tFocusEntries &lowEntries, unsigned int &out_totalticks, unsigned int &out_highticks, unsigned int &out_closesthighticks);

public:
    /// Marks the deferred arena activation finished (mDeferState 1).
    // 0x82888DC8
    void DeferArenaActivateComplete()
    {
        mDeferState = 1;
    }

    void ParseStreamXML(char *xmlData, eastl::vector<cAssetStreamSystem::tXMLCollection,eastl::allocator> *xmlCollections);

private:
    // 0x828AF1A8
    virtual void StartDocument()
    {
        mMode = MODE_NONE;
    }

    // 0x828AF1C8
    virtual void EndDocument()
    {
    }

    virtual void StartElement(const char *name, unsigned int namelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount);

    virtual void EndElement(const char *name, unsigned int namelen);

    // 0x828AF1D0
    virtual void Cdata(const char *data, unsigned int datalen)
    {
    }

    // 0x828AF1D8
    virtual unsigned int GetErrorCount() const
    {
        return 0;
    }

    virtual void Characters(const char *characters, unsigned int charLen);

    void StartCollectionMap();

    void EndCollectionMap();

    void AddHighLODMap(const char *name);

    void AddLowLODMap(const char *name);

    const char *GetCollectionName(const char *src, const char *srcEnd, char *dst, char *dstEnd);
};

/// Reports a high LOD collection load to the stream system.
class cHighCollectionLoadedCallback : public cCollectionRequestCallback
{
public:
    // 0x8287FDD8
    cHighCollectionLoadedCallback(cAssetStreamSystem *assetStreamSystem)
    : cCollectionRequestCallback(assetStreamSystem)
    {
    }

    // 0x8287FDF8
    virtual ~cHighCollectionLoadedCallback()
    {
    }

    virtual void OnComplete(assman::cAssetID assetID);
};

/// Reports a high LOD collection unload to the stream system.
class cHighCollectionUnloadedCallback : public cCollectionRequestCallback
{
public:
    // 0x8287FE70
    cHighCollectionUnloadedCallback(cAssetStreamSystem *assetStreamSystem)
    : cCollectionRequestCallback(assetStreamSystem)
    {
    }

    // 0x8287FE90
    virtual ~cHighCollectionUnloadedCallback()
    {
    }

    virtual void OnComplete(assman::cAssetID assetID);
};

/// Reports a low LOD collection load to the stream system.
class cLowCollectionLoadedCallback : public cCollectionRequestCallback
{
public:
    // 0x8287FCA8
    cLowCollectionLoadedCallback(cAssetStreamSystem *assetStreamSystem)
    : cCollectionRequestCallback(assetStreamSystem)
    {
    }

    // 0x8287FCC8
    virtual ~cLowCollectionLoadedCallback()
    {
    }

    virtual void OnComplete(assman::cAssetID assetID);
};

/// Reports a low LOD collection unload to the stream system.
class cLowCollectionUnloadedCallback : public cCollectionRequestCallback
{
public:
    // 0x8287FD40
    cLowCollectionUnloadedCallback(cAssetStreamSystem *assetStreamSystem)
    : cCollectionRequestCallback(assetStreamSystem)
    {
    }

    // 0x8287FD60
    virtual ~cLowCollectionUnloadedCallback()
    {
    }

    virtual void OnComplete(assman::cAssetID assetID);
};

#endif // ASSETS_ASSETSTREAMSYSTEM_H

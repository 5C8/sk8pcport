// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Game streams (the archive files collections stream from) and the manager that loads them and the parent collections.
#ifndef ASSETS_ASSETSTREAMMANAGER_H
#define ASSETS_ASSETSTREAMMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/array.h"
#include "EASTL/fixed_hash_map.h"
#include "EASTL/intrusive_list.h"
#include "EASTL/vector.h"
#include "assman/assetloader.h"
#include "assman/assetutils.h"
#include "eathread/eathread_mutex.h"
#include "generated/eventsys/messages/cmsgassetprescollection.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/fileloader.h"
#include "assets/assetstreamer.h"
#line 21

namespace assman {

class cAssetStreamer;

} // namespace assman

class cAssetStreamManager;
class cCollection;

// The asserting inline members below are put on the lines the binary's asserts pass with #line
// (the original header declared these classes in a different order).

/// Load progress of a game stream: map, then table of contents; unloading.
enum eGameStreamState
{
    kGameStreamState_Idle = 0,
    kGameStreamState_Load = 1,
    kGameStreamState_LoadingMap = 2,
    kGameStreamState_LoadingTOC = 3,
    kGameStreamState_Loaded = 4,
    kGameStreamState_Unload = 5,
    kGameStreamState_Unloading = 6,
    kGameStreamState_Unloaded = 7,
};

/// One collection listed in a game stream's table of contents.
struct tCollectionInfo
{
    unsigned __int64 mID;
};

/// Base of the stream manager's parent collection callbacks; the base OnComplete must never run.
class cParentCollectionRequestCallback : public assman::cAssetRequestCallback
{
    cAssetStreamManager *mAssetStreamManager;

public:
    cParentCollectionRequestCallback(cAssetStreamManager *assetStreamManager)
    : mAssetStreamManager(assetStreamManager)
    {
    }

    virtual ~cParentCollectionRequestCallback()
    {
    }

    cAssetStreamManager *GetAssetStreamManager() const
    {
        return mAssetStreamManager;
    }

#line 36
    virtual void OnComplete(assman::cAssetID assetID) { XCORE_ASSERT(0); }
};

/// Parent collection callbacks: report a parent collection's load or unload to the stream manager.
class cLoadParentCollectionRequestCallback : public cParentCollectionRequestCallback
{
public:
    cLoadParentCollectionRequestCallback(cAssetStreamManager *assetStreamManager)
    : cParentCollectionRequestCallback(assetStreamManager)
    {
    }

    virtual ~cLoadParentCollectionRequestCallback()
    {
    }

    virtual void OnComplete(assman::cAssetID assetID);
};

class cUnloadParentCollectionRequestCallback : public cParentCollectionRequestCallback
{
public:
    cUnloadParentCollectionRequestCallback(cAssetStreamManager *assetStreamManager)
    : cParentCollectionRequestCallback(assetStreamManager)
    {
    }

    virtual ~cUnloadParentCollectionRequestCallback()
    {
    }

    virtual void OnComplete(assman::cAssetID assetID);
};

class cParentCollectionLoadedCallback : public cParentCollectionRequestCallback
{
public:
    cParentCollectionLoadedCallback(cAssetStreamManager *assetStreamManager)
    : cParentCollectionRequestCallback(assetStreamManager)
    {
    }

    virtual ~cParentCollectionLoadedCallback()
    {
    }

    virtual void OnComplete(assman::cAssetID assetID);
};

class cParentCollectionUnloadedCallback : public cParentCollectionRequestCallback
{
public:
    cParentCollectionUnloadedCallback(cAssetStreamManager *assetStreamManager)
    : cParentCollectionRequestCallback(assetStreamManager)
    {
    }

    virtual ~cParentCollectionUnloadedCallback()
    {
    }

    virtual void OnComplete(assman::cAssetID assetID);
};

/// One game stream: an archive file whose map and table of contents (collections, asset IDs) are
/// loaded so its collections can be streamed. The manager keeps a fixed pool of them.
class cGameStream : public eastl::intrusive_list_node
{
    // The manager allocates, starts, updates and frees its streams.
    friend class cAssetStreamManager;

    cAssetStreamManager *mAssetStreamManager;
    assman::cAssetStreamer *mAssetStreamer;
    assman::cHashedID mStreamID;
    xcore::FileLoader *mFileLoader;
    xcore::ASyncLoadOp *mASyncOp;
    eGameStreamState mState;
    char mFilename[256];
    bool mUnload;
    bool mCollectionsLoaded;
    bool mAssetInfoLoaded;
    unsigned __int64 mMapStamp;
    unsigned int mNumCollections;
    eastl::vector<tCollectionInfo,eastl::allocator> mCollectionVector;
    unsigned int mNumAssets;
    eastl::vector<assman::cAssetID,eastl::allocator> mAssetIDVector;

public:
    cGameStream()
    {
        Clear();
    }

#line 91
    ~cGameStream() { XCORE_ASSERT(mASyncOp == NULL); }

private:
    void Init(cAssetStreamManager *assetStreamManager, xcore::FileLoader *fileLoader);

    // Returns the stream to its idle state for reuse; mStreamID and the vectors are kept.
    void Clear()
    {
        mState = kGameStreamState_Idle;
        mASyncOp = NULL;
        mAssetStreamManager = NULL;
        mAssetStreamer = NULL;
        mFileLoader = NULL;
        mUnload = false;
        mCollectionsLoaded = false;
        mAssetInfoLoaded = false;
        mNumCollections = 0;
        mNumAssets = 0;
        mMapStamp = 0;
    }

    void Update();

    assman::cHashedID Load(const char *filename);

    bool IsLoaded() const
    {
        return mState == kGameStreamState_Loaded;
    }

    bool IsUnloaded() const
    {
        return mState == kGameStreamState_Unloaded;
    }

#line 103
    void Unload() { XCORE_ASSERT(mUnload == false); mUnload = true; }

    unsigned __int64 GetMapStamp() const
    {
        return mMapStamp;
    }

    eastl::vector<tCollectionInfo,eastl::allocator> &GetCollectionVector()
    {
        return mCollectionVector;
    }
};

/// Loads and unloads game streams, routes collection requests to the asset streamer, tracks parent
/// collections and sends the presentation collection message.
class cAssetStreamManager
{
    typedef eastl::array<cGameStream,3> GameStreamArray;
    typedef eastl::vector<cGameStream *,eastl::allocator> GameStreamVector;
    typedef eastl::fixed_hash_map<assman::cHashedID,cGameStream *,16,8,0,eastl::hash<assman::cHashedID>,eastl::equal_to<assman::cHashedID>,0,eastl::allocator> GameStreamMap;
    typedef eastl::intrusive_list<cGameStream> GameStreamList;
    typedef eastl::fixed_hash_map<assman::cAssetID,assman::cAssetID,1024,256,1,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator> cParentCollectionMap;
    typedef eastl::fixed_hash_map<assman::cAssetID,unsigned int,16,32,1,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator> cParentCollectionCountMap;
    assman::cAssetStreamer *mAssetStreamer;
    xcore::FileLoader *mFileLoader;
    cMsgAssetPresCollection mPresCollectionMsg;
    eastl::array<cGameStream,3> mGameStreamArray;
    eastl::vector<cGameStream *,eastl::allocator> mFreeGameStreamVector;
    eastl::fixed_hash_map<assman::cHashedID,cGameStream *,16,8,0,eastl::hash<assman::cHashedID>,eastl::equal_to<assman::cHashedID>,0,eastl::allocator> mGameStreamMap;
    eastl::intrusive_list<cGameStream> mActiveGameStreamList;
    eastl::fixed_hash_map<assman::cAssetID,assman::cAssetID,1024,256,1,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator> mParentCollectionMap;
    EA::Thread::Mutex mFreeGameStreamVectorMutex;
    EA::Thread::Mutex mGameStreamMapMutex;
    EA::Thread::Mutex mActiveGameStreamListMutex;
    EA::Thread::Mutex mParentCollectionMapMutex;
    cLoadParentCollectionRequestCallback mLoadParentCollectionCallback;
    cUnloadParentCollectionRequestCallback mUnloadParentCollectionCallback;
    eastl::fixed_hash_map<assman::cAssetID,unsigned int,16,32,1,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator> mParentCollectionCountMap;

public:
    cAssetStreamManager(assman::cAssetStreamer *assetStreamer, xcore::FileLoader *fileLoader);

    ~cAssetStreamManager();

    void Init();

    void Update();

    assman::cHashedID LoadStream(const char *filename);

    void UnloadStream(assman::cHashedID streamID);

    bool IsStreamLoaded(assman::cHashedID streamID);

    bool IsStreamUnloaded(assman::cHashedID streamID);

    unsigned __int64 GetMapStamp(assman::cHashedID streamID);

    void AddParent(assman::cAssetID collectionID, assman::cAssetID parentID);

    void RemParent(assman::cAssetID collectionID);

    void LoadCollection(assman::cAssetID collectionID, assman::cAssetRequestCallback *callback);

    void UnloadCollection(assman::cAssetID collectionID, assman::cAssetRequestCallback *callback);

    unsigned __int64 GetStreamOffset(assman::cAssetID collectionID);

    unsigned int GetStreamSize(assman::cAssetID collectionID);

    cCollection *UpCollectionLoadedCount(assman::cAssetID collectionID);

    void DownCollectionLoadedCount(assman::cAssetID collectionID);

    void NotifyCollectionReg(assman::cAssetID id, int lod, bool deferred, assman::cAssetRequestCallback *simcallback, assman::cAssetRequestCallback *prescallback);

    void NotifyCollectionDReg(assman::cAssetID id, int lod, assman::cAssetRequestCallback *simcallback, assman::cAssetRequestCallback *prescallback);

    assman::cAssetStreamer *GetAssetStreamer() const
    {
        return mAssetStreamer;
    }

    eastl::vector<tCollectionInfo,eastl::allocator> &GetCollectionVector(assman::cHashedID streamID);

    void OnLoadParentComplete(assman::cAssetID collectionID);

    void OnUnloadParentComplete(assman::cAssetID collectionID);

    void SetPresCollectionMsg(assman::cAssetID collectionID, int activate, int lod, bool deferred, assman::cAssetRequestCallback *prescallback);

    void SendPresCollectionMsg();

private:
    cGameStream *AllocGameStream();

    void FreeGameStream(cGameStream *stream);

    void ClearPresCollectionMsg();
};

#endif // ASSETS_ASSETSTREAMMANAGER_H

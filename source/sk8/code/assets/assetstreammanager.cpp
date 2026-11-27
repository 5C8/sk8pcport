// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The asset stream manager: game streams (map and table of contents loading), collection parents and requests.
#include "assetstreammanager.h"

#include "assetstreamer.h"
#include "gameassets.h"
#include "assman/assetmanager.h"
#include "assmanex/assetstream.h"
#include "generated/eventsys/messages/cmsgassetsimcallback.h"
#include "generated/eventsys/messages/cmsgassetsimdregcollection.h"
#include "generated/eventsys/messages/cmsgassetsimregcollection.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/simpres/simthreadbroadcaster.h"
#include "main/sk8appman.h"
#include "scaffold/singletons/thexallocator.h"
#include "xcore/impl/fileloader.h"

#include <stdio.h>
#include <string.h>

namespace {

/// Game streams the manager has (the size of mGameStreamArray).
enum { kNumGameStreams = 3 };

} // namespace

/**
  \brief Creates the manager with its pool of game streams, all free.
  \param assetStreamer  Streamer the collections are loaded through.
  \param fileLoader     Loader the stream map files are read with.
*/
// 0x828AF1E8
#line 12
cAssetStreamManager::cAssetStreamManager(assman::cAssetStreamer *assetStreamer, xcore::FileLoader *fileLoader)
: mPresCollectionMsg(assman::kInvalidCollectionID, assman::kInvalidCollectionID, assman::kInvalidCollectionID, -1, -1, -1, NULL, NULL, NULL, false),
  mFreeGameStreamVectorMutex(NULL, true),
  mGameStreamMapMutex(NULL, true),
  mActiveGameStreamListMutex(NULL, true),
  mParentCollectionMapMutex(NULL, true),
  mLoadParentCollectionCallback(this),
  mUnloadParentCollectionCallback(this)
{
    mAssetStreamer = assetStreamer;
    mFileLoader = fileLoader;

    mFreeGameStreamVector.resize(kNumGameStreams);
    for (int i = 0; i < kNumGameStreams; ++i)
    {
        mGameStreamArray[i].Clear();
        mFreeGameStreamVector.at(i) = &mGameStreamArray[i];
    }

    ClearPresCollectionMsg();
}

/// Destroys the manager; every stream must have been unloaded.
// 0x828AB0F0
#line 30
cAssetStreamManager::~cAssetStreamManager()
{
    XCORE_ASSERT(mActiveGameStreamList.begin() == mActiveGameStreamList.end());
}

/**
  \brief The collections listed in a loaded stream's map (the stream must be known).
  \param streamID  The stream.
  \return          Its collection list.
*/
// 0x828A0D48
#line 35
eastl::vector<tCollectionInfo,eastl::allocator> &cAssetStreamManager::GetCollectionVector(assman::cHashedID streamID)
{
    EA::Thread::AutoMutex lock(mGameStreamMapMutex);
    GameStreamMap::iterator ic = mGameStreamMap.find(streamID);

    XCORE_ASSERT(ic != mGameStreamMap.end());
    return ic->second->GetCollectionVector();
}

/**
  \brief Starts loading a game stream: its map of collections, then its table of contents.
  \param filename  Stream file name, without extension.
  \return          The stream ID.
*/
// 0x828AB1D0
#line 46
assman::cHashedID cAssetStreamManager::LoadStream(const char *filename)
{
    cGameStream *stream = AllocGameStream();
    assman::cHashedID streamID = stream->Load(filename);

    EA::Thread::AutoMutex mapLock(mGameStreamMapMutex);
    mGameStreamMap.insert(GameStreamMap::value_type(streamID, stream));

    EA::Thread::AutoMutex listLock(mActiveGameStreamListMutex);
    mActiveGameStreamList.push_back(*stream);
    return streamID;
}

/**
  \brief Starts unloading a game stream (the stream must be known); Update frees it once it is unloaded.
  \param streamID  The stream.
*/
// 0x828A0DF8
#line 60
void cAssetStreamManager::UnloadStream(assman::cHashedID streamID)
{
    EA::Thread::AutoMutex lock(mGameStreamMapMutex);
    GameStreamMap::iterator ic = mGameStreamMap.find(streamID);

    XCORE_ASSERT(ic != mGameStreamMap.end());
    cGameStream *stream = ic->second;
    mGameStreamMap.erase(ic);
    stream->Unload();
}

/**
  \brief Whether a game stream has its map and table of contents loaded (the stream must be known).
  \param streamID  The stream.
  \return          true once it is loaded.
*/
// 0x828A0F00
#line 73
bool cAssetStreamManager::IsStreamLoaded(assman::cHashedID streamID)
{
    EA::Thread::AutoMutex lock(mGameStreamMapMutex);
    GameStreamMap::iterator ic = mGameStreamMap.find(streamID);

    XCORE_ASSERT(ic != mGameStreamMap.end());
    return ic->second->IsLoaded();
}

/**
  \brief Whether a game stream is gone: no active stream has its ID.
  \param streamID  The stream.
  \return          true if it is unloaded (or was never loaded).
*/
// 0x828929D0
#line 84
bool cAssetStreamManager::IsStreamUnloaded(assman::cHashedID streamID)
{
    EA::Thread::AutoMutex lock(mActiveGameStreamListMutex);
    for (GameStreamList::iterator it = mActiveGameStreamList.begin(); it != mActiveGameStreamList.end(); ++it)
    {
        if (it->mStreamID == streamID)
            return false;
    }

    return true;
}

/**
  \brief The stamp of a game stream's collection map (the stream must be known).
  \param streamID  The stream.
  \return          The map stamp.
*/
// 0x828A0FC0
#line 98
unsigned __int64 cAssetStreamManager::GetMapStamp(assman::cHashedID streamID)
{
    EA::Thread::AutoMutex lock(mGameStreamMapMutex);
    GameStreamMap::iterator ic = mGameStreamMap.find(streamID);

    XCORE_ASSERT(ic != mGameStreamMap.end());
    return ic->second->GetMapStamp();
}

/**
  \brief Updates the asset streamer, then steps every active game stream on and frees the unloaded ones.
*/
// 0x828B3C78
#line 109
void cAssetStreamManager::Update()
{
    mAssetStreamer->Update();

    EA::Thread::AutoMutex lock(mActiveGameStreamListMutex);
    GameStreamList::iterator it = mActiveGameStreamList.begin();
    while (it != mActiveGameStreamList.end())
    {
        cGameStream *stream = &*it;
        stream->Update();
        if (stream->IsUnloaded())
        {
            it = mActiveGameStreamList.erase(it);
            FreeGameStream(stream);
        }
        else
        {
            ++it;
        }
    }
}

/**
  \brief Records a collection's parent: loading the collection loads the parent first.
  \param collectionID  The collection.
  \param parentID      Its parent collection.
*/
// 0x828A6A80
#line 131
void cAssetStreamManager::AddParent(assman::cAssetID collectionID, assman::cAssetID parentID)
{
    EA::Thread::AutoMutex lock(mParentCollectionMapMutex);
    mParentCollectionMap.insert(cParentCollectionMap::value_type(collectionID, parentID));
}

/**
  \brief Forgets a collection's parent.
  \param collectionID  The collection.
*/
// 0x828A1070
#line 137
void cAssetStreamManager::RemParent(assman::cAssetID collectionID)
{
    EA::Thread::AutoMutex lock(mParentCollectionMapMutex);
    mParentCollectionMap.erase(collectionID);
}

/**
  \brief Queues the load of a collection, after the load of its parent if it has one.
  \param collectionID  The collection.
  \param callback      Told when the collection is loaded (may be NULL).
*/
// 0x828A10E8
#line 143
void cAssetStreamManager::LoadCollection(assman::cAssetID collectionID, assman::cAssetRequestCallback *callback)
{
    assman::cAssetID parentID = assman::kInvalidCollectionID;

    XCORE_PRINT("Asset", "cAssetStreamManager::LoadCollection() 0x%I64x\n", collectionID);
    mParentCollectionMapMutex.Lock();
    cParentCollectionMap::iterator imap = mParentCollectionMap.find(collectionID);
    if (imap != mParentCollectionMap.end())
        parentID = imap->second;
    mParentCollectionMapMutex.Unlock();

    // The parent goes first; OnLoadParentComplete registers it when it is in.
    if (parentID != assman::kInvalidCollectionID)
        LoadCollection(parentID, &mLoadParentCollectionCallback);

    mAssetStreamer->LoadCollection(collectionID, callback);
}

/**
  \brief Queues the unload of a collection, then the unload of its parent if it has one.
  \param collectionID  The collection.
  \param callback      Told when the collection is unloaded (may be NULL).
*/
// 0x8289ADE8
#line 163
void cAssetStreamManager::UnloadCollection(assman::cAssetID collectionID, assman::cAssetRequestCallback *callback)
{
    mAssetStreamer->UnloadCollection(collectionID, callback);

    XCORE_PRINT("Asset", "cAssetStreamManager::UnloadCollection() 0x%I64x\n", collectionID);
    assman::cAssetID parentID = assman::kInvalidCollectionID;
    mParentCollectionMapMutex.Lock();
    cParentCollectionMap::iterator imap = mParentCollectionMap.find(collectionID);
    if (imap != mParentCollectionMap.end())
        parentID = imap->second;
    mParentCollectionMapMutex.Unlock();

    if (parentID != assman::kInvalidCollectionID)
        UnloadCollection(parentID, &mUnloadParentCollectionCallback);
}

/**
  \brief Offset of a collection in its stream.
  \param collectionID  The collection.
  \return              The offset.
*/
// 0x828A11F8
#line 186
unsigned __int64 cAssetStreamManager::GetStreamOffset(assman::cAssetID collectionID)
{
    return mAssetStreamer->GetStreamOffset(collectionID);
}

/**
  \brief Size of a collection in its stream.
  \param collectionID  The collection.
  \return              The size.
*/
// 0x828A1208
#line 191
unsigned int cAssetStreamManager::GetStreamSize(assman::cAssetID collectionID)
{
    return mAssetStreamer->GetStreamSize(collectionID);
}

/**
  \brief Adds a reference to a loaded collection.
  \param collectionID  The collection.
  \return              The collection, or NULL if it is not loaded.
*/
// 0x8289AF00
#line 196
cCollection *cAssetStreamManager::UpCollectionLoadedCount(assman::cAssetID collectionID)
{
    return mAssetStreamer->UpCollectionLoadedCount(collectionID);
}

/**
  \brief Drops a reference to a loaded collection.
  \param collectionID  The collection.
*/
// 0x8289AF10
#line 201
void cAssetStreamManager::DownCollectionLoadedCount(assman::cAssetID collectionID)
{
    mAssetStreamer->DownCollectionLoadedCount(collectionID);
}

/// Resets the pending presentation collection message: no collection at any level of detail.
// 0x82881D58
#line 206
void cAssetStreamManager::ClearPresCollectionMsg()
{
    mPresCollectionMsg.SetHighID(assman::kInvalidCollectionID);
    mPresCollectionMsg.SetHighState(-1);
    mPresCollectionMsg.SetHighCallback(NULL);

    mPresCollectionMsg.SetLowID(assman::kInvalidCollectionID);
    mPresCollectionMsg.SetLowState(-1);
    mPresCollectionMsg.SetLowCallback(NULL);

    mPresCollectionMsg.SetProxyID(assman::kInvalidCollectionID);
    mPresCollectionMsg.SetProxyState(-1);
    mPresCollectionMsg.SetProxyCallback(NULL);

    mPresCollectionMsg.SetDeferred(false);
}

/// Sends the pending presentation collection message to the presentation thread, then resets it.
// 0x8289AF20
#line 223
void cAssetStreamManager::SendPresCollectionMsg()
{
    Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(mPresCollectionMsg);
    ClearPresCollectionMsg();
}

/**
  \brief Fills one level of detail of the pending presentation collection message.
  \param collectionID  The collection.
  \param activate      State to send: 1 registers the collection, 0 deregisters it.
  \param lod           Level of detail: 0 high, 1 low, 2 proxy.
  \param deferred      Whether the registration is deferred (high level only).
  \param prescallback  Told on the presentation thread when it is done.
*/
// 0x82881DB0
#line 229
void cAssetStreamManager::SetPresCollectionMsg(assman::cAssetID collectionID, int activate, int lod, bool deferred, assman::cAssetRequestCallback *prescallback)
{
    switch (lod)
    {
    case 0:
        mPresCollectionMsg.SetHighID(collectionID);
        mPresCollectionMsg.SetHighState(activate);
        mPresCollectionMsg.SetHighCallback(prescallback);
        mPresCollectionMsg.SetDeferred(deferred);
        break;
    case 1:
        mPresCollectionMsg.SetLowID(collectionID);
        mPresCollectionMsg.SetLowState(activate);
        mPresCollectionMsg.SetLowCallback(prescallback);
        break;
    case 2:
        mPresCollectionMsg.SetProxyID(collectionID);
        mPresCollectionMsg.SetProxyState(activate);
        mPresCollectionMsg.SetProxyCallback(prescallback);
        break;
    default:
        XCORE_ASSERT(0);
        break;
    }
}

/**
  \brief Registers a loaded collection: tells the simulation thread (with its callback) and fills the
         presentation message (sent by SendPresCollectionMsg); each side holds a reference.
  \param id            The collection.
  \param lod           Level of detail (see SetPresCollectionMsg).
  \param deferred      Whether the presentation registration is deferred.
  \param simcallback   Told on the simulation thread.
  \param prescallback  Told on the presentation thread.
*/
// 0x8289AFD8
#line 255
void cAssetStreamManager::NotifyCollectionReg(assman::cAssetID id, int lod, bool deferred, assman::cAssetRequestCallback *simcallback, assman::cAssetRequestCallback *prescallback)
{
    // The simulation's reference.
    mAssetStreamer->UpCollectionLoadedCount(id);
    cMsgAssetSimRegCollection smsg(id);
    cMsgAssetSimCallback scmsg(id, simcallback);
    Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(smsg);
    Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(scmsg);

    // The presentation's reference.
    mAssetStreamer->UpCollectionLoadedCount(id);
    SetPresCollectionMsg(id, 1, lod, deferred, prescallback);
}

/**
  \brief Deregisters a collection: tells the simulation thread (with its callback) and fills the
         presentation message (sent by SendPresCollectionMsg).
  \param id            The collection.
  \param lod           Level of detail (see SetPresCollectionMsg).
  \param simcallback   Told on the simulation thread.
  \param prescallback  Told on the presentation thread.
*/
// 0x8289B130
#line 269
void cAssetStreamManager::NotifyCollectionDReg(assman::cAssetID id, int lod, assman::cAssetRequestCallback *simcallback, assman::cAssetRequestCallback *prescallback)
{
    cMsgAssetSimDRegCollection dsmsg(id);
    cMsgAssetSimCallback scmsg(id, simcallback);
    Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(dsmsg);
    Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(scmsg);

    SetPresCollectionMsg(id, 0, lod, false, prescallback);
}

/**
  \brief Makes a free stream ready for a load by the given manager.
  \param assetStreamManager  The manager.
  \param fileLoader          Loader the stream map files are read with.
*/
// 0x82881E78
#line 280
void cGameStream::Init(cAssetStreamManager *assetStreamManager, xcore::FileLoader *fileLoader)
{
    Clear();
    mAssetStreamManager = assetStreamManager;
    mAssetStreamer = assetStreamManager->GetAssetStreamer();
    mFileLoader = fileLoader;
}

/**
  \brief Takes a stream from the free pool (one must be free) and makes it ready for a load.
  \return  The stream.
*/
// 0x8288BA48
#line 289
cGameStream *cAssetStreamManager::AllocGameStream()
{
    EA::Thread::AutoMutex lock(mFreeGameStreamVectorMutex);

    XCORE_ASSERT(mFreeGameStreamVector.size() > 0);
    cGameStream *stream = mFreeGameStreamVector.back();
    mFreeGameStreamVector.pop_back();
    stream->Init(this, mFileLoader);
    return stream;
}

/**
  \brief A parent collection has loaded: the first time, registers it (both threads, at the high level
         of detail) with callbacks that only delete themselves; later loads only count it.
  \param collectionID  The parent collection.
*/
// 0x828A6B00
#line 303
void cAssetStreamManager::OnLoadParentComplete(assman::cAssetID collectionID)
{
    cParentCollectionCountMap::iterator pmap = mParentCollectionCountMap.find(collectionID);
    if (pmap == mParentCollectionCountMap.end())
    {
        mParentCollectionCountMap.insert(cParentCollectionCountMap::value_type(collectionID, 1));
        cParentCollectionLoadedCallback *simCallback = new (kMemCategory_AssMan, "cParentCollectionLoadedCallback", EA::Allocator::MEM_PERM) cParentCollectionLoadedCallback(this);
        cParentCollectionLoadedCallback *presCallback = new (kMemCategory_AssMan, "cParentCollectionLoadedCallback", EA::Allocator::MEM_PERM) cParentCollectionLoadedCallback(this);
        NotifyCollectionReg(collectionID, 0, false, simCallback, presCallback);
        SendPresCollectionMsg();
    }
    else
    {
        ++pmap->second;
    }
}

/**
  \brief A parent collection has unloaded (it must be counted): the last one deregisters it.
  \param collectionID  The parent collection.
*/
// 0x828A1218
#line 321
void cAssetStreamManager::OnUnloadParentComplete(assman::cAssetID collectionID)
{
    cParentCollectionCountMap::iterator pmap = mParentCollectionCountMap.find(collectionID);
    XCORE_ASSERT(pmap != mParentCollectionCountMap.end());
    if (--pmap->second == 0)
    {
        mParentCollectionCountMap.erase(collectionID);
        cParentCollectionUnloadedCallback *simCallback = new (kMemCategory_AssMan, "cParentCollectionUnloadedCallback", EA::Allocator::MEM_PERM) cParentCollectionUnloadedCallback(this);
        cParentCollectionUnloadedCallback *presCallback = new (kMemCategory_AssMan, "cParentCollectionUnloadedCallback", EA::Allocator::MEM_PERM) cParentCollectionUnloadedCallback(this);
        NotifyCollectionDReg(collectionID, 0, simCallback, presCallback);
        SendPresCollectionMsg();
    }
}

/**
  \brief Returns a stream to the free pool.
  \param stream  The stream.
*/
// 0x828ADE00
#line 337
void cAssetStreamManager::FreeGameStream(cGameStream *stream)
{
    EA::Thread::AutoMutex lock(mFreeGameStreamVectorMutex);

    XCORE_ASSERT(stream != NULL);
    mFreeGameStreamVector.push_back(stream);
}

/**
  \brief Starts loading the stream from a file: adds its asset stream (<filename>.xsf); Update then reads
         its collection map and table of contents.
  \param filename  Stream file name, without extension.
  \return          The stream ID.
*/
// 0x828A6C70
#line 345
assman::cHashedID cGameStream::Load(const char *filename)
{
    XCORE_ASSERT(filename != NULL);
    XCORE_ASSERT(mState == kGameStreamState_Idle);
    strcpy(mFilename, filename);

    char tmp[xcore::kMaxFilenameSize];
    sprintf(tmp, "%s.%s", mFilename, assman::XenonStreamFileExt());
    mStreamID = mAssetStreamer->AddAssetStream(tmp);
    mState = kGameStreamState_Load;
    mCollectionsLoaded = false;
    mAssetInfoLoaded = false;
    return mStreamID;
}

/**
  \brief Steps the stream on: reads its collection map (<filename>.xsm; adds every collection to the
         streamer, records the parents), then its table of contents (<filename>.xst; adds every asset's
         info to the asset manager); an unload removes them again, then the asset stream.
*/
// 0x828ADEC8
#line 364
void cGameStream::Update()
{
    switch (mState)
    {
    case kGameStreamState_Idle:
    case kGameStreamState_Unloaded:
        break;

    case kGameStreamState_Load:
        if (mUnload)
        {
            mState = kGameStreamState_Unload;
        }
        else
        {
            char tmp[xcore::kMaxFilenameSize];
            sprintf(tmp, "%s.%s", mFilename, assman::XenonStreamMapExt());
            mASyncOp = mFileLoader->ASyncLoad(tmp, EA::Allocator::MEM_PERM, 16, NULL, &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Asset), 0);
            mState = kGameStreamState_LoadingMap;
        }
        break;

    case kGameStreamState_LoadingMap:
        if (mASyncOp->GetStatus() == xcore::kASyncLoadStatus_Complete)
        {
            void *data;
            unsigned int size;
            mASyncOp->Release(&data, &size);
            if (mUnload)
            {
                delete[] static_cast<char *>(data);
                mState = kGameStreamState_Unload;
                break;
            }

            const assman::tCollectionMapHeader *map = static_cast<const assman::tCollectionMapHeader *>(data);
            const assman::tCollectionMapEntry *entry = reinterpret_cast<const assman::tCollectionMapEntry *>(map + 1);

#line 406
            XCORE_ASSERT(map->m_uiVersion == assman::STREAM_VERSION);
            mMapStamp = map->m_uiStamp;
            mNumCollections = map->m_uiNumCollections;
            mCollectionVector.resize(map->m_uiNumCollections);
            for (unsigned int i = 0; i < map->m_uiNumCollections; ++i, ++entry)
            {
                mAssetStreamer->AddCollection(assman::cAssetID(entry->m_Id), mStreamID, entry->m_uiOffset, entry->m_uiNumAssets, entry->m_uiSize, map->m_StreamFormat);
                if (entry->m_ParentId != assman::kInvalidCollectionID)
                    mAssetStreamManager->AddParent(assman::cAssetID(entry->m_Id), assman::cAssetID(entry->m_ParentId));
                mCollectionVector.at(i).mID = entry->m_Id;
            }

            mCollectionsLoaded = true;
            delete[] static_cast<char *>(data);

            char tmp[xcore::kMaxFilenameSize];
            sprintf(tmp, "%s.%s", mFilename, assman::XenonStreamTableExt());
            mASyncOp = mFileLoader->ASyncLoad(tmp, EA::Allocator::MEM_PERM, 16, NULL, &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Asset), 0);
            mState = kGameStreamState_LoadingTOC;
        }
        break;

    case kGameStreamState_LoadingTOC:
        if (mASyncOp->GetStatus() == xcore::kASyncLoadStatus_Complete)
        {
            void *data;
            unsigned int size;
            mASyncOp->Release(&data, &size);
            if (mUnload)
            {
                delete[] static_cast<char *>(data);
                mState = kGameStreamState_Unload;
                break;
            }

            const assman::tAssetMapHeader *map = static_cast<const assman::tAssetMapHeader *>(data);
            const assman::tAssetMapEntry *entry = reinterpret_cast<const assman::tAssetMapEntry *>(map + 1);
            assman::cAssetManager *assetManager = mAssetStreamer->GetAssetManager();

#line 457
            XCORE_ASSERT(map->m_uiVersion == assman::STREAM_VERSION);
            mNumAssets = map->m_uiNumAssets;
            mAssetIDVector.resize(map->m_uiNumAssets);
            for (unsigned int i = 0; i < map->m_uiNumAssets; ++i, ++entry)
            {
                assman::cAssetInfo info(assman::cAssetType(entry->m_Type), entry->m_ResourceDescriptor);
                assetManager->AddAssetInfo(assman::cAssetID(entry->m_Id), info);
                mAssetIDVector.at(i) = entry->m_Id;
            }

            mAssetInfoLoaded = true;
            delete[] static_cast<char *>(data);
            mState = kGameStreamState_Loaded;
            mASyncOp = NULL;
        }
        break;

    case kGameStreamState_Loaded:
        if (mUnload)
            mState = kGameStreamState_Unload;
        break;

    case kGameStreamState_Unload:
        if (mCollectionsLoaded)
        {
            for (unsigned int i = 0; i < mNumCollections; ++i)
            {
                assman::cAssetID collectionID = mCollectionVector[i].mID;
                if (mAssetStreamer->RemCollection(collectionID, mStreamID))
                    mAssetStreamManager->RemParent(collectionID);
            }
        }

        if (mAssetInfoLoaded)
        {
            assman::cAssetManager *assetManager = mAssetStreamer->GetAssetManager();
            for (unsigned int i = 0; i < mNumAssets; ++i)
                assetManager->RemoveAssetInfoRef(mAssetIDVector[i]);
        }

        mState = kGameStreamState_Unloading;
        break;

    case kGameStreamState_Unloading:
        mAssetStreamer->RemAssetStream(mStreamID);
        mState = kGameStreamState_Unloaded;
        break;

    default:

#line 517
        XCORE_ASSERT(false);
        break;
    }
}

/// The parent collection has loaded: counts or registers it (OnLoadParentComplete).
// 0x828A6D78
#line 522
void cLoadParentCollectionRequestCallback::OnComplete(assman::cAssetID assetID)
{
    GetAssetStreamManager()->OnLoadParentComplete(assetID);
}

/// The parent collection has unloaded: deregisters it after the last unload (OnUnloadParentComplete).
// 0x828A1370
#line 527
void cUnloadParentCollectionRequestCallback::OnComplete(assman::cAssetID assetID)
{
    GetAssetStreamManager()->OnUnloadParentComplete(assetID);
}

/// A parent collection's registration is done: the callback was made for it alone and deletes itself.
// 0x82881EC8
#line 532
void cParentCollectionLoadedCallback::OnComplete(assman::cAssetID assetID)
{
    delete this;
}

/// A parent collection's deregistration is done: the callback was made for it alone and deletes itself.
// 0x82881EF0
#line 537
void cParentCollectionUnloadedCallback::OnComplete(assman::cAssetID assetID)
{
    delete this;
}

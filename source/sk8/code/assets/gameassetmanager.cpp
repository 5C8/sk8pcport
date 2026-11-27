// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The game asset manager: asset callbacks and registry, world streaming around the stream focus, the stream XML
/// focus, deferred garbage collection of assets and arenas, and the collection stream parser.
#include "gameassetmanager.h"

#include "assetstreamer.h"
#include "processarenaasset.h"
#include "assman/asset.h"
#include "eathread/eathread_atomic.h"
#include "eathread/eathread_mutex.h"
#include "generated/eventsys/messages/cmsgassetprescallback.h"
#include "generated/eventsys/messages/cmsgassetpresdregarena.h"
#include "generated/eventsys/messages/cmsgassetpresregarena.h"
#include "generated/eventsys/messages/cmsgassetsimcallback.h"
#include "generated/eventsys/messages/cmsgassetsimdregarena.h"
#include "generated/eventsys/messages/cmsgassetsimregarena.h"
#include "generated/eventsys/messages/cmsgpausesim.h"
#include "main/hdcacheman.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/simpres/simthreadbroadcaster.h"
#include "main/sk8appman.h"
#include "render/font/font.h"
#include "rw/core/arena/arena.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/singletons/thexallocator.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/print.h"

#include <stdio.h>
#include <string.h>

/// Front-end loads in flight (defined in fe_lib; the assets module never included fe/fe.h, which declares it).
extern EA::Thread::AtomicInt<int> bobhack;

// The singletons' debug names (allocation name in DynamicMemorySingletonTypeTraits::Construct).
// 0x8445C644
template <>
const char *SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::sName = "Sk8::TheGameAssetManager";
// 0x8445C648
template <>
const char *SingletonHolder<assman::cAssetRegistry, DynamicMemorySingletonTypeTraits<assman::cAssetRegistry> >::sName = "Sk8::TheAssetRegistry";

#line 41
static cVarBoolRef kDisableStreamFocusMovement("Stream", "kDisableStreamFocusMovement", "Disable stream focus movement", false, NULL);
static cVarBoolRef kbDisableLowLODLoading("Stream", "kbDisableLowLODLoading", "Disable loading of load lod's", false, NULL);

namespace { enum { kAssetStreamBufferSize = 0x540100, kAssetStreamReadSize = 0x40000, kMaxCollectionAssetSize = 0x280000 }; }
static cVarBoolRef kShowStreamMetrics("Stream", "kShowStreamMetrics", "Show Stream Metrics", false, NULL);

/// Reloads the streamed world around the current focus.
// 0x82899EB8
void RefreshLoadedWorld()
{
    SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().RefreshWorldLoad();
}

/// Creates the manager: the asset loader on the asset heap, the stream system with its own streamer, empty garbage
/// lists sized for kMaxGarbageAssets, and the arena asset processor singleton.
// 0x828B3120
#line 54
cGameAssetManager::cGameAssetManager()
: assman::cAssetManager(),
  assman::cAssetLoader(this, &SingletonHolder<assman::cAssetRegistry, DynamicMemorySingletonTypeTraits<assman::cAssetRegistry> >::Instance(), &TheXAllocator::Get().GetResourceAllocator(kMemCategory_Asset)),
  cAssetStreamSystem(this, new (kMemCategory_AssMan, "ASSETS_AssetStreamer", EA::Allocator::MEM_PERM) assman::cAssetStreamer(this, kAssetStreamBufferSize, kAssetStreamReadSize), &SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Instance()),
  cAssetTocLoader(this),
  mGarbageListMutex(NULL, true), mReleaseArenaMutex(NULL, true), mStreamFocusMutex(NULL, true)
{
    // The garbage lists never grow while the game runs.
    for (int i = 0; i < kMaxGarbageLists; ++i)
        mAssetGarbageVectors[i].reserve(kMaxGarbageAssets);
    mReleaseArenaVector.reserve(kMaxGarbageAssets);

    mAddGarbageIndex = 0;
    mStreamFocus = NULL;
    mSimHasBeenPaused = 0;

    // The collect index runs one ahead of the release index (see GetGarbageCollectStamp).
    mGarbageCollectIndex = 1;
    mGarbageReleaseIndex = 0;

    mXMLFocusGarbageStamp = 0;
    mStreamXMLState = kStreamXMLState_Unloaded;
    mStreamXMLAsyncOp = NULL;

    mbStreamActivty = false;
SingletonHolder<cProcessArenaAsset, DynamicMemorySingletonTypeTraits<cProcessArenaAsset> >::CreateInstance();
}

/// Destroys the manager, removing the stream focus if there still is one.
// 0x828B1B28
#line 82
cGameAssetManager::~cGameAssetManager()
{
    if (mStreamFocus != NULL)
        RemStreamFocus(mStreamFocus);
}

/**
  \brief Registers the functions that turn loaded data of one asset type into its object and back.
  \param assetType       The asset type.
  \param processAsset    Makes the asset from its loaded resource.
  \param unprocessAsset  Gives the asset's resource back when it is unloaded.
  \param userdata        Passed to both.
*/
// 0x828A4FB8
#line 88
void cGameAssetManager::RegisterAssetCallbacks(assman::cAssetType assetType, assman::cAsset *(*processAsset)(assman::cAssetID, rw::Resource, void *), rw::Resource (*unprocessAsset)(assman::cAsset *, void *), void *userdata)
{
    tAssetCallback callback;
    callback.mProcessAsset = processAsset;
    callback.mUnprocessAsset = unprocessAsset;
    callback.mUserData = userdata;


mAssetCallbackMap.insert(cAssetCallbackMap::value_type(assetType, callback));
}

/// Removes the callbacks of an asset type (RegisterAssetCallbacks).
// 0x8289FE88
#line 99
void cGameAssetManager::UnregisterAssetCallbacks(assman::cAssetType assetType)
{
    mAssetCallbackMap.erase(assetType);
}

/// Takes a reference on an arena asset and asks the presentation thread to register it.
// 0x82899F30
#line 104
void cGameAssetManager::SendPresRegArenaMsg(assman::cAssetID assetID)
{
    UpLoadedCount(assetID);

    cMsgAssetPresRegArena pmsg(assetID);
    Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(pmsg);
}

/// Takes a reference on an arena asset and asks the simulation thread to register it.
// 0x82899FE8
#line 112
void cGameAssetManager::SendSimRegArenaMsg(assman::cAssetID assetID)
{
    UpLoadedCount(assetID);

    cMsgAssetSimRegArena smsg(assetID);
    Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(smsg);
}

/// Asks the presentation thread to deregister an arena asset; its callback releases the reference when done.
// 0x8289A0A0
#line 120
void cGameAssetManager::SendPresDRegArenaMsg(assman::cAssetID assetID)
{
    cMsgAssetPresDRegArena pmsg(assetID);
    cMsgAssetPresCallback cmsg(assetID, &mPresDRegArenaRequestCallback);
    Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(pmsg);
    Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(cmsg);
}

/// Asks the simulation thread to deregister an arena asset; its callback releases the reference when done.
// 0x8289A1B0
#line 128
void cGameAssetManager::SendSimDRegArenaMsg(assman::cAssetID assetID)
{
    cMsgAssetSimDRegArena smsg(assetID);
    cMsgAssetSimCallback cmsg(assetID, &mSimDRegArenaRequestCallback);
    Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(smsg);
    Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(cmsg);
}

/// The presentation thread has deregistered a collection: drops its reference.
// 0x8289FEC8
#line 136
void cGameAssetManager::PresDRegCollectionComplete(assman::cAssetID collectionID)
{
    GetAssetStreamManager()->GetAssetStreamer()->DownCollectionLoadedCount(collectionID);
}

/// The simulation thread has deregistered a collection: drops its reference.
// 0x8289FEE8
#line 141
void cGameAssetManager::SimDRegCollectionComplete(assman::cAssetID collectionID)
{
    GetAssetStreamManager()->GetAssetStreamer()->DownCollectionLoadedCount(collectionID);
}

/**
  \brief Makes the asset for loaded data: through the asset type's registered callback, or else as a registry
         asset whose data is the main memory resource.
  \param assetID        The asset.
  \param assetType      Its type.
  \param assetResource  Its loaded resource.
  \return               The new asset.
*/
// 0x8289A2C0
#line 146
assman::cAsset *cGameAssetManager::ProcessAsset(assman::cAssetID assetID, assman::cAssetType assetType, rw::Resource assetResource)
{
    cAssetCallbackMap::iterator it = mAssetCallbackMap.find(assetType);

    if (it != mAssetCallbackMap.end())
    {
        const tAssetCallback &callback = it->second;
        return callback.mProcessAsset(assetID, assetResource, callback.mUserData);
    }


return AddRegistryAsset(assetID, assetType, assetResource.GetMemoryResource());
}

/**
  \brief Undoes ProcessAsset: through the asset type's registered callback, or else by removing the registry asset.
  \param asset  The asset.
  \return       The resource the asset was made from.
*/
// 0x8289A398
#line 160
rw::Resource cGameAssetManager::UnprocessAsset(assman::cAsset *asset)
{
    cAssetCallbackMap::iterator it = mAssetCallbackMap.find(asset->AssetType());



if (it != mAssetCallbackMap.end())
    {
        const tAssetCallback &callback = it->second;
        return callback.mUnprocessAsset(asset, callback.mUserData);
    }




void *assetData = RemRegistryAsset(asset);

    return rw::Resource(assetData);
}

/**
  \brief Makes an asset for data and adds it to the asset registry.
  \param assetID    The asset.
  \param assetType  Its type.
  \param data       Its data.
  \return           The new asset.
*/
// 0x82891900
#line 180
assman::cAsset *cGameAssetManager::AddRegistryAsset(assman::cAssetID assetID, assman::cAssetType assetType, void *data)
{
    assman::cAsset *asset = new (kMemCategory_Asset, "ASSET_asset", EA::Allocator::MEM_PERM) assman::cAsset(assetID, assetType, data);
    SingletonHolder<assman::cAssetRegistry, DynamicMemorySingletonTypeTraits<assman::cAssetRegistry> >::Get().AddAsset(asset);

    return asset;
}

/**
  \brief Removes an asset from the asset registry and deletes it.
  \param asset  The asset (may be NULL).
  \return       The asset's data, or NULL.
*/
// 0x828919C8
#line 188
void *cGameAssetManager::RemRegistryAsset(assman::cAsset *asset)
{
    if (asset == NULL)
        return NULL;

    SingletonHolder<assman::cAssetRegistry, DynamicMemorySingletonTypeTraits<assman::cAssetRegistry> >::Get().RemoveAsset(asset);

    void *assetData = asset->AssetDataPtr();
    delete asset;

    return assetData;
}

/**
  \brief Removes an asset from the asset registry and deletes it.
  \param assetID  The asset.
  \return         The asset's data, or NULL if it was not registered.
*/
// 0x82891A80
#line 201
void *cGameAssetManager::RemRegistryAsset(assman::cAssetID assetID)
{
    assman::cAsset *asset = SingletonHolder<assman::cAssetRegistry, DynamicMemorySingletonTypeTraits<assman::cAssetRegistry> >::Get().GetAsset(assetID);
    return RemRegistryAsset(asset);
}

/**
  \brief Per-frame update: moves the stream proxy to the focus, streams (unless the front end is loading), pauses
         the simulation while the focus is stalled, collects garbage, advances the stream XML focus and pauses the
         hard disc cache install while streaming.
*/
// 0x828B6688
#line 209
void cGameAssetManager::Update()
{
    PROFILE_FUNCTION();

    mStreamFocusMutex.Lock();

    if (mStreamFocus != NULL && !mStreamFocus->mLocked)
    {
        rw::math::vpu::Vector3 pos;
        if (GetStreamFocusCenter(mStreamFocus, pos))
        {
            mStreamFocusMutex.Unlock();
            SetProxyPos(pos);
        }
        else
        {
            mStreamFocusMutex.Unlock();
        }
    }
    else
    {
       mStreamFocusMutex.Unlock();
    }

if (bobhack == 0)
    {
        UpdateAssetStreamManager();
        UpdateAssetStreamSystem();
    }

    // The simulation waits while the focus cannot load what it needs.
bool focusStalled = IsStreamFocusStalled();

    if (focusStalled)
    {
        if (mSimHasBeenPaused == 0)
        {
           mSimHasBeenPaused = 1;
            cMsgPauseSim pauseMsg(1, Sk8::kPAUSE_STATE_FOCUSSTALLED);
            Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(pauseMsg);
        }
    }
    else if (mSimHasBeenPaused != 0)
    {



       mSimHasBeenPaused = 0;
        cMsgPauseSim resumeMsg(0, Sk8::kPAUSE_STATE_FOCUSSTALLED);
        Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(resumeMsg);
    }

UpdateGarbageCollector();
    UpdateStreamXMLFocus();

    // The hard disc cache install pauses while the focus is loading.
if (mStreamFocus != NULL)
    {
        unsigned int loadTicks = GetStreamFocusLoadTicks();


   if (loadTicks != 0 && !mbStreamActivty)
        {
            mbStreamActivty = true;
            Sk8::SK8App->GetHDCacheMan().PauseInstall(Sk8::HDCacheMan::kInstallPause_Streaming, true);
        }



   else if (loadTicks == 0 && mbStreamActivty == true)
        {
            mbStreamActivty = false;
            Sk8::SK8App->GetHDCacheMan().PauseInstall(Sk8::HDCacheMan::kInstallPause_Streaming, false);
        }
    }
}

/**
  \brief Queues an asset for release: it is unloaded once the garbage collector has cycled past its list (the
         reference taken here keeps it until then).
  \param assetID  The asset.
*/
// 0x828A9078
#line 288
void cGameAssetManager::GarbageCollectAsset(assman::cAssetID assetID)
{
    UpLoadedCount(assetID);

    EA::Thread::AutoMutex lock(mGarbageListMutex);

    XCORE_ASSERT_MSG(mAssetGarbageVectors[mAddGarbageIndex].size() < kMaxGarbageAssets, "AssetGarbageVectors[%d] full! Max Size = %d", mAddGarbageIndex, kMaxGarbageAssets);
    mAssetGarbageVectors[mAddGarbageIndex].push_back(assetID);
}

/**
  \brief Advances the garbage collector one list: new garbage goes to the next list, and the list after it (the
         oldest) is released.
*/
// 0x82891AF8
#line 298
void cGameAssetManager::UpdateGarbageCollector()
{
    EA::Thread::AutoMutex lock(mGarbageListMutex);

    mAddGarbageIndex = (mAddGarbageIndex + 1) % kMaxGarbageLists;
    XCORE_ASSERT(mAssetGarbageVectors[mAddGarbageIndex].size() == 0);

    unsigned int releaseIndex = (mAddGarbageIndex + 1) % kMaxGarbageLists;

    cGarbageAssetVector &garbage = mAssetGarbageVectors[releaseIndex];
    int numGarbageAssets = garbage.size();

    if (numGarbageAssets > 0)
    {
        XCORE_PRINT("Asset", "cGameAssetManager::UpdateGarbageCollector() %d\n", numGarbageAssets);
        for (int i = 0; i < numGarbageAssets; ++i)
            DownLoadedCount(garbage[i]);

        garbage.clear();
    }

++mGarbageCollectIndex;
}

/**
  \brief Queues an arena for release by UpdateArenaRelease.
  \param fixedArena  The arena.
*/
// 0x828AEF20
#line 322
void cGameAssetManager::DeferArenaRelease(rw::core::arena::Arena *fixedArena)
{
    EA::Thread::AutoMutex lock(mReleaseArenaMutex);

    mReleaseArenaVector.push_back(fixedArena);
}

/// Releases the queued arenas and frees their memory, then marks the garbage collected so far as released.
// 0x82891CF0
#line 329
void cGameAssetManager::UpdateArenaRelease()
{
    EA::Thread::AutoMutex lock(mReleaseArenaMutex);

    int numArenas = mReleaseArenaVector.size();

    if (numArenas > 0)
    {
        for (int i = 0; i < numArenas; ++i)
        {
            mReleaseArenaVector[i]->Release();
            rw::ResourceAllocatorRegistry::GetDefaultAllocator().Free(mReleaseArenaVector[i]->GetResource());
        }

   mReleaseArenaVector.clear();
    }

mGarbageReleaseIndex = mGarbageCollectIndex;     // a plain copy, no atomic operation
}

/**
  \brief Creates the stream focus.
  \param pos     Where it starts.
  \param locked  Whether it stays where it is put (the proxy does not follow it).
*/
// 0x8289FF08
#line 349
void cGameAssetManager::InitStreamFocus(const rw::math::vpu::Vector3 &pos, bool locked)
{
    XCORE_ASSERT(mStreamFocus == NULL);
    mStreamFocus = AddStreamFocus(pos, locked);
}

/// Removes the stream focus, if there is one.
// 0x828AC9E8
#line 355
void cGameAssetManager::PurgeStreamFocus()
{
    EA::Thread::AutoMutex lock(mStreamFocusMutex);

    if (mStreamFocus != NULL)
    {
        RemStreamFocus(mStreamFocus);
        mStreamFocus = NULL;
    }
}

/// Waits until every stream request has been processed.
// 0x8289A4A0
#line 366
void cGameAssetManager::PurgeStreamRequests()
{
    while (PendingRequests())
        EA::Thread::ThreadSleep(1);
}

/// Runs the garbage collector over every list, releasing all queued garbage.
// 0x82891E90
#line 372
void cGameAssetManager::PurgeGarbageCollector()
{
    for (int i = 0; i < kMaxGarbageLists; ++i)
        UpdateGarbageCollector();
}

/// Moves the stream focus (unless focus movement is disabled from the console).
// 0x8288A550
#line 378
void cGameAssetManager::MoveStreamFocus(const rw::math::vpu::Vector3 &pos)
{
    if (kDisableStreamFocusMovement)
        return;


if (mStreamFocus != NULL)
        cAssetStreamSystem::MoveStreamFocus(mStreamFocus, pos);
}

/// Gets the stream focus position (there must be a focus).
// 0x8288A5A8
#line 387
void cGameAssetManager::GetStreamFocus(rw::math::vpu::Vector3 &pos) const
{
    cAssetStreamSystem::GetStreamFocus(mStreamFocus, pos);
}

/**
  \brief Gets the stream cell the focus is in.
  \param x  Receives the cell's x (0 without a focus).
  \param z  Receives the cell's z (0 without a focus).
  \return   false without a focus.
*/
// 0x82891EF0
#line 392
bool cGameAssetManager::GetStreamFocusCell(int &x, int &z)
{



if (mStreamFocus != NULL)
        return cAssetStreamSystem::GetStreamFocusCell(mStreamFocus, x, z);
    x = 0;
    z = 0;
    return false;
}

/// Tells whether everything around the focus is loaded (true without a focus).
// 0x82891F40
#line 403
bool cGameAssetManager::IsStreamFocusLoaded()
{

if (mStreamFocus != NULL)
        return cAssetStreamSystem::IsStreamFocusLoaded(mStreamFocus);
    return true;
}

/// Tells whether the focus has collections left to load or unload (false without a focus).
// 0x8288A630
#line 411
bool cGameAssetManager::IsStreamFocusDirty()
{

if (mStreamFocus != NULL)
        return cAssetStreamSystem::IsStreamFocusDirty(mStreamFocus);
    return false;
}

/// Tells whether the focus is stalled: it needs collections that are not loaded yet (false without a focus).
// 0x82881570
#line 419
bool cGameAssetManager::IsStreamFocusStalled()
{
    if (mStreamFocus != NULL)
        return mStreamFocus->mStalled != 0;

    return false;
}

/// How much the focus would have to load at a position (there must be a focus).
// 0x828ACA60
#line 427
unsigned int cGameAssetManager::StreamFocusRequiresLoading(const rw::math::vpu::Vector3 &pos)
{
    XCORE_ASSERT(mStreamFocus);
    return cAssetStreamSystem::StreamFocusRequiresLoading(mStreamFocus, pos);
}

/// The focus's load tick info (all zero without a focus).
// 0x8288A668
#line 433
tStreamFocusInfo::tFocusStatus::tFocusTickInfo cGameAssetManager::GetStreamFocusLoadInfo() const
{












if (mStreamFocus != NULL)
        return cAssetStreamSystem::GetStreamFocusLoadInfo(mStreamFocus);
    tStreamFocusInfo::tFocusStatus::tFocusTickInfo dudinfo = { 0, 0, 0, 0 };
    return dudinfo;
}

/// The focus's load ticks (there must be a focus).
// 0x8288A750
#line 451
unsigned int cGameAssetManager::GetStreamFocusLoadTicks() const
{
    XCORE_ASSERT(mStreamFocus);
    return cAssetStreamSystem::GetStreamFocusLoadTicks(mStreamFocus);
}

/**
  \brief Starts loading a stream XML focus (data\\stream\\<filename>.xml: the collections to load, in order); the
         focus is made once it has loaded (UpdateStreamXMLFocus).
  \param filename  The stream XML file's name, without the extension.
*/
// 0x82891F78
#line 457
void cGameAssetManager::LoadStreamXMLFocus(const char *filename)
{
    char path[256];
    char convertedPath[256];

    mStreamXMLCollections.clear();
    sprintf(path, "data\\stream/%s.xml", filename);
    xcore::ConvertSlashes(path, convertedPath);

    mStreamXMLAsyncOp = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get().ASyncLoad(convertedPath, EA::Allocator::MEM_PERM, 16, NULL, NULL, 0);

    XCORE_ASSERT(mStreamXMLState == kStreamXMLState_Unloaded);
    mStreamXMLState = kStreamXMLState_Loading;
}

/// Tells whether the stream XML focus has loaded.
// 0x8288A7F0
#line 472
bool cGameAssetManager::IsStreamXMLFocusLoaded()
{
    return mStreamXMLState == kStreamXMLState_Loaded;
}

/// Tells whether the stream XML file failed to load.
// 0x8288A840
#line 477
bool cGameAssetManager::IsStreamXMLFocusError()
{
    return mStreamXMLState == kStreamXMLState_Error;
}

/// Clears a load error, so another stream XML focus can be loaded.
// 0x8288A890

#line 482
void cGameAssetManager::ClearStreamXMLFocusError()
{
    if (mStreamXMLState == kStreamXMLState_Error)

   mStreamXMLState = kStreamXMLState_Unloaded;
}

/**
  \brief The position of a collection of the stream XML focus.
  \param index  The collection's index in the stream XML file.
  \return       The collection's position.
*/
// 0x828A5028
#line 490
rw::math::vpu::Vector3 cGameAssetManager::GetStreamXMLFocusPos(unsigned int index)
{
    XCORE_ASSERT(index < mStreamXMLCollections.size());
    return GetCollectionPos(mStreamXMLCollections[index].mCollectionID);
}

/// Starts unloading the stream XML focus: removes the focus, then UpdateStreamXMLFocus waits for its collections.
// 0x828ACAD8
#line 496
void cGameAssetManager::UnloadStreamXMLFocus()
{
    XCORE_ASSERT(mStreamXMLState == kStreamXMLState_Loaded);
    PurgeStreamFocus();
    mStreamXMLState = kStreamXMLState_UnloadCollectionsWait;
}

/// Tells whether the stream XML focus has unloaded (or was never loaded).
// 0x8288A8F8
#line 503
bool cGameAssetManager::IsStreamXMLFocusUnloaded()
{
    return mStreamXMLState == kStreamXMLState_Unloaded;
}

/**
  \brief Advances the stream XML focus: once the file has loaded, parses it and puts a locked focus on its first
         collection; when unloading, waits for the stream requests, then for the garbage collector to release
         the collections' assets.
*/
// 0x828A50E8
#line 508
void cGameAssetManager::UpdateStreamXMLFocus()
{
    switch (mStreamXMLState)
    {
    case kStreamXMLState_Unloaded:
    case kStreamXMLState_Loaded:
    case kStreamXMLState_Error:
        break;

    case kStreamXMLState_Loading:
   if (mStreamXMLAsyncOp->GetStatus() == xcore::kASyncLoadStatus_Failed)
        {
            mStreamXMLAsyncOp->Release(NULL, NULL);
            mStreamXMLAsyncOp = NULL;

            mStreamXMLState = kStreamXMLState_Error;
        }
        else if (mStreamXMLAsyncOp->GetStatus() == xcore::kASyncLoadStatus_Complete)
        {
            char *data;
            mStreamXMLAsyncOp->Release((void **)&data, NULL);
            mStreamXMLAsyncOp = NULL;

       ParseStreamXML(data, &mStreamXMLCollections);
            delete data;

            // Without low LOD loading the first collection needs no low LOD collections around it.

       if (kbDisableLowLODLoading && !mStreamXMLCollections.empty())
            {
                mStreamXMLCollections.front().mLowCount = 0;
            }

       InitStreamFocus(GetStreamXMLFocusPos(0), true);

            mStreamXMLState = kStreamXMLState_Loaded;
        }
        break;

    case kStreamXMLState_UnloadCollectionsWait:
   if (!PendingRequests())
        {
            mXMLFocusGarbageStamp = GetGarbageCollectStamp();
            mStreamXMLState = kStreamXMLState_UnloadGarabageWait;
        }
        break;

    case kStreamXMLState_UnloadGarabageWait:
   if (IsGargageCollected(mXMLFocusGarbageStamp))
            mStreamXMLState = kStreamXMLState_Unloaded;
        break;

    default:
   XCORE_ASSERT(0);
        break;
    }
}

/**
  \brief Gets the box around the focus's high LOD collections.
  \param aabbox  Receives the box.
*/
// 0x828920F0
#line 566
void cGameAssetManager::GetStreamFocusHiLodAABBox(AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &aabbox)
{
    cAssetStreamSystem::GetStreamFocusHiLodAABBox(mStreamFocus, aabbox);
}

/// Draws the stream debug boxes.
// 0x8289FF88
#line 572
void cGameAssetManager::Render()
{
    DrawStreamBoxes();
}

/// Prints the stream read rate on screen (console variable kShowStreamMetrics).
// 0x8288A940
#line 578
void cGameAssetManager::RenderText()
{
    if (kShowStreamMetrics)
    {
        __lwsync();

        using namespace Sk8::Render;


   XCORE_ASSERT(GfxMan->GetCurrentCameraIndex()==CAMERAIDX_ORTHO_SCREENSPACE);

        cFont *font = GfxMan->fontMan->GetDebugFont();
        font->SetColor(xcore::tRGBA::kYellow);
        font->SetDrawShadow(true);







   font->Textf(GfxMan->GetScreenWidth() * 0.704f, GfxMan->GetScreenHeight() * 0.4f, "STREAM MB/SEC %3.2f", GetAssetStreamManager()->GetAssetStreamer()->GetStreamReadBytesPerSecond() * (1.0f / (1024.0f * 1024.0f)));
    }
}

namespace assman {

/**
  \brief Stream parse function of a collection load: cuts the collection's data into one chunk per asset (each
         asset's record starts with its tCollectionAsset header).
  \param pData          The data read so far.
  \param datasize       Its size.
  \param reqid          The stream request.
  \param userdata       The load request (tLoadCollectionRequest).
  \param filterfunc     Not used.
  \param filtercontext  Not used.
  \param blocksize      Receives the size of the chunk found.
  \return               Whether a chunk was found, the last one, or more data is needed.
*/
// 0x8288AAC0
#line 605
rw::core::filesys::Stream::ParseReturnValue tLoadCollectionRequest::ParseRawFunction(void *pData, unsigned int datasize, int reqid, void *userdata, bool (*filterfunc)(void *, void *), void *filtercontext, unsigned int *blocksize)
{
    tLoadCollectionRequest *request = static_cast<tLoadCollectionRequest *>(userdata);

    if (datasize > sizeof(tCollectionAsset))
    {
   if (request->mNextAsset)
        {
            // A new asset: its header gives the size of its whole record.
            request->mAssetTotalBytes = static_cast<const tCollectionAsset *>(pData)->m_uiStride;
            request->mNextAsset = false;

       XCORE_ASSERT_MSG(request->mAssetTotalBytes <= kMaxCollectionAssetSize, "Asset is too big!! %d > %d\n", request->mAssetTotalBytes, kMaxCollectionAssetSize);
            XCORE_ASSERT(request->mAssetTotalBytes != 0);
        }

        if (datasize >= request->mAssetTotalBytes)
        {
       XCORE_ASSERT(datasize != 0);

            // The whole record is there: it is one chunk.
       *blocksize = request->mAssetTotalBytes;
            request->mNumAssetsLoaded++;
            request->mCollection->AddSize(request->mAssetTotalBytes);
            request->mAssetStreamer->AddStreamReadBytes(request->mAssetTotalBytes);

       if (request->mNumAssetsLoaded >= request->mNumAssetsToLoad)
                return rw::core::filesys::Stream::PARSE_RETURN_CHUNK_END_REQ;

            request->mNextAsset = true;
            return rw::core::filesys::Stream::PARSE_RETURN_CHUNK;
        }
    }

return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;
}

} // namespace assman

/// An arena has been deregistered from the presentation: queues it for garbage collection and drops the
/// reference SendPresRegArenaMsg took.
// 0x82892118
#line 642
void cPresDRegArenaRequestCallback::OnComplete(assman::cAssetID assetID)
{
    SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GarbageCollectAsset(assetID);
    SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().DownLoadedCount(assetID);
}

/// An arena has been deregistered from the simulation: queues it for garbage collection and drops the reference
/// SendSimRegArenaMsg took.
// 0x828921D0
#line 648
void cSimDRegArenaRequestCallback::OnComplete(assman::cAssetID assetID)
{
    SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GarbageCollectAsset(assetID);
    SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().DownLoadedCount(assetID);
}

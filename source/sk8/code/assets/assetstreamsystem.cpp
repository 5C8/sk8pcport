// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The asset stream system: streams the world's high and low LOD collections in and out around the stream foci.
#include "assetstreamsystem.h"

#include "assetstreamer.h"
#include "assetstreammanager.h"
#include "collectionrequest.h"
#include "gameassetmanager.h"
#include "gameassets.h"
#include "assman/asset.h"
#include "EASTL/sort.h"
#include "generated/eventsys/messages/cmsgassetdeferpresregarena.h"
#include "generated/eventsys/messages/cmsgassetpresregarena.h"
#include "generated/eventsys/messages/cmsgproxyupdate.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/sk8appman.h"
#include "receffects/stateman.h"
#include "render/debugdraw.h"
#include "render/materials/gameeffects.h"
#include "rw/collision/octree.h"
#include "rw/core/xml/parser.h"
#include "scaffold/singletons/thexallocator.h"
#include "xcore/impl/fileloader.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

namespace {

typedef AABBoxTemplate<rw::math::vpu::Matrix44Affine, rw::math::vpu::Vector3, rw::collision::AABBoxMemoryDumpPolicy> AABBox;

typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

/// The request queues (mRequestVector): unloads are started before loads.
enum
{
    kRequest_HighUnload = 0,
    kRequest_LowUnload = 1,
    kRequest_HighLoad = 2,
    kRequest_LowLoad = 3,
};

/// Deferred arena registration of a loaded high LOD collection (mDeferState).
enum
{
    kDeferState_Idle = 0,           ///< Start registering the collection's arenas.
    kDeferState_RegisterArenas = 1, ///< Register the next deferred arena (or finish).
    kDeferState_WaitArena = 2,      ///< Waiting for the presentation thread to register an arena.
    kDeferState_Complete = 3,       ///< All arenas registered.
};

/// Stream bytes loaded per load tick (a collection's load ticks are its stream size / this).
enum { kStreamBytesPerTick = 133333 };

/// Minimap positions a stream may have.
const unsigned int kMaxMiniMapTextures = 512;

/// Activation count (tOctreeInfo::mHighActivation/mLowActivation) of a collection that is fully activated:
/// one Up*Activation from each of its two loaded callbacks.
enum { kActivationComplete = 2 };

/// Load ticks a collection still needs for its activation (CalcStreamLoadTicks).
enum { kActivationTicks = 2 };

} // namespace

/// A stream that is not loaded (the asserts name it; no symbol of its own).
#define kInvalidStreamID assman::kInvalidHashID

#line 19
static cVarBoolRef kShowLoadedBoxes("Stream", "kShowLoadedBoxes", "Show Loaded Boxes", false, NULL);
static cVarBoolRef kShowUnloadedBoxes("Stream", "kShowUnloadedBoxes", "Show Unloaded Boxes", false, NULL);

/// Memory left free (MB) below which the world stops loading collections.
static cVarIntRef kWorldMemoryHeapMinFree("Stream", "kWorldMemoryHeapMinFree", "World Memory Heap Min Free", 4, 0, 20, NULL);
static cVarIntRef kWorldMemoryGFXMinFree("Stream", "kWorldMemoryGFXMinFree", "World Memory Gfx Min Free", 20, 0, 40, NULL);

/// High LOD collections a focus keeps while memory is limited.

static cVarIntRef kWorldMemoryCollectionLimit("Stream", "kWorldMemoryCollectionLimit", "Collection Limit", 7, 1, 9, NULL);

/// Debug: load and unload the focus collections on alternate frames.

static cVarBoolRef kEnableStreamOscillation("Stream", "kEnableStreamOscillation", "Enable Stream Oscillation", false, NULL);

/// Debug: hide one LOD of the loaded world (RefreshLoadedWorld reapplies it).

static cVarBoolRef kStreamUnloadHighLOD("Stream", "kStreamUnloadHighLOD", "Unload High LOD", false, RefreshLoadedWorld);
static cVarBoolRef kStreamUnloadLowLOD("Stream", "kStreamUnloadLowLOD", "Unload Low LOD", false, RefreshLoadedWorld);
static cVarBoolRef kStreamUnloadProxyLOD("Stream", "kStreamUnloadProxyLOD", "Hide Proxy Hulls", false, RefreshLoadedWorld);

/**
  \brief Creates the stream system with no world loaded and its own stream manager.
  \param manager        Asset manager the collections are registered with.
  \param assetStreamer  Streamer the collections are loaded through.
  \param fileLoader     Loader the stream files are read with.
*/
// 0x828B1CF0
#line 40
cAssetStreamSystem::cAssetStreamSystem(assman::cAssetManager *manager, assman::cAssetStreamer *assetStreamer, xcore::FileLoader *fileLoader)
: mLoadCollectionCallback(this),
  mUnloadCollectionCallback(this),
  mDeferPresArenaRegCallback(this)
{
    XCORE_ASSERT(manager != NULL);
    XCORE_ASSERT(fileLoader != NULL);

    mLoading = kLoading_Complete;

    mAssetManager = manager;
    mFileLoader = fileLoader;
    mAssetStreamer = assetStreamer;
    mLimitMemory = false;
    mEnableMemoryLimiting = false;
    mLoadDelay = 0;
    mAssetStreamManager = new (kMemCategory_AssMan, "cAssetStreamManager", EA::Allocator::MEM_PERM) cAssetStreamManager(mAssetStreamer, fileLoader);

    mActiveCollectionID = assman::kInvalidCollectionID;
    mDeferActiveCollectionID = assman::kInvalidCollectionID;

    mDeferArenaActivateVector.reserve(1024);

    mOctree = NULL;
    mNumOctreeInfo = 0;
    mOctreeInfoVector.resize(kMaxGameOctreeEntries);
    for (int i = 0; i < 4; ++i)
    {
        mRequestVector[i].reserve(32);
    }

    mProxyActive = 0;
    mProxyPos = rw::math::vpu::Vector3(100.0f, 100.0f, 100.0f);
    mProxyDirty = 0;
    mWorldStreamID = kInvalidStreamID;
    mProxyWorldStreamID = kInvalidStreamID;
    mWorldBBox = AABBox(rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f), rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f));
    mMode = MODE_NONE;
    mXMLCollections = NULL;
    mLockStreamManagerUpdate = 0;
    mLockProxyUpdate = 0;
}

/// Destroys the stream system and the streamer and stream manager it owns; the world must be unloaded.
// 0x828AEFC8
cAssetStreamSystem::~cAssetStreamSystem()
{
    XCORE_ASSERT(mOctree == NULL);

    delete mAssetStreamer;
    delete mAssetStreamManager;
}

/// Sorts focus entries nearest first.
// 0x828816E8
#line 93
bool FocusLODDistanceCompare(const tFocusLOD &a, const tFocusLOD &b)
{
    return a.mDist < b.mDist;
}

/// Marks every stream focus and the proxy map dirty, so the next update recomputes what is loaded.
// 0x82892528
#line 99
void cAssetStreamSystem::RefreshWorldLoad()
{
    for (StreamFocusList::iterator it = mStreamFocusList.begin(); it != mStreamFocusList.end(); ++it)
    {
        tStreamFocus *focus = &*it;
        EA::Thread::AutoMutex lock(focus->mMutex);
        focus->mDirty = 1;
    }

    mProxyDirty = 1;
}

/**
  \brief Finds the collections a stream focus wants: the high and low LOD collections the stream map lists
         for the collection cell the focus is in, or, outside any listed cell, the high LOD collections of the
         cells around it.
  \param focus        The focus (its current collection, collection index and bounding-box mode are updated).
  \param highEntries  Receives the wanted high LOD collections, nearest first.
  \param lowEntries   Receives the wanted low LOD collections.
*/
// 0x828A94C8
#line 112
void cAssetStreamSystem::FindCollections(tStreamFocusInfo *focus, tStreamFocusInfo::tFocusEntries &highEntries, tStreamFocusInfo::tFocusEntries &lowEntries)
{
    tFocusLOD sortBuffer[kMaxLowFocusEntries];

    highEntries.mNumEntries = 0;
    lowEntries.mNumEntries = 0;


    const rw::math::vpu::Vector3 focusExtent(kFocusBoxRadius, kFocusBoxHeight, kFocusBoxRadius);
    assman::cAssetID collectionID = assman::kInvalidCollectionID;
    uint32_t collectionIndex = (uint32_t)(-1);

    // The collection cell the focus is in: its current one if the focus box still touches it.
    rw::collision::Octree::BBoxQuery query(mOctree, AABBox(focus->mPos - focusExtent, focus->mPos + focusExtent));
    unsigned int entry;

    while (query.GetNext(entry))
    {
        if (mOctreeInfoVector[entry].mHighID != assman::kInvalidAssetID)
        {
            collectionID = mOctreeInfoVector[entry].mHighID;
            collectionIndex = entry;

            if (collectionID == focus->mCurrentHighID)
                break;
        }
    }

    if (collectionID != assman::kInvalidCollectionID)
    {
        if (collectionID != focus->mCurrentHighID)
        {
            mLimitMemory = false;
        }

        mXMLCollectionMapMutex.Lock();

        XMLCollectionMap::iterator xmlIt = mXMLCollectionMap.find(collectionID);
        if (xmlIt != mXMLCollectionMap.end())
        {
            focus->mUseBoundingBox = 0;
            focus->mCurrentHighID = collectionID;

            XCORE_ASSERT((collectionIndex == (uint32_t)(-1)) || (collectionIndex < kMaxGameOctreeEntries));
            focus->mCollectionIndex = collectionIndex;

            const tXMLCollection &xmlCollection = xmlIt->second;

            for (int i = 0; i < xmlCollection.mHighCount; ++i)
            {
                CollectionOctreeMap::iterator octreeIt = mCollectionOctreeMap.find(xmlCollection.mHighCollectionID[i]);
                if (octreeIt != mCollectionOctreeMap.end())
                {
                    const tOctreeInfo *octreeInfo = octreeIt->second;
                    highEntries.mEntries[highEntries.mNumEntries].mInfoIndex = octreeInfo->mBBoxIndex;
                    highEntries.mEntries[highEntries.mNumEntries].mPos = octreeInfo->mPos;
                    highEntries.mEntries[highEntries.mNumEntries].mDist = rw::math::vpu::Magnitude(focus->mPos - octreeInfo->mPos);
                    highEntries.mEntries[highEntries.mNumEntries].mOffset = octreeInfo->mHighOffset;
                    highEntries.mEntries[highEntries.mNumEntries].mHighID = octreeInfo->mHighID;
                    highEntries.mEntries[highEntries.mNumEntries].mLowID = octreeInfo->mLowID;
                    highEntries.mEntries[highEntries.mNumEntries].mLOD = 0;
                    ++highEntries.mNumEntries;
                }
            }

            if (highEntries.mNumEntries > 1)
            {
                eastl::merge_sort_buffer(highEntries.mEntries, highEntries.mEntries + highEntries.mNumEntries, sortBuffer, FocusLODDistanceCompare);
            }

            // Short of memory (or reduced): keep only the nearest high LOD collections.
            if (mLimitMemory || focus->mReduceStreamFocus)
            {
                if (focus->mReduceStreamFocus)
                {
                    if (highEntries.mNumEntries > 1)
                        highEntries.mNumEntries = 1;
                }
                else
                {
                    if (highEntries.mNumEntries > (unsigned int)kWorldMemoryCollectionLimit)
                        highEntries.mNumEntries = kWorldMemoryCollectionLimit;
                }
            }

            if (!focus->mReduceStreamFocus)
            {
                for (int i = 0; i < xmlCollection.mLowCount; ++i)
                {
                    CollectionOctreeMap::iterator octreeIt = mCollectionOctreeMap.find(xmlCollection.mLowCollectionID[i]);
                    if (octreeIt != mCollectionOctreeMap.end())
                    {
                        const tOctreeInfo *octreeInfo = octreeIt->second;
                        lowEntries.mEntries[lowEntries.mNumEntries].mInfoIndex = octreeInfo->mBBoxIndex;
                        lowEntries.mEntries[lowEntries.mNumEntries].mPos = octreeInfo->mPos;
                        lowEntries.mEntries[lowEntries.mNumEntries].mDist = rw::math::vpu::Magnitude(focus->mPos - octreeInfo->mPos);
                        lowEntries.mEntries[lowEntries.mNumEntries].mOffset = octreeInfo->mLowOffset;
                        lowEntries.mEntries[lowEntries.mNumEntries].mHighID = octreeInfo->mHighID;
                        lowEntries.mEntries[lowEntries.mNumEntries].mLowID = octreeInfo->mLowID;
                        lowEntries.mEntries[lowEntries.mNumEntries].mLOD = 1;
                        ++lowEntries.mNumEntries;
                    }
                }
            }
            mXMLCollectionMapMutex.Unlock();
            return;
        }
        mXMLCollectionMapMutex.Unlock();
    }

    // Not in a listed cell: keep the last result unless the focus already uses its bounding box.
    if (!focus->mUseBoundingBox && !focus->mReduceStreamFocus)
    {
        if (focus->mCurrentHighID != assman::kInvalidCollectionID)
        {
            highEntries = focus->mEntries[0];
            lowEntries = focus->mEntries[1];
            return;
        }
    }

    // The high LOD collections of the cells around the focus.


    const rw::math::vpu::Vector3 boxExtent(kCollectionBoxSize * 0.5f - kFocusBoxRadius, kFocusBoxHeight, kCollectionBoxSize * 0.5f - kFocusBoxRadius);



    focus->mUseBoundingBox = 1;
    rw::collision::Octree::BBoxQuery boxQuery(mOctree, AABBox(focus->mPos - boxExtent, focus->mPos + boxExtent));
    unsigned int boxEntry;
    while (boxQuery.GetNext(boxEntry))
    {
        if (mOctreeInfoVector[boxEntry].mHighID != assman::kInvalidAssetID)
        {
            XCORE_ASSERT(highEntries.mNumEntries < (uint32_t)kMaxHighFocusEntries);

            const tOctreeInfo &octreeInfo = mOctreeInfoVector[boxEntry];
            highEntries.mEntries[highEntries.mNumEntries].mInfoIndex = octreeInfo.mBBoxIndex;
            highEntries.mEntries[highEntries.mNumEntries].mPos = octreeInfo.mPos;
            highEntries.mEntries[highEntries.mNumEntries].mDist = rw::math::vpu::Magnitude(focus->mPos - octreeInfo.mPos);
            highEntries.mEntries[highEntries.mNumEntries].mOffset = octreeInfo.mHighOffset;
            highEntries.mEntries[highEntries.mNumEntries].mHighID = mOctreeInfoVector[boxEntry].mHighID;
            highEntries.mEntries[highEntries.mNumEntries].mLowID = assman::kInvalidCollectionID;
            highEntries.mEntries[highEntries.mNumEntries].mLOD = 0;
            ++highEntries.mNumEntries;
        }
    }

    if (highEntries.mNumEntries != 0)
    {
        if (highEntries.mNumEntries > 4)
            highEntries.mNumEntries = 4;

        if (highEntries.mNumEntries > 1)
        {
            eastl::merge_sort_buffer(highEntries.mEntries, highEntries.mEntries + highEntries.mNumEntries, sortBuffer, FocusLODDistanceCompare);
        }

        // The nearest cell becomes the focus's current collection.
        XCORE_ASSERT(highEntries.mEntries[0].mInfoIndex < kMaxGameOctreeEntries);

        focus->mCurrentHighID = highEntries.mEntries[0].mHighID;
        focus->mCollectionIndex = highEntries.mEntries[0].mInfoIndex;
    }
    else
    {
        focus->mCurrentHighID = assman::kInvalidCollectionID;
        focus->mCollectionIndex = (uint32_t)(-1);
    }


}


/**
  \brief Updates a focus's loaded entries to a new set: requests the unload of every entry that is no longer
         wanted and the load of every new one (both lists ordered by octree info index), and keeps the result.
  \param focus         The focus.
  \param focusEntries  The focus's current entries (one LOD); receives the updated set.
  \param newEntries    The entries the focus now wants (sorted here).
*/
// 0x828ACF98
#line 286
void cAssetStreamSystem::ProcessEntries(tStreamFocus *focus, tStreamFocusInfo::tFocusEntries &focusEntries, tStreamFocusInfo::tFocusEntries &newEntries)
{
    if (newEntries.mNumEntries > 1)
    {
        tFocusLOD tmp[kMaxLowFocusEntries];
        eastl::merge_sort_buffer(newEntries.mEntries, newEntries.mEntries + newEntries.mNumEntries, tmp, eastl::less<tFocusLOD>());
    }

    tFocusLOD updatedEntries[kMaxLowFocusEntries];
    unsigned int numUpdatedEntries = 0;

    unsigned int i = 0;
    unsigned int j = 0;
    // Merge the sets (both sorted by octree info index): unload the old-only entries, load the new-only ones.
    while ((i < focusEntries.mNumEntries) || (j < newEntries.mNumEntries))
    {
        while ((i < focusEntries.mNumEntries) && ((j >= newEntries.mNumEntries) || (focusEntries.mEntries[i].mInfoIndex < newEntries.mEntries[j].mInfoIndex)))
        {
            const tFocusLOD &entry = focusEntries.mEntries[i++];

            if (entry.mLOD == 0)
                AddHighUnloadRequest(entry.mHighID, entry.mLowID);
            else
                AddLowUnloadRequest(entry.mHighID, entry.mLowID);
        }

        while ((j < newEntries.mNumEntries) && ((i >= focusEntries.mNumEntries) || (newEntries.mEntries[j].mInfoIndex < focusEntries.mEntries[i].mInfoIndex)))
        {
            const tFocusLOD &entry = newEntries.mEntries[j++];

            updatedEntries[numUpdatedEntries++] = entry;

            if (entry.mLOD == 0)
                AddHighLoadRequest(entry.mHighID, entry.mLowID, entry.mDist, entry.mOffset);
            else
                AddLowLoadRequest(entry.mHighID, entry.mLowID, entry.mDist, entry.mOffset);
        }

        while ((i < focusEntries.mNumEntries) && (j < newEntries.mNumEntries) && (focusEntries.mEntries[i].mInfoIndex == newEntries.mEntries[j].mInfoIndex))
        {
            updatedEntries[numUpdatedEntries++] = focusEntries.mEntries[i];
            ++i;
            ++j;
        }
    }

    // Keep the result.
    XCORE_ASSERT(numUpdatedEntries < (kMaxHighFocusEntries + kMaxLowFocusEntries));

    focusEntries.mNumEntries = numUpdatedEntries;
    for (unsigned int k = 0; k < numUpdatedEntries; ++k)
        focusEntries.mEntries[k] = updatedEntries[k];
}

/**
  \brief Runs the stream manager and the queued collection requests: hands finished loads and unloads to
         LoadComplete/UnloadComplete (a high LOD collection with many instances registers its arenas with the
         presentation one by one), then starts the next queued request (unloads first; loads wait for the
         load delay).
*/
// 0x828B3D30
#line 340
void cAssetStreamSystem::UpdateAssetStreamManager()
{


    if (mLoading != kLoading_DisableStreamManager)
    {

        if (mLoadDelay)
            --mLoadDelay;

        if (mLockStreamManagerUpdate.SetValue(1) == 0)  // the loading loops call this from other threads too
        {
            mAssetStreamManager->Update();

            assman::cAssetID collectionID;
            if (!mUnloadCompleteVector.empty())
            {
                collectionID = *mUnloadCompleteVector.begin();
                mUnloadCompleteVector.erase(mUnloadCompleteVector.begin());

                UnloadComplete(collectionID);
            }
            else if (!mLoadCompleteVector.empty())
            {



                collectionID = *mLoadCompleteVector.begin();
                mLoadCompleteVector.erase(mLoadCompleteVector.begin());

                CollectionOctreeMap::iterator imap = mCollectionOctreeMap.find(collectionID);

                if (imap->second->mHighID == collectionID)  // high LOD: its arenas register over the next updates
                {
                    mDeferActiveCollectionID = collectionID;
                    mDeferState = kDeferState_Idle;
                }
                else
                {
                    LoadComplete(collectionID, false);
                }
            }

            if (mDeferActiveCollectionID != assman::kInvalidCollectionID)
            {
                if (mDeferState == kDeferState_Idle)
                {
                    mDeferState = kDeferState_RegisterArenas;

                    // Register the collection's arenas with the presentation thread: now, or one per update
                    // (mDeferArenaActivateVector) for arenas with more than two instances.
                    cCollection *collection = SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetRegistryObject<cCollection>(mDeferActiveCollectionID);
                    XCORE_ASSERT(collection);

                    for (cAssetList::cTypeIterator ia = collection->Begin(assman::kInvalidAssetType); ia.Asset() != NULL; ia.Next(assman::kInvalidAssetType))
                    {
                        cArena *arena = static_cast<cArena *>(ia.Asset()->AssetDataPtr());
                        unsigned int numInstances = 0;

                        for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_EnviroInstance); it.Asset() != NULL; it.Next(kAssetType_EnviroInstance))
                        {
                            if (++numInstances > 2)
                                break;
                        }


                        if (numInstances > 2)
                        {
                            mDeferArenaActivateVector.push_back(ia.Asset()->AssetID());
                        }
                        else
                        {
                            cMsgAssetPresRegArena pmsg(ia.Asset()->AssetID());
                            Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(pmsg);
                        }
                    }
                }

                if (mDeferState == kDeferState_RegisterArenas)
                {
                    if (mDeferArenaActivateVector.begin() == mDeferArenaActivateVector.end())
                    {
                        mDeferState = kDeferState_Complete;

                        LoadComplete(mDeferActiveCollectionID, true);
                        mDeferActiveCollectionID = assman::kInvalidCollectionID;
                    }
                    else
                    {
                        mDeferState = kDeferState_WaitArena;

                        assman::cAssetID arenaID = *mDeferArenaActivateVector.begin();
                        mDeferArenaActivateVector.erase(mDeferArenaActivateVector.begin());

                        // cDeferPresArenaRegCallback sets kDeferState_RegisterArenas again once it is registered.
                        cMsgAssetDeferPresRegArena pmsg(arenaID, &mDeferPresArenaRegCallback);
                        Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(pmsg);
                    }
                }
            }

            if (mActiveCollectionID == assman::kInvalidCollectionID)  // next request: unloads first, loads after the delay
            {
                tRequest request;
                mRequestMutex.Lock();

                for (int lod = 0; lod < 4; ++lod)
                {
                    if (mRequestVector[lod].size())
                    {
                        if ((lod < 2) || (mLoadDelay == 0))
                        {
                            request = *mRequestVector[lod].begin();
                            mRequestVector[lod].erase(mRequestVector[lod].begin());

                            if (request.mLOD)
                                mActiveCollectionID = request.mLowID;
                            else
                                mActiveCollectionID = request.mHighID;
                        }
                        break;
                    }
                }

                mRequestMutex.Unlock();

                if (mActiveCollectionID != assman::kInvalidCollectionID)
                {
                    if (request.mLoad)
                        mAssetStreamManager->LoadCollection(mActiveCollectionID.GetValue(), &mLoadCollectionCallback);
                    else
                        mAssetStreamManager->UnloadCollection(mActiveCollectionID.GetValue(), &mUnloadCollectionCallback);

                    mAssetStreamManager->Update();
                }
            }

            mLockStreamManagerUpdate = 0;
        }
    }
}

/**
  \brief Updates every stream focus: limits memory when the heap runs low, finds and requests the collections
         of each dirty focus, and recounts each focus's loaded collections, load ticks and stall state; then
         updates the proxy map.
*/
// 0x828AD690
#line 482
void cAssetStreamSystem::UpdateAssetStreamSystem()
{
    // Out of graphics memory: keep fewer high LOD collections (FindCollections), and every focus refreshes.
    bool updateFocus = false;
    if (mEnableMemoryLimiting)
    {
        unsigned int heapSize = TheXAllocator::Get().GetHeapSize(1);
        unsigned int freeMemory = heapSize - TheXAllocator::Get().GetHeapSizeAlloced(1);

        if ((freeMemory < ((unsigned int)kWorldMemoryGFXMinFree << 20)) && !mLimitMemory)
        {
            updateFocus = true;
            mLimitMemory = true;
        }

        if (kEnableStreamOscillation && mLimitMemory && (freeMemory > (((unsigned int)kWorldMemoryGFXMinFree - 1) << 20)))
        {
            mLimitMemory = false;
            updateFocus = true;
        }
    }

    if (mOctree != NULL)
    {
        EA::Thread::AutoMutex focusListMutex(mFocusListMutex);













        for (StreamFocusList::iterator it = mStreamFocusList.begin(); it != mStreamFocusList.end(); ++it)
        {
            tStreamFocus *focus = &*it;
            focus->mMutex.Lock();

            unsigned int dirty = focus->mDirty;
            unsigned int stillDirty = dirty;

            if (dirty || updateFocus)
            {
                tStreamFocusInfo::tFocusEntries lowEntries;
                tStreamFocusInfo::tFocusEntries highEntries;

                focus->mStatus.mPos = focus->mPos;
                FindCollections(focus, highEntries, lowEntries);

                if (kStreamUnloadHighLOD)
                    highEntries.mNumEntries = 0;
                if (kStreamUnloadLowLOD)
                    lowEntries.mNumEntries = 0;


                ProcessEntries(focus, focus->mEntries[0], highEntries);
                ProcessEntries(focus, focus->mEntries[1], lowEntries);

                // A focus outside every collection cell stays dirty until it finds one.
                if (focus->mCollectionIndex != (uint32_t)(-1))
                    stillDirty = 0;
            }

            // Count the wanted and the activated collections of each LOD.
            unsigned int highCount = 0;
            unsigned int highLoaded = 0;
            for (unsigned int i = 0; i < focus->mEntries[0].mNumEntries; ++i)
            {
                ++highCount;


                if (mOctreeInfoVector[focus->mEntries[0].mEntries[i].mInfoIndex].mHighActivation == kActivationComplete)
                    ++highLoaded;
            }

            focus->mStatus.mHighCount = highCount;
            focus->mStatus.mHighLoaded = highLoaded;

            unsigned int lowCount = 0;
            unsigned int lowLoaded = 0;

            for (unsigned int i = 0; i < focus->mEntries[1].mNumEntries; ++i)
            {


                if (mOctreeInfoVector[focus->mEntries[1].mEntries[i].mInfoIndex].mHighLoadedCount == 0)
                    ++lowCount;

                if (mOctreeInfoVector[focus->mEntries[1].mEntries[i].mInfoIndex].mLowActivation == kActivationComplete)
                    ++lowLoaded;
            }

            ++focus->mLocalTick;
            focus->mStatus.mLowCount = lowCount;
            focus->mStatus.mLowLoaded = lowLoaded;
            focus->mStatus.mLoadInfo.mLastUpdateTick = focus->mLocalTick;



            CalcStreamLoadTicks(focus->mEntries[0], focus->mEntries[1], focus->mStatus.mLoadInfo.mLoadTicks, focus->mStatus.mLoadInfo.mLoadAllHighTicks, focus->mStatus.mLoadInfo.mLoadClosestHighTicks);

            // Stalled: a collection cell around the focus is not activated yet (or there is none).

            AABBox focusbbox(focus->mPos - rw::math::vpu::Vector3(kStallBoxRadius, kFocusBoxHeight, kStallBoxRadius), focus->mPos + rw::math::vpu::Vector3(kStallBoxRadius, kFocusBoxHeight, kStallBoxRadius));



            unsigned int stalled = 0;
            rw::collision::Octree::BBoxQuery focusquery(mOctree, focusbbox);
            unsigned int infoIndex;

            bool loaded = false;

            while (focusquery.GetNext(infoIndex))
            {
                if (mOctreeInfoVector[infoIndex].mHighID != assman::kInvalidAssetID)
                {
                    loaded = true;

                    if (mOctreeInfoVector[infoIndex].mHighActivation < kActivationComplete)
                    {
                        loaded = false;
                        break;
                    }
                }
            }

            if (!loaded)
                stalled = 1;

            // No collection or nothing wanted: nothing to wait for.
            if (focus->mCurrentHighID == assman::kInvalidCollectionID)
                stalled = 0;
            if (focus->mEntries[0].mNumEntries == 0)
                stalled = 0;

            focus->mStalled = stalled;
            focus->mStatus.mStalled = stalled;


            if (dirty)
                focus->mDirty = stillDirty;
            focus->mMutex.Unlock();
        }
    }

    UpdateProxyMap();
}

/**
  \brief Queues the load of a high LOD collection, or cancels its pending unload. Loads are ordered by stream
         offset while the world loads, else by distance.
  \param highID  The high LOD collection.
  \param lowID   Its low LOD collection.
  \param dist    Its distance from the focus.
  \param offset  Its offset in the stream.
*/
// 0x828AA008
#line 634
void cAssetStreamSystem::AddHighLoadRequest(assman::cAssetID highID, assman::cAssetID lowID, float dist, unsigned __int64 offset)
{
    if (highID == assman::kInvalidCollectionID)
        return;

    EA::Thread::AutoMutex lock(mRequestMutex);

    // A pending unload of the collection is cancelled instead.

    for (RequestVector::iterator it = mRequestVector[kRequest_HighUnload].begin(); it != mRequestVector[kRequest_HighUnload].end(); ++it)
    {


        if (it->mHighID == highID)
        {
            mRequestVector[kRequest_HighUnload].erase(it);
            return;
        }
    }

    tRequest newRequest(highID, lowID, 0, 1, dist, offset);



    if (mLoading == kLoading_Complete)
    {
        for (RequestVector::iterator it = mRequestVector[kRequest_HighLoad].begin(); it != mRequestVector[kRequest_HighLoad].end(); ++it)
        {
            if (it->mDist > dist)
            {
                mRequestVector[kRequest_HighLoad].insert(it, newRequest);
                return;
            }
        }
    }
    else
    {
        for (RequestVector::iterator it = mRequestVector[kRequest_HighLoad].begin(); it != mRequestVector[kRequest_HighLoad].end(); ++it)
        {


            if (it->mOffset > offset)
            {
                mRequestVector[kRequest_HighLoad].insert(it, newRequest);
                return;
            }
        }
    }

    mRequestVector[kRequest_HighLoad].push_back(newRequest);
}

/**
  \brief Queues the load of a low LOD collection, or cancels its pending unload (see AddHighLoadRequest).
  \param highID  Its high LOD collection.
  \param lowID   The low LOD collection.
  \param dist    Its distance from the focus.
  \param offset  Its offset in the stream.
*/
// 0x828AA238
#line 686
void cAssetStreamSystem::AddLowLoadRequest(assman::cAssetID highID, assman::cAssetID lowID, float dist, unsigned __int64 offset)
{
    if (lowID == assman::kInvalidCollectionID)
        return;

    EA::Thread::AutoMutex lock(mRequestMutex);

    // A pending unload of the collection is cancelled instead.
    for (RequestVector::iterator it = mRequestVector[kRequest_LowUnload].begin(); it != mRequestVector[kRequest_LowUnload].end(); ++it)
    {

        if (it->mLowID == lowID)
        {
            mRequestVector[kRequest_LowUnload].erase(it);
            return;
        }
    }



    tRequest newRequest(highID, lowID, 1, 1, dist, offset);

    if (mLoading == kLoading_Complete)
    {
        for (RequestVector::iterator it = mRequestVector[kRequest_LowLoad].begin(); it != mRequestVector[kRequest_LowLoad].end(); ++it)
        {
            if (it->mDist > dist)
            {
                mRequestVector[kRequest_LowLoad].insert(it, newRequest);
                return;
            }
        }
    }
    else
    {
        for (RequestVector::iterator it = mRequestVector[kRequest_LowLoad].begin(); it != mRequestVector[kRequest_LowLoad].end(); ++it)
        {


            if (it->mOffset > offset)
            {
                mRequestVector[kRequest_LowLoad].insert(it, newRequest);
                return;
            }
        }
    }

    mRequestVector[kRequest_LowLoad].push_back(newRequest);
}

/**
  \brief Queues the unload of a high LOD collection, or cancels its pending load.
  \param highID  The high LOD collection.
  \param lowID   Its low LOD collection.
*/
// 0x828AA468
#line 736
void cAssetStreamSystem::AddHighUnloadRequest(assman::cAssetID highID, assman::cAssetID lowID)
{
    if (highID != assman::kInvalidCollectionID)
    {

        EA::Thread::AutoMutex lock(mRequestMutex);

        for (RequestVector::iterator it = mRequestVector[kRequest_HighLoad].begin(); it != mRequestVector[kRequest_HighLoad].end(); ++it)
        {


            if (it->mHighID == highID)
            {
                mRequestVector[kRequest_HighLoad].erase(it);
                return;
            }
        }

        tRequest request(highID, lowID, 0, 0, 0.0f, 0);
        mRequestVector[kRequest_HighUnload].push_back(request);
    }
}

/**
  \brief Queues the unload of a low LOD collection, or cancels its pending load.
  \param highID  Its high LOD collection.
  \param lowID   The low LOD collection.
*/
// 0x828AA5C0
#line 758
void cAssetStreamSystem::AddLowUnloadRequest(assman::cAssetID highID, assman::cAssetID lowID)
{
    if (lowID != assman::kInvalidCollectionID)
    {

        EA::Thread::AutoMutex lock(mRequestMutex);

        for (RequestVector::iterator it = mRequestVector[kRequest_LowLoad].begin(); it != mRequestVector[kRequest_LowLoad].end(); ++it)
        {


            if (it->mLowID == lowID)
            {
                mRequestVector[kRequest_LowLoad].erase(it);
                return;
            }
        }

        tRequest request(highID, lowID, 1, 0, 0.0f, 0);
        mRequestVector[kRequest_LowUnload].push_back(request);
    }
}


/**
  \brief Loads the world stream: its collection map and octree infos (LoadStreamFile), the world octree over
         them, and the stream's xml collection lists (stream file name without path or extension).
  \param filename  The world stream's name.
*/
// 0x828B69A8
#line 780
void cAssetStreamSystem::LoadWorldStreamFile(const char *filename)
{
    XCORE_ASSERT(mOctree == NULL);
    XCORE_ASSERT(mWorldStreamID == kInvalidStreamID);

    char filePath[256];
    char convertedFilePath[256];

    sprintf(filePath, "data\\content/world/stream/%s", filename);
    xcore::ConvertSlashes(filePath, convertedFilePath);
    mWorldStreamID = LoadStreamFile(convertedFilePath);

    mWorldBBox = mOctreeInfoVector[0].mBBox;  // every cell's box, grown by a cell on each side
    for (unsigned int i = 1; i < mNumOctreeInfo; ++i)
        mWorldBBox.Union(mOctreeInfoVector[i].mBBox);

    const rw::math::vpu::Vector3 border(kCollectionBoxSize, kCollectionBoxSize, kCollectionBoxSize);
    mWorldBBox.m_min = mWorldBBox.m_min - border;
    mWorldBBox.m_max = mWorldBBox.m_max + border;

    rw::Resource resource = TheXAllocator::Get().GetResourceAllocator(kMemCategory_AssMan).Allocate(rw::collision::Octree::GetResourceDescriptor(kMaxGameOctreeEntries, mWorldBBox));

    mOctree = rw::collision::Octree::Initialize(resource, kMaxGameOctreeEntries, mWorldBBox);
    XCORE_ASSERT(mOctree != NULL);

    for (unsigned int i = 0; i < mNumOctreeInfo; ++i)
        mOctree->Insert(i, mOctreeInfoVector[i].mBBox);

    sprintf(filePath, "data\\stream/%s.xml", filename);
    xcore::ConvertSlashes(filePath, convertedFilePath);
    xcore::ASyncLoadOp *op = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get().ASyncLoad(convertedFilePath, EA::Allocator::MEM_PERM, 16, NULL, NULL, 0);

    while (op->GetStatus() != xcore::kASyncLoadStatus_Complete)
    {
        if (op->GetStatus() == xcore::kASyncLoadStatus_Failed)
            break;

        EA::Thread::ThreadSleep(1);
    }

    if (op->GetStatus() == xcore::kASyncLoadStatus_Complete)
    {
        void *data;
        op->Release(&data, NULL);

        ParseStreamXML(static_cast<char *>(data), NULL);
        operator delete(data);

        // Every high LOD collection of the stream should be listed in the xml.
        for (CollectionOctreeMap::iterator cmap = mCollectionOctreeMap.begin(); cmap != mCollectionOctreeMap.end(); ++cmap)
        {

            const tOctreeInfo *octreeInfo = cmap->second;

            if (cmap->first == octreeInfo->mHighID)
            {
                if (mXMLCollectionMap.find(cmap->first) == mXMLCollectionMap.end())
                {

                    int x = (int)floor(octreeInfo->mPos.GetX() + 0.5f);
                    int z = (int)floor(octreeInfo->mPos.GetZ() + 0.5f);
                    XCORE_PRINT("Asset", "Missing high lod collection in stream xml file c%d_%d_high 0x%I64x 0x%I64x\n", x, z, octreeInfo->mHighID, octreeInfo->mLowID);
                }
            }
        }
    }

}

/// Unloads the world stream: its collection map, octree infos and octree.
// 0x828B70B0
#line 849
void cAssetStreamSystem::UnloadWorldStreamFile()
{
    XCORE_ASSERT(mWorldStreamID != kInvalidStreamID);

    UnloadStreamFile(mWorldStreamID);
    mWorldStreamID = kInvalidStreamID;

    mCollectionOctreeMap.clear();
    mMinimapMap.clear();

    for (unsigned int i = 0; i < mNumOctreeInfo; ++i)
        mOctree->Remove(i);
    mNumOctreeInfo = 0;


    mOctree->Release();
    TheXAllocator::Get().GetResourceAllocator(kMemCategory_AssMan).Free(mOctree);
    mOctree = NULL;


    mWorldBBox = AABBox(rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f), rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f));
}

/**
  \brief Loads the proxy world stream (the low detail hulls shown far away): matches each proxy collection to
         the octree info of the high or low LOD collection of its cell and loads it.
  \param filename  The proxy stream's name.
*/
// 0x828B45A0
#line 872
void cAssetStreamSystem::LoadProxyWorldStreamFile(const char *filename)
{
    XCORE_ASSERT(mProxyWorldStreamID == kInvalidStreamID);

    char fileName[256];

    sprintf(fileName, "data\\content/world/stream/%s", filename);
    mProxyWorldStreamID = mAssetStreamManager->LoadStream(fileName);

    while (!mAssetStreamManager->IsStreamLoaded(mProxyWorldStreamID))
    {
        UpdateAssetStreamManager();
        EA::Thread::ThreadSleep(1);
    }

    // The proxy stream's collection space: one bounding box per collection.
    char tmp[256];


    sprintf(tmp, "%s.%s", fileName, assman::XenonStreamSpaceExt());

    assman::tCollectionSpaceHeader *data = static_cast<assman::tCollectionSpaceHeader *>(mFileLoader->SyncLoad(tmp, NULL, EA::Allocator::MEM_TEMP, 16, &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Asset)));
    XCORE_ASSERT(data);

    assman::tCollectionSpaceEntry *entries = reinterpret_cast<assman::tCollectionSpaceEntry *>(data + 1);


    for (unsigned int i = 0; i < data->m_uiNumCollections; ++i)
    {
        if (entries[i].m_LOD == 0)
        {
            const assman::tCollectionSpaceEntry &entry = entries[i];
            rw::math::vpu::Vector3 bbMin(entry.m_HullAABBMin.x, entry.m_HullAABBMin.y, entry.m_HullAABBMin.z);
            rw::math::vpu::Vector3 bbMax(entry.m_HullAABBMax.x, entry.m_HullAABBMax.y, entry.m_HullAABBMax.z);

            rw::math::vpu::Vector3 pos = bbMin + (bbMax - bbMin) * 0.5f;

            // The cell (collection name c<x>_<z>) the proxy covers.

            int x = (int)floor(pos.GetX() + 0.5f);
            int z = (int)floor(pos.GetZ() + 0.5f);

            XCORE_PRINT("Asset", "Proxy collection_xz 0x%I64x (%f, %f) (%d, %d)\n", entry.m_Id, (float)pos.GetX(), (float)pos.GetZ(), x, z);
            XCORE_PRINT("Asset", "Proxy collection_bb 0x%I64x (%f, %f) (%f, %f)\n", entry.m_Id, (float)bbMin.GetX(), (float)bbMin.GetZ(), (float)bbMax.GetX(), (float)bbMax.GetZ());

            sprintf(tmp, "c%d_%d_high", x, z);
            assman::cAssetID highID(tmp);
            tProxyInfo proxyInfo;


            CollectionOctreeMap::iterator imap = mCollectionOctreeMap.find(highID);
            if (imap != mCollectionOctreeMap.end())
            {
                tOctreeInfo *octreeInfo = imap->second;
                XCORE_ASSERT(octreeInfo->mProxyID == assman::kInvalidCollectionID);
                proxyInfo.mOctreeInfo = octreeInfo;
                octreeInfo->mProxyID = entry.m_Id;

                mProxyMap.insert(eastl::make_pair(entry.m_Id, proxyInfo));

                XCORE_PRINT("Asset", "Proxy found high 0x%I64x 0x%I64x (%d, %d)\n", entry.m_Id, (unsigned __int64)highID, x, z);
            }
            else
            {
                sprintf(tmp, "c%d_%d_low", x, z);
                assman::cAssetID lowID(tmp);

                CollectionOctreeMap::iterator imap = mCollectionOctreeMap.find(lowID);
                if (imap != mCollectionOctreeMap.end())
                {
                    tOctreeInfo *octreeInfo = imap->second;
                    XCORE_ASSERT(octreeInfo->mProxyID == assman::kInvalidCollectionID);
                    proxyInfo.mOctreeInfo = octreeInfo;
                    octreeInfo->mProxyID = entry.m_Id;

                    mProxyMap.insert(eastl::make_pair(entry.m_Id, proxyInfo));

                    XCORE_PRINT("Asset", "Proxy found low 0x%I64x 0x%I64x (%d, %d)\n", entry.m_Id, (unsigned __int64)lowID, x, z);
                }
                else
                {
                    mProxyMap.insert(eastl::make_pair(entry.m_Id, proxyInfo));
                    XCORE_PRINT("Asset", "Proxy missed 0x%I64x (%d, %d)\n", entry.m_Id, x, z);
                }
            }

            mAssetStreamManager->LoadCollection(entry.m_Id, NULL);
        }
    }
    while (mAssetStreamer->PendingRequests())
    {
        UpdateAssetStreamManager();
        EA::Thread::ThreadSleep(1);
    }

    delete[] data;

    mProxyActive = 0;
    mProxyDirty = 0;
}

/// Unloads the proxy world stream and its collections.
// 0x828B72B0
#line 973
void cAssetStreamSystem::UnloadProxyWorldStreamFile()
{
    if (mProxyWorldStreamID != kInvalidStreamID)
    {
        for (ProxyMap::iterator imap = mProxyMap.begin(); imap != mProxyMap.end(); ++imap)
            mAssetStreamManager->UnloadCollection(imap->first, NULL);

        while (mAssetStreamer->PendingRequests())
        {
            mAssetStreamManager->Update();
            EA::Thread::ThreadSleep(1);
        }

        UnloadStreamFile(mProxyWorldStreamID);
        mProxyWorldStreamID = kInvalidStreamID;

        mProxyMap.clear();
        mActiveProxyMap.clear();
    }
}

/// Shows the proxy collections (UpdateProxyMap activates them).
// 0x82881770
#line 994
void cAssetStreamSystem::InitProxyStreamCollections()
{
    mProxyActive = 1;
    mProxyDirty = 1;
}

/// Hides every proxy collection and waits until the requests are done.
// 0x828A5930
#line 1000
void cAssetStreamSystem::PurgeProxyStreamCollections()
{
    mProxyActive = 0;

    ActiveProxyMap::iterator imap = mActiveProxyMap.begin();
    while (imap != mActiveProxyMap.end())
    {
        DeactivateProxy(imap->first);
        imap = mActiveProxyMap.erase(imap);
    }

    while (mAssetStreamer->PendingRequests())
        EA::Thread::ThreadSleep(1);
}


/**
  \brief Loads a collection stream through the stream manager and waits for it; then reads its collection
         space (an octree info per collection cell, the high and low LOD collections of a cell sharing one)
         and its minimap positions.
  \param filename  The stream file, without extension.
  \return          The stream's ID.
*/
// 0x828B4E70
#line 1015
assman::cHashedID cAssetStreamSystem::LoadStreamFile(const char *filename)
{
    assman::cHashedID streamID = mAssetStreamManager->LoadStream(filename);

    while (!mAssetStreamManager->IsStreamLoaded(streamID))
    {
        UpdateAssetStreamManager();
        EA::Thread::ThreadSleep(1);
    }

    // The collection space: the bounding boxes and LOD of every collection.
    char tmp[256];


    sprintf(tmp, "%s.%s", filename, assman::XenonStreamSpaceExt());

    void *data = mFileLoader->SyncLoad(tmp, NULL, EA::Allocator::MEM_TEMP, 16, &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Asset));
    XCORE_ASSERT(data);

    const assman::tCollectionSpaceHeader *space = static_cast<const assman::tCollectionSpaceHeader *>(data);
    XCORE_ASSERT((mNumOctreeInfo + space->m_uiNumCollections) < kMaxGameOctreeEntries);

    const assman::tCollectionSpaceEntry *entry = reinterpret_cast<const assman::tCollectionSpaceEntry *>(space + 1);

    for (unsigned int i = 0; i < space->m_uiNumCollections; ++i, ++entry)
    {
        // The collection's hull and geometry boxes, its cell centre and the cell's name (c<x>_<z>).
        assman::cAssetID id = entry->m_Id;
        char name[32];



















        rw::math::vpu::Vector3 bbmin(entry->m_HullAABBMin.x, entry->m_HullAABBMin.y, entry->m_HullAABBMin.z);
        rw::math::vpu::Vector3 bbmax(entry->m_HullAABBMax.x, entry->m_HullAABBMax.y, entry->m_HullAABBMax.z);
        rw::math::vpu::Vector3 geobbmin(entry->m_GeoAABBMin.x, entry->m_GeoAABBMin.y, entry->m_GeoAABBMin.z);
        rw::math::vpu::Vector3 geobbmax(entry->m_GeoAABBMax.x, entry->m_GeoAABBMax.y, entry->m_GeoAABBMax.z);
        AABBox aabbox(bbmin, bbmax);
        rw::math::vpu::Vector3 pos = bbmin + (bbmax - bbmin) * 0.5f;
        int x = (int)floor(pos.GetX() + 0.5f);
        int z = (int)floor(pos.GetZ() + 0.5f);
        sprintf(name, (entry->m_LOD == 0) ? "c%d_%d_high" : "c%d_%d_low", x, z);
        assman::cAssetID newID(name);

        XCORE_ASSERT(id == newID);

        // The cell's octree info, if the other LOD of the cell made it already.
        unsigned int infoIndex;

        for (infoIndex = 0; infoIndex < mNumOctreeInfo; ++infoIndex)
        {
            const tOctreeInfo &octreeInfo = mOctreeInfoVector[infoIndex];
            if ((octreeInfo.mBBox.m_min.GetX() == bbmin.GetX()) && (octreeInfo.mBBox.m_min.GetZ() == bbmin.GetZ())
                && (octreeInfo.mBBox.m_max.GetX() == bbmax.GetX()) && (octreeInfo.mBBox.m_max.GetZ() == bbmax.GetZ()))
            {
                break;
            }
        }


        if (infoIndex < mNumOctreeInfo)
        {


            if (entry->m_LOD)
            {
                mOctreeInfoVector[infoIndex].mLowID = id;
                mOctreeInfoVector[infoIndex].mLowOffset = mAssetStreamManager->GetStreamOffset(id);
                mOctreeInfoVector[infoIndex].mLowTicks = mAssetStreamManager->GetStreamSize(id) / kStreamBytesPerTick;
            }
            else
            {
                mOctreeInfoVector[infoIndex].mHighID = id;
                mOctreeInfoVector[infoIndex].mHighOffset = mAssetStreamManager->GetStreamOffset(id);
                mOctreeInfoVector[infoIndex].mHighTicks = mAssetStreamManager->GetStreamSize(id) / kStreamBytesPerTick;
            }

            mCollectionOctreeMap.insert(CollectionOctreeMap::value_type(id, &mOctreeInfoVector[infoIndex]));
        }
        else
        {
            XCORE_ASSERT(mNumOctreeInfo < kMaxGameOctreeEntries);
            mCollectionOctreeMap.insert(CollectionOctreeMap::value_type(id, &mOctreeInfoVector[mNumOctreeInfo]));

            if (entry->m_LOD)
            {
                mOctreeInfoVector[mNumOctreeInfo].mLowID = id;
                mOctreeInfoVector[mNumOctreeInfo].mHighID = assman::kInvalidCollectionID;
                mOctreeInfoVector[mNumOctreeInfo].mHighTicks = 0;
                mOctreeInfoVector[mNumOctreeInfo].mLowOffset = mAssetStreamManager->GetStreamOffset(id);
                mOctreeInfoVector[mNumOctreeInfo].mLowTicks = mAssetStreamManager->GetStreamSize(id) / kStreamBytesPerTick;
            }
            else
            {
                mOctreeInfoVector[mNumOctreeInfo].mLowID = assman::kInvalidCollectionID;
                mOctreeInfoVector[mNumOctreeInfo].mLowTicks = 0;
                mOctreeInfoVector[mNumOctreeInfo].mHighID = id;
                mOctreeInfoVector[mNumOctreeInfo].mHighOffset = mAssetStreamManager->GetStreamOffset(id);
                mOctreeInfoVector[mNumOctreeInfo].mHighTicks = mAssetStreamManager->GetStreamSize(id) / kStreamBytesPerTick;
            }

            mOctreeInfoVector[mNumOctreeInfo].mProxyID = assman::kInvalidCollectionID;
            mOctreeInfoVector[mNumOctreeInfo].mBBox = aabbox;
            mOctreeInfoVector[mNumOctreeInfo].mGeoBBox = AABBox(geobbmin, geobbmax);
            mOctreeInfoVector[mNumOctreeInfo].mPos = pos;
            mOctreeInfoVector[mNumOctreeInfo].mHighLoadedCount = 0;
            mOctreeInfoVector[mNumOctreeInfo].mLowLoadedCount = 0;
            mOctreeInfoVector[mNumOctreeInfo].mHighActivated = 0;
            mOctreeInfoVector[mNumOctreeInfo].mLowActivated = 0;
            mOctreeInfoVector[mNumOctreeInfo].mHighActivation = 0;
            mOctreeInfoVector[mNumOctreeInfo].mLowActivation = 0;
            // Two statements: in one (`v[n].x = n++;`) the order of the index and the increment is
            // unspecified before C++17 and right-first since: clang stored the index into the next
            // cell's info (mBBoxIndex one too small everywhere), so the focus counted activations of
            // the wrong cells and the world stream never finished loading. The console compiler
            // evaluated the subscript first.
            mOctreeInfoVector[mNumOctreeInfo].mBBoxIndex = mNumOctreeInfo;
            ++mNumOctreeInfo;
        }
    }

    delete[] static_cast<char *>(data);

    // The minimap position of every collection.
    sprintf(tmp, "%s.%s", filename, assman::XenonStreamMiniMapExt());
    data = mFileLoader->SyncLoad(tmp, NULL, EA::Allocator::MEM_PERM, 16, &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Asset));
    if (data)
    {
        const assman::tMiniMapHeader *minimap = static_cast<const assman::tMiniMapHeader *>(data);
        const assman::tMiniMapEntry *pos = reinterpret_cast<const assman::tMiniMapEntry *>(minimap + 1);

        XCORE_ASSERT(minimap->m_uiNumMiniMaps<kMaxMiniMapTextures);

        for (unsigned int i = 0; i < minimap->m_uiNumMiniMaps; ++i, ++pos)
        {
            mMinimapMap.insert(eastl::make_pair(assman::cAssetID(pos->m_Id), tMinimapPosition(pos->m_fX, pos->m_fY)));
        }

        delete[] static_cast<char *>(data);
    }

    return streamID;
}

/**
  \brief Unloads a collection stream and waits until the stream manager has let it go.
  \param streamID  The stream (LoadStreamFile's result).
*/
// 0x828B6550
#line 1169
void cAssetStreamSystem::UnloadStreamFile(assman::cHashedID streamID)
{
    XCORE_ASSERT(mLoading == kLoading_Complete);

    mAssetStreamManager->UnloadStream(streamID);

    while (!mAssetStreamManager->IsStreamUnloaded(streamID))
    {
        UpdateAssetStreamManager();
        EA::Thread::ThreadSleep(1);
    }
}

/**
  \brief Creates a stream focus (a point the world streams around), dirty so the next update finds its
         collections.
  \param pos     Its position.
  \param locked  Whether it stays where it is (MoveStreamFocus ignores it).
  \return        The focus.
*/
// 0x8289A838
#line 1182
tStreamFocus *cAssetStreamSystem::AddStreamFocus(const rw::math::vpu::Vector3 &pos, bool locked)
{
    tStreamFocus *focus = new (kMemCategory_AssMan, "tStreamFocus", EA::Allocator::MEM_PERM) tStreamFocus;
    focus->mMutex.Lock();

    focus->mPos = pos;
    focus->mLocked = locked;
    focus->mDirty = 1;
    focus->mStalled = 1;
    focus->mUseBoundingBox = 0;
    focus->mReduceStreamFocus = 0;
    focus->mCurrentHighID = assman::kInvalidCollectionID;
    focus->mCollectionIndex = (uint32_t)(-1);
    focus->mLocalTick = 0;
    focus->mEntries[1].mNumEntries = 0;
    focus->mEntries[0].mNumEntries = 0;

    focus->mStatus.mPos = pos;
    focus->mStatus.mLowCount = 0;
    focus->mStatus.mLowLoaded = 0;
    focus->mStatus.mHighCount = 0;
    focus->mStatus.mHighLoaded = 0;
    focus->mStatus.mStalled = 1;
    focus->mStatus.mLoadInfo.mLoadTicks = 0;
    focus->mStatus.mLoadInfo.mLoadAllHighTicks = 0;
    focus->mStatus.mLoadInfo.mLoadClosestHighTicks = 0;
    focus->mStatus.mLoadInfo.mLastUpdateTick = 0;
    rw::core::stdc::MemFill8(focus->mEntries, 0, sizeof(focus->mEntries));

    mFocusListMutex.Lock();
    mStreamFocusList.push_back(*focus);
    mFocusListMutex.Unlock();

    focus->mMutex.Unlock();
    return focus;
}

/**
  \brief Removes a stream focus: unloads the collections it wanted and deletes it.
  \param focus  The focus (AddStreamFocus's result).
*/
// 0x828AA720
#line 1220
void cAssetStreamSystem::RemStreamFocus(tStreamFocus *focus)
{
    XCORE_ASSERT(focus);

    mFocusListMutex.Lock();
    mStreamFocusList.remove(*focus);
    mFocusListMutex.Unlock();

    focus->mMutex.Lock();

    for (unsigned int i = 0; i < focus->mEntries[1].mNumEntries; ++i)
    {
        AddLowUnloadRequest(focus->mEntries[1].mEntries[i].mHighID, focus->mEntries[1].mEntries[i].mLowID);
    }

    for (unsigned int i = 0; i < focus->mEntries[0].mNumEntries; ++i)
    {
        AddHighUnloadRequest(focus->mEntries[0].mEntries[i].mHighID, focus->mEntries[0].mEntries[i].mLowID);
    }

    focus->mMutex.Unlock();

    delete focus;
}

/**
  \brief Moves a stream focus (an unlocked one; it gets dirty if the position changes).
  \param focus  The focus.
  \param pos    Its new position.
*/
// 0x828817A8
#line 1247
void cAssetStreamSystem::MoveStreamFocus(tStreamFocus *focus, const rw::math::vpu::Vector3 &pos)
{
    XCORE_ASSERT(focus);
    EA::Thread::AutoMutex lock(focus->mMutex);

    if (!focus->mLocked)
    {
        if (pos != focus->mPos)
        {
            focus->mPos = pos;
            focus->mDirty = 1;
        }
    }
}

/// Makes a stream focus want only its nearest high LOD collection and no low LOD ones.
// 0x82881870
#line 1262
void cAssetStreamSystem::ReduceStreamFocus(tStreamFocus *focus)
{
    XCORE_ASSERT(focus);
    focus->mMutex.Lock();

    focus->mReduceStreamFocus = 1;
    focus->mDirty = 1;
    focus->mMutex.Unlock();
}

/// Undoes ReduceStreamFocus.
// 0x828818E8
#line 1271
void cAssetStreamSystem::RestoreStreamFocus(tStreamFocus *focus)
{
    XCORE_ASSERT(focus);
    focus->mMutex.Lock();

    focus->mReduceStreamFocus = 0;
    focus->mDirty = 1;
    focus->mMutex.Unlock();
}

/**
  \brief A stream focus's position.
  \param focus  The focus.
  \param pos    Receives its position.
*/
// 0x82881968
#line 1280
void cAssetStreamSystem::GetStreamFocus(const tStreamFocus *focus, rw::math::vpu::Vector3 &pos) const
{
    XCORE_ASSERT(focus);
    const_cast<tStreamFocus *>(focus)->mMutex.Lock();
    pos = focus->mPos;
    const_cast<tStreamFocus *>(focus)->mMutex.Unlock();
}

/**
  \brief The collection cell a stream focus is in.
  \param focus  The focus.
  \param x      Receives the cell's x (0 outside every cell).
  \param z      Receives the cell's z (0 outside every cell).
  \return       Whether the focus is in a cell.
*/
// 0x8288AED8
#line 1288
bool cAssetStreamSystem::GetStreamFocusCell(tStreamFocus *focus, int &x, int &z)
{
    XCORE_ASSERT(focus);
    focus->mMutex.Lock();

    if (focus->mCollectionIndex != (uint32_t)(-1))
    {
        unsigned int collectionIndex = focus->mCollectionIndex;
        x = (int)floor(mOctreeInfoVector[collectionIndex].mPos.GetX() + 0.5f);
        z = (int)floor(mOctreeInfoVector[collectionIndex].mPos.GetZ() + 0.5f);
        focus->mMutex.Unlock();
        return true;
    }

    x = 0;
    z = 0;
    focus->mMutex.Unlock();
    return false;
}

/**
  \brief The centre of the collection cell a stream focus is in.
  \param focus  The focus.
  \param pos    Receives the cell's centre (100, 100, 100 outside every cell).
  \return       Whether the focus is in a cell.
*/
// 0x8288B090
#line 1307
bool cAssetStreamSystem::GetStreamFocusCenter(tStreamFocus *focus, rw::math::vpu::Vector3 &pos)
{
    XCORE_ASSERT(focus);
    focus->mMutex.Lock();

    if (focus->mCollectionIndex != (uint32_t)(-1))
    {
        unsigned int collectionIndex = focus->mCollectionIndex;
        pos = mOctreeInfoVector[collectionIndex].mPos;
        focus->mMutex.Unlock();
        return true;
    }

    pos = rw::math::vpu::Vector3(100.0f, 100.0f, 100.0f);
    focus->mMutex.Unlock();
    return false;
}

/**
  \brief Whether everything a stream focus wants is loaded and activated, with no load queued.
  \param focus  The focus.
  \return       Whether the focus is loaded.
*/
// 0x8288B190
#line 1325
bool cAssetStreamSystem::IsStreamFocusLoaded(tStreamFocus *focus)
{

    XCORE_ASSERT(focus);
    focus->mMutex.Lock();

    if (focus->mDirty)
    {
        focus->mMutex.Unlock();
        return false;
    }
    if (focus->mStatus.mLowCount != focus->mStatus.mLowLoaded)
    {
        focus->mMutex.Unlock();
        return false;
    }
    if (focus->mStatus.mHighCount != focus->mStatus.mHighLoaded)
    {
        focus->mMutex.Unlock();
        return false;
    }
    focus->mMutex.Unlock();

    mRequestMutex.Lock();
    if (mRequestVector[kRequest_HighLoad].size())
    {
        mRequestMutex.Unlock();
        return false;
    }
    if (mRequestVector[kRequest_LowLoad].size())
    {
        mRequestMutex.Unlock();
        return false;
    }
    mRequestMutex.Unlock();

    return true;
}

/**
  \brief Whether a stream focus moved or changed since its collections were last found.
  \param focus  The focus.
  \return       Whether it is dirty.
*/
// 0x828819E0
#line 1354
bool cAssetStreamSystem::IsStreamFocusDirty(tStreamFocus *focus)
{
    XCORE_ASSERT(focus);
    focus->mMutex.Lock();
    bool dirty = (focus->mDirty != 0);
    focus->mMutex.Unlock();
    return dirty;
}

/**
  \brief How long (in load ticks) a stream focus would need to load what it wants at another position.
  \param focus  The focus.
  \param pos    The position.
  \return       The load ticks (0 for a locked focus).
*/
// 0x828AA8A8
#line 1362
unsigned int cAssetStreamSystem::StreamFocusRequiresLoading(const tStreamFocus *focus, const rw::math::vpu::Vector3 &pos)
{
    const_cast<tStreamFocus *>(focus)->mMutex.Lock();
    tStreamFocusInfo tmpFocus(*focus);
    const_cast<tStreamFocus *>(focus)->mMutex.Unlock();

    if (tmpFocus.mLocked)
        return 0;

    tStreamFocusInfo::tFocusEntries lowEntries;
    tStreamFocusInfo::tFocusEntries highEntries;
    tmpFocus.mPos = pos;
    FindCollections(&tmpFocus, highEntries, lowEntries);

    unsigned int totalticks;
    unsigned int highticks;
    unsigned int closesthighticks;
    CalcStreamLoadTicks(highEntries, lowEntries, totalticks, highticks, closesthighticks);

    return totalticks;
}

/**
  \brief The box around a stream focus's high LOD collections' geometry (and a cell around the focus).
  \param focus   The focus.
  \param aabbox  Receives the box.
*/
// 0x8288B4B8
#line 1387
void cAssetStreamSystem::GetStreamFocusHiLodAABBox(tStreamFocus *focus, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &aabbox)
{
    XCORE_ASSERT(focus);

    focus->mMutex.Lock();

    const rw::math::vpu::Vector3 extent(kCollectionBoxSize, kFocusBoxHeight, kCollectionBoxSize);
    aabbox = AABBox(focus->mPos - extent, focus->mPos + extent);

    for (unsigned int i = 0; i < focus->mEntries[0].mNumEntries; ++i)
    {
        aabbox.Union(mOctreeInfoVector[focus->mEntries[0].mEntries[i].mInfoIndex].mGeoBBox);
    }

    focus->mMutex.Unlock();
}

/**
  \brief Whether a collection request is active or queued here or in the streamer.
  \return  Whether requests are pending.
*/
// 0x82892778
#line 1404
bool cAssetStreamSystem::PendingRequests()
{
    mRequestMutex.Lock();

    if (mActiveCollectionID != assman::kInvalidCollectionID)
    {
        mRequestMutex.Unlock();
        return true;
    }

    for (int lod = 0; lod < 4; ++lod)
    {
        if (mRequestVector[lod].size())
        {
            mRequestMutex.Unlock();
            return true;
        }
    }

    mRequestMutex.Unlock();
    return mAssetStreamer->PendingRequests();
}

/**
  \brief A collection's position on the minimap.
  \param assetID  The collection.
  \param x        Receives its x (0 if it has none).
  \param y        Receives its y (0 if it has none).
  \return         Whether it has a minimap position.
*/
// 0x828A04D0
#line 1422
bool cAssetStreamSystem::GetMinimapAssetPosition(assman::cAssetID assetID, float &x, float &y)
{
    MinimapMap::iterator imap = mMinimapMap.find(assetID);

    if (imap != mMinimapMap.end())
    {
        x = imap->second.mX;
        y = imap->second.mY;
        return true;
    }

    x = 0.0f;
    y = 0.0f;
    return false;
}

/**
  \brief The centre of a collection's cell.
  \param collectionID  The collection (must be in the world stream).
  \return              Its cell's centre.
*/
// 0x828A0570
#line 1440
rw::math::vpu::Vector3 cAssetStreamSystem::GetCollectionPos(assman::cAssetID collectionID)
{
    CollectionOctreeMap::iterator imap = mCollectionOctreeMap.find(collectionID);
    XCORE_ASSERT(imap != mCollectionOctreeMap.end());

    return imap->second->mPos;
}


/**
  \brief A collection finished loading: counts it loaded and activates it (a low LOD collection unless its
         cell's high LOD one is active; a high LOD collection replacing its cell's low LOD one), then updates
         the cell's proxy and sends the presentation message.
  \param collectionID  The collection.
  \param deferred      Whether its arenas registered with the presentation one by one (high LOD only).
*/
// 0x828A5AD0
#line 1449
void cAssetStreamSystem::LoadComplete(assman::cAssetID collectionID, bool deferred)
{
    mActiveCollectionID = assman::kInvalidCollectionID;

    CollectionOctreeMap::iterator imap = mCollectionOctreeMap.find(collectionID);
    XCORE_ASSERT(imap != mCollectionOctreeMap.end());

    tOctreeInfo *octreeInfo = imap->second;

    if (octreeInfo->mLowID == collectionID)
    {
        XCORE_ASSERT(!deferred);

        assman::cAssetID activateLowID = assman::kInvalidCollectionID;
        ++octreeInfo->mLowLoadedCount;


        if (!octreeInfo->mHighActivated && !octreeInfo->mLowActivated)
        {
            activateLowID = octreeInfo->mLowID;
            octreeInfo->mLowActivated = 1;
        }

        if (activateLowID != assman::kInvalidCollectionID)
        {
            cLowCollectionLoadedCallback *simCallback = new (kMemCategory_AssMan, "cLowCollectionLoadedCallback", EA::Allocator::MEM_PERM) cLowCollectionLoadedCallback(this);
            cLowCollectionLoadedCallback *presCallback = new (kMemCategory_AssMan, "cLowCollectionLoadedCallback", EA::Allocator::MEM_PERM) cLowCollectionLoadedCallback(this);
            mAssetStreamManager->NotifyCollectionReg(activateLowID, 1, false, simCallback, presCallback);

            XCORE_PRINT("Asset", "Low activate 0x%I64x\n", (unsigned __int64)activateLowID);
        }
    }
    else
    {
        assman::cAssetID deactivateLowID = assman::kInvalidCollectionID;
        assman::cAssetID activateHighID = assman::kInvalidCollectionID;
        ++octreeInfo->mHighLoadedCount;

        // The high LOD collection replaces its cell's low LOD one.




        if (octreeInfo->mLowActivated)
        {

            deactivateLowID = octreeInfo->mLowID;
            octreeInfo->mLowActivated = 0;
        }

        if (!octreeInfo->mHighActivated)
        {
            activateHighID = octreeInfo->mHighID;
            octreeInfo->mHighActivated = 1;
        }

        if (deactivateLowID != assman::kInvalidCollectionID)
        {
            cLowCollectionUnloadedCallback *simCallback = new (kMemCategory_AssMan, "cLowCollectionUnloadedCallback", EA::Allocator::MEM_PERM) cLowCollectionUnloadedCallback(this);
            cLowCollectionUnloadedCallback *presCallback = new (kMemCategory_AssMan, "cLowCollectionUnloadedCallback", EA::Allocator::MEM_PERM) cLowCollectionUnloadedCallback(this);
            mAssetStreamManager->NotifyCollectionDReg(deactivateLowID, 1, simCallback, presCallback);

            XCORE_PRINT("Asset", "Low dectivate 0x%I64x\n", (unsigned __int64)deactivateLowID);
        }

        if (activateHighID != assman::kInvalidCollectionID)
        {
            cHighCollectionLoadedCallback *simCallback = new (kMemCategory_AssMan, "cHighCollectionLoadedCallback", EA::Allocator::MEM_PERM) cHighCollectionLoadedCallback(this);
            cHighCollectionLoadedCallback *presCallback = new (kMemCategory_AssMan, "cHighCollectionLoadedCallback", EA::Allocator::MEM_PERM) cHighCollectionLoadedCallback(this);

            mAssetStreamManager->NotifyCollectionReg(activateHighID, 0, deferred, simCallback, presCallback);

            XCORE_PRINT("Asset", "High activate 0x%I64x\n", (unsigned __int64)activateHighID);
        }
    }

    UpdateProxy(octreeInfo);
    mAssetStreamManager->SendPresCollectionMsg();

}

/**
  \brief Queues a finished collection load (UpdateAssetStreamManager hands it to LoadComplete).
  \param collectionID  The collection.
*/
// 0x828AA978
#line 1530
void cAssetStreamSystem::OnLoadComplete(assman::cAssetID collectionID)
{
    mLoadCompleteVector.push_back(collectionID);
}

/**
  \brief A collection finished unloading: counts it unloaded and deactivates it (activating the other LOD
         of its cell where that one is loaded), then updates the cell's proxy and sends the presentation
         message.
  \param collectionID  The collection.
*/
// 0x828A5F28
#line 1535
void cAssetStreamSystem::UnloadComplete(assman::cAssetID collectionID)
{
    mActiveCollectionID = assman::kInvalidCollectionID;
    mLoadDelay = 6;

    CollectionOctreeMap::iterator imap = mCollectionOctreeMap.find(collectionID);
    XCORE_ASSERT(imap != mCollectionOctreeMap.end());

    tOctreeInfo *octreeInfo = imap->second;

    if (octreeInfo->mLowID == collectionID)
    {
        assman::cAssetID deactivateLowID = assman::kInvalidCollectionID;
        assman::cAssetID activateHighID = assman::kInvalidCollectionID;
        --octreeInfo->mLowLoadedCount;


        if (octreeInfo->mLowActivated)
        {

            deactivateLowID = octreeInfo->mLowID;
            octreeInfo->mLowActivated = 0;
        }

        if (octreeInfo->mHighLoadedCount && !octreeInfo->mHighActivated)
        {
            activateHighID = octreeInfo->mHighID;
            octreeInfo->mHighActivated = 1;
        }

        if (deactivateLowID != assman::kInvalidCollectionID)
        {


            cLowCollectionUnloadedCallback *simCallback = new (kMemCategory_AssMan, "cLowCollectionUnloadedCallback", EA::Allocator::MEM_PERM) cLowCollectionUnloadedCallback(this);
            cLowCollectionUnloadedCallback *presCallback = new (kMemCategory_AssMan, "cLowCollectionUnloadedCallback", EA::Allocator::MEM_PERM) cLowCollectionUnloadedCallback(this);
            mAssetStreamManager->NotifyCollectionDReg(deactivateLowID, 1, simCallback, presCallback);

            XCORE_PRINT("Asset", "Low deactivate 0x%I64x\n", (unsigned __int64)deactivateLowID);
        }

        if (activateHighID != assman::kInvalidCollectionID)
        {
            cHighCollectionLoadedCallback *simCallback = new (kMemCategory_AssMan, "cHighCollectionLoadedCallback", EA::Allocator::MEM_PERM) cHighCollectionLoadedCallback(this);
            cHighCollectionLoadedCallback *presCallback = new (kMemCategory_AssMan, "cHighCollectionLoadedCallback", EA::Allocator::MEM_PERM) cHighCollectionLoadedCallback(this);
            mAssetStreamManager->NotifyCollectionReg(activateHighID, 0, false, simCallback, presCallback);

            XCORE_PRINT("Asset", "High activate 0x%I64x\n", (unsigned __int64)activateHighID);
        }
    }
    else
    {
        assman::cAssetID activateLowID = assman::kInvalidCollectionID;
        assman::cAssetID deactivateHighID = assman::kInvalidCollectionID;
        --octreeInfo->mHighLoadedCount;

        // The cell's low LOD collection (if loaded) replaces the high LOD one.




        if (octreeInfo->mLowLoadedCount && !octreeInfo->mLowActivated)
        {
            activateLowID = octreeInfo->mLowID;

            octreeInfo->mLowActivated = 1;
        }
        if (octreeInfo->mHighActivated)
        {
            deactivateHighID = octreeInfo->mHighID;
            octreeInfo->mHighActivated = 0;
        }

        if (activateLowID != assman::kInvalidCollectionID)
        {



            cLowCollectionLoadedCallback *simCallback = new (kMemCategory_AssMan, "cLowCollectionLoadedCallback", EA::Allocator::MEM_PERM) cLowCollectionLoadedCallback(this);
            cLowCollectionLoadedCallback *presCallback = new (kMemCategory_AssMan, "cLowCollectionLoadedCallback", EA::Allocator::MEM_PERM) cLowCollectionLoadedCallback(this);
            mAssetStreamManager->NotifyCollectionReg(activateLowID, 1, false, simCallback, presCallback);

            XCORE_PRINT("Asset", "Low activate 0x%I64x\n", (unsigned __int64)activateLowID);
        }

        if (deactivateHighID != assman::kInvalidCollectionID)
        {
            cHighCollectionUnloadedCallback *simCallback = new (kMemCategory_AssMan, "cHighCollectionUnloadedCallback", EA::Allocator::MEM_PERM) cHighCollectionUnloadedCallback(this);
            cHighCollectionUnloadedCallback *presCallback = new (kMemCategory_AssMan, "cHighCollectionUnloadedCallback", EA::Allocator::MEM_PERM) cHighCollectionUnloadedCallback(this);
            mAssetStreamManager->NotifyCollectionDReg(deactivateHighID, 0, simCallback, presCallback);

            XCORE_PRINT("Asset", "High deactivate 0x%I64x\n", (unsigned __int64)deactivateHighID);
        }
    }

    UpdateProxy(octreeInfo);
    mAssetStreamManager->SendPresCollectionMsg();

}

/**
  \brief Queues a finished collection unload (UpdateAssetStreamManager hands it to UnloadComplete).
  \param collectionID  The collection.
*/
// 0x828AAA00
#line 1635
void cAssetStreamSystem::OnUnloadComplete(assman::cAssetID collectionID)
{
    mUnloadCompleteVector.push_back(collectionID);
}

/**
  \brief Shows a proxy collection (while proxies are on), unless a collection of its cell is active.
  \param proxyID  The proxy collection.
*/
// 0x828A0628
#line 1640
void cAssetStreamSystem::ActivateProxy(assman::cAssetID proxyID)
{
    if (mProxyActive && !kStreamUnloadProxyLOD)
    {






        ActiveProxyMap::iterator pmap = mActiveProxyMap.find(proxyID);
        if (pmap != mActiveProxyMap.end())
        {
            pmap->second = 0;


            ProxyMap::iterator imap = mProxyMap.find(proxyID);

            if (imap != mProxyMap.end())
            {
                const tOctreeInfo *octreeInfo = imap->second.mOctreeInfo;

                if (((octreeInfo == NULL) || (!octreeInfo->mHighActivated && !octreeInfo->mLowActivated)) && !imap->second.mActivated)
                {

                    imap->second.mActivated = 1;


                    mAssetStreamManager->SetPresCollectionMsg(proxyID, 1, 2, false, NULL);




                    XCORE_PRINT("Asset", "Proxy activate 0x%I64x\n", (unsigned __int64)proxyID);
                }
            }
        }
    }
}

/**
  \brief Hides a shown proxy collection.
  \param proxyID  The proxy collection.
*/
// 0x828A0798
#line 1678
void cAssetStreamSystem::DeactivateProxy(assman::cAssetID proxyID)
{
    ProxyMap::iterator imap = mProxyMap.find(proxyID);

    if ((imap != mProxyMap.end()) && (imap->second.mActivated == 1))
    {
        imap->second.mActivated = 0;

        mAssetStreamManager->SetPresCollectionMsg(proxyID, 0, 2, false, NULL);




        XCORE_PRINT("Asset", "Proxy deactivate 0x%I64x\n", (unsigned __int64)proxyID);
    }

}

/**
  \brief Shows or hides a cell's proxy: hidden while a collection of the cell is active.
  \param octreeInfo  The cell.
*/
// 0x828A0868
#line 1696
void cAssetStreamSystem::UpdateProxy(tOctreeInfo *octreeInfo)
{
    if (octreeInfo->mProxyID != assman::kInvalidCollectionID)
    {
        if (octreeInfo->mHighActivated || octreeInfo->mLowActivated)
            DeactivateProxy(octreeInfo->mProxyID);
        else
            ActivateProxy(octreeInfo->mProxyID);
    }
}

/// One of a low LOD collection's two loaded callbacks ran.
// 0x828A0900
#line 1707
void cAssetStreamSystem::UpLowActivation(assman::cAssetID collectionID)
{
    CollectionOctreeMap::iterator imap = mCollectionOctreeMap.find(collectionID);
    XCORE_ASSERT(imap != mCollectionOctreeMap.end());

    ++imap->second->mLowActivation;

}

/// One of a low LOD collection's two unloaded callbacks ran.
// 0x828A09A0
#line 1716
void cAssetStreamSystem::DownLowActivation(assman::cAssetID collectionID)
{
    CollectionOctreeMap::iterator imap = mCollectionOctreeMap.find(collectionID);
    XCORE_ASSERT(imap != mCollectionOctreeMap.end());

    --imap->second->mLowActivation;

}

/// One of a high LOD collection's two loaded callbacks ran.
// 0x828A0A40
#line 1725
void cAssetStreamSystem::UpHighActivation(assman::cAssetID collectionID)
{
    CollectionOctreeMap::iterator imap = mCollectionOctreeMap.find(collectionID);
    XCORE_ASSERT(imap != mCollectionOctreeMap.end());

    ++imap->second->mHighActivation;

}

/// One of a high LOD collection's two unloaded callbacks ran.
// 0x828A0AE0
#line 1734
void cAssetStreamSystem::DownHighActivation(assman::cAssetID collectionID)
{
    CollectionOctreeMap::iterator imap = mCollectionOctreeMap.find(collectionID);
    XCORE_ASSERT(imap != mCollectionOctreeMap.end());

    --imap->second->mHighActivation;

}

/**
  \brief The load ticks still needed for a set of focus entries: the stream ticks of each collection not
         loaded yet, plus the activation ticks of each collection not activated yet.
  \param highEntries           The high LOD entries.
  \param lowEntries            The low LOD entries.
  \param out_totalticks        Receives the ticks for everything.
  \param out_highticks         Receives the ticks for the high LOD collections.
  \param out_closesthighticks  Receives the ticks for the nearest high LOD collection.
*/
// 0x8288B658
#line 1743
void cAssetStreamSystem::CalcStreamLoadTicks(const tStreamFocusInfo::tFocusEntries &highEntries, const tStreamFocusInfo::tFocusEntries &lowEntries, unsigned int &out_totalticks, unsigned int &out_highticks, unsigned int &out_closesthighticks)
{
    unsigned int totalticks = 0;
    unsigned int highticks = 0;


    out_closesthighticks = 0;

    for (unsigned int i = 0; i < highEntries.mNumEntries; ++i)
    {
        if (mOctreeInfoVector[highEntries.mEntries[i].mInfoIndex].mHighLoadedCount == 0)
        {
            unsigned int ticks = mOctreeInfoVector[highEntries.mEntries[i].mInfoIndex].mHighTicks;
            totalticks += ticks;
            highticks += ticks;
        }
        if (mOctreeInfoVector[highEntries.mEntries[i].mInfoIndex].mHighActivation != kActivationComplete)
        {
            totalticks += kActivationTicks;
            highticks += kActivationTicks;
        }
        if (i == 0)
            out_closesthighticks = highticks;
    }

    for (unsigned int i = 0; i < lowEntries.mNumEntries; ++i)
    {
        if (mOctreeInfoVector[lowEntries.mEntries[i].mInfoIndex].mLowLoadedCount == 0)
            totalticks += mOctreeInfoVector[lowEntries.mEntries[i].mInfoIndex].mLowTicks;

        if ((mOctreeInfoVector[lowEntries.mEntries[i].mInfoIndex].mHighActivation != kActivationComplete) && (mOctreeInfoVector[lowEntries.mEntries[i].mInfoIndex].mLowActivation != kActivationComplete))
            totalticks += kActivationTicks;
    }

    out_totalticks = totalticks;

    out_highticks = highticks;






}

/// Queues the loaded collection for UpdateAssetStreamManager.
// 0x828AAA88
#line 1788
void cLoadCollectionRequestCallback::OnComplete(assman::cAssetID assetID)
{
    GetAssetStreamSystem()->OnLoadComplete(assetID);
}

/// Queues the unloaded collection for UpdateAssetStreamManager.
// 0x828AAB10
#line 1793
void cUnloadCollectionRequestCallback::OnComplete(assman::cAssetID assetID)
{
    GetAssetStreamSystem()->OnUnloadComplete(assetID);
}

/// Counts the low LOD collection's activation; called once, so it deletes itself.
// 0x828A0B80
#line 1798
void cLowCollectionLoadedCallback::OnComplete(assman::cAssetID assetID)
{
    GetAssetStreamSystem()->UpLowActivation(assetID);
    delete this;
}

/// The presentation registered the deferred arena: register the next one.
// 0x8288BA10
#line 1805
void cDeferPresArenaRegCallback::OnComplete(assman::cAssetID assetID)
{
    GetAssetStreamSystem()->DeferArenaActivateComplete();
}

/// Releases the low LOD collection's load count and counts its deactivation; deletes itself.
// 0x828A0BE0
#line 1809
void cLowCollectionUnloadedCallback::OnComplete(assman::cAssetID assetID)
{
    GetAssetStreamSystem()->GetAssetStreamer()->DownCollectionLoadedCount(assetID);
    GetAssetStreamSystem()->DownLowActivation(assetID);
    delete this;
}

/// Counts the high LOD collection's activation; called once, so it deletes itself.
// 0x828A0C60
#line 1816
void cHighCollectionLoadedCallback::OnComplete(assman::cAssetID assetID)
{
    GetAssetStreamSystem()->UpHighActivation(assetID);
    delete this;
}

/// Releases the high LOD collection's load count and counts its deactivation; deletes itself.
// 0x828A0CC0
#line 1822
void cHighCollectionUnloadedCallback::OnComplete(assman::cAssetID assetID)
{
    GetAssetStreamSystem()->GetAssetStreamer()->DownCollectionLoadedCount(assetID);
    GetAssetStreamSystem()->DownHighActivation(assetID);
    delete this;
}


/// Debug: draws the box of every collection cell (purple: low LOD active, red: high LOD active, blue: none).
// 0x8289A9E0
#line 1831
void cAssetStreamSystem::DrawStreamBoxes()
{
    if (kShowLoadedBoxes || kShowUnloadedBoxes)
    {


        AutoDepthState depthState(States::ZTestEnable_ZWriteDisable);
        AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);






        rw::math::vpu::Matrix44 mat(rw::math::vpu::GetMatrix44_Identity());

        if (kShowLoadedBoxes || kShowUnloadedBoxes)
        {
            for (unsigned int i = 0; i < mNumOctreeInfo; ++i)
            {
                const AABBox &bbox = mOctreeInfoVector[i].mBBox;
                rw::math::vpu::Vector3 size = (bbox.m_max - bbox.m_min) * 0.5f;
                rw::math::vpu::Vector4 centre(bbox.m_min + size);
                centre.SetW(1.0f);
                mat.wAxis = centre;

                if (kShowLoadedBoxes)
                {
                    if (mOctreeInfoVector[i].mLowActivated)
                    {
                        Sk8::Render::Debug::WireBox wireBox(mat, size, xcore::tRGBA::kPurple);
                        wireBox.Draw();
                    }
                    if (mOctreeInfoVector[i].mHighActivated)
                    {
                        Sk8::Render::Debug::WireBox wireBox(mat, size, xcore::tRGBA::kRed);
                        wireBox.Draw();
                    }
                }

                if (kShowUnloadedBoxes && !mOctreeInfoVector[i].mLowActivated && !mOctreeInfoVector[i].mHighActivated)
                {
                    Sk8::Render::Debug::WireBox wireBox(mat, size, xcore::tRGBA::kBlue);
                    wireBox.Draw();
                }
            }
        }
    }
}

/**
  \brief Parses a stream xml (the collection lists of each cell) into mXMLCollectionMap.
  \param xmlData         The xml text.
  \param xmlCollections  Receives a copy of each cell's lists too (NULL: none).
*/
// 0x82881B38
#line 1883
void cAssetStreamSystem::ParseStreamXML(char *xmlData, eastl::vector<cAssetStreamSystem::tXMLCollection,eastl::allocator> *xmlCollections)
{
    mXMLCollections = xmlCollections;

    rw::core::xml::Parser parser(this);
    parser.Parse(xmlData);

    mXMLCollections = NULL;
}

/**
  \brief Copies the next name of a comma separated collection list (leading spaces skipped).
  \param src     The list.
  \param srcEnd  Its end.
  \param dst     Receives the name.
  \param dstEnd  The end of dst.
  \return        Where the rest of the list starts.
*/
// 0x82881BB0
#line 1893
const char *cAssetStreamSystem::GetCollectionName(const char *src, const char *srcEnd, char *dst, char *dstEnd)
{


    while ((src < srcEnd) && (*src == ' '))
        ++src;

    while ((src < srcEnd) && (dst < (dstEnd - 1)))
    {
        char c = *src++;

        if (c == ',')
            break;

        *dst++ = c;
    }

    *dst = 0;

    return src;
}

/// xml callback: a StreamTiles/StreamTile element ends the cell, Center starts one, Collections lists its collections.
// 0x82881C48
#line 1915
void cAssetStreamSystem::StartElement(const char *name, unsigned int namelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount)
{
    if (strncmp("StreamTiles", name, namelen) == 0)

        mMode = MODE_NONE;

    else if (strncmp("StreamTile", name, namelen) == 0)

        mMode = MODE_NONE;

    else if (strncmp("Center", name, namelen) == 0)

        mMode = MODE_CENTER;

    else if (strncmp("Collections", name, namelen) == 0)

        mMode = MODE_COLLECTION;

}

/// xml callback: an element ended.
// 0x82881D38
#line 1935
void cAssetStreamSystem::EndElement(const char *name, unsigned int namelen)
{
    mMode = MODE_NONE;
}

/**
  \brief xml callback: the text of a Center element (the cell's x and z, which name its high LOD collection)
         or of a Collections element (the cell's high and low LOD collections, comma separated), which
         completes the cell in mXMLCollectionMap.
  \param characters  The text.
  \param charLen     Its length.
*/
// 0x828AAB98
#line 1940
void cAssetStreamSystem::Characters(const char *characters, unsigned int charLen)
{
    if (mMode == MODE_CENTER)
    {
        memset(&mXMLCollection, 0, sizeof(mXMLCollection));
        int x = 0;
        int z = 0;
        sscanf(characters, "%d, %d", &x, &z);
        XCORE_ASSERT((x != 0) && (z != 0));

        sprintf(mCollectionName, "c%d_%d_high", x, z);


        strcpy(mXMLCollection.mCollectionName, mCollectionName);

        mXMLCollection.mCollectionID = assman::cAssetID(mCollectionName);

        mXMLCollection.mHighCount = 0;
        mXMLCollection.mLowCount = 0;
    }

    else if (mMode == MODE_COLLECTION)
    {
        const char *src = characters;

        const char *srcEnd = characters + charLen;
        while (src < srcEnd)
        {
            char buf[32];
            src = GetCollectionName(src, srcEnd, buf, buf + sizeof(buf));
            if (strlen(buf) > 8)
            {
                if (strcmp(buf + strlen(buf) - 3, "low") == 0)  // names end in _high or _low
                {

                    if (mXMLCollection.mLowCount >= kMaxLowFocusEntries)
                        XCORE_PRINT("Asset", "Too many low lod collections for %s\n", mCollectionName);

                    if (mXMLCollection.mLowCount < kMaxLowFocusEntries)
                        mXMLCollection.mLowCollectionID[mXMLCollection.mLowCount++] = assman::cAssetID(buf);
                }
                else
                {

                    if (mXMLCollection.mHighCount >= kMaxHighFocusEntries)
                        XCORE_PRINT("Asset", "Too many high lod collections for %s\n", mCollectionName);

                    if (mXMLCollection.mHighCount < kMaxHighFocusEntries)
                        mXMLCollection.mHighCollectionID[mXMLCollection.mHighCount++] = assman::cAssetID(buf);
                }
            }
        }

        if (mXMLCollections)
            mXMLCollections->push_back(mXMLCollection);

        mXMLCollectionMapMutex.Lock();

        XMLCollectionMap::iterator imap = mXMLCollectionMap.find(mXMLCollection.mCollectionID);
        if (imap != mXMLCollectionMap.end())
        {

            imap->second = mXMLCollection;
        }
        else
        {
            // A cell whose collection the stream does not have is skipped.
            CollectionOctreeMap::iterator imap = mCollectionOctreeMap.find(mXMLCollection.mCollectionID);
            if (imap != mCollectionOctreeMap.end())
                mXMLCollectionMap.insert(eastl::make_pair(mXMLCollection.mCollectionID, mXMLCollection));
            else



                XCORE_PRINT("Asset", "Invalid collection in stream map %s 0x%I64x\n", mCollectionName, (unsigned __int64)mXMLCollection.mCollectionID);
        }



        mXMLCollectionMapMutex.Unlock();
    }
}

/**
  \brief Shows the proxy collections of the 5x5 cells around the proxy position and hides the others (all
         of them while kStreamUnloadProxyLOD is set), then tells the presentation the proxy area.
*/
// 0x828A6468
#line 2023
void cAssetStreamSystem::UpdateProxyMap()
{
    if ((mProxyWorldStreamID != kInvalidStreamID) && mProxyActive)
    {




        if (kStreamUnloadProxyLOD)
        {
            ActiveProxyMap::iterator imap = mActiveProxyMap.begin();
            while (imap != mActiveProxyMap.end())
            {
                DeactivateProxy(imap->first);
                mAssetStreamManager->SendPresCollectionMsg();
                imap = mActiveProxyMap.erase(imap);
            }
        }



        else if (mProxyDirty)
        {

            if (mLockProxyUpdate.SetValue(1) == 0)
            {
                /// Cell offsets (x, z) of the 5x5 cells around the proxy position.
                struct tOffsets
                {
                    float x;
                    float z;
                };
                static tOffsets offsets[25] =
                {
                    { -400.0f,  400.0f }, { -200.0f,  400.0f }, { 0.0f,  400.0f }, { 200.0f,  400.0f }, { 400.0f,  400.0f },
                    { -400.0f,  200.0f }, { -200.0f,  200.0f }, { 0.0f,  200.0f }, { 200.0f,  200.0f }, { 400.0f,  200.0f },
                    { -400.0f,    0.0f }, { -200.0f,    0.0f }, { 0.0f,    0.0f }, { 200.0f,    0.0f }, { 400.0f,    0.0f },
                    { -400.0f, -200.0f }, { -200.0f, -200.0f }, { 0.0f, -200.0f }, { 200.0f, -200.0f }, { 400.0f, -200.0f },
                    { -400.0f, -400.0f }, { -200.0f, -400.0f }, { 0.0f, -400.0f }, { 200.0f, -400.0f }, { 400.0f, -400.0f },
                };

                // Mark the wanted proxies: 1 new, 2 still wanted; the others keep 0.
                rw::math::vpu::Vector3 pos = mProxyPos;
                for (int i = 0; i < 25; ++i)
                {
                    char tmp[32];
                    float x = (float)floor(pos.GetX() + offsets[i].x + 0.5f);
                    float z = (float)floor(pos.GetZ() + offsets[i].z + 0.5f);
                    sprintf(tmp, "c%.f_%.f_high_proxy", x, z);
                    assman::cAssetID proxyID(tmp);

                    ActiveProxyMap::iterator imap = mActiveProxyMap.find(proxyID);
                    if (imap != mActiveProxyMap.end())
                        imap->second = 2;
                    else
                        mActiveProxyMap.insert(ActiveProxyMap::value_type(proxyID, 1));
                }

                // Hide and drop the proxies no longer wanted, show the new ones.
                ActiveProxyMap::iterator imap = mActiveProxyMap.begin();
                while (imap != mActiveProxyMap.end())
                {

                    if (imap->second == 0)
                    {
                        DeactivateProxy(imap->first);
                        mAssetStreamManager->SendPresCollectionMsg();
                        imap = mActiveProxyMap.erase(imap);
                    }
                    else
                    {
                        if (imap->second == 1)
                        {
                            ActivateProxy(imap->first);
                            mAssetStreamManager->SendPresCollectionMsg();
                        }

                        imap->second = 0;
                        ++imap;
                    }
                }

                mProxyDirty = 0;

                // The proxy area: a cell's width around the proxy position, 500 each way.
                float x = (float)floor(mProxyPos.GetX() + 0.5f);
                float z = (float)floor(mProxyPos.GetZ() + 0.5f);

                cMsgProxyUpdate pmsg(x - 500.0f, x + 500.0f, z - 500.0f, z + 500.0f);
                Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(pmsg);

                mLockProxyUpdate = 0;
            }
        }
    }
}

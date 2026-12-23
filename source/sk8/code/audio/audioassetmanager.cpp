// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::AudioAssetManager: synchronous and asynchronous loads of the audio banks' assets
/// (AEMS module banks, splicer data), their unloads, and the swap banks.
#include "audioassetmanager.h"

#include <string.h>

#include "audiocore.h"
#include "audio/SFXObj/sfxobjbase.hpp"
#include "audio/splicer/splicemanager.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "snd/sndo.h"
#include "xcore/impl/print.h"

#define TOTALBANKS (MAXBANKS + MAXSWAPBANKS)   // the fixed banks and the swap banks (mAssetInfo)
#define MAXASYNCLOADS 40                       // asynchronous load requests (tAsyncInfo) the manager owns

// SNDAEMS_addmodulebank comes from snd/sndo.h (rwaudiocore's AEMS interface).


namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioCore, DynamicMemorySingletonTypeTraits<AudioCore> > AudioCoreSingleton;
typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > FileLoaderSingleton;

/**
  \brief Builds the manager: every asset slot empty, MAXASYNCLOADS load requests available, every
         swap bank empty.
*/
// 0x828F8870
#line 13
AudioAssetManager::AudioAssetManager()
{
    bDisableAsyncs = false;
    for (int bankID = 0; bankID < TOTALBANKS; ++bankID)
    {
        for (int sfxID = 0; sfxID < MAXSFXPERBANK; ++sfxID)
        {
            mAssetInfo[bankID][sfxID].Reset();
            mAssetInfo[bankID][sfxID].assetType = eAssetType_Max;
            mAssetInfo[bankID][sfxID].resolved = false;
            mAssetInfo[bankID][sfxID].assetHandle = 0;
        }
    }
    for (int i = 0; i < MAXASYNCLOADS; ++i)
    {
        mAvailableAsyncList.push_back(new (kMemCategory_Audio, "tAsyncInfo", EA::Allocator::MEM_PERM) tAsyncInfo);
    }
    XCORE_ASSERT(mAvailableAsyncList.size() == MAXASYNCLOADS);

    mAsyncStatus = eAsyncStatus_Idle;
    InitSwapBank();
}

/**
  \brief Deletes the load requests (they must all be back in the available list).
*/
// 0x828ED948
#line 36
AudioAssetManager::~AudioAssetManager()
{
    eastl::list<tAsyncInfo *>::iterator it = mAvailableAsyncList.begin();
    while (it != mAvailableAsyncList.end())
    {
        delete *it;
        it = mAvailableAsyncList.erase(it);
    }

    XCORE_ASSERT(mAvailableAsyncList.size() == 0);
}

/**
  \brief Runs the manager once per frame: pending unloads, the asynchronous loads, then the swap
         banks' unloads and frees.
*/
// 0x828FC470
#line 48
void AudioAssetManager::Update()
{
    UpdateUnloads();
    UpdateAsyncLoads();
    UpdateUnloadsFromSwapBank();
    UpdateFreeSwapBank();
}

/**
  \brief Loads an asset of a fixed bank now (or takes another reference to it if it is loaded).
  \param pFileName  The file to load.
  \param bankID     The fixed bank, below MAXBANKS.
  \param sfxID      The asset's slot in the bank.
  \param assetType  What the data is (ResolveData hands it to AEMS or the splicer).
  \param typeData   The splicer type, for splicer data.
  \return           The asset's data.
*/
// 0x828F8B00
#line 62
char *AudioAssetManager::SyncLoad(const char *pFileName, int bankID, int sfxID, eAssetType assetType, int typeData)
{
    XCORE_ASSERT(bankID < MAXBANKS);
    return SyncLoadImp(pFileName, bankID, sfxID, assetType, typeData);
}

/**
  \brief SyncLoad for any bank (the swap banks included).
*/
// 0x828F6798
#line 69
char *AudioAssetManager::SyncLoadImp(const char *pFileName, int bankID, int sfxID, eAssetType assetType, int typeData)
{
    XCORE_ASSERT(bankID < TOTALBANKS);
    XCORE_ASSERT(sfxID < MAXSFXPERBANK);
    tAudioAssetInfo *asset = &mAssetInfo[bankID][sfxID];

    XCORE_ASSERT(((asset->assetStatus == eAssetStatus_Empty) || (asset->assetStatus == eAssetStatus_Loaded)));
    if (asset->assetStatus == eAssetStatus_Loaded)
    {
        // Already in memory: one more user.
        ++asset->refCount;
        return asset->pData;
    }

    // Read the whole file into memory from the audio allocator, then hand it to AEMS or the splicer.
    XCORE_ASSERT(asset->assetStatus == eAssetStatus_Empty);
    XCORE_ASSERT(asset->pData == 0);
    XCORE_ASSERT(asset->refCount == 0);
    asset->pData = static_cast<char *>(FileLoaderSingleton::Get().SyncLoad(pFileName, NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator()));
    asset->assetType = assetType;
    asset->assetStatus = eAssetStatus_Loaded;
    asset->refCount = 1;
    ResolveData(asset, typeData);
    return asset->pData;
}

/**
  \brief Queues an asynchronous load of an asset of a fixed bank (UpdateAsyncLoads runs the queue).
  \param pFileName  The file to load.
  \param bankID     The fixed bank, below MAXBANKS.
  \param sfxID      The asset's slot in the bank.
  \param assetType  What the data is.
  \param typeData   The splicer type, for splicer data.
  \param pSFXObj    The sound object to initialise (InitSFX) once its last pending load is in, or NULL.
*/
// 0x828FC4C8
#line 103
void AudioAssetManager::AsyncLoad(const char *pFileName, int bankID, int sfxID, eAssetType assetType, int typeData, SFXObjBase *pSFXObj)
{
    XCORE_ASSERT(bankID < MAXBANKS);
    AsyncLoadImp(pFileName, bankID, sfxID, assetType, typeData, pSFXObj);
}

/**
  \brief AsyncLoad for any bank: marks the asset loading and moves a request from the available
         list to the end of the queue.
*/
// 0x828F8B88
#line 110
void AudioAssetManager::AsyncLoadImp(const char *pFileName, int bankID, int sfxID, eAssetType assetType, int typeData, SFXObjBase *pSFXObj)
{
    XCORE_ASSERT(mAvailableAsyncList.size() > 0);

    XCORE_ASSERT(bankID < TOTALBANKS);
    XCORE_ASSERT(sfxID < MAXSFXPERBANK);
    tAudioAssetInfo *asset = &mAssetInfo[bankID][sfxID];
    XCORE_ASSERT(asset->assetStatus != eAssetStatus_Loading);
    asset->assetStatus = eAssetStatus_Loading;
    asset->refCount = 1;
    asset->preAllocated = false;

    // A module bank still resolved in this slot (unloaded without unresolving: a swap slot that
    // kept its data) starts leaving AEMS now; UpdateAsyncLoads waits until it is gone before the
    // new data is read over it.
#line 130
    if (asset->resolved)
    {
        XCORE_ASSERT(asset->assetType == eAssetType_AEMSBank);
        Snd9::Aems::BeginRemoveModuleBank(asset->assetHandle);
    }

    tAsyncInfo *pInfo = mAvailableAsyncList.back();
    pInfo->bankID = bankID;
    pInfo->sfxID = sfxID;
    pInfo->assetType = assetType;
    pInfo->typeData = typeData;
    pInfo->pSFXObj = pSFXObj;
    strcpy(pInfo->filename, pFileName);
    pInfo->pBuffer = NULL;
    pInfo->bufferSize = 0;
    mAvailableAsyncList.pop_back();
    mCurrentAsyncList.push_back(pInfo);
}

/**
  \brief Queues an asynchronous load of an asset of a fixed bank into memory the caller owns.
  \param pFileName   The file to load.
  \param pBuffer     Where to load it.
  \param bufferSize  The size of pBuffer.
  \param bankID      The fixed bank, below MAXBANKS.
  \param sfxID       The asset's slot in the bank.
  \param assetType   What the data is.
  \param typeData    The splicer type, for splicer data.
  \param pSFXObj     The sound object to initialise once its last pending load is in, or NULL.
*/
// 0x828FC558
#line 149
void AudioAssetManager::AsyncLoadAt(const char *pFileName, void *pBuffer, int bufferSize, int bankID, int sfxID, eAssetType assetType, int typeData, SFXObjBase *pSFXObj)
{
    XCORE_ASSERT(bankID < MAXBANKS);
    AsyncLoadAtImp(pFileName, pBuffer, bufferSize, bankID, sfxID, assetType, typeData, pSFXObj);
}

/**
  \brief AsyncLoadAt for any bank: queues the load, then gives the request the buffer and marks
         the asset preallocated (its memory is not freed on unload).
*/
// 0x828F8DB0
#line 156
void AudioAssetManager::AsyncLoadAtImp(const char *pFileName, void *pBuffer, int bufferSize, int bankID, int sfxID, eAssetType assetType, int typeData, SFXObjBase *pSFXObj)
{
    AsyncLoadImp(pFileName, bankID, sfxID, assetType, typeData, pSFXObj);
    tAsyncInfo *pInfo = mCurrentAsyncList.back();
    XCORE_ASSERT(pBuffer != 0);
    pInfo->pBuffer = pBuffer;
    pInfo->bufferSize = bufferSize;

    XCORE_ASSERT(bankID < TOTALBANKS);
    XCORE_ASSERT(sfxID < MAXSFXPERBANK);
    mAssetInfo[bankID][sfxID].preAllocated = true;
}

/**
  \brief Runs the asynchronous load queue, one file at a time: starts the load at the front of
         mCurrentAsyncList when idle, and finishes it (resolves the data, initialises the waiting
         sound object) when the file loader is done.
*/
// 0x828F8EC0
#line 170
void AudioAssetManager::UpdateAsyncLoads()
{
    if (mAsyncStatus == eAsyncStatus_Idle)
    {
        if (mCurrentAsyncList.size() > 0)
        {
            tAsyncInfo *pInfo = mCurrentAsyncList.front();
            tAudioAssetInfo *asset = &mAssetInfo[pInfo->bankID][pInfo->sfxID];

            if (asset->resolved)
            {
                XCORE_ASSERT(asset->assetType == eAssetType_AEMSBank);
                // The slot's previous module bank (AsyncLoadImp began its removal) must be out of
                // AEMS before the new data is read over it: wait for it.
                if (!Snd9::Aems::IsModuleBankRemoved(asset->assetHandle))
                {
                    return;
                }
                asset->ResetAssetType();
            }
#if defined(SK8_PC)
            // PC: nor may another module bank still be in AEMS where the data goes (a swap block region another
            // system used last); Snd9::Aems::IsMemoryFreeOfModuleBanks starts its removal and we wait.
            if (pInfo->pBuffer != NULL && !Snd9::Aems::IsMemoryFreeOfModuleBanks(pInfo->pBuffer, pInfo->bufferSize))
                return;
#endif

            // Read into memory from the audio allocator, 16-byte aligned, or into the request's
            // buffer (AsyncLoadAt).
            mAsyncStatus = eAsyncStatus_Loading;
            if (pInfo->pBuffer == NULL)
                mpLoadOp = FileLoaderSingleton::Get().ASyncLoad(pInfo->filename, EA::Allocator::MEM_PERM, 16, NULL, AudioCoreSingleton::Get().GetAudioAllocator(), 0);
            else
                mpLoadOp = FileLoaderSingleton::Get().ASyncLoadAt(pInfo->filename, pInfo->pBuffer, pInfo->bufferSize, NULL, 0);
        }
        else
        {
            // Nothing queued: every request must be back in the available list.
            int otherSize = mAvailableAsyncList.size();
            XCORE_ASSERT(otherSize == MAXASYNCLOADS);
        }
    }
    else if (mAsyncStatus == eAsyncStatus_Loading)
    {
        xcore::eASyncLoadStatus status = mpLoadOp->GetStatus();
        if (status != xcore::kASyncLoadStatus_Busy)
        {
            // The load at the front of the queue is over: its request is available again.
            tAsyncInfo *pInfo = mCurrentAsyncList.front();
            mCurrentAsyncList.pop_front();
            mAvailableAsyncList.push_back(pInfo);

            tAudioAssetInfo *asset = &mAssetInfo[pInfo->bankID][pInfo->sfxID];
            XCORE_ASSERT((asset->assetStatus == eAssetStatus_Loading) || (asset->assetStatus == eAssetStatus_Empty));
            if (status == xcore::kASyncLoadStatus_Failed)
            {
                // The name printed is the swap slot's file name (as the binary indexes it).
                XCORE_SPAM("Failed to load audio data: %s\n", mSwapFileNames[pInfo->bankID - MAXBANKS][pInfo->sfxID]);
                XCORE_ASSERT(0);
            }

            if (asset->assetStatus == eAssetStatus_Loading)
            {
                void *temp;
                mpLoadOp->Release(&temp, NULL);
                asset->pData = static_cast<char *>(temp);
                asset->assetStatus = eAssetStatus_Loaded;
                asset->assetType = pInfo->assetType;
                ResolveData(asset, pInfo->typeData);

                // The sound object is ready once none of its loads is still queued.
                SFXObjBase *pSFXObj = pInfo->pSFXObj;
                if (pSFXObj != NULL)
                {
                    bool loadPending = false;
                    for (eastl::list<tAsyncInfo *>::iterator it = mCurrentAsyncList.begin(); it != mCurrentAsyncList.end(); ++it)
                    {
                        if ((*it)->pSFXObj == pSFXObj)
                        {
                            loadPending = true;
                            break;
                        }
                    }

                    if (!loadPending)
                    {
                        pSFXObj->InitSFX();
                    }
                }
            }
            else if (asset->assetStatus == eAssetStatus_Empty)
            {
                // Unloaded while it was loading (UnLoadImp): let the loader free the data.
                mpLoadOp->Release(NULL, NULL);
            }

            mAsyncStatus = eAsyncStatus_Idle;
            if (bDisableAsyncs)
            {
                mAsyncStatus = eAsyncStatus_Disabled;
            }
        }
    }
}

/**
  \brief Takes data already in memory as a loaded asset (a swap slot that still holds its file).
  \param pBuffer    The data.
  \param bankID     The asset's bank.
  \param sfxID      The asset's slot in the bank.
  \param assetType  What the data is.
  \param typeData   Unused: the data is still resolved.
*/
// 0x828C2188
#line 270
void AudioAssetManager::ResolvePreloadedData(void *pBuffer, int bankID, int sfxID, eAssetType assetType, int typeData)
{
    XCORE_ASSERT(bankID < TOTALBANKS);
    XCORE_ASSERT(sfxID < MAXSFXPERBANK);
    tAudioAssetInfo *asset = &mAssetInfo[bankID][sfxID];

    asset->preAllocated = true;
    XCORE_ASSERT(asset->assetStatus == eAssetStatus_Empty);
    asset->pData = static_cast<char *>(pBuffer);
    asset->assetStatus = eAssetStatus_Loaded;
    asset->refCount = 1;
    asset->assetType = assetType;
}

/**
  \brief The load status of an asset of a fixed bank.
*/
// 0x828CF450
#line 286
eAssetStatus AudioAssetManager::AsyncStatus(int bankID, int sfxID)
{
    XCORE_ASSERT(bankID < MAXBANKS);
    return AsyncStatusImp(bankID, sfxID);
}

/**
  \brief The load status of an asset of any bank.
*/
// 0x828C2270
#line 293
eAssetStatus AudioAssetManager::AsyncStatusImp(int bankID, int sfxID)
{
    XCORE_ASSERT(bankID < TOTALBANKS);
    XCORE_ASSERT(sfxID < MAXSFXPERBANK);
    return mAssetInfo[bankID][sfxID].assetStatus;
}

/**
  \brief AEMS allocation callback for SNDAEMS_addmodulebank: the module bank stays where it was
         loaded.
  \return The bank itself.
*/
// 0x828C2308
#line 301
void *_fnBankMallocStayInPlace(void *pBank, int iResidentSize, int iTotalSize)
{
    return pBank;
}

/**
  \brief Hands loaded data to its user: an AEMS module bank is added to AEMS (its handle kept),
         splicer data to the splice manager (its type kept as the handle).
  \param asset     The loaded asset.
  \param typeData  The splicer type, for splicer data.
*/
// 0x828EDA40
#line 312
void AudioAssetManager::ResolveData(tAudioAssetInfo *asset, int typeData)
{
    switch (asset->assetType)
    {
    case eAssetType_AEMSBank:
        asset->assetHandle = SNDAEMS_addmodulebank(asset->pData, NULL, 0, _fnBankMallocStayInPlace);
        break;

    case eAssetType_SplicerData:
        {
            // Splicer data: the data size and the number of splices, then the data.
            char *pData = asset->pData;
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
            SpliceManager::CheckConverted(pData);   // little-endian on disk (converter)
#endif
            const int sizeData = *reinterpret_cast<int *>(pData);
            pData += sizeof(int);
            const int numSplices = *reinterpret_cast<int *>(pData);
            pData += sizeof(int);
            asset->assetHandle = typeData;
            g_pSpliceManager->LoadSpliceData(pData, static_cast<SPLICE_TYPE>(typeData), sizeData, numSplices);
        }
        break;

    default:
        return;
    }

    asset->resolved = true;
}

/**
  \brief The data of a loaded asset of a fixed bank.
*/
// 0x828CF4B8
#line 341
char *AudioAssetManager::GetData(int bankID, int sfxID)
{
    XCORE_ASSERT(bankID < MAXBANKS);
    return GetDataImp(bankID, sfxID);
}

/**
  \brief The data of a loaded asset of any bank.
  \return The data, or NULL while the asset is not loaded.
*/
// 0x828C2310
#line 348
char *AudioAssetManager::GetDataImp(int bankID, int sfxID)
{
    XCORE_ASSERT(bankID < TOTALBANKS);
    XCORE_ASSERT(sfxID < MAXSFXPERBANK);
    char *pData = NULL;
    tAudioAssetInfo *asset = &mAssetInfo[bankID][sfxID];
    if (asset->assetStatus == eAssetStatus_Loaded)
    {
        pData = asset->pData;
    }
    return pData;
}

/**
  \brief The asset info of a slot of any bank.
*/
// 0x828C23C0
#line 360
tAudioAssetInfo *AudioAssetManager::GetAudioAsset(int bankID, int sfxID)
{
    XCORE_ASSERT(bankID < TOTALBANKS);
    XCORE_ASSERT(sfxID < MAXSFXPERBANK);
    return &mAssetInfo[bankID][sfxID];
}

/**
  \brief Drops a reference to an asset of a fixed bank, unloading it with the last one.
*/
// 0x828FC5F8
#line 375
void AudioAssetManager::UnLoad(int bankID, int sfxID)
{
    XCORE_ASSERT(bankID < MAXBANKS);
    UnLoadImp(bankID, sfxID, true);
}

/**
  \brief Drops a reference to an asset of any bank. With the last one, an AEMS module bank (when
         unresolveData) and splicer data go to the unload list (UpdateUnloads frees them later);
         other data is freed now. An asset still loading is just marked empty (UpdateAsyncLoads
         drops the data when its load ends).
  \param unresolveData  Whether an AEMS module bank leaves AEMS; if not, it stays resolved and its
                        memory is kept (swap slots reuse it, AsyncLoadToSwapSlot).
*/
// 0x828F9318
#line 382
void AudioAssetManager::UnLoadImp(int bankID, int sfxID, bool unresolveData)
{
    XCORE_ASSERT(bankID < TOTALBANKS);
    XCORE_ASSERT(sfxID < MAXSFXPERBANK);
    tAudioAssetInfo *asset = &mAssetInfo[bankID][sfxID];

    if (asset->refCount != 0)
    {
        --asset->refCount;
        if (asset->refCount <= 0)
        {
            if (asset->assetStatus != eAssetStatus_Loading)
            {
                switch (asset->assetType)
                {
                case eAssetType_AEMSBank:
                    if (unresolveData)
                    {
                        asset->assetStatus = eAssetStatus_Unloading;
                        Snd9::Aems::BeginRemoveModuleBank(asset->assetHandle);
                        mUnloadList.push_back(asset);
                        return;
                    }
                    break;

                case eAssetType_SplicerData:
                    asset->assetStatus = eAssetStatus_Unloading;
                    mUnloadList.push_back(asset);
                    return;
                }

                if (!asset->preAllocated)
                {
                    delete[] asset->pData;
                }
            }

            // Empty the slot (tAudioAssetInfo::Reset, its stores in reverse order).
            asset->unloadCount = kSplicerDataUnloadUpdates;
            asset->preAllocated = false;
            asset->pData = NULL;
            asset->refCount = 0;
            asset->assetStatus = eAssetStatus_Empty;
        }
    }
}

/**
  \brief Finishes the unloads in mUnloadList: an AEMS module bank once AEMS has removed it,
         splicer data after kSplicerDataUnloadUpdates updates; the asset's memory is freed (unless
         preallocated) and the slot is empty again.
*/
// 0x828EDAF0
#line 434
void AudioAssetManager::UpdateUnloads()
{
    if (mUnloadList.size() > 0)
    {
        eastl::list<tAudioAssetInfo *>::iterator it = mUnloadList.begin();
        while (it != mUnloadList.end())
        {
            tAudioAssetInfo *asset = *it;
            XCORE_ASSERT(asset->assetStatus == eAssetStatus_Unloading);

            if (asset->assetType == eAssetType_AEMSBank)
            {
                if (Snd9::Aems::IsModuleBankRemoved(asset->assetHandle))
                {
                    it = mUnloadList.erase(it);
                    if (!asset->preAllocated)
                    {
                        delete[] asset->pData;
                    }
                    asset->Reset();
                    asset->assetType = eAssetType_Max;
                    asset->resolved = false;
                    asset->assetHandle = 0;
                }
                else
                {
                    ++it;
                }
            }
            else if (asset->assetType == eAssetType_SplicerData)
            {
                // The splicer may still be playing from the data for a few updates.
                --asset->unloadCount;
                if (asset->unloadCount <= 0)
                {
                    it = mUnloadList.erase(it);
                    if (!asset->preAllocated)
                    {
                        delete[] asset->pData;
                    }
                    asset->Reset();
                    asset->assetType = eAssetType_Max;
                    asset->resolved = false;
                    asset->assetHandle = 0;
                }
                else
                {
                    ++it;
                }
            }
            else
            {
                ++it;
            }
        }
    }
}

/**
  \brief Empties every swap bank.
*/
// 0x828C2458
#line 489
void AudioAssetManager::InitSwapBank()
{
    for (int swapBank = 0; swapBank < MAXSWAPBANKS; ++swapBank)
    {
        mSwapBanks[swapBank].Reset();
    }
}

/**
  \brief Makes a swap bank of a buffer: numSlots slots of slotSize bytes each.
  \param pMem      The buffer.
  \param memSize   Its size, at least slotSize * numSlots.
  \param slotSize  The size of a slot, a multiple of 32.
  \param numSlots  The number of slots, at most MAXSWAPSLOTS.
  \param freeMem   Whether FreeSwapBank deletes the buffer.
  \return          The swap bank (the first empty one).
*/
// 0x828C24B8
#line 495
int AudioAssetManager::CreateSwapBank(char *pMem, int memSize, int slotSize, int numSlots, bool freeMem)
{
    int rem = slotSize % 32;

    // Slots start on 32-byte boundaries (CreateSwapBank(int, int) rounds the size up).
    XCORE_ASSERT(rem == 0);
    XCORE_ASSERT(numSlots <= MAXSWAPSLOTS);
    XCORE_ASSERT(slotSize * numSlots <= memSize);
    int index;
    for (index = 0; index < MAXSWAPBANKS; ++index)
    {
        if (mSwapBanks[index].status == eSwapBankStatus_Empty)
        {
            break;
        }
    }
    XCORE_ASSERT(index != MAXSWAPBANKS);

    mSwapBanks[index].status = eSwapBankStatus_Used;
    mSwapBanks[index].slotSize = slotSize;
    mSwapBanks[index].numSwapSlots = numSlots;
    for (int slot = 0; slot < MAXSWAPSLOTS; ++slot)
    {
        mSwapBanks[index].slotLoaded[slot] = false;
    }
    mSwapBanks[index].pBuffer = pMem;
    XCORE_ASSERT(mSwapBanks[index].pBuffer != 0);
    mSwapBanks[index].freeMem = freeMem;

    // The slots hold no file yet. This clears the file names of every swap bank, not only this
    // one's (as the binary does).
    for (int swapBank = 0; swapBank < MAXSWAPBANKS; ++swapBank)
    {
        for (int slot = 0; slot < MAXSWAPSLOTS; ++slot)
        {
            mSwapFileNames[swapBank][slot][0] = '\0';
        }
    }
    return index;
}

/**
  \brief Makes a swap bank with a buffer of its own (FreeSwapBank deletes it).
  \param slotSize  The size of a slot (rounded up to a multiple of 32).
  \param numSlots  The number of slots, at most MAXSWAPSLOTS.
  \return          The swap bank.
*/
// 0x828C26B8
#line 531
int AudioAssetManager::CreateSwapBank(int slotSize, int numSlots)
{
    XCORE_ASSERT(numSlots <= MAXSWAPSLOTS);

    // Round the slot size up to the 32-byte boundary the slots need.
    int rem = slotSize % 32;
    if (rem != 0)
    {
        slotSize = slotSize - rem + 32;
    }

    char *pBuffer = new (kMemCategory_Audio, "SwapBank", EA::Allocator::MEM_PERM) char[slotSize * numSlots];
    // The manager owns this buffer: FreeSwapBank deletes it (freeMem).

    XCORE_ASSERT(pBuffer != 0);
    return CreateSwapBank(pBuffer, slotSize * numSlots, slotSize, numSlots, true);
}

/**
  \brief Finds a slot of a swap bank to load a file into: an unloaded slot that last held the
         same file (its data may still be resolved), else the first (or last) unloaded slot.
  \param swapBank   The swap bank, in use.
  \param direction  Which end to search a free slot from.
  \param pFileName  The file to load, or NULL.
  \return           The slot, or -1 if every slot is loaded or the slot has a load queued.
*/
// 0x828D9818
#line 550
int AudioAssetManager::FindFreeSlot(int swapBank, eSearchDirection direction, char *pFileName)
{
    XCORE_ASSERT(swapBank >= 0 && swapBank < MAXSWAPBANKS);
    tSwapBankInfo *bank = &mSwapBanks[swapBank];

    XCORE_ASSERT(bank->status == eSwapBankStatus_Used);
    int slot = bank->numSwapSlots;

    if (pFileName != NULL)
    {
        for (slot = 0; slot < bank->numSwapSlots; ++slot)
        {
            if (!bank->slotLoaded[slot] && strcmp(mSwapFileNames[swapBank][slot], pFileName) == 0)
            {
                break;
            }
        }
    }

    if (slot == bank->numSwapSlots)
    {
        if (direction == eSearchDirection_Forwards)
        {
            for (slot = 0; slot < bank->numSwapSlots; ++slot)
            {
                if (!bank->slotLoaded[slot])
                {
                    break;
                }
            }

            if (slot == bank->numSwapSlots)
            {
                return -1;
            }
        }
        else
        {
            for (slot = bank->numSwapSlots - 1; slot > -1; --slot)
            {
                if (!bank->slotLoaded[slot])
                {
                    break;
                }
            }

            if (slot == -1)
            {
                return -1;
            }
        }
    }

    // A slot with a load still queued is not free.
    const int assetBank = GetAssetBank(swapBank);
    for (eastl::list<tAsyncInfo *>::iterator it = mCurrentAsyncList.begin(); it != mCurrentAsyncList.end(); ++it)
    {
        if ((*it)->bankID == assetBank && (*it)->sfxID == slot)
        {
            slot = -1;
            break;
        }
    }

    return slot;
}

/**
  \brief Loads a file into a slot of a swap bank: asynchronously into the slot's memory, or, if
         the slot still holds that file resolved, at once (ResolvePreloadedData).
  \param pFileName  The file to load (shorter than FILENAMELENGTH).
  \param swapBank   The swap bank.
  \param swapSlot   The slot, not loaded.
  \param assetType  What the data is.
  \param typeData   The splicer type, for splicer data.
*/
// 0x828F94B8
#line 617
void AudioAssetManager::AsyncLoadToSwapSlot(const char *pFileName, int swapBank, int swapSlot, eAssetType assetType, int typeData)
{
    XCORE_ASSERT(swapBank >= 0 && swapBank < MAXSWAPBANKS);
    tSwapBankInfo *bank = &mSwapBanks[swapBank];

    XCORE_ASSERT(swapSlot >= 0 && swapSlot < bank->numSwapSlots);
    XCORE_ASSERT(bank->slotLoaded[swapSlot] == false);
    bank->slotLoaded[swapSlot] = true;
    char *pSlotBuffer = &bank->pBuffer[swapSlot * bank->slotSize];

    if (!GetAudioAsset(GetAssetBank(swapBank), swapSlot)->resolved
        || strcmp(mSwapFileNames[swapBank][swapSlot], pFileName) != 0)
    {
        AsyncLoadAtImp(pFileName, pSlotBuffer, bank->slotSize, GetAssetBank(swapBank), swapSlot, assetType, typeData, NULL);

        // Remember the slot's file: a later load of it can take the data still resolved here
        // (above, and FindFreeSlot prefers this slot for it).
#line 639
        strcpy(mSwapFileNames[swapBank][swapSlot], pFileName);
        XCORE_ASSERT(strlen(mSwapFileNames[swapBank][swapSlot]) < FILENAMELENGTH);
    }
    else
    {
        ResolvePreloadedData(pSlotBuffer, GetAssetBank(swapBank), swapSlot, assetType, typeData);
    }
}

/**
  \brief The load status of a swap slot's asset.
*/
// 0x828C27A8
#line 644
eAssetStatus AudioAssetManager::AsyncToSwapSlotStatus(int swapBank, int swapSlot)
{
    XCORE_ASSERT(swapBank >= 0 && swapBank < MAXSWAPBANKS);
    mSwapBanks[swapBank].status = eSwapBankStatus_Used;  // a store in the binary (most likely a mistyped "==" assert)
    XCORE_ASSERT(swapSlot >= 0 && swapSlot < mSwapBanks[swapBank].numSwapSlots);
    return AsyncStatusImp(GetAssetBank(swapBank), swapSlot);
}

/**
  \brief Unloads a swap slot's asset; the slot is free again once the asset is empty.
  \param unresolveData  Whether an AEMS module bank leaves AEMS (UnLoadImp).
*/
// 0x828F97B0
#line 653
void AudioAssetManager::UnloadFromSwapSlot(int swapBank, int swapSlot, bool unresolveData)
{
    XCORE_ASSERT(swapBank >= 0 && swapBank < MAXSWAPBANKS);
    tSwapBankInfo *bank = &mSwapBanks[swapBank];

    XCORE_ASSERT(swapSlot >= 0 && swapSlot < bank->numSwapSlots);
    if (bank->slotLoaded[swapSlot])
    {
        UnLoadImp(GetAssetBank(swapBank), swapSlot, unresolveData);
        if (AsyncStatusImp(GetAssetBank(swapBank), swapSlot) == eAssetStatus_Empty)
        {
            bank->slotLoaded[swapSlot] = false;
        }
    }
}

/**
  \brief Frees the swap slots whose asset has finished unloading (UpdateUnloads).
*/
// 0x828C28B0
#line 670
void AudioAssetManager::UpdateUnloadsFromSwapBank()
{
    for (int swapBank = 0; swapBank < MAXSWAPBANKS; ++swapBank)
    {
        for (int swapSlot = 0; swapSlot < mSwapBanks[swapBank].numSwapSlots; ++swapSlot)
        {
            if (mSwapBanks[swapBank].slotLoaded[swapSlot]
                && AsyncStatusImp(GetAssetBank(swapBank), swapSlot) == eAssetStatus_Empty)
            {
                mSwapBanks[swapBank].slotLoaded[swapSlot] = false;
            }
        }
    }
}

/**
  \brief Unloads every loaded slot of a swap bank (their AEMS module banks leave AEMS).
*/
// 0x828F9920
#line 685
void AudioAssetManager::UnloadAllSwapSlots(int swapBank)
{
    XCORE_ASSERT(swapBank >= 0 && swapBank < MAXSWAPBANKS);
    tSwapBankInfo *bank = &mSwapBanks[swapBank];
    for (int slot = 0; slot < bank->numSwapSlots; ++slot)
    {
        if (bank->slotLoaded[slot])
        {
            UnLoadImp(GetAssetBank(swapBank), slot, true);
            if (AsyncStatusImp(GetAssetBank(swapBank), slot) == eAssetStatus_Empty)
            {
                bank->slotLoaded[slot] = false;
            }
        }
    }
}

/**
  \brief Whether no slot of a swap bank is loaded.
*/
// 0x828C29F0
#line 703
bool AudioAssetManager::AllSwapSlotsUnloaded(int swapBank)
{
    XCORE_ASSERT(swapBank >= 0 && swapBank < MAXSWAPBANKS);
    tSwapBankInfo *bank = &mSwapBanks[swapBank];
    for (int slot = 0; slot < bank->numSwapSlots; ++slot)
    {
        if (bank->slotLoaded[slot])
        {
            return false;
        }
    }
    return true;
}

/**
  \brief Frees a swap bank (its buffer too if the manager owns it), now if no slot is still
         unloading, else from UpdateFreeSwapBank once they are done.
*/
// 0x828F9AD0
#line 719
void AudioAssetManager::FreeSwapBank(int swapBank)
{
    XCORE_ASSERT(swapBank >= 0 && swapBank < MAXSWAPBANKS);
    if (!SafeToFree(swapBank))
    {
        mFreeSwapList.push_back(swapBank);
    }
    else
    {
        if (mSwapBanks[swapBank].freeMem)
        {
            delete[] mSwapBanks[swapBank].pBuffer;
        }
        mSwapBanks[swapBank].pBuffer = NULL;
        mSwapBanks[swapBank].Reset();
    }
}

/**
  \brief Whether a swap bank's buffer may be freed: every slot must have been unloaded, and none
         may still be in the unload list.
*/
// 0x828C2AB8
#line 736
bool AudioAssetManager::SafeToFree(int swapBank)
{
    tSwapBankInfo *bank = &mSwapBanks[swapBank];
    for (int slot = 0; slot < bank->numSwapSlots; ++slot)
    {
        tAudioAssetInfo asset = mAssetInfo[GetAssetBank(swapBank)][slot];
        eAssetStatus status = asset.assetStatus;
        // Every slot must have been unloaded first (UnloadAllSwapSlots).
        XCORE_ASSERT(status != eAssetStatus_Loading);
        XCORE_ASSERT(status != eAssetStatus_Loaded);
        if (status == eAssetStatus_Unloading)
        {
            return false;
        }
    }
    return true;
}

/**
  \brief Frees the swap banks FreeSwapBank had to defer, once SafeToFree allows it. Their buffer is
         deleted whatever freeMem says.
*/
// 0x828EDCD8
#line 756
void AudioAssetManager::UpdateFreeSwapBank()
{
    if (mFreeSwapList.size() > 0)
    {
        eastl::list<int>::iterator it = mFreeSwapList.begin();
        while (it != mFreeSwapList.end())
        {
            const int swapBank = *it;
            if (SafeToFree(swapBank))
            {
                it = mFreeSwapList.erase(it);
                delete[] mSwapBanks[swapBank].pBuffer;
                mSwapBanks[swapBank].pBuffer = NULL;
                mSwapBanks[swapBank].Reset();
            }
            else
            {
                ++it;
            }
        }
    }
}

/**
  \brief Meant to return a loaded swap slot's data: the binary drops GetDataImp's result and
         returns NULL.
*/
// 0x828C2C18
#line 782
char *AudioAssetManager::GetSwapData(int swapBank, int swapSlot)
{
    XCORE_ASSERT(swapBank >= 0 && swapBank < MAXSWAPBANKS);
    XCORE_ASSERT(swapSlot >= 0 && swapSlot < mSwapBanks[swapBank].numSwapSlots);

    XCORE_ASSERT(mSwapBanks[swapBank].slotLoaded[swapSlot]);
    GetDataImp(GetAssetBank(swapBank), swapSlot);
    return NULL;
}

/**
  \brief Starts removing from AEMS the module banks a swap bank's unloaded slots kept resolved
         (AreAllSwapSlotsUnresolved tells when they are gone).
*/
// 0x828C2D50
#line 793
void AudioAssetManager::UnresolveAllSwapSlots(int swapBank)
{
    XCORE_ASSERT(AllSwapSlotsUnloaded(swapBank));
    tSwapBankInfo *bank = &mSwapBanks[swapBank];
    for (int slot = 0; slot < bank->numSwapSlots; ++slot)
    {
        tAudioAssetInfo *asset = &mAssetInfo[GetAssetBank(swapBank)][slot];
        if (asset->resolved)
        {
            // Only AEMS module banks stay resolved after their unload (UnLoadImp without unresolveData).
            XCORE_ASSERT(asset->assetType == eAssetType_AEMSBank);
            Snd9::Aems::BeginRemoveModuleBank(asset->assetHandle);
        }
    }
}

/**
  \brief Whether every module bank of a swap bank's slots has left AEMS (after
         UnresolveAllSwapSlots); the ones gone are marked unresolved.
*/
// 0x828C2E88
#line 809
bool AudioAssetManager::AreAllSwapSlotsUnresolved(int swapBank)
{
    XCORE_ASSERT(AllSwapSlotsUnloaded(swapBank));
    tSwapBankInfo *bank = &mSwapBanks[swapBank];
    bool allUnresolved = true;

    for (int slot = 0; slot < bank->numSwapSlots; ++slot)
    {
        tAudioAssetInfo *asset = &mAssetInfo[GetAssetBank(swapBank)][slot];
        if (asset->resolved)
        {
            // Gone from AEMS: the slot no longer holds the bank.
            XCORE_ASSERT(asset->assetType == eAssetType_AEMSBank);
            if (Snd9::Aems::IsModuleBankRemoved(asset->assetHandle))
            {
                asset->assetType = eAssetType_Max;
                asset->resolved = false;
                asset->assetHandle = 0;
            }
            else
            {
                allUnresolved = false;
            }
        }
    }
    return allUnresolved;
}

/**
  \brief Stops the asynchronous loads: at once when idle, else after the load in flight.
*/
// 0x828C3000
#line 836
void AudioAssetManager::DisableAysncLoads()
{
    if (mAsyncStatus == eAsyncStatus_Idle)
    {
        mAsyncStatus = eAsyncStatus_Disabled;
    }
    else if (mAsyncStatus != eAsyncStatus_Disabled)
    {
        bDisableAsyncs = true;
    }
}

/**
  \brief Lets the asynchronous loads run again.
*/
// 0x828C3050
#line 844
void AudioAssetManager::EnableAsyncLoads()
{
    mAsyncStatus = eAsyncStatus_Idle;
    bDisableAsyncs = false;
}

} // namespace Audio
} // namespace Sk8

// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The audio asset manager: loads and unloads the audio banks' assets (AEMS module banks and
/// splicer data), synchronously or asynchronously, and the swap banks whose slots share a buffer.

#ifndef AUDIO_AUDIOASSETMANAGER_H
#define AUDIO_AUDIOASSETMANAGER_H
#if defined _MSC_VER
    #pragma once
#endif

#include "audio/music/musictasks.h"
#include "xcore/impl/assert.h"
#include "EASTL/list.h"
#include "xcore/impl/fileloader.h"
#include "interfaces/icamera.h"
/// Bank IDs 0 to MAXBANKS - 1 are the fixed banks (up to MAXSFXPERBANK assets each); swap bank n
/// (MAXSWAPBANKS, up to MAXSWAPSLOTS slots of one buffer) keeps its assets as bank MAXBANKS + n.
#define MAXBANKS 32
#define MAXSFXPERBANK 36
#define MAXSWAPBANKS 5
#define MAXSWAPSLOTS 5
#define FILENAMELENGTH 64   // the longest swap slot file name, with its terminator
#include "singletons/themusicsystem.h"
namespace Sk8 {
namespace Audio {

class SFXObjBase;

enum { kSplicerDataUnloadUpdates = 3 };   // updates splicer data waits in the unload list

/// One asset slot of a bank: its load status and type, reference count, data, AEMS handle.
struct tAudioAssetInfo
{
    eAssetStatus assetStatus;
    eAssetType assetType;
    int refCount;
    char *pData;
    int assetHandle;
    bool preAllocated;
    int unloadCount;
    bool resolved;

    void Reset()
    {
        assetStatus = eAssetStatus_Empty;
        refCount = 0;
        pData = NULL;
        preAllocated = false;
        unloadCount = kSplicerDataUnloadUpdates;
    }

    void ResetAssetType()
    {
        resolved = false;
        assetType = eAssetType_Max;
        assetHandle = 0;
    }
};

/// A swap bank: its status, which slots hold a loaded asset, the slot count and size, the
/// buffer the slots share and whether the manager frees it.
struct tSwapBankInfo
{
    eSwapBankStatus status;
    bool slotLoaded[MAXSWAPSLOTS];
    int numSwapSlots;
    int slotSize;
    char *pBuffer;
    bool freeMem;

    void Reset()
    {
        status = eSwapBankStatus_Empty;
        pBuffer = NULL;
        for (int slot = 0; slot < MAXSWAPSLOTS; ++slot)
        {
            slotLoaded[slot] = false;
        }
        numSwapSlots = 0;
        slotSize = 0;
        freeMem = false;
    }
};

/**
  \brief Loads, tracks and unloads the audio assets: AEMS module banks and splicer data.

  An asset is addressed by bank ID and sfx ID (mAssetInfo). The swap banks follow the MAXBANKS
  fixed banks there (GetAssetBank). Loads are synchronous (SyncLoad) or asynchronous (AsyncLoad,
  AsyncLoadAt, AsyncLoadToSwapSlot, polled with AsyncStatus); unloads go through mUnloadList,
  where an AEMS module bank waits until Snd9 reports it removed and splicer data for
  kSplicerDataUnloadUpdates updates.
*/
class AudioAssetManager
{
public:
    AudioAssetManager();

    ~AudioAssetManager();

    void Update();

    // The assets of the fixed banks, by bank ID and sfx ID.
    char *SyncLoad(const char *pFileName, int bankID, int sfxID, eAssetType assetType, int typeData);

    void AsyncLoad(const char *pFileName, int bankID, int sfxID, eAssetType assetType, int typeData, SFXObjBase *pSFXObj);

    void AsyncLoadAt(const char *pFileName, void *pBuffer, int bufferSize, int bankID, int sfxID, eAssetType assetType, int typeData, SFXObjBase *pSFXObj);

    eAssetStatus AsyncStatus(int bankID, int sfxID);

    char *GetData(int bankID, int sfxID);

    void UnLoad(int bankID, int sfxID);

    // The swap banks: create one, load into and unload its slots, free it.
    int CreateSwapBank(int slotSize, int numSlots);

    int CreateSwapBank(char *pMem, int memSize, int slotSize, int numSlots, bool freeMem);

    int FindFreeSlot(int swapBank, eSearchDirection direction, char *pFileName);

    void AsyncLoadToSwapSlot(const char *pFileName, int swapBank, int swapSlot, eAssetType assetType, int typeData);

    eAssetStatus AsyncToSwapSlotStatus(int swapBank, int swapSlot);

    void UnloadFromSwapSlot(int swapBank, int swapSlot, bool unresolveData);

    void UnloadAllSwapSlots(int swapBank);

    void FreeSwapBank(int swapBank);

    char *GetSwapData(int swapBank, int swapSlot);

    bool AllSwapSlotsUnloaded(int swapBank);

    void UnresolveAllSwapSlots(int swapBank);

    bool AreAllSwapSlotsUnresolved(int swapBank);

    // Switch the asynchronous loads off and on (bDisableAsyncs).
    void DisableAysncLoads();

    void EnableAsyncLoads();

private:
    // The assets of all banks: the fixed banks, then the swap banks (GetAssetBank).
    tAudioAssetInfo mAssetInfo[MAXBANKS + MAXSWAPBANKS][MAXSFXPERBANK];

    // The asynchronous load requests: unused and queued or running ones.
    eastl::list<tAsyncInfo *,eastl::allocator> mAvailableAsyncList;
    eastl::list<tAsyncInfo *,eastl::allocator> mCurrentAsyncList;

    // The assets being unloaded (UpdateUnloads) and the swap banks to free.
    eastl::list<tAudioAssetInfo *,eastl::allocator> mUnloadList;
    eastl::list<int,eastl::allocator> mFreeSwapList;

    eAsyncStatus mAsyncStatus;
    xcore::ASyncLoadOp *mpLoadOp;

    // The file loaded into each swap slot.
    char mSwapFileNames[MAXSWAPBANKS][MAXSWAPSLOTS][FILENAMELENGTH];

    // Implementations of the public loads and unloads.
    char *SyncLoadImp(const char *pFileName, int bankID, int sfxID, eAssetType assetType, int typeData);

    void AsyncLoadImp(const char *pFileName, int bankID, int sfxID, eAssetType assetType, int typeData, SFXObjBase *pSFXObj);

    void AsyncLoadAtImp(const char *pFileName, void *pBuffer, int bufferSize, int bankID, int sfxID, eAssetType assetType, int typeData, SFXObjBase *pSFXObj);

    eAssetStatus AsyncStatusImp(int bankID, int sfxID);

    void ResolvePreloadedData(void *pBuffer, int bankID, int sfxID, eAssetType assetType, int typeData);

    char *GetDataImp(int bankID, int sfxID);

    void UnLoadImp(int bankID, int sfxID, bool unresolveData);

    void ResolveData(tAudioAssetInfo *asset, int typeData);

    tAudioAssetInfo *GetAudioAsset(int bankID, int sfxID);

    // Per update.
    void UpdateUnloads();

    void UpdateAsyncLoads();

    // Swap bank housekeeping.
    void InitSwapBank();

    void UpdateUnloadsFromSwapBank();

    bool SafeToFree(int swapBank);

    void UpdateFreeSwapBank();

    /**
      \brief The bank whose asset infos (mAssetInfo) hold swapBank's slots: the swap banks follow
             the MAXBANKS fixed banks.
      \param swapBank  The swap bank, 0 to MAXSWAPBANKS - 1 (asserted).
      \return          Its bank ID, MAXBANKS + swapBank, for the functions taking a bank ID
                       (GetAudioAsset, AsyncLoadAtImp).
    */
    // 0x828BDA70
    int GetAssetBank(int swapBank) { XCORE_ASSERT(swapBank >= 0 && swapBank < MAXSWAPBANKS); return swapBank + MAXBANKS; }

    tSwapBankInfo mSwapBanks[MAXSWAPBANKS];
    bool bDisableAsyncs;
};

void *_fnBankMallocStayInPlace(void *pBank, int iResidentSize, int iTotalSize);

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_AUDIOASSETMANAGER_H

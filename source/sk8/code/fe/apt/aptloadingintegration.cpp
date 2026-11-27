// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::AptLoadingIntegration: Apt's loader and memory callbacks for the front end's movies, the asynchronous
/// load queue (movie data, constants, geometry and texture arena of each movie) and the preloaded movies.

#include "aptloadingintegration.h"

#include "aptanimation.h"
#include "aptintegration.h"
#include "apt.h"
#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "assman/assetutil.h"
#include "assmanex/assettypes.h"
#include "audio/audioassetmanager.h"
#include "fe/fe.h"
#include "main/hdcacheman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "renderengine/texture.h"
#include "rw/core/codec/refpack.h"
#include "rw/core/filesys/async.h"
#include "scaffold/singletons/thexallocator.h"
#include "util/hashname.h"
#include "xcore/impl/bigfile.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/xallocator.h"

#include <string.h>

// The #line directives put each assert and print on the line the binary passes as __LINE__.

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;
typedef SingletonHolder<Sk8::Audio::AudioAssetManager, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioAssetManager> > TheAudioAssetManager;
typedef SingletonHolder<Sk8::FE::AptIntegration, DynamicMemorySingletonTypeTraits<Sk8::FE::AptIntegration> > TheAptIntegration;

/// Alignment and priority of the asynchronous loads of a movie's files.
enum
{
    kAptFileAlignment = 16,
    kAptFileLoadPriority = 2000
};

namespace Sk8 {
namespace FE {

/// Apt's garbage collection runs once the next movie load completes (SetGCOnNextLoad).
bool AptLoadingIntegration::mGCOnNextLoadComplete;

} // namespace FE
} // namespace Sk8

// 0x841FCFB0: dynamic initializer
/// The front end's screens come from data\fe\screens.big.
static cVarBoolRef kbUseFEBigFile("FE", "kbUseFEBigFile", "Use the FE big file", true, NULL);
// 0x841FD008: dynamic initializer
/// The screens' asset table of contents (data\fe/source/screens.toc) is loaded at start-up.
static cVarBoolRef kLoadFEAssetTOCFile("Asset", "kLoadFEAssetTOCFile", "Load FE AssetTOC file", true, NULL);

namespace Sk8 {
namespace FE {

/**
  \brief Creates the file loader (and the screens big file when kbUseFEBigFile is on).
*/
// 0x837B6548
AptLoadingIntegration::AptLoadingIntegration()
    : mFileLoader(NULL), mpScreensBig(NULL), mUseBigFile(kbUseFEBigFile)
{
    Initialize();
}

/**
  \brief Deletes the file loader, the big file and the preloaded movies; every load must be finished.
*/
// 0x837B65E0
AptLoadingIntegration::~AptLoadingIntegration()
{
    if (mFileLoader != NULL)
    {
        delete mFileLoader;
        mFileLoader = NULL;
    }

    if (mpScreensBig != NULL)
    {
        delete mpScreensBig;
        mpScreensBig = NULL;
    }

    ClearPreloadVector();

#line 66
    XCORE_ASSERT(this->mPreloadVector.size() == 0);
    XCORE_ASSERT(this->mAsyncLoadVector.size() == 0);
    XCORE_ASSERT(this->mActiveFileAnimations.size() == 0);
}

/**
  \brief Frees the files of every preloaded movie and empties the preload vector.
*/
// 0x837B6788
void AptLoadingIntegration::ClearPreloadVector()
{
    for (unsigned int i = 0; i < mPreloadVector.size(); i++)
    {
        tAsyncLoads *pPreloadEntry = mPreloadVector[i];

#line 78
        XCORE_ASSERT(( pPreloadEntry->Status == eLoadStatus_LoadComplete ) || ( pPreloadEntry->Status == eLoadStatus_Resolved ));

#line 81
        XCORE_ASSERT(pPreloadEntry->FileData.Data == 0);

        if (pPreloadEntry->AptData.Data != NULL)
        {
            delete[] pPreloadEntry->AptData.Data;
        }

        if (pPreloadEntry->ConstData.Data != NULL)
        {
            delete[] pPreloadEntry->ConstData.Data;
        }

        if (pPreloadEntry->GeoData.Data != NULL)
        {
            delete[] pPreloadEntry->GeoData.Data;
        }

        delete pPreloadEntry;
    }

    mPreloadVector.clear();
}

/**
  \return  Whether the load is in the asynchronous load vector.
*/
// 0x837B6910
bool AptLoadingIntegration::AsyncLoadVectorContains(tAsyncLoads *item)
{
    for (eastl::fixed_vector<tAsyncLoads *, 64, 0, eastl::allocator>::iterator it = mAsyncLoadVector.begin(); it != mAsyncLoadVector.end(); ++it)
    {
        if (*it == item)
        {
            return true;
        }
    }

    return false;
}

/**
  \brief Takes the load out of the asynchronous load vector (asserts it is there).
*/
// 0x837B6990
void AptLoadingIntegration::AsyncLoadVectorRemove(tAsyncLoads *item)
{
    for (eastl::fixed_vector<tAsyncLoads *, 64, 0, eastl::allocator>::iterator it = mAsyncLoadVector.begin(); it != mAsyncLoadVector.end(); ++it)
    {
        if (*it == item)
        {
            mAsyncLoadVector.erase(it);
            return;
        }
    }

#line 127
    XCORE_ASSERT_MSG(false, "Asked to delete an item not in the async load vector");
}

/**
  \return  Whether the load is in the preload vector.
*/
// 0x837B6A48
bool AptLoadingIntegration::PreloadVectorContains(tAsyncLoads *item)
{
    for (eastl::fixed_vector<tAsyncLoads *, 64, 0, eastl::allocator>::iterator it = mPreloadVector.begin(); it != mPreloadVector.end(); ++it)
    {
        if (*it == item)
        {
            return true;
        }
    }

    return false;
}

/**
  \brief Takes the load out of the preload vector (asserts it is there).
*/
// 0x837B6AC8
void AptLoadingIntegration::PreloadVectorRemove(tAsyncLoads *item)
{
    for (eastl::fixed_vector<tAsyncLoads *, 64, 0, eastl::allocator>::iterator it = mPreloadVector.begin(); it != mPreloadVector.end(); ++it)
    {
        if (*it == item)
        {
            mPreloadVector.erase(it);
            return;
        }
    }

#line 153
    XCORE_ASSERT_MSG(false, "Asked to delete an item not in the preload vector");
}

/**
  \brief Installs the loading, memory and texture callbacks in Apt's user functions.
*/
// 0x837B6B80
void AptLoadingIntegration::ApplyLoadingCallbacks(AptUserFunctions *pUserFunctions)
{
    pUserFunctions->pfnLoadAnimation = LoadAnimationFile;
    pUserFunctions->pfnFreeAnimation = FreeAnimation;
    pUserFunctions->pfnFreeConstantTable = FreeConstantTable;
    pUserFunctions->pfnMemAlloc = AllocateMemory;
    pUserFunctions->pfnMemFree = FreeMemory;
    pUserFunctions->pfnLoadAnimationCompleted = LoadAnimationCompleted;
    pUserFunctions->pfnLoadTexture = GetTexture;
    pUserFunctions->pfnBindTexture = BindTexture;
    pUserFunctions->pfnFreeTexture = FreeTexture;
}

/**
  \brief Creates the file loader; with the big file on, opens data\\fe\\screens.big and (kLoadFEAssetTOCFile)
         loads the screens' asset table of contents.
*/
// 0x837B6C20
void AptLoadingIntegration::Initialize()
{
    mFileLoader = new xcore::FileLoader;

    if (mUseBigFile)
    {
        mpScreensBig = new (kMemCategory_FE, "Apt-Memory-BigFile", EA::Allocator::MEM_PERM) xcore::BigFile("data\\fe\\screens.big", false);

        if (kLoadFEAssetTOCFile)
        {
            TheGameAssetManager::Get().AddAssetTocFile("data\\fe/source/screens.toc");
            TheGameAssetManager::Get().SyncLoadAssetToc();
        }
    }
}

/**
  \brief Apt's callback once a movie is loaded: runs Apt's garbage collection if SetGCOnNextLoad asked for it.
  \param szBaseName    The movie.
  \param szTargetName  Where Apt loaded it.
*/
// 0x837B6D50
void AptLoadingIntegration::LoadAnimationCompleted(const char *szBaseName, const char *szTargetName)
{
#line 191
    XCORE_PRINT("APT", "AptLoadingIntegration::LoadAnimationCompleted: Base %s, Target %s", szBaseName, szTargetName);

    if (AptLoadingIntegration::mGCOnNextLoadComplete)
    {
        AptLoadingIntegration::mGCOnNextLoadComplete = false;
        AptPartialGarbageCollection();
    }
}

/**
  \brief Starts loading a movie (pausing the audio streams and the hard disk cache install for the first load). A
         preloaded movie is handed to Apt at once instead.
  \param fileName           The movie's path without extension.
  \param pAsyncLoadContext  Apt's load context, given back with the loaded movie.
  \param preloadState       Whether and how the movie is kept after loading.
  \param allowCancel        Whether CancelAllLoads may cancel the load.
  \return                   The new load entry (NULL for a preloaded movie).
*/
// 0x837B6DD0
tAsyncLoads *AptLoadingIntegration::LoadAnimation(const char *fileName, AptSharedPtr<AptFile> pAsyncLoadContext, ePreloadState preloadState, bool allowCancel)
{
    // bobhack counts the front end loads in flight; the audio streams wait while there are any.
    if (bobhack == 0)
    {
        TheAudioAssetManager::Get().DisableAysncLoads();
    }

    bobhack++;

    Sk8::SK8App->GetHDCacheMan().PauseInstall(Sk8::HDCacheMan::kInstallPause_FrontEndLoad, true);

    unsigned int fileNameHash = GetHashValue32(fileName);

    for (unsigned int i = 0; i < mPreloadVector.size(); i++)
    {
        tAsyncLoads *pPreloadEntry = mPreloadVector[i];

#line 228
        XCORE_ASSERT(( pPreloadEntry->Status == eLoadStatus_LoadComplete ) || ( pPreloadEntry->Status == eLoadStatus_Resolved ));

        if (fileNameHash == pPreloadEntry->LoadFileHash)
        {
#line 234
            XCORE_ASSERT_MSG(preloadState == ePreloadState_NotPreloaded, "Loading %s", pPreloadEntry->LoadFileName);

            pPreloadEntry->AsyncLoadContext = pAsyncLoadContext;
            ResolveAnimation(pPreloadEntry);

            if (pPreloadEntry->PreloadState == ePreloadState_ReleaseToApt)
            {
                // Apt owns the movie now.
                PreloadVectorRemove(pPreloadEntry);
                delete pPreloadEntry;
            }
            else
            {
                pPreloadEntry->AsyncLoadContext = AptSharedPtr<AptFile>(NULL);
            }

            return NULL;
        }
    }

    tAsyncLoads *pNewLoad = new (kMemCategory_FE, "Apt-Memory-AsyncLoads", EA::Allocator::MEM_PERM) tAsyncLoads;

#line 261
    XCORE_ASSERT(pNewLoad);

    xcore::ConvertSlashes(fileName, pNewLoad->LoadFileName);
    pNewLoad->LoadFileHash = fileNameHash;

    // The base name is what follows the last slash.
    int fileNameLength = rw::core::stdc::StringLength(pNewLoad->LoadFileName);
    int slashLoc = -1;
    int charCount = 0;

    for (int i = fileNameLength - 1; i >= 0; i--)
    {
        if (pNewLoad->LoadFileName[i] == '/' || pNewLoad->LoadFileName[i] == '\\')
        {
            slashLoc = i;
            break;
        }

        charCount++;
    }

#line 293
    XCORE_ASSERT(slashLoc != -1);

    rw::core::stdc::StringnCopy(pNewLoad->BaseFileName, &pNewLoad->LoadFileName[slashLoc + 1], fileNameLength - slashLoc - 1);
    pNewLoad->BaseFileName[fileNameLength - slashLoc - 1] = 0;
    pNewLoad->PreloadState = preloadState;
    pNewLoad->AllowCancelLoad = allowCancel;
    pNewLoad->AsyncLoadContext = pAsyncLoadContext;
    pNewLoad->Status = eLoadStatus_Queued;
    mAsyncLoadVector.push_back(pNewLoad);
    return pNewLoad;
}

/**
  \brief Frees a preloaded movie.
  \param fileName  The movie's path without extension.
*/
// 0x837B71E0
void AptLoadingIntegration::UnloadAptScreen(const char *fileName)
{
#line 314
    XCORE_PRINT("APT", "AptLoadingIntegration::Unloading Screen: %s", fileName);

    unsigned int fileNameHash = GetHashValue32(fileName);

    for (unsigned int i = 0; i < mPreloadVector.size(); i++)
    {
        tAsyncLoads *pPreloadEntry = mPreloadVector[i];

#line 323
        XCORE_ASSERT(( pPreloadEntry->Status == eLoadStatus_LoadComplete ) || ( pPreloadEntry->Status == eLoadStatus_Resolved ));

        if (pPreloadEntry->LoadFileHash == fileNameHash)
        {
#line 328
            XCORE_ASSERT(pPreloadEntry->PreloadState != ePreloadState_NotPreloaded);

#line 330
            XCORE_PRINT("APT", "Unload element from preload vector: %s \n", fileName);

            delete[] pPreloadEntry->AptData.Data;
            delete[] pPreloadEntry->ConstData.Data;
            delete[] pPreloadEntry->GeoData.Data;

            PreloadVectorRemove(pPreloadEntry);
            delete pPreloadEntry;
            return;
        }
    }
}

/**
  \brief Cancels a load: frees the files it has so far, takes it out of its vector and deletes it.
  \param Handle  The load entry LoadAnimation returned.
*/
// 0x837B73D8
void AptLoadingIntegration::CancelLoad(tAsyncLoads *Handle)
{
#line 352
    XCORE_PRINT("APT", "AptLoadingIntegration::Cancel Load");

    // Each state frees the files loaded before it (the cases fall through to the earlier files).
    switch (Handle->Status)
    {
    case eLoadStatus_Queued:
#line 360
        XCORE_ASSERT(AsyncLoadVectorContains( Handle ));

        AsyncLoadVectorRemove(Handle);
        delete Handle;
        break;

    case eLoadStatus_DecompressedGeo:
    case eLoadStatus_DecompressedTexture:
#line 386
        XCORE_ASSERT(Handle->GeoData.Data);
        delete[] Handle->GeoData.Data;
        Handle->GeoData.Data = NULL;

    case eLoadStatus_DecompressedConst:
#line 395
        XCORE_ASSERT(Handle->ConstData.Data);
        delete[] Handle->ConstData.Data;
        Handle->ConstData.Data = NULL;

    case eLoadStatus_DecompressedApt:
#line 404
        XCORE_ASSERT(Handle->AptData.Data);
        delete[] Handle->AptData.Data;
        Handle->AptData.Data = NULL;

    case eLoadStatus_LoadComplete:
    case eLoadStatus_Resolved:
#line 415
        XCORE_ASSERT(PreloadVectorContains( Handle ));

#line 426
        XCORE_ASSERT(Handle->GeoData.Data);
        delete[] Handle->GeoData.Data;
        Handle->GeoData.Data = NULL;

        XCORE_ASSERT(Handle->ConstData.Data);
        delete[] Handle->ConstData.Data;
        Handle->ConstData.Data = NULL;

        XCORE_ASSERT(Handle->AptData.Data);
        delete[] Handle->AptData.Data;
        Handle->AptData.Data = NULL;

        XCORE_ASSERT(Handle->FileData.Data == 0);

#line 442
        PreloadVectorRemove(Handle);
        delete Handle;
        break;

    case eLoadStatus_WaitingForTexture:
#line 450
        XCORE_ASSERT(0);
        break;

    case eLoadStatus_LoadedTexture:
#line 456
        XCORE_ASSERT(Handle->GeoData.Data);
        delete[] Handle->GeoData.Data;
        Handle->GeoData.Data = NULL;

    case eLoadStatus_LoadingGeo:
#line 464
        XCORE_ASSERT(Handle->ConstData.Data);
        delete[] Handle->ConstData.Data;
        Handle->ConstData.Data = NULL;

    case eLoadStatus_LoadingConst:
#line 472
        XCORE_ASSERT(Handle->AptData.Data);
        delete[] Handle->AptData.Data;
        Handle->AptData.Data = NULL;

    case eLoadStatus_LoadingApt:
#line 480
        XCORE_ASSERT(AsyncLoadVectorContains( Handle ));

        Handle->LoadHandle->Release(NULL, NULL);
        AsyncLoadVectorRemove(Handle);
        delete Handle;
        break;

    default:
#line 491
        XCORE_ASSERT(0);
        break;
    }
}

/**
  \brief Cancels every load that allows it, newest first.
*/
// 0x837B7930
void AptLoadingIntegration::CancelAllLoads()
{
    for (int i = mAsyncLoadVector.size() - 1; i >= 0; i--)
    {
        tAsyncLoads *pLoadEntry = mAsyncLoadVector[i];

        if (pLoadEntry->AllowCancelLoad)
        {
            CancelLoad(pLoadEntry);
        }
    }
}

/**
  \brief Advances the asynchronous loads by one step: the first load that is busy takes its next step (polling its
         file load, unpacking its next file or completing); when none is, the first queued load starts loading its
         .apt file.
*/
// 0x837B79B8
void AptLoadingIntegration::CheckAndCompleteAsyncLoad()
{
    bool startNewLoad = true;

    for (unsigned int i = 0; i < mAsyncLoadVector.size() && startNewLoad; i++)
    {
        tAsyncLoads *pLoadEntry = mAsyncLoadVector[i];

        char subfile[256];
        rw::core::stdc::StringCopy(subfile, pLoadEntry->BaseFileName);

        switch (pLoadEntry->Status)
        {
        case eLoadStatus_LoadingApt:
        case eLoadStatus_LoadingConst:
        case eLoadStatus_LoadingGeo:
        case eLoadStatus_WaitingForTexture:
        case eLoadStatus_LoadedTexture:
            CheckLoadingOperation(pLoadEntry);
            startNewLoad = false;
            break;

        case eLoadStatus_DecompressedApt:
            rw::core::stdc::StringCat(subfile, ".const");

            if (pLoadEntry->PreloadState == ePreloadState_KeepCompressed)
            {
                CopyInternalFile(pLoadEntry->FileData.Data, pLoadEntry->ConstData, subfile, true);
            }
            else
            {
                DecompressInternalFile(pLoadEntry->FileData.Data, pLoadEntry->ConstData, subfile, true);
            }

            pLoadEntry->Status = eLoadStatus_DecompressedConst;
            startNewLoad = false;
            break;

        case eLoadStatus_DecompressedConst:
            rw::core::stdc::StringCat(subfile, ".geo");

            if (pLoadEntry->PreloadState == ePreloadState_KeepCompressed)
            {
                CopyInternalFile(pLoadEntry->FileData.Data, pLoadEntry->GeoData, subfile, true);
            }
            else
            {
                DecompressInternalFile(pLoadEntry->FileData.Data, pLoadEntry->GeoData, subfile, true);
            }

            pLoadEntry->Status = eLoadStatus_DecompressedGeo;
            startNewLoad = false;
            break;

        case eLoadStatus_DecompressedGeo:
            rw::core::stdc::StringCat(subfile, ASSMANEX_ARENA_EXT);
            pLoadEntry->Status = eLoadStatus_DecompressedTexture;
            startNewLoad = false;
            break;

        case eLoadStatus_DecompressedTexture:
            CompleteLoad(pLoadEntry);
            startNewLoad = false;
            break;
        }
    }

    if (startNewLoad)
    {
        for (unsigned int i = 0; i < mAsyncLoadVector.size(); i++)
        {
            tAsyncLoads *pLoadEntry = mAsyncLoadVector[i];

            if (pLoadEntry->Status == eLoadStatus_Queued)
            {
                char aptFileName[256];
                rw::core::stdc::Sprintf(aptFileName, "%s%s", pLoadEntry->LoadFileName, ".apt");
                pLoadEntry->LoadHandle = mFileLoader->ASyncLoad(aptFileName, EA::Allocator::MEM_PERM, kAptFileAlignment, NULL, &TheXAllocator::Get().GetCoreAllocator(kMemCategory_FE), kAptFileLoadPriority);
                pLoadEntry->Status = eLoadStatus_LoadingApt;
                break;
            }
        }
    }
}

/**
  \brief Polls the file load of a loading movie. A finished file is kept and the next one requested (.apt, .const,
         .geo, then the .rx2 texture arena when it exists); a failed or cancelled load is dropped.
  \param pLoadEntry  The load.
*/
// 0x837B7CE8
void AptLoadingIntegration::CheckLoadingOperation(tAsyncLoads *pLoadEntry)
{
#line 630
    XCORE_ASSERT(pLoadEntry->LoadHandle);

    if (pLoadEntry->Status == eLoadStatus_LoadedTexture)
    {
        CompleteLoad(pLoadEntry);
        return;
    }

    if (pLoadEntry->Status == eLoadStatus_WaitingForTexture)
    {
        return;
    }

    xcore::eASyncLoadStatus status = pLoadEntry->LoadHandle->GetStatus();

    if (status == xcore::kASyncLoadStatus_Busy)
    {
        return;
    }
    else if (status == xcore::kASyncLoadStatus_Failed)
    {
#line 652
        XCORE_ASSERT_MSG(false, "Load Error '%s'!\n", pLoadEntry->LoadFileName);

        pLoadEntry->LoadHandle->Release(NULL, NULL);

        if (pLoadEntry->FileData.Data != NULL)
        {
            delete[] pLoadEntry->FileData.Data;
        }

#if !defined(SK8_PC)
        delete pLoadEntry;
#endif
    }
    else if (status == xcore::kASyncLoadStatus_Cancelled)
    {
        pLoadEntry->LoadHandle->Release(NULL, NULL);

        if (pLoadEntry->FileData.Data != NULL)
        {
            delete[] pLoadEntry->FileData.Data;
        }

#if !defined(SK8_PC)
        delete pLoadEntry;
#endif
    }

    // A failed or cancelled load falls through to here too (with pLoadEntry deleted).
#if defined(SK8_PC)
    // The console code falls through with the entry already deleted: the second Release of its
    // released load handle gives no data, so it takes the "Couldn't load" path below (Apt is told
    // the load failed, the entry leaves the async load vector) and deletes the entry a second
    // time. PC does that once, without touching the freed entry and handle. Leaving the deleted
    // entry in mAsyncLoadVector (an earlier PC early return) had every later
    // CheckAndCompleteAsyncLoad read the freed entry (found with SK8_GUARD_ALLOC): its stale file
    // names, copied into 256-byte stack buffers, zeroed the low byte of a register the caller
    // (AptIntegration::Update) had saved on the stack, so Update unlocked a "mutex" next to
    // mAptMutex (lock count = the small block allocator's check value 0xDECAFBAD); mAptMutex stayed
    // locked and the render thread blocked in AptIntegration::Render. Was reached with the 10/10
    // decomp's HUD2 movies (hud2/minimap...), which the data does not have; the 10/11 code (the binary
    // that goes with the data) has no HUD2 and requests none (decomp_errata.md, 10/10 vs 10/11).
    if (status != xcore::kASyncLoadStatus_Complete)
    {
        AptCompleteAnimationAsyncLoad(pLoadEntry->AsyncLoadContext, NULL, NULL, NULL);
        AsyncLoadVectorRemove(pLoadEntry);
        delete pLoadEntry;
#if 0 /* PC workaround for the 10/10 HUD2 movies (boot_log blocker 11), not console behaviour: unneeded with the 10/11 code */
        // LoadAnimation counted this load in bobhack and only CompleteLoad takes it
        // back; the console's failure path never does (no shipped movie was missing there). With
        // the absent hud2 movies the count stayed at 4: bobhack != 0 means "the front end is
        // loading", so cGameAssetManager::Update never ran the stream system and the game load
        // waited for the world stream forever (focus 0/14 low, 0/9 high). Take it back as
        // CompleteLoad does.
        bobhack--;
        XCORE_ASSERT(bobhack >= 0);
        if (bobhack == 0)
        {
            TheAudioAssetManager::Get().EnableAsyncLoads();
        }
        Sk8::SK8App->GetHDCacheMan().PauseInstall(Sk8::HDCacheMan::kInstallPause_FrontEndLoad, false);
#endif
        return;
    }
#endif
#line 674
    XCORE_ASSERT(status == xcore::kASyncLoadStatus_Complete);

    char *pData = NULL;
    unsigned int nSize = 0;

    pLoadEntry->LoadHandle->Release((void **)&pData, &nSize);

    if (nSize == 0 && pData == NULL)
    {
#line 684
        XCORE_ASSERT_MSG(false, "Couldnt't load '%s'!\n", pLoadEntry->LoadFileName);

        AptCompleteAnimationAsyncLoad(pLoadEntry->AsyncLoadContext, NULL, NULL, NULL);
        AsyncLoadVectorRemove(pLoadEntry);
        delete pLoadEntry;
    }
    else
    {
        char internalFileName[256];
        rw::core::stdc::StringCopy(internalFileName, pLoadEntry->LoadFileName);

        switch (pLoadEntry->Status)
        {
        case eLoadStatus_LoadingApt:
            pLoadEntry->Status = eLoadStatus_LoadingConst;

            // The files are used as loaded, from the big file or not.
            if (mUseBigFile)
            {
                CopyUncompressedFile(pData, pLoadEntry->AptData, nSize);
            }
            else
            {
                CopyUncompressedFile(pData, pLoadEntry->AptData, nSize);
            }

            rw::core::stdc::StringCat(internalFileName, ".const");
            pLoadEntry->LoadHandle = mFileLoader->ASyncLoad(internalFileName, EA::Allocator::MEM_PERM, kAptFileAlignment, NULL, &TheXAllocator::Get().GetCoreAllocator(kMemCategory_FE), kAptFileLoadPriority);
            break;

        case eLoadStatus_LoadingConst:
            pLoadEntry->Status = eLoadStatus_LoadingGeo;

            if (mUseBigFile)
            {
                CopyUncompressedFile(pData, pLoadEntry->ConstData, nSize);
            }
            else
            {
                CopyUncompressedFile(pData, pLoadEntry->ConstData, nSize);
            }

            rw::core::stdc::StringCat(internalFileName, ".geo");
            pLoadEntry->LoadHandle = mFileLoader->ASyncLoad(internalFileName, EA::Allocator::MEM_PERM, kAptFileAlignment, NULL, &TheXAllocator::Get().GetCoreAllocator(kMemCategory_FE), kAptFileLoadPriority);
            break;

        case eLoadStatus_LoadingGeo:
            if (mUseBigFile)
            {
                CopyUncompressedFile(pData, pLoadEntry->GeoData, nSize);
            }
            else
            {
                CopyUncompressedFile(pData, pLoadEntry->GeoData, nSize);
            }

            rw::core::stdc::StringCat(internalFileName, ASSMANEX_ARENA_EXT);

#line 749
            XCORE_PRINT("APT", "eLoadStatus_LoadedTexture: %s", internalFileName);

            {
                // The texture arena is loaded when the asset table of contents (or the file system) has it.
                bool bFoundTexture = false;

                if (kLoadFEAssetTOCFile)
                {
                    assman::cAssetID assetID = assman::FilenameToAssetID(internalFileName);

                    if (TheGameAssetManager::Get().GetAssetInfo(assetID) != NULL)
                    {
                        bFoundTexture = true;
                    }
                }
                else if (rw::core::filesys::Exists(internalFileName))
                {
                    bFoundTexture = true;
                }

                if (bFoundTexture)
                {
                    pLoadEntry->Status = eLoadStatus_WaitingForTexture;
                    pLoadEntry->TextureAssetID = LoadAsyncArena(internalFileName, pLoadEntry);
                }
                else
                {
                    pLoadEntry->Status = eLoadStatus_LoadedTexture;
                    pLoadEntry->TextureAssetID = (unsigned __int64)0;
                    CompleteLoad(pLoadEntry);
                }
            }
            break;

        case eLoadStatus_WaitingForTexture:
            break;

        case eLoadStatus_LoadedTexture:
            CompleteLoad(pLoadEntry);
            break;

        default:
#line 796
            XCORE_ASSERT_MSG(false, "Invalid Load State %d on %s", pLoadEntry->Status, pLoadEntry->LoadFileName);
            break;
        }
    }
}

/**
  \brief Starts loading a movie's texture arena; cAptArenaCallBack tells the load when it is in.
  \param filename    The arena's file.
  \param pAsyncLoad  The movie's load.
  \return            The arena's asset ID (kNullAssetID when no asset info can be made for it).
*/
// 0x837B8338
assman::cAssetID AptLoadingIntegration::LoadAsyncArena(const char *filename, tAsyncLoads *pAsyncLoad)
{
    assman::cAssetID assetID = assman::FilenameToAssetID(filename);

    if (TheGameAssetManager::Get().GetAssetInfo(assetID) == NULL)
    {
#line 811
        XCORE_PRINT("Asset", "Missing AssetInfo %s\n", filename);

        assman::cAssetInfo assetInfo;

        if (!assman::SyncCreateArenaAssetInfo(filename, assetInfo))
            return assman::kNullAssetID;

        TheGameAssetManager::Get().AddAssetInfo(assetID, assetInfo);
    }
    else
    {
        TheGameAssetManager::Get().AddAssetInfoRef(assetID);
    }

    mArenaCallBack.SetAsyncLoad(pAsyncLoad);
    TheGameAssetManager::Get().LoadAsset(filename, assetID, assman::kAssetType_Arena, &mArenaCallBack, &TheXAllocator::Get().GetResourceAllocator(kMemCategory_FE));
    return assetID;
}

/**
  \brief Loads an arena (without a callback) and registers it with the presentation thread.
  \param filename  The arena's file.
  \return          The arena's asset ID (kNullAssetID when no asset info can be made for it).
*/
// 0x837B84F0
assman::cAssetID AptLoadingIntegration::LoadSyncArena(const char *filename)
{
    assman::cAssetID assetID = assman::FilenameToAssetID(filename);

    if (TheGameAssetManager::Get().GetAssetInfo(assetID) == NULL)
    {
#line 842
        XCORE_PRINT("Asset", "Missing AssetInfo %s\n", filename);

        assman::cAssetInfo assetInfo;

        if (!assman::SyncCreateArenaAssetInfo(filename, assetInfo))
            return assman::kNullAssetID;

        TheGameAssetManager::Get().AddAssetInfo(assetID, assetInfo);
    }
    else
    {
        TheGameAssetManager::Get().AddAssetInfoRef(assetID);
    }

    TheGameAssetManager::Get().LoadAsset(filename, assetID, assman::kAssetType_Arena, NULL, &TheXAllocator::Get().GetResourceAllocator(kMemCategory_FE));
    TheGameAssetManager::Get().SendPresRegArenaMsg(assetID);
    return assetID;
}

/**
  \brief The texture arena is in: registers it with the presentation thread and marks the movie's load.
*/
// 0x837B86A8
void cAptArenaCallBack::OnComplete(assman::cAssetID assetID)
{
    TheGameAssetManager::Get().SendPresRegArenaMsg(assetID);

#line 870
    XCORE_ASSERT(mpASyncLoad);

    mpASyncLoad->Status = eLoadStatus_LoadedTexture;
    mpASyncLoad = NULL;
}

/**
  \brief Unregisters an arena from the presentation thread and unloads it.
*/
// 0x837B8730
void AptLoadingIntegration::UnloadArena(assman::cAssetID assetID)
{
    TheGameAssetManager::Get().SendPresDRegArenaMsg(assetID);
    TheGameAssetManager::Get().UnloadAsset(assetID, NULL);
    TheGameAssetManager::Get().RemoveAssetInfoRef(assetID);
}

/**
  \brief Keeps a loaded file as it is.
*/
// 0x837B87A8
void AptLoadingIntegration::CopyUncompressedFile(char *pData, tAptInternalFile &copyEntry, int size)
{
    copyEntry.Data = pData;
    copyEntry.Size = size;
}

/**
  \brief Not supported (asserts).
*/
// 0x837B87D8
void AptLoadingIntegration::CopyInternalFile(const char *pData, tAptInternalFile &copyEntry, const char *fileName, bool virtualMemory)
{
#line 895
    XCORE_ASSERT(0);
}

/**
  \brief Unpacks refpack-compressed data into a new buffer of the front end's resource allocator.
  \param pData            The compressed data.
  \param decompressEntry  Gets the buffer and its size.
*/
// 0x837B8828
void AptLoadingIntegration::DecompressInternalFile(const char *pData, tAptInternalFile &decompressEntry, const char *fileName, bool virtualMemory)
{
    rw::core::codec::RefpackBuf inflator;
    decompressEntry.Size = inflator.GetDecompressedSize(pData);
    decompressEntry.Data = (char *)TheXAllocator::Get().GetResourceAllocator(kMemCategory_FE).Alloc(decompressEntry.Size, "Apt Decompression", EA::Allocator::MEM_PERM);
    inflator.Decompress(decompressEntry.Data, pData);
}

/**
  \brief Not supported (asserts).
  \return  NULL.
*/
// 0x837B88F0
char *AptLoadingIntegration::DecompressBuffer(tAptInternalFile &entry, const char *allocateName, bool virtualMemory)
{
#line 912
    XCORE_ASSERT(0);
    return NULL;
}

/**
  \brief Finishes a load: a movie Apt waits for is handed over and its entry deleted; a preload moves to the
         preload vector. Resumes the audio streams after the last front end load.
  \param pLoadEntry  The load (its texture arena unpacked or loaded).
*/
// 0x837B8940
void AptLoadingIntegration::CompleteLoad(tAsyncLoads *pLoadEntry)
{
#line 919
    XCORE_ASSERT(( pLoadEntry->Status == eLoadStatus_DecompressedTexture ) || ( pLoadEntry->Status == eLoadStatus_LoadedTexture ));

#line 921
    XCORE_PRINT("APT", "AptLoadingIntegration: CompleteLoad\n");

    pLoadEntry->Status = eLoadStatus_LoadComplete;

    if (pLoadEntry->PreloadState == ePreloadState_NotPreloaded)
    {
        ResolveAnimation(pLoadEntry);
        AsyncLoadVectorRemove(pLoadEntry);
    }
    else
    {
        AsyncLoadVectorRemove(pLoadEntry);
        mPreloadVector.push_back(pLoadEntry);
    }

    if (pLoadEntry->FileData.Data != NULL)
    {
        delete[] pLoadEntry->FileData.Data;
        pLoadEntry->FileData.Data = NULL;
        pLoadEntry->FileData.Size = 0;
    }

#line 947
    XCORE_ASSERT(pLoadEntry->FileData.Size == 0);

    if (pLoadEntry->PreloadState == ePreloadState_NotPreloaded)
    {
        delete pLoadEntry;
    }
    else
    {
        pLoadEntry->LoadHandle = NULL;
    }

    bobhack--;

#line 962
    XCORE_ASSERT(bobhack>=0);

    if (bobhack == 0)
    {
        TheAudioAssetManager::Get().EnableAsyncLoads();
    }

    Sk8::SK8App->GetHDCacheMan().PauseInstall(Sk8::HDCacheMan::kInstallPause_FrontEndLoad, false);
}

/**
  \brief Makes the AptAnimation of a loaded movie and hands it to Apt. A movie kept in memory gets copies of its
         data and constants; a compressed one would be unpacked (not supported).
  \param pLoadEntry  The load (complete, or resolved before for a preload).
*/
// 0x837B8B68
void AptLoadingIntegration::ResolveAnimation(tAsyncLoads *pLoadEntry)
{
#line 978
    XCORE_ASSERT(( pLoadEntry->Status == eLoadStatus_LoadComplete ) || ( pLoadEntry->Status == eLoadStatus_Resolved ));

    char *aptData = NULL;
    char *constData = NULL;
    char *geoData = NULL;

    // The geometry is resolved only the first time; only the animation of a movie Apt owns frees its arena.
    bool resolveGeo = true;
    bool deleteTexture = true;

    switch (pLoadEntry->PreloadState)
    {
    case ePreloadState_NotPreloaded:
    case ePreloadState_ReleaseToApt:
        aptData = pLoadEntry->AptData.Data;
        constData = pLoadEntry->ConstData.Data;
        geoData = pLoadEntry->GeoData.Data;
        break;

    case ePreloadState_KeepInMemory:
        aptData = new (kMemCategory_FE, "Apt-Animation-Apt", EA::Allocator::MEM_PERM) char[pLoadEntry->AptData.Size];
        memcpy(aptData, pLoadEntry->AptData.Data, pLoadEntry->AptData.Size);

        constData = new (kMemCategory_FE, "Apt-Animation-Const", EA::Allocator::MEM_PERM) char[pLoadEntry->ConstData.Size];
        memcpy(constData, pLoadEntry->ConstData.Data, pLoadEntry->ConstData.Size);

        geoData = pLoadEntry->GeoData.Data;

        resolveGeo = (pLoadEntry->Status == eLoadStatus_LoadComplete);
        deleteTexture = false;
        break;

    case ePreloadState_KeepCompressed:
        aptData = DecompressBuffer(pLoadEntry->AptData, "Apt-Animation-Apt", true);
        constData = DecompressBuffer(pLoadEntry->ConstData, "Apt-Animation-Const", true);
        geoData = DecompressBuffer(pLoadEntry->GeoData, "Apt-Animation-Geo", true);
        deleteTexture = false;
        break;
    }

#line 1027
    XCORE_ASSERT(aptData);
    XCORE_ASSERT(constData);
    XCORE_ASSERT(geoData);

#line 1040
    AptAnimation *pLoadedAnimation = new (kMemCategory_FE, "AptAnimation", EA::Allocator::MEM_PERM) AptAnimation(pLoadEntry->BaseFileName, aptData, constData, geoData, resolveGeo, deleteTexture, pLoadEntry->TextureAssetID, pLoadEntry->LoadFileName);

    // The animation keeps the geometry it resolved, except for a movie kept in memory.
    if (pLoadEntry->PreloadState != ePreloadState_KeepInMemory)
    {
        delete[] geoData;
    }

    mActiveFileAnimations.push_back(pLoadedAnimation);

    AptCompleteAnimationAsyncLoad(pLoadEntry->AsyncLoadContext, pLoadedAnimation->GetAptData(), pLoadedAnimation->GetConstData(), pLoadedAnimation);
    pLoadEntry->Status = eLoadStatus_Resolved;
}

/**
  \brief Apt's callback to load a movie: queues it (data\\fe\\ + its name) on the loading integration.
  \param szBaseName         The movie.
  \param pAsyncLoadContext  Apt's load context.
*/
// 0x837B8EF8
void AptLoadingIntegration::LoadAnimationFile(const char *szBaseName, AptSharedPtr<AptFile> pAsyncLoadContext)
{
    char fullFileName[256];
    GenerateFullFilename(szBaseName, fullFileName);

    TheAptIntegration::Get().getAptLoadingInt()->LoadAnimation(fullFileName, pAsyncLoadContext, ePreloadState_NotPreloaded, true);
}

/**
  \brief Writes the path of a front end file: data\\fe\\ + its name.
*/
// 0x837B8F80
void AptLoadingIntegration::GenerateFullFilename(const char *baseName, char *fullFileName)
{
    rw::core::stdc::StringCopy(fullFileName, "data\\fe\\");
    rw::core::stdc::StringCat(fullFileName, baseName);
}

/**
  \brief Apt's memory allocation callback.
  \param s  The size.
  \return   The memory.
*/
// 0x837B8FC0
void *AptLoadingIntegration::AllocateMemory(unsigned int s)
{
    void *p = new (kMemCategory_FE, "Apt-Memory-Allocate", EA::Allocator::MEM_PERM) char[s];

    if (p == NULL)
    {
#line 1081
        XCORE_ASSERT_MSG(false, "Apt out of memory");
    }

    return p;
}

/**
  \brief Apt's memory free callback.
*/
// 0x837B9048
void AptLoadingIntegration::FreeMemory(void *p)
{
    delete[] p;
}

/**
  \brief Apt's callback to free a movie: unloads its texture arena and deletes its animation.
  \param pUserHandle  The movie's AptAnimation.
*/
// 0x837B9078
void AptLoadingIntegration::FreeAnimation(void *pUserHandle)
{
#line 1094
    XCORE_PRINT("APT", "AptLoadingIntegration:FreeAnimation");

    AptAnimation *pAnimation = (AptAnimation *)pUserHandle;

    if (pAnimation->GetTextureAssetID() != 0)
    {
#line 1099
        XCORE_PRINT("APT", "AptLoadingIntegration:FreeAnimation FOUND TEXTURE ASSET\n");
        TheAptIntegration::Get().getAptLoadingInt()->UnloadArena(pAnimation->GetTextureAssetID());
    }

#line 1102
    XCORE_PRINT("APT", "AptLoadingIntegration:FreeAnimation REMOVING ANIMATION");

    eastl::fixed_vector<AptAnimation *, 64, 0, eastl::allocator> &activeFileAnimations = TheAptIntegration::Get().getAptLoadingInt()->mActiveFileAnimations;

    for (eastl::fixed_vector<AptAnimation *, 64, 0, eastl::allocator>::iterator it = activeFileAnimations.begin(); it != activeFileAnimations.end(); ++it)
    {
        if (*it == pAnimation)
        {
#line 1111
            XCORE_PRINT("APT", "AptLoadingIntegration:FreeAnimation REMOVED FROM ANIMATION VECTOR");
            activeFileAnimations.erase(it);
            break;
        }
    }

#line 1117
    XCORE_PRINT("APT", "AptLoadingIntegration:FreeAnimation DELETED");
    delete pAnimation;
}

/**
  \brief Apt's callback to free a constant table: the animation that holds it frees it.
*/
// 0x837B9278
void AptLoadingIntegration::FreeConstantTable(void *pConstTable)
{
    AptLoadingIntegration *pMemory = TheAptIntegration::Get().getAptLoadingInt();

#line 1125
    XCORE_ASSERT(pMemory);

    for (unsigned int i = 0; i < pMemory->mActiveFileAnimations.size(); i++)
    {
        AptAnimation *pAnimation = pMemory->mActiveFileAnimations[i];

        if (pAnimation->FreeConstantTable((char *)pConstTable))
        {
            break;
        }
    }
}

/**
  \brief Apt's callback to load a texture: the registered texture <screen>_textures\\<nID>.Texture (or
         missingtexture.Texture).
  \param userData  The movie's AptAnimation.
  \param nID       The texture's number in the movie.
  \return          A new tAptTextureInfo with the texture.
*/
// 0x837B9338
void *AptLoadingIntegration::GetTexture(void *userData, int nID)
{
    AptAnimation *pAnimation = (AptAnimation *)userData;

#line 1142
    XCORE_ASSERT(pAnimation);

    char mTextureName[256];

#line 1148
    XCORE_ASSERT(strlen(pAnimation->GetScreenName()) < static_cast<size_t>(xcore::kMaxFilenameSize));

    sprintf(mTextureName, "%s_textures\\%i.Texture", pAnimation->GetScreenName(), nID);

#line 1152
    XCORE_PRINT("APT", "Loading texture %i from screen %s\n", nID, pAnimation->GetScreenName());

    assman::cAssetID assetID(mTextureName);
    tGameTextureAsset *textureAsset = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(assetID);

    if (textureAsset == NULL)
    {
        assman::cAssetID MissingAssetID("missingtexture.Texture");
        textureAsset = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(MissingAssetID);
    }

#line 1165
    XCORE_ASSERT(textureAsset);

    tAptTextureInfo *aptTextureInfo = new (kMemCategory_FE, "AptTextureInfo", EA::Allocator::MEM_PERM) tAptTextureInfo;
    aptTextureInfo->texture = textureAsset->mTexture;
    return aptTextureInfo;
}

/**
  \brief Apt's callback to free a texture GetTexture made.
*/
// 0x837B9500
void AptLoadingIntegration::FreeTexture(void *texture)
{
    tAptTextureInfo *aptTextureInfo = (tAptTextureInfo *)texture;
    delete aptTextureInfo; aptTextureInfo = NULL;
}

/**
  \brief Apt's callback to bind a texture to a movie's geometry.
*/
// 0x837B9540
void AptLoadingIntegration::BindTexture(void *pUserData, int nID, void *texture)
{
    AptAnimation *pAnimation = (AptAnimation *)pUserData;
    tAptTextureInfo *pTextureInfo = (tAptTextureInfo *)texture;
    pAnimation->BindTexture(nID, pTextureInfo);
}

/**
  \return  Whether no load is in flight.
*/
// 0x837B9588
bool AptLoadingIntegration::IsLoadVectorClear()
{
    return mAsyncLoadVector.size() == 0;
}

} // namespace FE
} // namespace Sk8

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Loading of the front end's Apt movies: the asynchronous load queue (file data, constants, geometry and the
/// texture arena of each movie), the Apt loader callbacks and the texture bindings.

#ifndef FE_APT_APTLOADINGINTEGRATION_H
#define FE_APT_APTLOADINGINTEGRATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/fe_thumbnail.h"    // eLoadStatus, ePreloadState
#include "aptsharedptr.h"
#include "assman/assetloader.h"
#include "EASTL/fixed_vector.h"
#include "xcore/impl/assert.h"

// AptFile: forward-declared in aptsharedptr.h.
struct AptUserFunctions;

namespace Sk8 {
namespace FE {

class AptAnimation;

} // namespace FE
} // namespace Sk8

namespace renderengine {

class Texture;

} // namespace renderengine

namespace xcore {

class ASyncLoadOp;
class BigFile;
class FileLoader;

} // namespace xcore

namespace Sk8 {
namespace FE {

/// One file of an Apt movie in memory (the movie data, its constants, its geometry or a whole loaded file).
struct tAptInternalFile
{
    char *Data;
    int Size;

    tAptInternalFile()
    : Data(NULL),
      Size(0)
    {
    }
};

/// A texture handed to Apt (GetTexture/BindTexture).
struct tAptTextureInfo
{
    renderengine::Texture *texture;

    tAptTextureInfo()
    : texture(NULL)
    {
    }
};

/// One entry of the asynchronous load queue: the movie being loaded, its state, its files and texture arena.
struct tAsyncLoads
{
    eLoadStatus Status;
    char LoadFileName[256];
    unsigned int LoadFileHash;
    char BaseFileName[256];
    AptSharedPtr<AptFile> AsyncLoadContext;
    xcore::ASyncLoadOp *LoadHandle;
    tAptInternalFile AptData;
    tAptInternalFile ConstData;
    tAptInternalFile GeoData;
    assman::cAssetID TextureAssetID;
    tAptInternalFile FileData;
    ePreloadState PreloadState;
    bool AllowCancelLoad;

    tAsyncLoads()
    : AsyncLoadContext(NULL)
    {
        Status = eLoadStatus_Invalid;
        AsyncLoadContext = AptSharedPtr<AptFile>(NULL);
        LoadHandle = NULL;
        PreloadState = ePreloadState_NotPreloaded;
        AllowCancelLoad = true;
        LoadFileName[0] = 0;
        BaseFileName[0] = 0;
    }
};

/// Asset request callback of a movie's texture arena: tells the load entry it belongs to that the arena is in.
class cAptArenaCallBack : public assman::cAssetRequestCallback
{
    tAsyncLoads *mpASyncLoad;

public:
    cAptArenaCallBack()
    : mpASyncLoad(NULL)
    {
    }

    virtual ~cAptArenaCallBack()
    {
    }

    void SetAsyncLoad(tAsyncLoads *pASyncLoad)
    {
// The asserts pass the lines of the original header.
#line 100
        XCORE_ASSERT(mpASyncLoad == NULL);
        mpASyncLoad = pASyncLoad;
    }

    virtual void OnComplete(assman::cAssetID assetID);

    virtual void OnFail(assman::cAssetID assetID)
    {
#line 104
        XCORE_ASSERT(0);
    }
};

/// The Apt loading integration: Apt's loader and memory callbacks, the queue of asynchronous movie loads (with
/// preloads and cancels), the screens big file and the arenas of the movies' textures.
class AptLoadingIntegration
{
    cAptArenaCallBack mArenaCallBack;
    xcore::FileLoader *mFileLoader;
    xcore::BigFile *mpScreensBig;
    eastl::fixed_vector<AptAnimation *,64,0,eastl::allocator> mActiveFileAnimations;
    eastl::fixed_vector<tAsyncLoads *,64,0,eastl::allocator> mAsyncLoadVector;
    eastl::fixed_vector<tAsyncLoads *,64,0,eastl::allocator> mPreloadVector;
    static bool mGCOnNextLoadComplete;
    bool mUseBigFile;

public:
    AptLoadingIntegration();

    virtual ~AptLoadingIntegration();

    void ApplyLoadingCallbacks(AptUserFunctions *pUserFunctions);

    void Initialize();

    bool IsLoadVectorClear();

private:
    void ClearPreloadVector();

public:
    static void LoadAnimationFile(const char *szBaseName, AptSharedPtr<AptFile> pAsyncLoadContext);

    static void LoadAnimationCompleted(const char *szBaseName, const char *szTargetName);

    static void FreeAnimation(void *pUserHandle);

    static void FreeConstantTable(void *pConstTable);

    static void *AllocateMemory(unsigned int s);

    static void FreeMemory(void *p);

    assman::cAssetID LoadAsyncArena(const char *filename, tAsyncLoads *pAsyncLoad);

    void UnloadArena(assman::cAssetID assetID);

    assman::cAssetID LoadSyncArena(const char *filename);

    static void *GetTexture(void *userData, int nID);

    static void FreeTexture(void *texture);

    static void BindTexture(void *pUserData, int nID, void *texture);

    void CheckAndCompleteAsyncLoad();

    static void SetGCOnNextLoad(bool flag)
    {
        AptLoadingIntegration::mGCOnNextLoadComplete = flag;
    }

private:
    void CheckLoadingOperation(tAsyncLoads *pLoadEntry);

    void ResolveAnimation(tAsyncLoads *pLoadEntry);

    void CompleteLoad(tAsyncLoads *pLoadEntry);

    void DecompressInternalFile(const char *pData, tAptInternalFile &decompressEntry, const char *fileName, bool virtualMemory);

    void CopyInternalFile(const char *pData, tAptInternalFile &copyEntry, const char *fileName, bool virtualMemory);

    void CopyUncompressedFile(char *pData, tAptInternalFile &copyEntry, int size);

    char *DecompressBuffer(tAptInternalFile &entry, const char *allocateName, bool virtualMemory);

public:
    static void GenerateFullFilename(const char *baseName, char *fullFileName);

    tAsyncLoads *LoadAnimation(const char *fileName, AptSharedPtr<AptFile> pAsyncLoadContext, ePreloadState preloadState, bool allowCancel);

    void UnloadAptScreen(const char *fileName);

    void CancelLoad(tAsyncLoads *Handle);

    void CancelAllLoads();

private:
    bool AsyncLoadVectorContains(tAsyncLoads *item);

    void AsyncLoadVectorRemove(tAsyncLoads *item);

    bool PreloadVectorContains(tAsyncLoads *item);

    void PreloadVectorRemove(tAsyncLoads *item);
};

} // namespace FE
} // namespace Sk8

#endif // FE_APT_APTLOADINGINTEGRATION_H

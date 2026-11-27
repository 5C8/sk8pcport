// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Loads loose texture files (.tga) outside the asset collections and unloads them again.
#ifndef ASSETS_LOOSETEXTUREMANAGER_H
#define ASSETS_LOOSETEXTUREMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetloader.h"
#include "EASTL/intrusive_list.h"
#include "eathread/eathread_mutex.h"
#include "assets/processtexturemanager.h"
#include "singletons/theassetregistry.h"
/// Queue of loose texture load/unload requests, processed one at a time by Update.
class cLooseTextureManager
{
public:
    // The nested types are declared in the order the PDB's line numbers give (the callbacks before
    // the enums and request types they use), so tRequestBase is forward-declared here.
    struct tRequestBase;

    /// Asset request callbacks that forward the asset manager's completions to their request.
    class cRequestLoadCallback : public assman::cAssetRequestCallback
    {
        cLooseTextureManager::tRequestBase *mRequest;

    public:
        cRequestLoadCallback(cLooseTextureManager::tRequestBase *request)
        : mRequest(request)
        {
        }

        virtual void OnComplete(assman::cAssetID assetID);
    };

    class cRequestProcessCallback : public assman::cAssetRequestCallback
    {
        cLooseTextureManager::tRequestBase *mRequest;

    public:
        cRequestProcessCallback(cLooseTextureManager::tRequestBase *request)
        : mRequest(request)
        {
        }

        virtual void OnComplete(assman::cAssetID assetID);
    };

    class cRequestUnloadCallback : public assman::cAssetRequestCallback
    {
        cLooseTextureManager::tRequestBase *mRequest;

    public:
        cRequestUnloadCallback(cLooseTextureManager::tRequestBase *request)
        : mRequest(request)
        {
        }

        virtual void OnComplete(assman::cAssetID assetID);
    };

    /// Kind of request.
    enum eSourceType
    {
        kType_None = 0,
        kType_LoadTga = 1,
        kType_UnloadTexture = 2,
    };

    /// Progress of a request (read the file, load and process the texture asset, unload, delete).
    enum eState
    {
        kState_Init = 0,
        kState_Reading = 1,
        kState_ReadComplete = 2,
        kState_Loading = 3,
        kState_LoadComplete = 4,
        kState_Processing = 5,
        kState_ProcessComplete = 6,
        kState_Unloading = 7,
        kState_UnloadComplete = 8,
        kState_Delete = 9,
    };

    /// A queued request: its type, state, the caller's callback and the texture asset it is about.
    struct tRequestBase : public eastl::intrusive_list_node
    {
        cLooseTextureManager::eSourceType mType;
        cLooseTextureManager::eState mState;
        assman::cAssetRequestCallback *mCallback;
        assman::cAssetID mTextureAssetID;
        EA::Thread::Mutex mRequestMutex;

        tRequestBase(cLooseTextureManager::eSourceType type, assman::cAssetID assetID, assman::cAssetRequestCallback *callback)
        : mType(type),
          mState(kState_Init),
          mCallback(callback),
          mTextureAssetID(assetID),
          mRequestMutex(NULL, true)
        {
        }

        // The texture asset ID stays kInvalidAssetID until the texture is loaded.
        tRequestBase(cLooseTextureManager::eSourceType type, assman::cAssetRequestCallback *callback)
        : mType(type),
          mState(kState_Init),
          mCallback(callback),
          mRequestMutex(NULL, true)
        {
        }
    };

    /// A request that reads a file: its name, size, asset ID (hash of the name) and the async read.
    struct tRequestLoadBase : public cLooseTextureManager::tRequestBase
    {
        unsigned int mFilesize;
        assman::cAssetID mFileAssetID;
        char mFilename[256];
        rw::core::filesys::AsyncOp mASyncOp;

        tRequestLoadBase(cLooseTextureManager::eSourceType type, const char *filename, assman::cAssetRequestCallback *callback)
        : tRequestBase(type, callback),
          mFilesize(0),
          mASyncOp()
        {
            // mFileAssetID is default-constructed (kInvalidAssetID) first, then set to the name's hash.
            mFileAssetID = assman::cAssetID(filename);
            strcpy(mFilename, filename);
        }
    };

    /// Loads a .tga file as a texture; the three callbacks track the load, process and unload steps.
    struct tLoadTgaRequest : public cLooseTextureManager::tRequestLoadBase
    {
        cLooseTextureManager::cRequestLoadCallback mLoadCallback;
        cLooseTextureManager::cRequestProcessCallback mProcessCallback;
        cLooseTextureManager::cRequestUnloadCallback mUnloadCallback;

#pragma warning(push)
#pragma warning(disable: 4355)   // 'this' used in base member initializer list
        tLoadTgaRequest(const char *filename, assman::cAssetRequestCallback *callback)
        : tRequestLoadBase(kType_LoadTga, filename, callback),
          mLoadCallback(this),
          mProcessCallback(this),
          mUnloadCallback(this)
        {
        }
#pragma warning(pop)
    };

    /// Unloads a texture loaded by an earlier tLoadTgaRequest.
    struct tUnloadTextureRequest : public cLooseTextureManager::tRequestBase
    {
        tUnloadTextureRequest(assman::cAssetID assetID, assman::cAssetRequestCallback *callback)
        : tRequestBase(kType_UnloadTexture, assetID, callback)
        {
        }
    };

    typedef eastl::intrusive_list<cLooseTextureManager::tRequestBase> RequestList;
private:
    EA::Thread::Mutex mRequestListMutex;
    eastl::intrusive_list<cLooseTextureManager::tRequestBase> mRequestList;
    cLooseTextureManager::tRequestBase *mActiveRequest;

public:
    cLooseTextureManager()
    : mRequestListMutex(NULL, true),
      mActiveRequest(NULL)
    {
    }

    ~cLooseTextureManager()
    {
    }

    void LoadTga(const char *filename, assman::cAssetRequestCallback *callback);

    void UnloadTexture(assman::cAssetID assetID, assman::cAssetRequestCallback *callback);

    void Update();

private:
    void UpdateLoadTga();

    void UpdateUnloadTexture();

    static void OpenedCallback(rw::core::filesys::AsyncOp *asyncOp);

    static void ClosedCallback(rw::core::filesys::AsyncOp *asyncOp);
};

#endif // ASSETS_LOOSETEXTUREMANAGER_H

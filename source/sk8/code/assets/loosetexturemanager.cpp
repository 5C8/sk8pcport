// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The loose texture manager: loads .tga files outside the asset collections as texture assets, one queued request
/// at a time, and unloads them again.
#include "loosetexturemanager.h"

#include "gameassetmanager.h"
#include "gameassets.h"
#include "processtexturemanager.h"
#include "assman/asset.h"
#include "assman/assetutil.h"
#include "assmanex/assettypes.h"
#include "rw/core/filesys/directory.h"
#include "scaffold/core/memory/memcategories.h"
#include "tga/tga.h"

/// The singleton's debug name (allocation name in DynamicMemorySingletonTypeTraits::Construct).
// 0x8445C640
template <>
const char *SingletonHolder<cLooseTextureManager, DynamicMemorySingletonTypeTraits<cLooseTextureManager> >::sName = "Sk8::TheLooseTextureManager";

/// The texture's file asset has loaded.
// 0x82889DD8
#line 14
void cLooseTextureManager::cRequestLoadCallback::OnComplete(assman::cAssetID assetID)
{
    EA::Thread::AutoMutex lock(mRequest->mRequestMutex);
    mRequest->mState = kState_LoadComplete;
}

/// The texture has been made from the file: keeps its asset ID.
// 0x82889E50
#line 20
void cLooseTextureManager::cRequestProcessCallback::OnComplete(assman::cAssetID assetID)
{
    EA::Thread::AutoMutex lock(mRequest->mRequestMutex);
    mRequest->mTextureAssetID = assetID;
    mRequest->mState = kState_ProcessComplete;
}

/// The texture's file asset has unloaded.
// 0x82889EB8
#line 27
void cLooseTextureManager::cRequestUnloadCallback::OnComplete(assman::cAssetID assetID)
{
    EA::Thread::AutoMutex lock(mRequest->mRequestMutex);
    mRequest->mState = kState_UnloadComplete;
}

/**
  \brief Queues loading a .tga file as a texture.
  \param filename  The file.
  \param callback  Told the texture's asset ID once it is ready.
*/
// 0x82889F30
#line 33
void cLooseTextureManager::LoadTga(const char *filename, assman::cAssetRequestCallback *callback)
{
    tLoadTgaRequest *request = new (kMemCategory_Asset, "tLoadTgaRequest", EA::Allocator::MEM_PERM) tLoadTgaRequest(filename, callback);

    EA::Thread::AutoMutex lock(request->mRequestMutex);
    mRequestList.push_back(*request);
}

/**
  \brief Queues unloading a texture LoadTga made.
  \param assetID   The texture.
  \param callback  Told when it has been unloaded.
*/
// 0x82889FF0
#line 41
void cLooseTextureManager::UnloadTexture(assman::cAssetID assetID, assman::cAssetRequestCallback *callback)
{
    tUnloadTextureRequest *request = new (kMemCategory_Asset, "tUnloadTextureRequest", EA::Allocator::MEM_PERM) tUnloadTextureRequest(assetID, callback);

    EA::Thread::AutoMutex lock(request->mRequestMutex);
    mRequestList.push_back(*request);
}

/// Takes the next request off the queue when none is active, and advances the active one.
// 0x8289FD88
#line 49
void cLooseTextureManager::Update()
{
    if (mActiveRequest == NULL)
    {
        EA::Thread::AutoMutex lock(mRequestListMutex);

        if (mRequestList.begin() != mRequestList.end())
        {
            tRequestBase &request = mRequestList.front();     // the oldest request becomes the active one
            mRequestList.pop_front();
            mActiveRequest = &request;
        }
    }

    if (mActiveRequest != NULL)
    {
        switch (mActiveRequest->mType)
        {
        case kType_LoadTga:
            UpdateLoadTga();
            break;
        case kType_UnloadTexture:
            UpdateUnloadTexture();
            break;
        default:
            XCORE_ASSERT(0);
            break;
        }
    }
}

/**
  \brief Advances the active load request one step: read the file's size, load the file as an asset, make the
         texture from it, unload the file asset, tell the caller, delete the request.
*/
// 0x82899B98
#line 80
void cLooseTextureManager::UpdateLoadTga()
{
    tLoadTgaRequest *request = static_cast<tLoadTgaRequest *>(mActiveRequest);
request->mRequestMutex.Lock();

    switch (request->mState)
    {
    case kState_Init:
        request->mState = kState_Reading;
        request->mASyncOp.Open(request->mFilename, 0, OpenedCallback, request, 0);
        break;

    case kState_ReadComplete:
        {
        request->mState = kState_Loading;

            rw::ResourceDescriptor rd = assman::GetResourceDescriptor(assman::kAssetMemory_Heap, request->mFilesize, 16);
            assman::cAssetInfo assetInfo(kAssetType_LooseTexture, rd);

            SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().AddAssetInfo(request->mFileAssetID, assetInfo);
            SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().LoadAsset(request->mFilename, request->mFileAssetID, assman::kAssetType_Arena, &request->mLoadCallback, NULL);
        }
        break;

    case kState_LoadComplete:
        {
       request->mState = kState_Processing;

            assman::cAsset *asset = SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetAsset(request->mFileAssetID);

            SingletonHolder<cProcessTextureManager, DynamicMemorySingletonTypeTraits<cProcessTextureManager> >::Get().AddTga(asset->AssetObject<sTga>(), &request->mProcessCallback);
        }
        break;

    case kState_ProcessComplete:

   request->mState = kState_Unloading;
        SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().UnloadAsset(request->mFileAssetID, &request->mUnloadCallback);
        break;

    case kState_UnloadComplete:

   request->mState = kState_Delete;
        SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().RemoveAssetInfoRef(request->mFileAssetID);
        request->mCallback->OnComplete(request->mTextureAssetID);
        break;
    case kState_Delete:
   mActiveRequest = NULL;
        request->mRequestMutex.Unlock();
        delete request;
        return;

    default:
   XCORE_ASSERT(0);
        break;
    case kState_Reading: case kState_Loading: case kState_Processing: case kState_Unloading:
        break;      // waiting for a callback
    }
request->mRequestMutex.Unlock();
}

/// Advances the active unload request: removes the texture, then deletes the request.
// 0x82891400
#line 141
void cLooseTextureManager::UpdateUnloadTexture()
{
    tUnloadTextureRequest *request = static_cast<tUnloadTextureRequest *>(mActiveRequest);

request->mRequestMutex.Lock();

    switch (request->mState)
    {
    case kState_Init:
        request->mState = kState_Delete;
        SingletonHolder<cProcessTextureManager, DynamicMemorySingletonTypeTraits<cProcessTextureManager> >::Get().RemTexture(request->mTextureAssetID, request->mCallback);
        break;
    case kState_Delete:
        mActiveRequest = NULL;
        request->mRequestMutex.Unlock();
        delete request;
        return;

    default:
        XCORE_ASSERT(0);
        break;
    }


request->mRequestMutex.Unlock();
}

/**
  \brief The request's file has been opened (or failed to open): keeps its size and closes it, or, on failure,
         goes on with an empty file.
  \param asyncOp  The request's file operation.
*/
// 0x82891518
#line 168
void cLooseTextureManager::OpenedCallback(rw::core::filesys::AsyncOp *asyncOp)
{
    tLoadTgaRequest *request = static_cast<tLoadTgaRequest *>(asyncOp->GetContext());
    XCORE_ASSERT(&request->mASyncOp == asyncOp);

    EA::Thread::AutoMutex lock(request->mRequestMutex);

    if (asyncOp->GetStatus() == rw::core::filesys::AsyncOp::OPSTATUS_COMPLETE)
    {
        request->mFilesize = (unsigned int)rw::core::filesys::GetSize(asyncOp->GetResultHandle());

        // ClosedCallback moves the request on.
        request->mASyncOp.Close(request->mASyncOp.GetResultHandle(), ClosedCallback, request, 0);
    }
    else
    {
        request->mFilesize = 0;

   EA::Thread::AutoMutex stateLock(request->mRequestMutex);
        request->mState = kState_ReadComplete;
    }
}

/// The request's file has been closed: the request can load it.
// 0x8288A1D0
#line 191
void cLooseTextureManager::ClosedCallback(rw::core::filesys::AsyncOp *asyncOp)
{
    tLoadTgaRequest *request = static_cast<tLoadTgaRequest *>(asyncOp->GetContext());
    XCORE_ASSERT(&request->mASyncOp == asyncOp);

    XCORE_ASSERT(asyncOp->GetStatus() != rw::core::filesys::AsyncOp::OPSTATUS_FAILED);

    EA::Thread::AutoMutex lock(request->mRequestMutex);
    request->mState = kState_ReadComplete;
}

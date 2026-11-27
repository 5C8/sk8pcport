// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The process texture manager: makes loose texture assets from TGA data and removes them again, freeing their
/// textures through rotating garbage lists.
#include "processtexturemanager.h"

#include "gameassetmanager.h"
#include "gameassets.h"
#include "assman/asset.h"
#include "render/renderman.h"
#include "renderengine/texture2d.h"
#include "scaffold/core/memory/memcategories.h"
#include "tga/tga.h"

#include <stdio.h>
#include <string.h>

/// The singleton's debug name (allocation name in DynamicMemorySingletonTypeTraits::Construct).
// 0x8445C63C
template <>
const char *SingletonHolder<cProcessTextureManager, DynamicMemorySingletonTypeTraits<cProcessTextureManager> >::sName = "Sk8::TheProcessTextureManager";

/// Loose textures made so far (numbers their asset names).
unsigned int cProcessTextureManager::mTextureCount;

/// Creates the manager with empty request and garbage lists (the garbage lists never grow).
// 0x828AECC0
#line 16
cProcessTextureManager::cProcessTextureManager()
: mRequestListMutex(NULL, true), mGarbageMutex(NULL, true)
{
    for (int i = 0; i < kMaxGarbageLists; ++i)
        mGarbageVectors[i].reserve(kMaxGarbageAssets);


mAddGarbageIndex = 0;
}

/// Collects garbage, then runs the oldest queued request.
// 0x828B2E10
#line 25
void cProcessTextureManager::Update()
{
    UpdateGarbageCollector();

    tRequestBase *request = NULL;


mRequestListMutex.Lock();

    if (mRequestList.begin() != mRequestList.end())
    {
        request = &mRequestList.front();
        mRequestList.pop_front();
    }

    mRequestListMutex.Unlock();

    if (request != NULL)
    {
        switch (request->mType)
        {
        case kType_AddTga:
            ProcessAddTga(static_cast<tAddTgaRequest *>(request));
            break;
        case kType_RemTexture:
            ProcessRemTexture(static_cast<tRemTextureRequest *>(request));
            break;

        default:
            XCORE_ASSERT(0);
            break;
        }
    }
}

/**
  \brief Queues making a loose texture asset from TGA data.
  \param tgaData   The TGA data.
  \param callback  Told the new texture asset's ID.
*/
// 0x82889BF8
#line 60
void cProcessTextureManager::AddTga(sTga *tgaData, assman::cAssetRequestCallback *callback)
{
    XCORE_ASSERT(tgaData);
    XCORE_ASSERT(callback);

    tAddTgaRequest *request = new (kMemCategory_Asset, "tAddTgaRequest", EA::Allocator::MEM_PERM) tAddTgaRequest(tgaData, callback);

    EA::Thread::AutoMutex lock(mRequestListMutex);
    mRequestList.push_back(*request);
}

/**
  \brief Makes the texture of an add request, registers it as "loose texture <n>" with the asset registry and the
         renderer, tells the request's callback its ID and deletes the request.
  \param request  The request.
*/
// 0x82899A40
#line 71
void cProcessTextureManager::ProcessAddTga(cProcessTextureManager::tAddTgaRequest *request)
{
    tGameTextureAsset *textureAsset = new (kMemCategory_Asset, "tGameTextureAsset", EA::Allocator::MEM_PERM) tGameTextureAsset;

    textureAsset->mTexture = TgaFile_ToTexture2D(request->mTgaData, NULL);

    char name[64];
    sprintf(name, "loose texture %d", mTextureCount++);

    assman::cAssetID assetID(name);
    SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().AddRegistryAsset(assetID, kAssetType_Texture, textureAsset);

    Sk8::Render::RenderMan::Get()->AddTexture(assetID);

    request->mCallback->OnComplete(assetID);
    delete request;
}

/**
  \brief Queues removing a loose texture asset.
  \param assetID   The texture asset.
  \param callback  Told once its texture has been freed (may be NULL).
*/
// 0x82889CF8
#line 89
void cProcessTextureManager::RemTexture(assman::cAssetID assetID, assman::cAssetRequestCallback *callback)
{
    XCORE_ASSERT(callback);

    tRemTextureRequest *request = new (kMemCategory_Asset, "tRemTextureRequest", EA::Allocator::MEM_PERM) tRemTextureRequest(assetID, callback);

    EA::Thread::AutoMutex lock(mRequestListMutex);
    mRequestList.push_back(*request);
}

/// Takes a texture out of the renderer and queues it for garbage collection.
// 0x828B1AE0
#line 99
void cProcessTextureManager::ProcessRemTexture(cProcessTextureManager::tRemTextureRequest *request)
{
    Sk8::Render::RenderMan::Get()->RemTexture(request->mAssetID);

    GarbageCollect(request);
}

/**
  \brief Advances the garbage collector one list: new garbage goes to the next list, and the oldest list is freed
         (each texture is released and its asset deleted, then the request's callback is told).
*/
// 0x828910E0
#line 106
void cProcessTextureManager::UpdateGarbageCollector()
{
    EA::Thread::AutoMutex lock(mGarbageMutex);

    mAddGarbageIndex = (mAddGarbageIndex + 1) % kMaxGarbageLists;


unsigned int releaseIndex = (mAddGarbageIndex + 1) % kMaxGarbageLists;
    cGarbageVector &garbage = mGarbageVectors[releaseIndex];
    int numGarbage = garbage.size();
    if (numGarbage > 0)
    {
        for (int i = 0; i < numGarbage; ++i)
        {
            tGameTextureAsset *textureAsset = SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetRegistryObject<tGameTextureAsset>(garbage[i]->mAssetID);
            XCORE_ASSERT(textureAsset);
            XCORE_ASSERT(textureAsset->mTexture);

            textureAsset->mTexture->Release();
            delete textureAsset;

            if (garbage[i]->mCallback != NULL)
            {
                garbage[i]->mCallback->OnComplete(garbage[i]->mAssetID);
            }

            delete garbage[i];
        }

        garbage.clear();
    }
}

/**
  \brief Queues a remove request for garbage collection: its texture is freed a few collector cycles later.
  \param request  The request.
*/
// 0x828AEE28
#line 139
void cProcessTextureManager::GarbageCollect(cProcessTextureManager::tRemTextureRequest *request)
{
    XCORE_ASSERT(mGarbageVectors[mAddGarbageIndex].size() < kMaxGarbageAssets);

    EA::Thread::AutoMutex lock(mGarbageMutex);
    mGarbageVectors[mAddGarbageIndex].push_back(request);
}

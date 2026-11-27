// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cProcessTextureManager: queued creation and removal of loose texture assets (textures made at run time).

#ifndef ASSETS_PROCESSTEXTUREMANAGER_H
#define ASSETS_PROCESSTEXTUREMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetid.h"
#include "EASTL/intrusive_list.h"
#include "EASTL/vector.h"
#include "eathread/eathread_mutex.h"
#include "xcore/impl/memory.h"

namespace assman {

class cAssetRequestCallback;

} // namespace assman

struct sTga;

/// Makes loose texture assets from TGA data (AddTga: "loose texture <n>", registered with the game
/// asset manager and the renderer) and removes them again (RemTexture). Requests are queued under a
/// mutex and run by Update(); removed textures are freed through rotating garbage lists.
class cProcessTextureManager
{
public:
    /// Kind of a queued request.
    enum eSourceType
    {
        kType_None = 0,
        kType_AddTga = 1,
        kType_RemTexture = 2,
    };

    /// Garbage collector sizes: number of rotating garbage lists and capacity of each.
    enum
    {
        kMaxGarbageLists = 3,
        kMaxGarbageAssets = 64,
    };

    /// A queued request (node of mRequestList); the callback is told when it has been processed.
    struct tRequestBase : public eastl::intrusive_list_node
    {
        cProcessTextureManager::eSourceType mType;
        assman::cAssetRequestCallback *mCallback;

        // 0x82880170
        tRequestBase(cProcessTextureManager::eSourceType type, assman::cAssetRequestCallback *callback)
            : mType(type), mCallback(callback)
        {
        }
    };

    /// Request to make a loose texture asset from TGA data.
    struct tAddTgaRequest : public cProcessTextureManager::tRequestBase
    {
        sTga *mTgaData;

        // 0x82880180
        tAddTgaRequest(sTga *tgaData, assman::cAssetRequestCallback *callback)
            : tRequestBase(kType_AddTga, callback), mTgaData(tgaData)
        {
        }
    };

    /// Request to remove a loose texture asset.
    struct tRemTextureRequest : public cProcessTextureManager::tRequestBase
    {
        assman::cAssetID mAssetID;

        // 0x828801A0
        tRemTextureRequest(assman::cAssetID assetID, assman::cAssetRequestCallback *callback)
            : tRequestBase(kType_RemTexture, callback), mAssetID(assetID)
        {
        }
    };

    typedef eastl::intrusive_list<cProcessTextureManager::tRequestBase> RequestList;
    typedef eastl::vector<cProcessTextureManager::tRemTextureRequest *,eastl::allocator> cGarbageVector;
private:
    EA::Thread::Mutex mRequestListMutex;
    eastl::intrusive_list<cProcessTextureManager::tRequestBase> mRequestList;
    unsigned int mAddGarbageIndex;
    eastl::vector<cProcessTextureManager::tRemTextureRequest *,eastl::allocator> mGarbageVectors[kMaxGarbageLists];
    EA::Thread::Mutex mGarbageMutex;
    static unsigned int mTextureCount;

public:
    cProcessTextureManager();

    // 0x82BF8680: only the members' destructors run (mGarbageMutex, the garbage vectors, mRequestListMutex).
    ~cProcessTextureManager()
    {
    }

    void AddTga(sTga *tgaData, assman::cAssetRequestCallback *callback);

    void RemTexture(assman::cAssetID assetID, assman::cAssetRequestCallback *callback);

    void Update();

private:
    void ProcessAddTga(cProcessTextureManager::tAddTgaRequest *request);

    void ProcessRemTexture(cProcessTextureManager::tRemTextureRequest *request);

    void GarbageCollect(cProcessTextureManager::tRemTextureRequest *request);

    void UpdateGarbageCollector();
};

#endif // ASSETS_PROCESSTEXTUREMANAGER_H

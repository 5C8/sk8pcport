// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Game asset containers: cAssetList (loaded assets, iterated by type), the cArena and cCollection lists, and the game's asset types.

#ifndef ASSETS_GAMEASSETS_H
#define ASSETS_GAMEASSETS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/asset.h"
#include "assman/assettype.h"
#include "EASTL/vector.h"
#include "eathread/eathread_atomic.h"
#include "xcore/impl/assert.h"
#include "assets/collectionid.h"
namespace rw { namespace core { namespace arena { class Arena; } } }

/// A list of loaded assets (an arena's or a collection's), walked by asset type with cTypeIterator.
class cAssetList : public eastl::vector<assman::cAsset *,eastl::allocator>
{
public:
    // 0x828AE918
    cAssetList(int numAssets) { reserve(numAssets); }
    // 0x828AE978
    void AddAsset(assman::cAsset *asset) { XCORE_ASSERT(asset != NULL); push_back(asset); }

    /// Walks the assets of one type in a list (every asset when the type is kInvalidAssetType).
    class cTypeIterator
    {
        friend class cAssetList;    // Begin() constructs it

        assman::cAssetType mType;
        assman::cAsset **mIt;
        eastl::vector<assman::cAsset *,eastl::allocator> *mList;

        // 0x82890A28
        cTypeIterator(eastl::vector<assman::cAsset *,eastl::allocator> *assetTOC, assman::cAssetType type)
            : mType(type), mList(assetTOC) { Start(type); }

    public:
        // 0x8287F510
        ~cTypeIterator() {}

        /// The asset the iterator is on, NULL at the end of the list.
        // 0x82888A50
        assman::cAsset *Asset() { return (mIt == mList->end()) ? NULL : *mIt; }

        /// Goes to the first asset of the iterator's type and returns it (NULL if there is none); with
        /// type kInvalidAssetType, to the first asset whatever its type.
        // 0x82888A80
        assman::cAsset *Start(assman::cAssetType type)
        {
            mIt = mList->begin();
            if (type != assman::kInvalidAssetType)
            {
                while (mIt != mList->end() && (*mIt)->AssetType() != mType)
                    ++mIt;
            }
            return Asset();
        }

        /// Goes to the next asset of the iterator's type (see Start); asserts that it is not at the end.
        // 0x82888B20
        assman::cAsset *Next(assman::cAssetType type)
        {
            XCORE_ASSERT(mIt != mList->end());
            ++mIt;
            if (type != assman::kInvalidAssetType)
            {
                while (mIt != mList->end() && (*mIt)->AssetType() != mType)
                    ++mIt;
            }
            return Asset();
        }
    };

    /// An iterator on the first asset of the type (see cTypeIterator::Start).
    // 0x82890A78
    cAssetList::cTypeIterator Begin(assman::cAssetType type) { return cTypeIterator(this, type); }
};

/// The assets loaded into a RenderWare arena, with the arena.
class cArena : public cAssetList
{
    rw::core::arena::Arena *mRwArena;

public:
    // 0x828AEA30
    cArena(rw::core::arena::Arena *arena, int numAssets)
        : cAssetList(numAssets), mRwArena(arena)
    {
    }

    // 0x82898DC8
    ~cArena()
    {
    }

    // 0x8287F518
    rw::core::arena::Arena *GetRwArena()
    {
        return mRwArena;
    }
};

/// The assets of a collection and their total size (an atomic counter).
class cCollection : public cAssetList
{
    EA::Thread::AtomicInt<unsigned int> mSize;

public:
    // 0x828AEAA8
    cCollection(int numAssets)
        : cAssetList(numAssets), mSize(0)
    {
    }

    // 0x82890AE8
    ~cCollection()
    {
    }

    // 0x82888C40
    void AddSize(unsigned int size)
    {
        mSize += size;
    }
};

namespace renderengine { class Texture; }

/// A game texture asset: the engine texture and its Massive (in-game advertising) asset id.
struct tGameTextureAsset
{
    renderengine::Texture *mTexture;
    unsigned int mMassiveAssetId;

    // 0x8287F528
    tGameTextureAsset()
    : mTexture(NULL),
          mMassiveAssetId(0)
    {
    }
};

extern assman::cAssetType kAssetType_Texture;
extern assman::cAssetType kAssetType_CubeMapTexture;
extern assman::cAssetType kAssetType_Material;
extern assman::cAssetType kAssetType_MiniMapTexture;
extern assman::cAssetType kAssetType_JPEG;
extern assman::cAssetType kAssetType_PhysicsVolume;
extern assman::cAssetType kAssetType_SplineList;
extern assman::cAssetType kAssetType_MarqueeInstance;
extern assman::cAssetType kAssetType_CACInstance;
extern assman::cAssetType kAssetType_LWInstance;
extern assman::cAssetType kAssetType_EnviroInstance;
extern assman::cAssetType kAssetType_Ribbon;
extern assman::cAssetType kAssetType_WorldRenderInstance;
extern assman::cAssetType kAssetType_InstanceList;
extern assman::cAssetType kAssetType_WorldTrigger;
extern assman::cAssetType kAssetType_WorldTriggerFull;
extern assman::cAssetType kAssetType_LocationList;
extern assman::cAssetType kAssetType_WorldPainterLayer;
extern assman::cAssetType kAssetType_NavMesh;
extern assman::cAssetType kAssetType_LooseTexture;
extern assman::cAssetType kAssetType_RAINData;
extern assman::cAssetType kAssetType_MassiveData;
extern assman::cAssetType kAssetType_AIPathData;
extern assman::cAssetType kAssetType_WaypointData;
extern assman::cAssetType kAssetType_DepthMapData;

#endif // ASSETS_GAMEASSETS_H

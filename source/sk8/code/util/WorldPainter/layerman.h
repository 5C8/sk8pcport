// (c) Electronic Arts. All Rights Reserved.

/// \file
/// World painter layer manager: the streamed world painter tiles and the per-layer data lookups
/// (attributes, region names, no-skate zones) by world position.

#ifndef UTIL_WORLDPAINTER_LAYERMAN_H
#define UTIL_WORLDPAINTER_LAYERMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "quadtree.h"
#include "worldpainterbroadcaster.h"
#include "assman/assetloader.h"
#include "EASTL/fixed_list.h"
#include "EASTL/fixed_map.h"
#include "EASTL/fixed_vector.h"
#include "eathread/eathread_mutex.h"
#include "rw/math/vpu/vector2.h"

namespace Sk8 {
namespace Render {
namespace Debug {

class GoraudMesh;
class LineList;

} // namespace Debug
} // namespace Render
} // namespace Sk8

namespace rw {
namespace math {
namespace vpu {

class VecFloat;

} // namespace vpu
} // namespace math
} // namespace rw

namespace pegasus {

struct tWorldPainterDictionaryData;
struct tWorldPainterLayerData;

} // namespace pegasus

namespace WorldPainter {

struct TileHandle;

/// Manages the world painter layers: keeps the streamed tiles (by tile ID, up to 128 mapped, 512
/// listed), the tiles still loading, a key cache per layer, and answers data queries for a layer at
/// a world position through the tile's quad trees; broadcasts changes to its listeners.
class LayerMan
{
    typedef eastl::fixed_map<unsigned int,TileHandle *,128,0,eastl::less<unsigned int>,eastl::allocator> tileMap_t;
    typedef eastl::fixed_list<TileHandle *,32,1,eastl::allocator> loadInProgressList_t;
public:
    static LayerHandle sLayerData[14];
private:
    EA::Thread::Mutex mloadInProgressMutex;
    eastl::fixed_list<TileHandle *,32,1,eastl::allocator> mloadInProgressList;
    eastl::fixed_vector<TileHandle *,512,0,eastl::allocator> mTileList;
    WorldPainterBroadcaster mBroadCaster;
    tKeyCache mKeyCache[14];
    eastl::fixed_map<unsigned int,TileHandle *,128,0,eastl::less<unsigned int>,eastl::allocator> mTileMap;

public:
    LayerMan();

    void LoadLayers();

    void UnloadLayers();

    unsigned __int64 GetAttribData(eLayerID layerId, const rw::math::vpu::Vector2 &pos, pegasus::tWorldPainterQuadTreeData::tNode *pHintNode);

    const char *GetRegionName(eLayerID layerId, const rw::math::vpu::Vector2 &pos, pegasus::tWorldPainterQuadTreeData::tNode *pHintNode);

    unsigned int GetData(eLayerID layerId, const rw::math::vpu::Vector2 &pos, pegasus::tWorldPainterQuadTreeData::tNode *pHintNode);

    void RemoveTileHandleFromLoadList(TileHandle *pHandle);

    void AddHandleToTileList(TileHandle *pHandle);

    void Update();

    void UnRegisterStreamedTile(assman::cAssetID assetID);

    void RegisterStreamedTile(assman::cAssetID assetID);

    unsigned int GetLayerIDFromGUID(__int64);

    static bool KeyIsNoSkateZoneKey(unsigned __int64 key);

    unsigned int GenTileId(const rw::math::vpu::Vector2 &pos2, const rw::math::vpu::Vector2 &width) const;

    short GetDataID(const rw::math::vpu::Vector2 &point, const TileHandle &pHandle, eLayerID layerId, pegasus::tWorldPainterQuadTreeData::tNode *pHintNode);

    const TileHandle *GetTileHandle(const rw::math::vpu::Vector2 &pos);

    static void SetLayerActive(eLayerID layerId, bool bActive);

    void PRESENTATIONSIDE_DEBUGRENDER();

    // 0x829B2778
    WorldPainterBroadcaster &GetBroadcaster()
    {
        return mBroadCaster;
    }

private:
    const Palette::TOC *GetTOCEntry(eLayerID layerId, const rw::math::vpu::Vector2 &pos, pegasus::tWorldPainterQuadTreeData::tNode *pHintNode);

    void AddTileHandleToLoadList(TileHandle *pHandle);

    bool TileHandleIsBeingLoaded(const rw::math::vpu::Vector2 &offset);
};

/// A streamed world painter tile: its offset in the world, the data of each layer once the tile
/// asset has loaded (OnComplete), its layer manager and the debug meshes drawn for it.
struct TileHandle : public assman::cAssetRequestCallback
{
    enum
    {
        eMaxLayers = 32,
    };

    rw::math::vpu::Vector2 offset;
    pegasus::tWorldPainterLayerData *pLayer[32];
    LayerMan *pLayerMan;
    Sk8::Render::Debug::GoraudMesh *mGoraudMesh;
    Sk8::Render::Debug::LineList *mLineList;
    eLayerID mDebugLayerId;

    virtual void OnComplete(assman::cAssetID assetID);

    // 0x830A2D60 (offset and mDebugLayerId are left uninitialized)
    TileHandle()
    : mGoraudMesh(NULL)
    , mLineList(NULL)
    {
        for (int layerIndex = 0; layerIndex < eMaxLayers; ++layerIndex)
            pLayer[layerIndex] = NULL;
        pLayerMan = NULL;
    }

    virtual ~TileHandle();
};

void PRESENTATION_DebugDrawQuadTree(const Palette::TOC *pToc, pegasus::tWorldPainterDictionaryData *pDictionary, bool bTextOnly, Sk8::Render::Debug::LineList *pLineList, Sk8::Render::Debug::GoraudMesh *pMesh, const pegasus::tWorldPainterQuadTreeData::tNode *pNodeList, short nodeId, const rw::math::vpu::Vector2 &halfWidth, const rw::math::vpu::Vector2 &centroid, const rw::math::vpu::VecFloat &yPos);

short DoQuadTreeLookup(const rw::math::vpu::Vector2 &point, const pegasus::tWorldPainterQuadTreeData *pData, pegasus::tWorldPainterQuadTreeData::tNode *pHintNode);

extern rw::math::vpu::Vector2 quad[4];

} // namespace WorldPainter

#endif // UTIL_WORLDPAINTER_LAYERMAN_H

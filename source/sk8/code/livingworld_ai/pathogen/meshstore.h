// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pathogen::MeshStore: the navigation mesh tiles of the pedestrian AI and lookups of mesh cells.

#ifndef LIVINGWORLD_AI_PATHOGEN_MESHSTORE_H
#define LIVINGWORLD_AI_PATHOGEN_MESHSTORE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "types.h"
#include "EASTL/fixed_map.h"
#include "eathread/eathread_mutex.h"

namespace Sk8 {
namespace LivingWorld {

class MeshMan;

} // namespace LivingWorld
} // namespace Sk8

namespace Pathogen {

/// Navigation mesh store of the pedestrian AI (Pathogen): holds the mesh tiles that are streamed in
/// (at most 32 at a time, by tile id) and finds the mesh cell at a position and the far neighbour of a
/// cell across an edge.
class MeshStore
{
public:
    /// The edge of a mesh cell: top, bottom, right or left.
    enum eCellDesc
    {
        eTop = 0,
        eBottom = 1,
        eRight = 2,
        eLeft = 3,
    };

    /// Most tiles loaded at once.
    enum
    {
        eMaxConcurrentTilesLoaded = 32,
    };

    typedef eastl::fixed_map<unsigned int,NavTileHandle *,32,1,eastl::less<unsigned int>,eastl::allocator> tilemap_t;
private:
    // MeshMan's debug drawing walks the tile map under its mutex directly (no accessor in the PDB).
    friend class Sk8::LivingWorld::MeshMan;

    EA::Thread::Mutex mTileMapMutex;
    eastl::fixed_map<unsigned int,NavTileHandle *,32,1,eastl::less<unsigned int>,eastl::allocator> mTileMap;
    const rw::math::vpu::VecFloat mtileWidth;
    const rw::math::vpu::VecFloat mtileWidthRecip;

public:
    MeshStore();

    virtual ~MeshStore();

    void AddTile(NavTileHandle &navTile);

    void RegisterStreamedTile(assman::cAssetID assetID);

    void UnRegisterStreamedTile(assman::cAssetID assetID);

    void DEBUGINIT();

    static float GetCellScore(const tMeshCell &pMeshCell, float zerothreshold);

    tMeshCell GetMeshCell(const rw::math::vpu::Vector3 &position);

    tMeshCell GetFarNeighbor(const tMeshCell &cell, unsigned int edgeId, MeshStore::eCellDesc &desc);

    void MeshMemoryAnalyzer();

private:
    unsigned int GenTileId(const rw::math::vpu::Vector3 &pos) const;
};

} // namespace Pathogen

#endif // LIVINGWORLD_AI_PATHOGEN_MESHSTORE_H

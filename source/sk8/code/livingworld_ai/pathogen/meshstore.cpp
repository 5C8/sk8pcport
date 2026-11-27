// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Pathogen::MeshStore: the streamed navigation mesh tiles (NavTileHandle) by tile id, cell lookups.
#include "meshstore.h"

#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "debug/debugoverlay.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/util/geotests.h"
#include "scaffold/core/math/math.h"
#include "pegasus/wpdictionarydata.h"   // tWorldPainterDictionaryData
#include "sim/sim.h"
#include "util/WorldPainter/layerman.h"

namespace Pathogen {

// The #line directives below put the profiler sites, asserts and prints on the lines the binary passes.

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerHolder;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlayHolder;

/// Width of a nav mesh tile in metres (the tile grid of GenTileId).
#define PATHOGEN_TILE_WIDTH 128.0f

/// GetCellScore of an invalid or blocked cell.
#define PATHOGEN_BLOCKED_CELL_SCORE 10000000.0f

enum
{
    /// Grid size of a nav mesh tile, in edges along a side (RegisterStreamedTile rejects others).
    kTileSizeInEdges = 32,

    /// Most cells one world painter dictionary entry may list (GetMeshCell).
    kMAXTABLESIZE = 64,
};

// 0x82BDADA8
MeshStore::MeshStore()
    : mTileMapMutex(NULL, true)
    , mtileWidth(PATHOGEN_TILE_WIDTH)
    , mtileWidthRecip(1.0f / mtileWidth)
{
}

/**
  \brief Destroys the tile map; the tiles themselves are released by UnRegisterStreamedTile.
*/
// 0x82BD6128
MeshStore::~MeshStore()
{
}

// 0x82B7CF10
void MeshStore::DEBUGINIT()
{
}

/**
  \brief The cell across a tile border: the neighbour of a cell on the tile's edge in the next tile.
  \param cell    A cell on the border of its tile.
  \param edgeId  The cell edge to cross (1 for the left/right border, 0 for the top/bottom border).
  \param desc    Receives which border was crossed.
  \return        The cell in the neighbouring tile, or an invalid cell (not on that border, tile not loaded).
*/
// 0x82BE1440
tMeshCell MeshStore::GetFarNeighbor(const tMeshCell &cell, unsigned int edgeId, MeshStore::eCellDesc &desc)
{
#line 42
    PROFILE_SCOPE(MeshStore_GetFarNeighbor);
    using rw::math::vpu::VecFloat;
    using rw::math::vpu::Vector3;

    // A tile has sizeInEdges rows of sizeInEdges squares, two triangle cells each, numbered
    // row by row: a row holds sizeInEdges * 2 cells.
    const float sizeInEdges = 32.0f;
    const float tileWidth = 128.0f;
    const float cellID = cell.pMeshHandle->pMesh->GetCellID(*cell.pCell);

    if (cellID < cell.pMeshHandle->pMesh->GetNumCells())
    {
        const bool firstInRow = Modulo(VecFloat(cellID), VecFloat(sizeInEdges * 2.0f)) == 0.0f;
        const bool lastInRow = Modulo(VecFloat(cellID + 1.0f), VecFloat(sizeInEdges * 2.0f)) == 0.0f;
        const bool evenInFirstRow = cellID < sizeInEdges * 2.0f - 1.0f
            && Modulo(VecFloat(cellID), VecFloat(2.0f)) == 0.0f;
        const bool oddInLastRow = cellID > (sizeInEdges - 1.0f) * sizeInEdges * 2.0f
            && cellID < sizeInEdges * sizeInEdges * 2.0f
            && Modulo(VecFloat(cellID), VecFloat(2.0f)) != 0.0f;

        const Vector3 tilePosition(cell.pMeshHandle->pMesh->GetLocation());
        Vector3 tileOffset;
        float neighborID;

        if (firstInRow && edgeId == 1)
        {
            // Last cell of the same row in the tile to the left.
            tileOffset = Vector3(-tileWidth, 0.0f, 0.0f);
            desc = eLeft;
            neighborID = sizeInEdges * 2.0f + cellID - 1.0f;
        }
        else if (lastInRow && edgeId == 1)
        {
            // First cell of the same row in the tile to the right.
            tileOffset = Vector3(tileWidth, 0.0f, 0.0f);
            desc = eRight;
            neighborID = cellID - sizeInEdges * 2.0f + 1.0f;
        }
        else if (evenInFirstRow && edgeId == 0)
        {
            // The odd cell above it in the last row of the tile behind.
            tileOffset = Vector3(0.0f, 0.0f, tileWidth);
            desc = eTop;
            neighborID = (sizeInEdges - 1.0f) * sizeInEdges * 2.0f + cellID + 1.0f;
        }
        else if (oddInLastRow && edgeId == 0)
        {
            // The even cell below it in the first row of the tile in front.
            tileOffset = Vector3(0.0f, 0.0f, -tileWidth);
            desc = eBottom;
            neighborID = cellID - (sizeInEdges - 1.0f) * sizeInEdges * 2.0f - 1.0f;
        }
        else
        {
            return tMeshCell();
        }

        const unsigned int neighborCellID = static_cast<unsigned int>(neighborID);
        const unsigned int tileId = GenTileId(tilePosition + tileOffset);
        mTileMapMutex.Lock();
        NavTileHandle *pTile = mTileMap[tileId];
        mTileMapMutex.Unlock();

        if (pTile != NULL)
        {
            if (neighborCellID >= pTile->pMesh->GetNumCells())
            {
#line 102
                XCORE_ASSERT(0);
            }
            else
            {
                return tMeshCell(&pTile->pMesh->GetCell(neighborCellID), pTile);
            }
        }
    }

    return tMeshCell();
}

/**
  \brief The mesh cell under a position: the tile's world painter quad tree gives the candidate
         triangles at the position's ground point, then a point-in-triangle test picks one.
  \param position  The position (only x and z are used).
  \return          The cell, or an invalid cell where no loaded tile has one.
*/
// 0x82BE1A78
tMeshCell MeshStore::GetMeshCell(const rw::math::vpu::Vector3 &position)
{
#line 116
    PROFILE_SCOPE(MeshStore_GetMeshCell);
    using rw::math::vpu::Vector3;

    const rw::math::vpu::Vector2 pos2D(position.GetX(), position.GetZ());
    const unsigned int tileId = GenTileId(position);

    mTileMapMutex.Lock();
    NavTileHandle *pTile = mTileMap[tileId];

    if (pTile != NULL && pTile->pMesh != NULL)
    {
        const short entryIndex = WorldPainter::DoQuadTreeLookup(pos2D, &pTile->pMesh->GetQuadTree(), NULL);
        if (entryIndex != -1)
        {
            // The dictionary entry lists the ids of the cells the quad tree leaf overlaps.
            const pegasus::tWorldPainterDictionaryData::tEntryTable &entryTable
                = pTile->pMesh->GetDictionary().m_pEntryTable[entryIndex];
            const unsigned int *cellIDs = static_cast<const unsigned int *>(entryTable.m_pEntry);

            Vector3 pointList[kMAXTABLESIZE * 3];
            bool results[kMAXTABLESIZE];
#line 143
            XCORE_ASSERT(entryTable.m_iSize< kMAXTABLESIZE);

            for (unsigned int i = 0; i < entryTable.m_iSize; ++i)
            {
                const tMeshCell cell(&pTile->pMesh->GetCell(cellIDs[i]), pTile);
                pointList[i * 3 + 0] = cell.GetPoint(0);
                pointList[i * 3 + 1] = cell.GetPoint(1);
                pointList[i * 3 + 2] = cell.GetPoint(2);
            }

            Sk8::geotest::PointInTris_XZ(position, pointList, results, entryTable.m_iSize);

            for (unsigned int i = 0; i < entryTable.m_iSize; ++i)
            {
                if (results[i])
                {
                    const unsigned int cellID = cellIDs[i];
                    mTileMapMutex.Unlock();
                    return tMeshCell(&pTile->pMesh->GetCell(cellID), pTile);
                }
            }
        }
    }

    mTileMapMutex.Unlock();
    return tMeshCell();
}

/**
  \brief Adds a tile whose mesh is set to the map, under the id of its location.
  \param navTile  The tile.
*/
// 0x82BE1D40
void MeshStore::AddTile(NavTileHandle &navTile)
{
    if (navTile.pMesh != NULL)
    {
        const unsigned int tileId = GenTileId(rw::math::vpu::Vector3(navTile.pMesh->GetLocation()));
        mTileMapMutex.Lock();
        mTileMap[tileId] = &navTile;
        mTileMapMutex.Unlock();
    }
}

/**
  \brief The tile id of a position: its ground point (x, z) snapped to the tile grid, as
         (x + 1) * 1000000 + z.
  \param pos  A position in the tile.
*/
// 0x82B8FC88
unsigned int MeshStore::GenTileId(const rw::math::vpu::Vector3 &pos) const
{
    using rw::math::vpu::VecFloat;
    using rw::math::vpu::Vector2;

    const VecFloat half(0.5f);
    const Vector2 tileCoords = Vector2(Floor(pos.GetX() + half), Floor(pos.GetZ() + half)) * mtileWidthRecip;
    const Vector2 tileOrigin = Vector2(Floor(tileCoords.GetX()), Floor(tileCoords.GetY())) * mtileWidth;
    // float -> unsigned: the console's code is fctidz (truncate to 64 bits) and the low word, so a
    // negative or large value wraps; in C++ an out-of-range conversion is undefined. Same result,
    // defined: through a 64-bit integer.
    return static_cast<unsigned int>(static_cast<long long>(static_cast<float>(tileOrigin.GetY())))
        + static_cast<unsigned int>(static_cast<long long>(static_cast<float>((tileOrigin.GetX() + VecFloat(1.0f)) * VecFloat(1000000.0f))));
}

/**
  \brief Releases the tile of a nav mesh asset that streams out.
  \param assetID  The nav mesh asset.
*/
// 0x82BE1E00
void MeshStore::UnRegisterStreamedTile(assman::cAssetID assetID)
{
    pegasus::tNavMeshData *pNavMesh = GameAssetManagerHolder::Get().GetRegistryObject<pegasus::tNavMeshData>(assetID);

    if (pNavMesh != NULL)
    {
        const unsigned int tileId = GenTileId(rw::math::vpu::Vector3(pNavMesh->GetLocation()));
        // The lookup is not locked (as the binary).
        NavTileHandle *pTile = mTileMap[tileId];

        if (pTile != NULL)
        {
            Sk8::TheSimulation::Get().GetLivingWorldManager().ReleaseNavMeshTile(pTile);
            mTileMapMutex.Lock();
            mTileMap.erase(tileId);
            mTileMapMutex.Unlock();
            delete pTile;
        }
    }
}

/**
  \brief Makes a tile for a nav mesh asset that streamed in and registers its mesh; meshes of
         another size than kTileSizeInEdges are reported and ignored.
  \param assetID  The nav mesh asset.
*/
// 0x82BB2FB8
void MeshStore::RegisterStreamedTile(assman::cAssetID assetID)
{
    pegasus::tNavMeshData *pNavMesh = GameAssetManagerHolder::Get().GetRegistryObject<pegasus::tNavMeshData>(assetID);

    if (pNavMesh != NULL)
    {
        if (pNavMesh->GetSizeInEdges() != kTileSizeInEdges)
        {
            const rw::math::fpu::Vector3Template<float> &location = pNavMesh->GetLocation();
#line 253
            XCORE_SPAM("Invalid NavMesh data found at location (%0.3f, %0.3f, %0.3f) *** Expecting %d SizeInEdges(), Found %d\n", location.x, location.y, location.z, kTileSizeInEdges, pNavMesh->GetSizeInEdges());
        }
        else
        {
            NavTileHandle *pTile = new (kMemCategory_Asset, "NavTileHandle", EA::Allocator::MEM_PERM) NavTileHandle;
            pTile->pMeshStore = this;
            pTile->RegisterTileData(*pNavMesh);
        }
    }
}

/**
  \brief Takes the tile's mesh: its centre and half width on the ground plane for point tests,
         then adds the tile to the mesh store.
  \param pNavMeshData  The tile's nav mesh.
*/
// 0x82BE1F90
void NavTileHandle::RegisterTileData(pegasus::tNavMeshData &pNavMeshData)
{
    using rw::math::vpu::VecFloat;
    using rw::math::vpu::Vector2;
    using rw::math::vpu::Vector3;

    pNavMeshData.GetCell(0);    // result unused (as the binary)
    pMesh = &pNavMeshData;

    const VecFloat tileSize(pNavMeshData.GetSizeInMeters());
    const Vector3 location(pNavMeshData.GetLocation());
    mTestSubtractor = Vector2(location.GetX() + tileSize * 0.5f, location.GetZ() + tileSize * 0.5f);
    mHalfWidth = Vector2(tileSize * 0.5f, tileSize * 0.5f);

    pMeshStore->AddTile(*this);
}

/**
  \brief Asset load callback: registers the nav mesh of each nav mesh asset in the loaded arena
         (the first one found becomes the tile's mesh).
  \param assetID  The loaded arena.
*/
// 0x82BB3140
void NavTileHandle::OnComplete(assman::cAssetID assetID)
{
    cArena *pArena = GameAssetManagerHolder::Get().GetRegistryObject<cArena>(assetID);

    for (cAssetList::cTypeIterator it = pArena->Begin(kAssetType_NavMesh); it.Asset() != NULL; it.Next(kAssetType_NavMesh))
    {
        if (pMesh == NULL)
        {
            pMesh = static_cast<pegasus::tNavMeshData *>(it.Asset()->AssetDataPtr());
            RegisterTileData(*pMesh);
        }
        else
        {
            RegisterTileData(*pMesh);
        }
    }
}

/**
  \brief The path cost score of a cell: PATHOGEN_BLOCKED_CELL_SCORE for an invalid or blocked cell (cost
         0.99 or more), else the cost * 1000, or 0 when the cost is under zerothreshold.
  \param pMeshCell      The cell.
  \param zerothreshold  Costs below it score 0.
*/
// 0x82B8FDB0
float MeshStore::GetCellScore(const tMeshCell &pMeshCell, float zerothreshold)
{
    if (!pMeshCell.IsValid())
    {
        return PATHOGEN_BLOCKED_CELL_SCORE;
    }

    const float cost = pMeshCell.pCell->GetData(pMeshCell.pMeshHandle->pMesh).m_fCost;
    const float score = Math::Fsel(cost - zerothreshold, cost * 1000.0f, 0.0f);
    return Math::Fsel(cost - 0.99f, PATHOGEN_BLOCKED_CELL_SCORE, score);
}

/**
  \brief Debug: for every loaded tile, counts the cullable cells (blocked cells whose three
         neighbours are blocked too) and shows and prints the counts.
*/
// 0x82BB3268
void MeshStore::MeshMemoryAnalyzer()
{
    mTileMapMutex.Lock();

    int textY = 100;
    for (tilemap_t::iterator it = mTileMap.begin(); it != mTileMap.end(); ++it)
    {
        NavTileHandle *pTile = it->second;
        if (pTile == NULL)
        {
            continue;
        }

        unsigned int numCullable = 0;
        const unsigned int numCells = pTile->pMesh->GetNumCells();

        for (unsigned int cellIndex = 0; cellIndex < numCells; ++cellIndex)
        {
            const tMeshCell meshCell(&pTile->pMesh->GetCell(cellIndex), pTile);
            bool cullable = false;

            if (meshCell.IsValid() && GetCellScore(meshCell, 0.0f) == PATHOGEN_BLOCKED_CELL_SCORE)
            {
                cullable = true;
                for (unsigned int edge = 0; edge < 3; ++edge)
                {
                    const tMeshCell neighbor = meshCell.GetNeighborCell(edge);
                    if (GetCellScore(neighbor, 0.0f) != PATHOGEN_BLOCKED_CELL_SCORE || !neighbor.IsValid())
                    {
                        cullable = false;
                        break;
                    }
                }
            }

            if (cullable)
            {
                ++numCullable;
            }
        }

        const rw::math::fpu::Vector3Template<float> &location = pTile->pMesh->GetLocation();
        DebugOverlayHolder::Get().DrawText2D(300, textY, xcore::tRGBA::kOrange, true, "Tile: %f:%f,  numCells: %u numCullable %u", location.x, location.z, numCells, numCullable);
#line 385
        XCORE_PRINT("LW", "Tile: %f:%f,  numCells: %u numCullable %u", pTile->pMesh->GetLocation().x, pTile->pMesh->GetLocation().z, numCells, numCullable);
        textY += 12;
    }

    mTileMapMutex.Unlock();
}

} // namespace Pathogen

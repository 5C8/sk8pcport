// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Pathogen navigation mesh types: loaded nav mesh tiles, cell and edge references, and paths.

#ifndef LIVINGWORLD_AI_PATHOGEN_TYPES_H
#define LIVINGWORLD_AI_PATHOGEN_TYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetloader.h"
#include "pegasus/navmeshdata.h"
#include "render/debugobjects.h"
#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/vector3.h"
#include "xcore/impl/memory.h"

namespace Sk8 {
namespace Render {
namespace Debug {

class LineList;

} // namespace Debug
} // namespace Render
} // namespace Sk8

namespace Pathogen {

class MeshStore;
struct tMeshEdge;

/// One nav mesh tile: an asset request callback that takes the tile's pegasus nav mesh when its
/// asset loads (OnComplete, RegisterTileData), keeps the tile's centre (mTestSubtractor) and half
/// width on the ground plane for point tests and adds itself to the MeshStore; also owns the
/// tile's debug line lists.
struct NavTileHandle : public assman::cAssetRequestCallback
{
    rw::math::vpu::Vector2 mTestSubtractor;
    rw::math::vpu::Vector2 mHalfWidth;
    MeshStore *pMeshStore;
    pegasus::tNavMeshData *pMesh;
    Sk8::Render::Debug::LineList **mpScoreLineLists;
    unsigned int mNumScoreLineLists;
    Sk8::Render::Debug::LineList **mpLineLists;
    unsigned int mNumLineLists;

    // 0x82B867A8
    NavTileHandle()
    {
        pMesh = NULL;
        mpLineLists = NULL;
        mNumLineLists = 0;
        mpScoreLineLists = NULL;
        mNumScoreLineLists = 0;
    }

    // 0x82B867E0
    virtual ~NavTileHandle()
    {
        pMesh = NULL;

        for (unsigned int i = 0; i < mNumLineLists; ++i)
        {
            delete mpLineLists[i];
        }
        // Scalar delete on the pointer arrays, as the binary does (operator delete, not delete[]).
        delete mpLineLists;
        mNumLineLists = 0;

        for (unsigned int i = 0; i < mNumScoreLineLists; ++i)
        {
            delete mpScoreLineLists[i];
        }
        delete mpScoreLineLists;
        mNumScoreLineLists = 0;
    }

    virtual void OnComplete(assman::cAssetID assetID);

    virtual void RegisterTileData(pegasus::tNavMeshData &pNavMeshData);

    // 0x82B86908
    virtual void OnDestroy()
    {
        pMesh = NULL;
    }
};

/// A reference to one nav mesh cell: the pegasus cell and the tile it belongs to.
struct tMeshCell
{
    const pegasus::NavMesh::tCell *pCell;
    NavTileHandle *pMeshHandle;

    // 0x82AC8150
    tMeshCell(const pegasus::NavMesh::tCell *pCell, NavTileHandle *pMeshHandle)
        : pCell(pCell)
        , pMeshHandle(pMeshHandle)
    {
    }

    // 0x82AC8130
    tMeshCell(const tMeshCell &rhs)
        : pCell(rhs.pCell)
        , pMeshHandle(rhs.pMeshHandle)
    {
    }

    // 0x82AC8118
    tMeshCell()
        : pCell(NULL)
        , pMeshHandle(NULL)
    {
    }

    // 0x82AC8160
    const tMeshCell *operator=(const tMeshCell &rhs)
    {
        if (&rhs != this)
        {
            pCell = rhs.pCell;
            pMeshHandle = rhs.pMeshHandle;
        }
        return this;
    }

    // 0x82A3BEC0
    bool IsValid() const
    {
        return pCell != NULL && pMeshHandle != NULL && pMeshHandle->pMesh != NULL;
    }

    // 0x82B20818
    bool operator==(const tMeshCell &rhs) const
    {
        return pMeshHandle == rhs.pMeshHandle && pCell == rhs.pCell;
    }

    // 0x82B73558
    bool operator<(const tMeshCell &rhs) const
    {
        return pCell < rhs.pCell;
    }

    unsigned int GetID() const;

    rw::math::vpu::Vector3 GetCentroid() const;

    tMeshEdge GetEdge(unsigned int id) const;

    unsigned int GetNeighborCellID(unsigned int id) const;

    tMeshCell GetNeighborCell(unsigned int id) const;

    // 0x82AD60E0
    rw::math::vpu::Vector3 GetPoint(unsigned int id) const
    {
        return rw::math::vpu::Vector3(pCell->GetPoint(pMeshHandle->pMesh, id));
    }

    const pegasus::NavMesh::tCellData &GetData() const;
};

/// A reference to one nav mesh edge: the pegasus edge and the tile it belongs to.
struct tMeshEdge
{
    const pegasus::NavMesh::tEdge *pEdge;
    NavTileHandle *pMeshHandle;

    // 0x82B73590
    tMeshEdge(const pegasus::NavMesh::tEdge *pEdge, NavTileHandle *pMeshHandle)
        : pEdge(pEdge)
        , pMeshHandle(pMeshHandle)
    {
    }

    // 0x82AC8188
    tMeshEdge(const tMeshEdge &rhs)
        : pEdge(rhs.pEdge)
        , pMeshHandle(rhs.pMeshHandle)
    {
    }

    // 0x82B73578
    tMeshEdge()
        : pEdge(NULL)
        , pMeshHandle(NULL)
    {
    }

    // 0x82B735A0
    const tMeshEdge *operator=(const tMeshEdge &rhs)
    {
        if (&rhs != this)
        {
            pEdge = rhs.pEdge;
            pMeshHandle = rhs.pMeshHandle;
        }
        return this;
    }

    // 0x82B735C8
    bool operator<(const tMeshEdge &rhs) const
    {
        return pEdge < rhs.pEdge;
    }

    bool IsValid();

    // 0x82AC81A8
    // Returns the cell on side id of the edge, or an invalid cell on the mesh border.
    tMeshCell GetCell(unsigned int id) const
    {
        const unsigned int cellID = pEdge->GetCellID(pMeshHandle->pMesh, id);
        if (cellID != pegasus::tNavMeshData::kInvalidCellID)
        {
            NavTileHandle *const meshHandle = pMeshHandle;
            return tMeshCell(&meshHandle->pMesh->GetCell(cellID), meshHandle);
        }
        return tMeshCell();
    }

    // 0x82AD6170
    rw::math::vpu::Vector3 GetPoint(unsigned int id) const
    {
        return rw::math::vpu::Vector3(pEdge->GetPoint(pMeshHandle->pMesh, id));
    }

    // 0x82B86980
    // The binary returns the edge's direction (pegasus m_Direction), not m_Normal.
    rw::math::vpu::Vector3 GetLineNormal() const
    {
        return rw::math::vpu::Vector3(pEdge->GetDirection(pMeshHandle->pMesh));
    }

    // 0x82B869C8
    rw::math::vpu::VecFloat GetLineMagnitude() const
    {
        return rw::math::vpu::VecFloat(pEdge->GetMagnitude(pMeshHandle->pMesh));
    }

    rw::math::vpu::Vector3 GetCrossNormal() const;
};

/// A path across the nav mesh: its cost, start and end cells, the cells and edges it crosses
/// and whether it is (still) valid.
struct tNavPath
{
    /// Capacity of the cell and edge lists.
    enum
    {
        eMaxPathDepth = 24,
        eMaxEdgesInPath = 48,
    };

    float fNavCost;
    tMeshCell pStart;
    tMeshCell pEnd;
    unsigned int numCells;
    unsigned int numEdges;
    tMeshCell targetCell;
    tMeshCell currentCell;
    tMeshCell mCellList[24];
    tMeshEdge mEdgeList[48];
    bool bPathValid;
    bool bHiFiValidation;

    // 0x82B869F0
    tNavPath()
        : fNavCost(0.0f)
        , numCells(0)
        , numEdges(0)
        , bPathValid(false)
    {
    }

    // 0x82B735E8
    // Starts a new search from startCell; the parameter targetCell (not the member) becomes pEnd.
    void Reset(tMeshCell startCell, tMeshCell targetCell)
    {
        fNavCost = 0.0f;
        pStart = startCell;
        pEnd = targetCell;
        currentCell = startCell;
        bPathValid = false;
        bHiFiValidation = false;
        numEdges = 0;
        numCells = 0;
    }

    // 0x82B73680
    void InvalidatePath()
    {
        numEdges = 0;
        bPathValid = false;
    }
};

} // namespace Pathogen

#endif // LIVINGWORLD_AI_PATHOGEN_TYPES_H

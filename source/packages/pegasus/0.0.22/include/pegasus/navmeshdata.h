// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pegasus navigation mesh data: a square grid of triangle cells over the world (points, edges and
/// cells with their neighbours), with the world painter quad tree and dictionary it uses.

#ifndef PEGASUS_NAVMESHDATA_H
#define PEGASUS_NAVMESHDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"
#include "rw/core/debug/debug.h"
#include "rw/core/objecttypes.h"
#include "rw/math/fpu/vector3.h"

namespace rw { namespace core { namespace arena { class ArenaIterator; struct SizeAndAlignment; } } }

namespace pegasus {

struct tNavMeshData;
struct tWorldPainterQuadTreeData;
struct tWorldPainterDictionaryData;

namespace NavMesh {

struct tEdge;

/// The data of a navigation mesh cell: its traversal cost.
struct tCellData
{
    float m_fCost;
};

/// A triangle cell of the navigation mesh: its three points, edges and neighbour cells (ids into
/// the mesh's lists), its centroid and data. The accessors take the mesh that owns the lists.
struct tCell
{
private:
    unsigned short m_uiPointID[3];
    unsigned short m_uiEdgeID[3];
    unsigned short m_uiNeighborID[3];
    rw::math::fpu::Vector3Template<float> m_Centroid;
    tCellData m_Data;

public:
    unsigned short GetID(const pegasus::tNavMeshData *pNavMesh) const;

    const rw::math::fpu::Vector3Template<float> &GetPoint(const pegasus::tNavMeshData *pNavMesh, unsigned int i) const;

    const rw::math::fpu::Vector3Template<float> &GetCentroid(const pegasus::tNavMeshData *pNavMesh) const;

    const tEdge &GetEdge(const pegasus::tNavMeshData *pNavMesh, unsigned int i) const;

    unsigned short GetNeighborCellID(const pegasus::tNavMeshData *pNavMesh, unsigned int i) const;

    const tCellData &GetData(const pegasus::tNavMeshData *pNavMesh) const;

    tCell();
};

/// An edge of the navigation mesh: its two points and the cells on either side (ids), its normal,
/// direction and length.
struct tEdge
{
private:
    unsigned short m_uiPointID[2];
    unsigned short m_uiCellID[2];
    rw::math::fpu::Vector3Template<float> m_Normal;
    rw::math::fpu::Vector3Template<float> m_Direction;
    float m_Magnitude;

public:
    unsigned short GetID(const pegasus::tNavMeshData *) const;

    const rw::math::fpu::Vector3Template<float> &GetPoint(const pegasus::tNavMeshData *pNavMesh, unsigned int i) const;

    unsigned short GetCellID(const pegasus::tNavMeshData *pNavMesh, unsigned int i) const;

    const rw::math::fpu::Vector3Template<float> &GetNormal(const pegasus::tNavMeshData *) const;

    const rw::math::fpu::Vector3Template<float> &GetDirection(const pegasus::tNavMeshData *pNavMesh) const;

    float GetMagnitude(const pegasus::tNavMeshData *pNavMesh) const;

    tEdge();
};

} // namespace NavMesh

/// A navigation mesh resource: its quad tree depth, size and location in the world, its size in
/// edges (the grid has (n + 1)^2 points, (3n + 2)n edges and 2n^2 cells) and its point, edge and
/// cell lists, quad tree and dictionary.
struct tNavMeshData
{
    /// The size of the grid, in edges along a side.
    struct Parameters
    {
        unsigned int m_uiSizeInEdges;

        Parameters()
        : m_uiSizeInEdges(0)
        {
        }

        unsigned short GetSizeInPoints() const
        {
            return m_uiSizeInEdges + 1;
        }

        unsigned short GetSizeInEdges() const
        {
            return m_uiSizeInEdges;
        }

        unsigned short GetSizeInCells() const;

        unsigned short GetNumPoints() const
        {
            return (m_uiSizeInEdges + 1) * (m_uiSizeInEdges + 1);
        }

        unsigned short GetNumEdges() const
        {
            return (3 * m_uiSizeInEdges + 2) * m_uiSizeInEdges;
        }

        unsigned short GetNumCells() const
        {
            return 2 * m_uiSizeInEdges * m_uiSizeInEdges;
        }
    };

    // The cell id of no cell (an edge on the border has a cell on one side only).
    static const unsigned short kInvalidCellID = 0xFFFF;
private:
    int m_iQuadTreeDepth;
    float m_fSizeInMeters;
    rw::math::fpu::Vector3Template<float> m_Location;
    tNavMeshData::Parameters m_Params;
    rw::math::fpu::Vector3Template<float> *m_pPointList;
    NavMesh::tEdge *m_pEdgeList;
    NavMesh::tCell *m_pCellList;
    tWorldPainterQuadTreeData *m_pQuadTree;
    tWorldPainterDictionaryData *m_pDictionary;

public:
    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tNavMeshData();

    static tNavMeshData *Initialize(const rw::Resource &resource, const tNavMeshData::Parameters &Params);

    static tNavMeshData *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(const tNavMeshData::Parameters &Params);

    static unsigned int GetSize(unsigned int numValues);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    int GetQuadTreeDepth() const;

    float GetSizeInMeters() const
    {
        return m_fSizeInMeters;
    }

    const rw::math::fpu::Vector3Template<float> &GetLocation() const
    {
        return m_Location;
    }

    unsigned short GetSizeInPoints() const;

    unsigned short GetSizeInEdges() const
    {
        return m_Params.m_uiSizeInEdges;
    }

    unsigned short GetSizeInCells() const;

    unsigned short GetNumPoints() const
    {
        return (m_Params.m_uiSizeInEdges + 1) * (m_Params.m_uiSizeInEdges + 1);
    }

    unsigned short GetNumEdges() const
    {
        return (3 * m_Params.m_uiSizeInEdges + 2) * m_Params.m_uiSizeInEdges;
    }

    unsigned short GetNumCells() const
    {
        return 2 * m_Params.m_uiSizeInEdges * m_Params.m_uiSizeInEdges;
    }

    unsigned short GetPointID(const rw::math::fpu::Vector3Template<float> &) const;

    unsigned short GetEdgeID(const NavMesh::tEdge &) const;

    // The accessors below sit on their original lines (#line): their asserts pass __LINE__.

    /**
      \brief The id of rCell, a cell of this mesh's cell list.
    */
#line 165
    unsigned short GetCellID(const NavMesh::tCell &rCell) const
    {
        rwASSERT(&rCell >= m_pCellList && &rCell <= (m_pCellList + GetNumCells()));
        return &rCell - m_pCellList;
    }

    /**
      \brief Point pointID of the mesh.
    */
#line 171
    const rw::math::fpu::Vector3Template<float> &GetPoint(unsigned short pointID) const
    {
        rwASSERT(pointID < GetNumPoints());
        return m_pPointList[pointID];
    }

    /**
      \brief Edge edgeID of the mesh.
    */
#line 177
    const NavMesh::tEdge &GetEdge(unsigned short edgeID) const
    {
        rwASSERT(edgeID < GetNumEdges());
        return m_pEdgeList[edgeID];
    }

    /**
      \brief Cell cellID of the mesh.
    */
#line 183
    const NavMesh::tCell &GetCell(unsigned short cellID) const
    {
        rwASSERT(cellID < GetNumCells());
        return m_pCellList[cellID];
    }

    const tWorldPainterQuadTreeData &GetQuadTree() const
    {
        return *m_pQuadTree;
    }

    const tWorldPainterDictionaryData &GetDictionary() const
    {
        return *m_pDictionary;
    }
};

namespace NavMesh {

// The endian swaps of the lists: nothing to swap on the big-endian Xbox 360 (the binary keeps
// the empty loops over the elements).

// 0x837625A0
inline void EndianSwapList(rw::math::fpu::Vector3Template<float> *pPointList, unsigned short uCount)
{
    for (unsigned short i = 0; i < uCount; i++)
    {
    }
}

// The cell and edge accessors, on their original lines (the asserts pass __LINE__).

#line 212
inline unsigned short tCell::GetID(const pegasus::tNavMeshData *pNavMesh) const
{
    return pNavMesh->GetCellID(*this);
}

/**
  \brief Point i (0-2) of the cell.
*/
#line 217
inline const rw::math::fpu::Vector3Template<float> &tCell::GetPoint(const pegasus::tNavMeshData *pNavMesh, unsigned int i) const
{
    rwASSERT(i < 3);
    return pNavMesh->GetPoint(m_uiPointID[i]);
}

inline const rw::math::fpu::Vector3Template<float> &tCell::GetCentroid(const pegasus::tNavMeshData *pNavMesh) const
{
    return m_Centroid;
}

/**
  \brief Edge i (0-2) of the cell.
*/
#line 228
inline const tEdge &tCell::GetEdge(const pegasus::tNavMeshData *pNavMesh, unsigned int i) const
{
    rwASSERT(i < 3);
    return pNavMesh->GetEdge(m_uiEdgeID[i]);
}

/**
  \brief The id of the cell across edge i (0-2); kInvalidCellID on the border.
*/
#line 234
inline unsigned short tCell::GetNeighborCellID(const pegasus::tNavMeshData *pNavMesh, unsigned int i) const
{
    rwASSERT(i < 3);
    return m_uiNeighborID[i];
}

inline const tCellData &tCell::GetData(const pegasus::tNavMeshData *pNavMesh) const
{
    return m_Data;
}

// 0x837625C8
inline void EndianSwapList(tCell *pCellList, unsigned short uCount)
{
    for (unsigned short i = 0; i < uCount; i++)
    {
    }
}

/**
  \brief Point i (0-1) of the edge.
*/
#line 267
inline const rw::math::fpu::Vector3Template<float> &tEdge::GetPoint(const pegasus::tNavMeshData *pNavMesh, unsigned int i) const
{
    rwASSERT(i < 2);
    return pNavMesh->GetPoint(m_uiPointID[i]);
}

/**
  \brief The id of the cell on side i (0-1) of the edge; kInvalidCellID on the border.
*/
#line 273
inline unsigned short tEdge::GetCellID(const pegasus::tNavMeshData *pNavMesh, unsigned int i) const
{
    rwASSERT(i < 2);
    return m_uiCellID[i];
}

inline const rw::math::fpu::Vector3Template<float> &tEdge::GetDirection(const pegasus::tNavMeshData *pNavMesh) const
{
    return m_Direction;
}

inline float tEdge::GetMagnitude(const pegasus::tNavMeshData *pNavMesh) const
{
    return m_Magnitude;
}

// 0x837625F0
inline void EndianSwapList(tEdge *pEdgeList, unsigned short uCount)
{
    for (unsigned short i = 0; i < uCount; i++)
    {
    }
}

} // namespace NavMesh
} // namespace pegasus

#endif // PEGASUS_NAVMESHDATA_H

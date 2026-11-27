// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Pathogen::tMeshCell: the centroid, id, edges, neighbours and data of a nav mesh cell reference.
#include "types.h"
// The #line directive below puts the asserts on the lines the binary passes.

namespace Pathogen {

/**
  \brief The centroid of the cell.
  \return  The pegasus cell's centroid (w = 0).
*/
// 0x82B7CF18
rw::math::vpu::Vector3 tMeshCell::GetCentroid() const
{
#line 11
    XCORE_ASSERT(pCell);
    XCORE_ASSERT(pMeshHandle);
    return rw::math::vpu::Vector3(pCell->GetCentroid(pMeshHandle->pMesh));
}

// 0x82B7CFE0
unsigned int tMeshCell::GetID() const
{
    return pMeshHandle->pMesh->GetCellID(*pCell);
}

// 0x82B7D020
unsigned int tMeshCell::GetNeighborCellID(unsigned int id) const
{
    return pCell->GetNeighborCellID(pMeshHandle->pMesh, id);
}

/**
  \brief Edge id (0-2) of the cell.
  \param id  The edge.
  \return    The edge in the cell's tile, or an invalid edge when the tile has no mesh loaded.
*/
// 0x82B7D068
tMeshEdge tMeshCell::GetEdge(unsigned int id) const
{
    const pegasus::tNavMeshData *const pMesh = pMeshHandle->pMesh;
    if (pMesh != NULL)
    {
        const pegasus::NavMesh::tEdge &edge = pCell->GetEdge(pMesh, id);
        return tMeshEdge(&edge, pMeshHandle);
    }
    return tMeshEdge();
}

/**
  \brief The cell across edge id (0-2) of the cell.
  \param id  The edge.
  \return    The neighbouring cell, or an invalid cell on the mesh border or when the tile has no
             mesh loaded.
*/
// 0x82B7D0F0
tMeshCell tMeshCell::GetNeighborCell(unsigned int id) const
{
    const pegasus::tNavMeshData *const pMesh = pMeshHandle->pMesh;
    if (pMesh != NULL)
    {
        const unsigned short neighborID = pCell->GetNeighborCellID(pMesh, id);
        if (neighborID != pegasus::tNavMeshData::kInvalidCellID)
        {
            NavTileHandle *const meshHandle = pMeshHandle;
            return tMeshCell(&meshHandle->pMesh->GetCell(neighborID), meshHandle);
        }
    }
    return tMeshCell();
}

// 0x82B7D198
const pegasus::NavMesh::tCellData &tMeshCell::GetData() const
{
    return pCell->GetData(pMeshHandle->pMesh);
}

} // namespace Pathogen

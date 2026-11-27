// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Pathogen::Solver: A* search over the navigation mesh cells and the boundary edges of a found path.
#include "solver.h"
#include "cellproxy.h"
#include "meshstore.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include <string.h>
// The #line directives below put the profiler sites, asserts and prints on the lines the binary
// passes.

namespace Pathogen {

MeshStore *Solver::sMeshStore;
static cVarBoolRef kPrintPathSpam("AI_Pathogen_AStar", "kPrintPathSpam", "Print Path Spam", false, NULL);
static cVarBoolRef kShowOpenCells("AI_Pathogen_AStar", "kShowOpenCells", "AStar Analysis", false, NULL);
static cVarBoolRef kShowPathEdgeIntersections("AI_Pathogen_AStar", "kShowPathEdgeIntersections", "Show Path Edge Intersections", false, NULL);
static cVarBoolRef kShowPathEdges("AI_Pathogen_AStar", "kShowPathEdges", "AStar Show PathEdges", true, NULL);

/**
  \brief Allocates the pool of maxpathcells path cells.
*/
// 0x82BDAB88
Solver::Solver()
{
    mPathCells.AllocBuffer(maxpathcells, kMemCategory_LivingWorld, "mPathCells");
}

// 0x82BD6068
Solver::~Solver()
{
}

/**
  \brief Finds a path from path.pStart to path.pEnd with A* over the mesh cells. Only cells of zero
         cost are entered. When the path cell pool runs out or a neighbour cannot be found, the
         best cell so far becomes the end of a partial path.
  \param path                The path: pStart and pEnd in, the cells out.
  \param maxPathLength       The most cells taken from the open list.
  \param scorezerothreshold  Cell costs up to this score as zero (MeshStore::GetCellScore).
*/
// 0x82BE5DB8
void Solver::SolveAStar(tNavPath &path, unsigned int maxPathLength, float scorezerothreshold)
{
#line 41
    PROFILE_FUNCTION();

    if (kPrintPathSpam)
    {
#line 46
        XCORE_PRINT("LW", "PathGen: Begin Resolve-------------------------------------------------\n");
    }

    path.numCells = 0;

    if (path.pStart.IsValid() && path.pEnd.IsValid())
    {
        const rw::math::vpu::VecFloat distance = Magnitude(path.pStart.GetCentroid() - path.pEnd.GetCentroid());

        PathCellProxy *pStartCell = new (AllocCell()) PathCellProxy;
        pStartCell->cell = path.pStart;
        pStartCell->SetCostAndDistance(distance, MeshStore::GetCellScore(path.pStart, scorezerothreshold));
        AddToOpen(pStartCell);

        unsigned int pathLength = 0;
        while (openList.size() > 0)
        {
            // The open list is ordered by weight: its first cell is the best one.
            PathCellProxy *best = NULL;
            for (cellList_t::iterator it = openList.begin(); it != openList.end() && best == NULL; ++it)
            {
                best = it->mData;
                ++pathLength;
            }
#line 80
            XCORE_ASSERT(best);

            if (kPrintPathSpam)
            {
                const unsigned int parentID = (best->pParent != NULL) ? best->pParent->cell.GetID() : 0;
#line 95
                XCORE_PRINT("LW", "A* Best = %f, %f %d ( %d )\n", static_cast<float>(best->weight), static_cast<float>(best->distance), best->cell.GetID(), parentID);

                for (cellList_t::iterator it = openList.begin(); it != openList.end(); ++it)
                {
                    const PathCellProxy *pCell = it->mData;
#line 100
                    XCORE_PRINT("LW", "                           %d %f\n", pCell->cell.GetID(), static_cast<float>(pCell->weight));
                }
            }

            RemoveFromOpen(best);
            AddToClosed(best);

            if (best->cell.GetID() == path.pEnd.GetID() || pathLength >= maxPathLength)
            {
                PopulatePath(best, path);
                break;
            }

            bool bNeighborAdded = false;
            for (unsigned int edgeId = 0; edgeId < 3; ++edgeId)
            {
                // The cell across the edge: the edge's cell that is not best.
                const tMeshEdge edge = best->cell.GetEdge(edgeId);
                const tMeshCell cell0 = edge.GetCell(0);
                const tMeshCell cell1 = edge.GetCell(1);
                const unsigned int cell0ID = cell0.IsValid() ? cell0.GetID() : pegasus::tNavMeshData::kInvalidCellID;
                tMeshCell neighborCell = (cell0ID == best->cell.GetID()) ? cell1 : cell0;
                if (!neighborCell.IsValid())
                {
                    // Across a tile border: the cell of the neighbouring tile.
                    MeshStore::eCellDesc desc;
                    neighborCell = sMeshStore->GetFarNeighbor(best->cell, edgeId, desc);
                }

                if (mPathCells.GetNumAllocated() == mPathCells.GetMaxItems() - 2 || !neighborCell.IsValid())
                {
                    if (kPrintPathSpam)
                    {
#line 145
                        XCORE_PRINT("LW", "NumPreallocated pathcells of %d exceeded. returning partial path", mPathCells.GetMaxItems());
                    }

                    // Return the path to the best cell so far (the search goes on while the open
                    // list has cells, as the shipped code does).
                    path.pEnd = best->cell;
                    PopulatePath(best, path);
                    break;
                }

                bNeighborAdded |= EvaluateNeighborCell(*best, neighborCell, path.pEnd, pathLength, scorezerothreshold, true);
            }
        }

        Reset();
    }
}

/**
  \brief Scores a neighbour of the best cell and moves it between the open and closed lists.
  \param best                     The cell the neighbour is reached from.
  \param cell                     The neighbour.
  \param endCell                  The target cell.
  \param pathLength               The number of cells taken from the open list (not changed).
  \param scorezerothreshold       Cell costs up to this score as zero.
  \param bOnlyAllowZeroCostCells  Rejects cells that do not score zero.
  \return                         Whether the neighbour weighs less than best.
*/
// 0x82BDFAC8
bool Solver::EvaluateNeighborCell(PathCellProxy &best, const tMeshCell &cell, const tMeshCell &endCell, unsigned int &pathLength, float scorezerothreshold, bool bOnlyAllowZeroCostCells)
{
    using rw::math::vpu::VecFloat;

#line 164
    PROFILE_FUNCTION();

    const VecFloat distance = Magnitude(cell.GetCentroid() - endCell.GetCentroid());
    const VecFloat cost(MeshStore::GetCellScore(cell, scorezerothreshold));
    if (bOnlyAllowZeroCostCells && cost > 0.0f)
    {
        return false;
    }

    PathCellProxy lookupCell;
    lookupCell.cell = cell;
    lookupCell.SetCostAndDistance(distance, cost);

    // Shipped bug, kept: GetFromOpen searches the closed list (see GetFromOpen).
    PathCellProxy *pPathCell = GetFromOpen(lookupCell);
    if (pPathCell != NULL)
    {
        if (pPathCell->weight >= best.weight)
        {
            RemoveFromOpen(pPathCell);
            AddToClosed(pPathCell);
#line 192
            XCORE_ASSERT(pPathCell);
        }
    }
    else
    {
        pPathCell = GetFromClosed(lookupCell);
        if (pPathCell != NULL)
        {
            if (best.weight > pPathCell->weight)
            {
                // The lookup cell, not the one found, is passed (as the binary does).
                RemoveFromClosed(&lookupCell);
                pPathCell->cost = MeshStore::GetCellScore(cell, scorezerothreshold);
                AddToOpen(pPathCell);
            }
        }
        else
        {
            pPathCell = new (AllocCell()) PathCellProxy(lookupCell);
            pPathCell->pParent = &best;
            AddToOpen(pPathCell);
        }
    }

    return best.weight > pPathCell->weight;
}

/**
  \brief Empties the open, closed and boundary lists and the path cell pool.
*/
// 0x82BBEBA8
void Solver::Reset()
{
    openList.clear();
    closedList.clear();
    mPathCells.Clear();
    boundaryList.clear();
}

// 0x82B8FC78
PathCellProxy *Solver::AllocCell()
{
    return mPathCells.Alloc();
}

/**
  \brief Fills the path's cell list from pStart to best, following the cells' parents back from
         best, which becomes pEnd. The path becomes valid.
  \param best  The last cell of the path.
  \param path  The path.
*/
// 0x82BBEC70
void Solver::PopulatePath(PathCellProxy *best, tNavPath &path)
{
#line 244
    PROFILE_FUNCTION();

    if (kPrintPathSpam)
    {
#line 247
        XCORE_PRINT("LW", "PathGen: PopulatePath-------------------------------------------------\n");
    }

    tMeshCell cellList[MaxPathDepth];
    PathCellProxy *pParent = best->pParent;
    unsigned int pathIdx = 0;
    path.pEnd = best->cell;

    // Collect the cells from best back to (not including) the start.
    while (pParent != NULL)
    {
#line 263
        XCORE_ASSERT(pathIdx < MaxPathDepth);

        // Looks for the parent's edge to this cell; the shipped code never uses the result.
        for (unsigned int edgeId = 0; edgeId < 3; ++edgeId)
        {
            if (best->cell.GetID() == pParent->cell.GetNeighborCellID(edgeId))
            {
                break;
            }
        }

        cellList[pathIdx] = best->cell;
        best = pParent;
        pParent = pParent->pParent;
        ++pathIdx;
    }

    path.numCells = 1;
    path.mCellList[0] = path.pStart;
    while (pathIdx != 0)
    {
        --pathIdx;
        path.mCellList[path.numCells++] = cellList[pathIdx];
    }

    path.bPathValid = true;

    if (kPrintPathSpam)
    {
#line 303
        XCORE_PRINT("LW", "PathGen: Path Print:  Start: %d    End: %d -------------------------------------------------\n", path.pStart.GetID(), path.pEnd.GetID());
        for (unsigned int cellIdx = 0; cellIdx < path.numCells; ++cellIdx)
        {
#line 306
            XCORE_PRINT("LW", "%d: cellId: %d\n", cellIdx, path.mCellList[cellIdx].GetID());
        }
#line 308
        XCORE_PRINT("LW", "PathGen: End Print-------------------------------------------------\n");
    }
}

/**
  \brief Finds the boundary of a valid path: the path's cells and their zero-cost neighbours,
         widened twice by the zero-cost neighbours of those, make the broadened area; every edge
         of a broadened cell whose other side lies outside it becomes a path edge (at most
         tNavPath::eMaxEdgesInPath).
  \param path                The path: its cells in, its edges out.
  \param scorezerothreshold  Cell costs up to this score as zero.
*/
// 0x82BE68C0
void Solver::SolvePathBoundary(tNavPath &path, float scorezerothreshold)
{
#line 355
    PROFILE_FUNCTION();

    if (!path.bPathValid)
    {
        return;
    }

#line 361
    XCORE_ASSERT(MaxPathDepth > path.numCells);

    broadenList.clear();
    tmpCellList.clear();

    MeshStore::eCellDesc desc;

    // The path's cells and their zero-cost neighbours.
    for (unsigned int cellIdx = 0; cellIdx < path.numCells; ++cellIdx)
    {
        const tMeshCell cell = path.mCellList[cellIdx];
        broadenList.insert(cell);

        for (unsigned int edgeId = 0; edgeId < 3; ++edgeId)
        {
            tMeshCell neighborCell = cell.GetNeighborCell(edgeId);
            if (!neighborCell.IsValid())
            {
                neighborCell = sMeshStore->GetFarNeighbor(cell, edgeId, desc);
            }

            if (neighborCell.IsValid() && MeshStore::GetCellScore(neighborCell, scorezerothreshold) == 0.0f)
            {
                broadenList.insert(neighborCell);
            }
        }
    }

    // Widen twice by the zero-cost neighbours of the broadened cells.
    for (unsigned int pass = 0; pass < 2; ++pass)
    {
        for (broadencelllist_t::iterator it = broadenList.begin(); it != broadenList.end(); ++it)
        {
            const tMeshCell cell = *it;

            for (unsigned int edgeId = 0; edgeId < 3; ++edgeId)
            {
                tMeshCell neighborCell = cell.GetNeighborCell(edgeId);
                if (!neighborCell.IsValid())
                {
                    neighborCell = sMeshStore->GetFarNeighbor(cell, edgeId, desc);
                }

                if (neighborCell.IsValid() && MeshStore::GetCellScore(neighborCell, scorezerothreshold) == 0.0f)
                {
                    tmpCellList.insert(neighborCell);
                }
            }
        }

        for (tmpcelllist_t::iterator it = tmpCellList.begin(); it != tmpCellList.end(); ++it)
        {
            broadenList.insert(*it);
        }

        tmpCellList.clear();
    }

    // The edges that lead out of the broadened area.
    for (broadencelllist_t::iterator it = broadenList.begin(); it != broadenList.end(); ++it)
    {
        const tMeshCell cell = *it;

        for (unsigned int edgeId = 0; edgeId < 3; ++edgeId)
        {
            const tMeshEdge edge = cell.GetEdge(edgeId);
            const tMeshCell edgeCell0 = edge.GetCell(0);
            const tMeshCell edgeCell1 = edge.GetCell(1);
            tMeshCell neighborCell = (edgeCell0.IsValid() && edgeCell0.GetID() == cell.GetID()) ? edgeCell1 : edgeCell0;
            if (!neighborCell.IsValid())
            {
                neighborCell = sMeshStore->GetFarNeighbor(cell, edgeId, desc);
            }

            if (!neighborCell.IsValid() || eastl::binary_search_i(broadenList.begin(), broadenList.end(), neighborCell) == broadenList.end())
            {
                boundaryList.insert(edge);
            }
        }
    }

    unsigned int numEdges = 0;
    for (edgeList_t::iterator it = boundaryList.begin(); it != boundaryList.end() && numEdges < tNavPath::eMaxEdgesInPath; ++it)
    {
        const tMeshEdge edge = *it;
        path.mEdgeList[numEdges++] = edge;
    }
    path.numEdges = numEdges;
}

/**
  \brief Adds a cell to the closed list.
  \param pCell  The cell.
*/
// 0x82BDE340
void Solver::AddToClosed(PathCellProxy *pCell)
{
#line 498
    PROFILE_FUNCTION();

#line 505
    XCORE_ASSERT(pCell);
    const proxy_t value(pCell);
    closedList.insert(value);
    closedListSize = closedList.size();
}

/**
  \brief Removes the closed list's entry equivalent to pCell (same weight and cell), if any.
  \param pCell  The cell to look up.
*/
// 0x82BBF060
void Solver::RemoveFromClosed(PathCellProxy *pCell)
{
#line 517
    PROFILE_FUNCTION();

    const proxy_t value(pCell);
    // The equivalent entry: the lower bound, unless value sorts before it.
    const cellList_t::iterator loc = eastl::lower_bound(closedList.begin(), closedList.end(), value);
    if (loc != closedList.end() && !(value < *loc))
    {
        closedList.erase(loc);
    }
    closedListSize = closedList.size();
}

/**
  \brief Finds the closed list's entry equivalent to lookup (same weight and cell).
  \param lookup  The cell to look up.
  \return        The entry, or NULL.
*/
// 0x82BBF188
PathCellProxy *Solver::GetFromClosed(PathCellProxy &lookup)
{
#line 539
    PROFILE_FUNCTION();

    const proxy_t proxy(&lookup);
    const cellList_t::iterator loc = eastl::lower_bound(closedList.begin(), closedList.end(), proxy);
    return (loc != closedList.end() && !(proxy < *loc)) ? loc->mData : NULL;
}

/**
  \brief Meant to find the open list's entry equivalent to lookup.
  \param lookup  The cell to look up.
  \return        The entry, or NULL.
*/
// 0x82BBF2C0
PathCellProxy *Solver::GetFromOpen(PathCellProxy &lookup)
{
#line 556
    PROFILE_FUNCTION();

    // Shipped bug, kept: the binary searches the closed list, like GetFromClosed.
    const proxy_t proxy(&lookup);
    const cellList_t::iterator loc = eastl::lower_bound(closedList.begin(), closedList.end(), proxy);
    return (loc != closedList.end() && !(proxy < *loc)) ? loc->mData : NULL;
}

/**
  \brief Adds a cell to the open list.
  \param pCell  The cell.
*/
// 0x82BDE400
void Solver::AddToOpen(PathCellProxy *pCell)
{
#line 575
    PROFILE_FUNCTION();

#line 584
    XCORE_ASSERT(pCell);
    const proxy_t value(pCell);
    openList.insert(value);
    openListSize = openList.size();
}

/**
  \brief Removes the open list's entry equivalent to pCell (same weight and cell), if any.
  \param pCell  The cell to look up.
*/
// 0x82BBF3F8
void Solver::RemoveFromOpen(PathCellProxy *pCell)
{
#line 596
    PROFILE_FUNCTION();

    const proxy_t value(pCell);
    // The equivalent entry: the lower bound, unless value sorts before it.
    const cellList_t::iterator loc = eastl::lower_bound(openList.begin(), openList.end(), value);
    if (loc != openList.end() && !(value < *loc))
    {
        openList.erase(loc);
    }
    openListSize = openList.size();
}

} // namespace Pathogen

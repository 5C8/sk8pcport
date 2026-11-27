// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pathogen::Solver, the A* path search over the navigation mesh cells.

#ifndef LIVINGWORLD_AI_PATHOGEN_SOLVER_H
#define LIVINGWORLD_AI_PATHOGEN_SOLVER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "cellproxy.h"
#include "types.h"
#include "EASTL/fixed_set.h"
#include "EASTL/vector_set.h"
#include "util/tlistproxy.h"
#include "util/tmemstore.h"
#include "state/transferable/transferconditionfactory.h"
namespace Pathogen {

class MeshStore;

/// A* path solver over the navigation mesh (MeshStore) cells: open and closed cell sets, path
/// cell pool, and the boundary search that widens a found path.
class Solver
{
public:
    enum
    {
        MaxPathDepth = 256,
        maxpathcells = 256,
        maxCells = 512,
        tmpCellListSize = 512,
        MaxEdges = 256,
    };

    typedef unsigned int ID_t;
    typedef Sk8::util::tListProxy<PathCellProxy> proxy_t;
    typedef eastl::fixed_set<Sk8::util::tListProxy<PathCellProxy>,512,0,eastl::less<Sk8::util::tListProxy<PathCellProxy> > > cellList_t;
    typedef eastl::vector_set<tMeshCell,eastl::less<tMeshCell>,eastl::allocator,eastl::fixed_vector<tMeshCell,512,0,eastl::allocator> > broadencelllist_t;
    typedef eastl::vector_set<tMeshCell,eastl::less<tMeshCell>,eastl::allocator,eastl::fixed_vector<tMeshCell,512,0,eastl::allocator> > tmpcelllist_t;
    typedef eastl::fixed_set<tMeshEdge,256,0,eastl::less<tMeshEdge> > edgeList_t;
private:
    unsigned int closedListSize;
    unsigned int openListSize;
    eastl::vector_set<tMeshCell,eastl::less<tMeshCell>,eastl::allocator,eastl::fixed_vector<tMeshCell,512,0,eastl::allocator> > tmpCellList;
    eastl::vector_set<tMeshCell,eastl::less<tMeshCell>,eastl::allocator,eastl::fixed_vector<tMeshCell,512,0,eastl::allocator> > broadenList;
    eastl::fixed_set<tMeshEdge,256,0,eastl::less<tMeshEdge> > boundaryList;
    eastl::fixed_set<Sk8::util::tListProxy<PathCellProxy>,512,0,eastl::less<Sk8::util::tListProxy<PathCellProxy> > > openList;
    eastl::fixed_set<Sk8::util::tListProxy<PathCellProxy>,512,0,eastl::less<Sk8::util::tListProxy<PathCellProxy> > > closedList;
    Sk8::util::tMemStore<PathCellProxy> mPathCells;
    static MeshStore *sMeshStore;

public:
    Solver();

    virtual ~Solver();

    // 0x82ACABE0
    static void RegisterMeshStore(MeshStore &meshStore)
    {
        sMeshStore = &meshStore;
    }

    void SolveAStar(tNavPath &path, unsigned int maxPathLength, float scorezerothreshold);

    void SolvePathBoundary(tNavPath &path, float scorezerothreshold);

    void Reset();

    void DebugDrawPath(tNavPath &);

private:
    bool EvaluateNeighborCell(PathCellProxy &best, const tMeshCell &cell, const tMeshCell &endCell, unsigned int &pathLength, float scorezerothreshold, bool bOnlyAllowZeroCostCells);

    void PopulatePath(PathCellProxy *best, tNavPath &path);

    PathCellProxy *AllocCell();

    PathCellProxy *GetFromClosed(PathCellProxy &lookup);

    PathCellProxy *GetFromOpen(PathCellProxy &lookup);

    void AddToClosed(PathCellProxy *pCell);

    void RemoveFromClosed(PathCellProxy *pCell);

    void AddToOpen(PathCellProxy *pCell);

    void RemoveFromOpen(PathCellProxy *pCell);
};

} // namespace Pathogen

#endif // LIVINGWORLD_AI_PATHOGEN_SOLVER_H

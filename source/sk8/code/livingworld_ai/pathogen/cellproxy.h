// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pathogen::PathCellProxy: a mesh cell as a node of the A* search (distance, cost, weight and parent).

#ifndef LIVINGWORLD_AI_PATHOGEN_CELLPROXY_H
#define LIVINGWORLD_AI_PATHOGEN_CELLPROXY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "types.h"

namespace pegasus {
namespace NavMesh {

struct tCell;

} // namespace NavMesh
} // namespace pegasus

namespace Pathogen {

/// A node of the Solver's A* search: the mesh cell, the distance travelled to it, the cost estimate from it, their
/// sum (weight, the open and closed lists' order) and the node it was reached from.
class PathCellProxy
{
public:
    rw::math::vpu::VecFloat distance;
    rw::math::vpu::VecFloat cost;
    rw::math::vpu::VecFloat weight;
    tMeshCell cell;
    PathCellProxy *pParent;

    // 0x82B7CD50
    void SetCostAndDistance(const rw::math::vpu::VecFloat &distance, float cost)
    {
        this->distance = distance;
        this->cost = cost;
        weight = distance + cost;
    }

    // 0x82B7CE50
    PathCellProxy(const PathCellProxy &rhs)
        : distance(rhs.distance)
        , cost(rhs.cost)
        , weight(rhs.weight)
        , cell(rhs.cell)
        , pParent(rhs.pParent)
    {
    }

    // 0x82B7CDD8
    PathCellProxy()
        : distance(0.0f)
        , cost(0.0f)
        , weight(0.0f)
        , pParent(NULL)
    {
    }

    bool operator<(const PathCellProxy &rhs) const;
};

/**
  \brief Orders by weight, then (equal weights) by cell.
*/
// 0x82B7CEA0
inline bool PathCellProxy::operator<(const PathCellProxy &rhs) const
{
    bool isLess = rhs.weight > weight;
    if (!isLess && weight == rhs.weight)
    {
        isLess = cell < rhs.cell;
    }
    return isLess;
}

} // namespace Pathogen

#endif // LIVINGWORLD_AI_PATHOGEN_CELLPROXY_H

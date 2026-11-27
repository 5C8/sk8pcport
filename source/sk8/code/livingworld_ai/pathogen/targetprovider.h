// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pathogen::TargetProvider: keeps movement targets and NavRig rays inside the walkable bounds of a navigation path.

#ifndef LIVINGWORLD_AI_PATHOGEN_TARGETPROVIDER_H
#define LIVINGWORLD_AI_PATHOGEN_TARGETPROVIDER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"

namespace Pathogen {

class NavRig;
struct tNavPath;

/// Static helpers that keep movement targets and NavRig rays of living world agents inside the walkable bounds of a
/// navigation path (tNavPath): ResolveTargetWithinPathBounds accepts the destination as the target when the line from
/// pos to it crosses no edge of the path (LineIntersectsEdgeList), FindFurthestValidPathTarget searches the path,
/// falling back to the centroids of its cells, for the furthest valid target, ResolveNavRigWithinPathBounds shortens
/// the 7 NavRig rays that hit an edge, AddNavRigPathBoundsLineTestsToBatch adds the same test for every ray and path
/// edge to the NavRigValidator of the living world mesh manager; ResolveNavRigWithPhysicsTests is deprecated and
/// asserts ("deprecated function: avoid this as it is slow").
class TargetProvider
{
public:
    static bool FindFurthestValidPathTarget(tNavPath &path, const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &destination, rw::math::vpu::Vector3 &target);

    static bool ResolveTargetWithinPathBounds(tNavPath &path, const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &destination, rw::math::vpu::Vector3 &target);

    static void ResolveNavRigWithinPathBounds(tNavPath &path, const rw::math::vpu::Vector3 &pos, NavRig &navRig);

    static void ResolveNavRigWithPhysicsTests(const rw::math::vpu::Vector3 &pos, NavRig &navRig);

    static void AddNavRigPathBoundsLineTestsToBatch(tNavPath &path, const rw::math::vpu::Vector3 &pos, NavRig &navRig);

private:
    static bool LineIntersectsEdgeList(const rw::math::vpu::Vector3 &p0, const rw::math::vpu::Vector3 &p1, const tNavPath &path, float &distance);
};

} // namespace Pathogen

#endif // LIVINGWORLD_AI_PATHOGEN_TARGETPROVIDER_H

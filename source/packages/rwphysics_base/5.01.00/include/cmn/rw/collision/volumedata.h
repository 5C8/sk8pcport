// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::collision volume data: the arena object type ids of the collision objects (ObjectType) and
/// the primitive query thresholds krGPFeatureSimplificationThreshold and krGPMinimumAllowedClippingAngle.

#ifndef RW_COLLISION_VOLUMEDATA_H
#define RW_COLLISION_VOLUMEDATA_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace collision {

/// Arena object type ids of the collision objects.
enum ObjectType
{
    RWCOBJECTTYPE_NA = 524288,
    RWCOBJECTTYPE_VOLUME = 524289,
    RWCOBJECTTYPE_SIMPLEMAPPEDARRAY = 524290,
    RWCOBJECTTYPE_TRIANGLEKDTREEPROCEDURAL = 524291,
    RWCOBJECTTYPE_KDTREEMAPPEDARRAY = 524292,
    RWCOBJECTTYPE_BBOX = 524293,
    RWCOBJECTTYPE_CLUSTEREDMESH = 524294,
    RWCOBJECTTYPE_FORCEENUMSIZEINT = 2147483647,
};

} // namespace collision
} // namespace rw

// Threshold on the dot products of the query direction with the edge normals of a triangle when the primitive
// pair query (rwcprimitivepairquery.cpp) simplifies a triangle feature.
const float krGPFeatureSimplificationThreshold = 0.0500000007f;

// Edge planes whose normal (the cross product of the face edge and the query direction) is shorter than this are
// skipped when an edge is clipped to a face's prism (rwcfeatureintersection.cpp).
const float krGPMinimumAllowedClippingAngle = 0.00100000005f;

#endif // RW_COLLISION_VOLUMEDATA_H

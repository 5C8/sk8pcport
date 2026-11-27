// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics: the triangle tests, bounding boxes and job stages shared by the optimized collision jobs.

#ifndef PHYSICS_OPTIMIZEDCOLLISION_SHARED_H
#define PHYSICS_OPTIMIZEDCOLLISION_SHARED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "entity/Entity.h"
#include "rw/collision/aabbox.h"
#include "physics/linetests.h"

namespace Sk8 {
namespace Physics {

struct CollisionJobData;

} // namespace Physics
} // namespace Sk8

namespace rw {
namespace collision {

struct GPTriangle;
class Volume;

} // namespace collision

namespace math {
namespace vpu {

class VecFloat;

} // namespace vpu
} // namespace math

namespace physics {

class RigidBody;

} // namespace physics
} // namespace rw

namespace Sk8 {
namespace Physics {

// Intersects the line segment given by s and r with a triangle; on a hit result is the intersection point and lambda the
// parameter along the segment.
bool LineSegmentTriangleIntersectionTest(const rw::math::vpu::Vector3 &s, const rw::math::vpu::Vector3 &r, const rw::collision::GPTriangle &triangle, rw::math::vpu::Vector3 &result, rw::math::vpu::VecFloat &lambda);

// Optimized overlap test of an axis aligned box and a triangle.
bool AABoxTriangleOverlapTestOpt(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &box, const rw::collision::GPTriangle &triangle);

// Bounding box of a part's volume under the given transform (asserts "Bounding box is corrupted" when the volume's box is
// bad).
AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> CalculatePartBBox(const rw::collision::Volume *volume, const rw::math::vpu::Matrix44Affine &transform, const rw::physics::RigidBody *body, CollisionJobData *collisionJobData);

// Bounding box of the assembly with the given index, the union of the boxes of its parts.
AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> CalculatePartBBoxUnion(unsigned int assemblyIndex, CollisionJobData *collisionJobData);

// Job stage that adds the contacts the collision jobs found to the physics world's simulation ("Simulation is out of
// contacts!" when it has no room left).
void AddContactsToSimulationJobStage(CollisionJobData *collisionJobData);

// Collision job of one assembly: runs InstanceAssemblyPartsJobStage, RipAssemblyTrianglesJobStage and
// RunAssemblyGPQueriesJobStage with param0 as the assembly index, param1 as the CollisionJobData and param2 as the
// simulation flags (param3 is not used).
void CollisionAssemblyJob(unsigned int param0, unsigned int param1, unsigned int param2, unsigned int param3);

// Job stage that rips the triangles of the clustered meshes inside an assembly's bounding box ("Too many triangles ripped,
// (MAX_TRIANGLE_INSTANCES too low)").
void RipAssemblyTrianglesJobStage(int assemblyIndex, CollisionJobData *collisionJobData, Sk8::SimulationFlags flags);

// Job stage that instances the parts of an assembly (volume, transform and material of each, with the part bounding boxes)
// for the collision queries.
void InstanceAssemblyPartsJobStage(int assemblyIndex, CollisionJobData *collisionJobData, Sk8::SimulationFlags flags);

// Job stage that runs the primitive pair queries of an assembly's instanced parts against its ripped triangles and fills the
// assembly's contact cache (defined in gpqueriesjobstage.cpp, which the same bulk unit compiles after the shared code).
void RunAssemblyGPQueriesJobStage(int assemblyIndex, CollisionJobData *collisionJobData, Sk8::SimulationFlags flags);

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OPTIMIZEDCOLLISION_SHARED_H

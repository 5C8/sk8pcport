// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SphereSphereOverlap_Branchless, the overlap test of two spheres computed without branches.
///
/// RenderWare Physics 5.01's collision_ppq version (TestIntersectionSphereSphere in the later
/// eacollision_primitives spheresphere.h, which has no padding). The #line directive gives the
/// asserts the line numbers the binary passes.

#ifndef RW_COLLISION_COLLISION_PPQ_SPHERESPHEREQUERY_H
#define RW_COLLISION_COLLISION_PPQ_SPHERESPHEREQUERY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eaassert/eaassert.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"

namespace collision_ppq {

/**
\brief Tests whether two spheres overlap or are nearer to each other than a padding, without
       branches.
\param centerA  Center of sphere A.
\param radiusA  Radius of sphere A (positive).
\param centerB  Center of sphere B.
\param radiusB  Radius of sphere B (positive).
\param padding  Separation (not negative) below which the spheres count as overlapping.
\return         True when the distance between the centers is less than radiusA + radiusB + padding.
*/
// 0x82D09758
inline bool SphereSphereOverlap_Branchless(const rw::math::vpu::Vector3 &centerA, const rw::math::vpu::VecFloat &radiusA, const rw::math::vpu::Vector3 &centerB, const rw::math::vpu::VecFloat &radiusB, const rw::math::vpu::VecFloat &padding)
{
    using namespace rw::math::vpu;

#line 105
    EA_ASSERT(radiusA.GetFloat() > 0.0f);
    EA_ASSERT(radiusB.GetFloat() > 0.0f);
    EA_ASSERT(padding.GetFloat() >= 0.0f);

    const Vector3 centerAToB = centerB - centerA;
    const VecFloat reach = radiusA + radiusB + padding;

    // Squared distances are compared, so no square root is needed.
    return CompLessThan(MagnitudeSquared(centerAToB), reach * reach).GetBool();
}

} // namespace collision_ppq

#endif // RW_COLLISION_COLLISION_PPQ_SPHERESPHEREQUERY_H

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CapsuleSphereOverlap_Branchless, the overlap test of a capsule and a sphere computed without
/// branches.
///
/// RenderWare Physics 5.01's collision_ppq version (TestIntersectionCapsuleSphere in the later
/// eacollision_primitives capsulesphere.h, which has no padding). The #line directive gives the
/// asserts the line numbers the binary passes.

#ifndef RW_COLLISION_COLLISION_PPQ_CAPSULESPHEREQUERY_H
#define RW_COLLISION_COLLISION_PPQ_CAPSULESPHEREQUERY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eaassert/eaassert.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"

namespace collision_ppq {

/**
\brief Tests whether a capsule and a sphere overlap or are nearer to each other than a padding,
       without branches.

The capsule is the segment capsuleCenter + t * capsuleUnitAxis, -capsuleHalfHeight <= t <=
capsuleHalfHeight, rounded by capsuleRadius. The point of that segment nearest to the sphere center
is where the projection of the center onto the axis, clamped to the segment, lies.

\param capsuleCenter      Center of the capsule.
\param capsuleUnitAxis    Unit direction of the capsule's axis.
\param capsuleHalfHeight  Half length of the capsule's axis segment (positive).
\param capsuleRadius      Radius of the capsule (positive).
\param sphereCenter       Center of the sphere.
\param sphereRadius       Radius of the sphere (positive).
\param padding            Separation (not negative) below which the shapes count as overlapping.
\return                   True when the sphere center is nearer to the capsule's axis segment than
                          sphereRadius + capsuleRadius + padding.
*/
// 0x82D13830
inline bool CapsuleSphereOverlap_Branchless(const rw::math::vpu::Vector3 &capsuleCenter, const rw::math::vpu::Vector3 &capsuleUnitAxis, const rw::math::vpu::VecFloat &capsuleHalfHeight, const rw::math::vpu::VecFloat &capsuleRadius, const rw::math::vpu::Vector3 &sphereCenter, const rw::math::vpu::VecFloat &sphereRadius, const rw::math::vpu::VecFloat &padding)
{
    using namespace rw::math::vpu;

#line 137
    EA_ASSERT(capsuleRadius.GetFloat() > 0.0f);
    EA_ASSERT(capsuleHalfHeight.GetFloat() > 0.0f);
    EA_ASSERT(IsSimilar(rw::math::Magnitude(capsuleUnitAxis), 1.0f));
    EA_ASSERT(sphereRadius.GetFloat() > 0.0f);
    EA_ASSERT(padding.GetFloat() >= 0.0f);

    const VecFloat reach = sphereRadius + capsuleRadius + padding;

    // The point of the axis segment nearest to the sphere center.
    const VecFloat t = Clamp(Dot(sphereCenter - capsuleCenter, capsuleUnitAxis), -capsuleHalfHeight, capsuleHalfHeight);
    const Vector3 nearestAxisPoint = capsuleCenter + capsuleUnitAxis * t;

    // Squared distances are compared, so no square root is needed.
    const Vector3 axisPointToCenter = sphereCenter - nearestAxisPoint;
    return CompLessThan(MagnitudeSquared(axisPointToCenter), reach * reach).GetBool();
}

} // namespace collision_ppq

#endif // RW_COLLISION_COLLISION_PPQ_CAPSULESPHEREQUERY_H

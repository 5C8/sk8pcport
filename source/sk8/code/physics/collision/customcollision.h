// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::CustomCollision, the game's own line segment, line and plane intersection tests.

#ifndef PHYSICS_COLLISION_CUSTOMCOLLISION_H
#define PHYSICS_COLLISION_CUSTOMCOLLISION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vec_float_type_inline.h"
#include "physics/privatephysdata.h"
namespace Sk8 {
namespace Physics {

struct CustomCollisionInfo;
struct LineIntersectInfo;

/// Static intersection tests of line segments and lines against triangles, planes and other lines.
class CustomCollision
{
public:
    static bool LineSegment_Triangle_Test(const rw::math::vpu::Vector3 &s, const rw::math::vpu::Vector3 &t, const rw::math::vpu::Vector3 &p0, const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, CustomCollisionInfo *collInfo_outArg);

    static bool LineSegment_Plane_Test(const rw::math::vpu::Vector3 &s, const rw::math::vpu::Vector3 &t, const rw::math::vpu::Vector3 &pPlane, const rw::math::vpu::Vector3 &normal, CustomCollisionInfo *collInfo_outArg);

    static bool Line_Plane_Test(const rw::math::vpu::Vector3 &s, const rw::math::vpu::Vector3 &t, const rw::math::vpu::Vector3 &pPlane, const rw::math::vpu::Vector3 &normal, CustomCollisionInfo *collInfo_outArg);

    static bool Line_Line_Test(const rw::math::vpu::Vector3 &s1, const rw::math::vpu::Vector3 &u1, const rw::math::vpu::Vector3 &s2, const rw::math::vpu::Vector3 &u2, LineIntersectInfo &intersectInfo_outArg);
};

/// Result of CustomCollision::Line_Line_Test: whether the lines are parallel or skew, and the distance along
/// each line to its closest point.
struct LineIntersectInfo
{
    enum eIntersectInfo
    {
        eIntersectInfo_Parallel = 0,
        eIntersectInfo_Skew = 1,
        eIntersectInfo_INVALID = 2,
    };

    LineIntersectInfo::eIntersectInfo info;
    rw::math::vpu::VecFloat distance1;
    rw::math::vpu::VecFloat distance2;

    // 0x82B27500
    LineIntersectInfo()
    : info(eIntersectInfo_INVALID),
      distance1(0.0f),
      distance2(0.0f)
    {
    }
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_COLLISION_CUSTOMCOLLISION_H

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::CustomCollision: the game's own segment/triangle, segment/plane, line/plane and line/line tests.

#include "customcollision.h"
#include "physics/privatephysdata.h"

namespace Sk8 {
namespace Physics {

/**
  \brief Intersects the segment from s to t with the triangle (p0, p1, p2), from either side.
  \param s, t             The segment's ends.
  \param p0, p1, p2       The triangle's corners.
  \param collInfo_outArg  Receives the intersection point (must not be 0 when the test hits).
  \return                 Whether the segment crosses the triangle.
*/
// 0x82D4A268
bool CustomCollision::LineSegment_Triangle_Test(const rw::math::vpu::Vector3 &s, const rw::math::vpu::Vector3 &t, const rw::math::vpu::Vector3 &p0, const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, CustomCollisionInfo *collInfo_outArg)
{
    const rw::math::vpu::Vector3 edge1 = p1 - p0;
    const rw::math::vpu::Vector3 edge2 = p2 - p0;
    const rw::math::vpu::Vector3 segment = t - s;

    const rw::math::vpu::Vector3 normal = rw::math::vpu::Cross(edge1, edge2);
    const float denom = -rw::math::vpu::Dot(segment, normal);
    if (denom != 0.0f)
    {
        // Where the segment crosses the triangle's plane, as a fraction of the segment.
        const rw::math::vpu::Vector3 toStart = s - p0;
        const float fraction = rw::math::vpu::Dot(toStart, normal) / denom;

        if (fraction >= 0.0f && fraction <= 1.0f)
        {
            // Barycentric coordinates of the crossing point (Ericson, Real-Time Collision Detection 5.3.6).
            const rw::math::vpu::Vector3 e = rw::math::vpu::Cross(toStart, segment);

            const float v = rw::math::vpu::Dot(edge2, e) / denom;
            const float w = rw::math::vpu::Dot(edge1, e) / -denom;
            if (v + w <= 1.0f && v >= 0.0f && w >= 0.0f)
            {
                // The segment crosses the triangle: report the crossing point.
                XCORE_ASSERT(collInfo_outArg != 0);
                collInfo_outArg->mCollisionPoint = s + segment * fraction;
                return true;
            }
        }
    }

    return false;
}

/**
  \brief Intersects the segment from s to t with the plane through pPlane with normal normal.

  The signed distances of the two ends from the plane (along the normal) are compared first: the same
  sign means the segment stays on one side. Otherwise the crossing point is s + (t - s) * fraction,
  where fraction is the start's distance over the segment's length along the normal.

  \param s, t             The segment's ends.
  \param pPlane           A point on the plane.
  \param normal           The plane's normal.
  \param collInfo_outArg  Receives the intersection point.
  \return                 False when both ends are on the same side of the plane or the segment is
                          (nearly) parallel to it.
*/
// 0x82D4A4E0
bool CustomCollision::LineSegment_Plane_Test(const rw::math::vpu::Vector3 &s, const rw::math::vpu::Vector3 &t, const rw::math::vpu::Vector3 &pPlane, const rw::math::vpu::Vector3 &normal, CustomCollisionInfo *collInfo_outArg)
{
    XCORE_ASSERT(collInfo_outArg != 0);

    const rw::math::vpu::Vector3 segment = t - s;
    const float denom = rw::math::vpu::Dot(normal, segment);
    const rw::math::vpu::VecFloat endSide = rw::math::vpu::Dot(normal, pPlane - t);
    const rw::math::vpu::VecFloat startSide = rw::math::vpu::Dot(normal, pPlane - s);
    if (startSide * endSide > 0.0f || fabsf(denom) < rw::math::SMALL_FLOAT)
        return false;

    // Fraction of the segment from s to the plane.
    const float fraction = rw::math::vpu::Dot(normal, pPlane - s) / denom;

    collInfo_outArg->mCollisionPoint = s + (t - s) * fraction;
    return true;
}

/**
  \brief Intersects the infinite line through s and t with the plane through pPlane with normal normal.

  Unlike LineSegment_Plane_Test the intersection may lie outside the segment from s to t: the point is
  s + (t - s) * fraction for any fraction, so s and t only give a point on the line and its
  direction.

  \param s, t             Two points on the line.
  \param pPlane           A point on the plane.
  \param normal           The plane's normal.
  \param collInfo_outArg  Receives the intersection point.
  \return                 False when the line is (nearly) parallel to the plane; collInfo_outArg is then
                          left unchanged.
*/
// 0x82D4A6A0
bool CustomCollision::Line_Plane_Test(const rw::math::vpu::Vector3 &s, const rw::math::vpu::Vector3 &t, const rw::math::vpu::Vector3 &pPlane, const rw::math::vpu::Vector3 &normal, CustomCollisionInfo *collInfo_outArg)
{
    XCORE_ASSERT(collInfo_outArg != 0);

    const rw::math::vpu::Vector3 direction = t - s;
    const float denom = rw::math::vpu::Dot(normal, direction);

    if (fabsf(denom) < rw::math::SMALL_FLOAT)
        return false;

    // The line meets the plane where (s + direction * fraction - pPlane) . normal = 0.
    const float fraction = rw::math::vpu::Dot(normal, pPlane - s) / denom;

    collInfo_outArg->mCollisionPoint = s + direction * fraction;
    return true;
}

/**
  \brief Finds the closest points of the lines s1 + a * u1 and s2 + b * u2.

  With n = u1 x u2 and d = s2 - s1, the closest points are at

      a = ((d x u2) . n) / |n|^2
      b = ((d x u1) . n) / |n|^2

  (the line between them is perpendicular to both lines). |n|^2 near zero means the lines are
  parallel; the distances are still written, from the reciprocal of that tiny value.

  \param s1, u1                A point on the first line and its direction.
  \param s2, u2                A point on the second line and its direction.
  \param intersectInfo_outArg  Receives eIntersectInfo_Parallel or eIntersectInfo_Skew and the
                               parameters a (distance1) and b (distance2) of the closest points.
  \return                      Whether the lines are skew (not parallel).
*/
// 0x82D4A7E0
bool CustomCollision::Line_Line_Test(const rw::math::vpu::Vector3 &s1, const rw::math::vpu::Vector3 &u1, const rw::math::vpu::Vector3 &s2, const rw::math::vpu::Vector3 &u2, LineIntersectInfo &intersectInfo_outArg)
{
    const rw::math::vpu::VectorIntrinsic parallelEpsilonVector = { 1.0e-9f, 1.0e-9f, 1.0e-9f, 1.0e-9f };
    const rw::math::vpu::VecFloat parallelEpsilon(parallelEpsilonVector);

    const rw::math::vpu::Vector3 delta = s2 - s1;
    const rw::math::vpu::Vector3 n = rw::math::vpu::Cross(u1, u2);
    const rw::math::vpu::VecFloat x = n[0], y = n[1], z = n[2];
    const rw::math::vpu::VecFloat nMagnitudeSquared = x * x + y * y + z * z;
    const rw::math::vpu::VecFloat nMagnitudeSquaredRecip = rw::math::vpu::Reciprocal(nMagnitudeSquared);

    intersectInfo_outArg.distance1 = rw::math::vpu::Dot(rw::math::vpu::Cross(delta, u2), n) * nMagnitudeSquaredRecip;
    intersectInfo_outArg.distance2 = rw::math::vpu::Dot(rw::math::vpu::Cross(delta, u1), n) * nMagnitudeSquaredRecip;
    intersectInfo_outArg.info = (float)(nMagnitudeSquared - parallelEpsilon) < 0.0f ? LineIntersectInfo::eIntersectInfo_Parallel : LineIntersectInfo::eIntersectInfo_Skew;
    return intersectInfo_outArg.info != LineIntersectInfo::eIntersectInfo_Parallel;
}

} // namespace Physics
} // namespace Sk8

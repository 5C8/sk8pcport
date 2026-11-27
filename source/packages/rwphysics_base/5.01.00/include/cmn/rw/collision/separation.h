// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Separating axis helpers of the primitive pair query: the separation of two primitives along a
/// direction, the triangle fix-up and the best separating direction for some primitive pairs.
///
/// RenderWare Physics 5.01 (no reference source covers this header). Parameter names are the PDB's.

#ifndef RW_COLLISION_SEPARATION_H
#define RW_COLLISION_SEPARATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "volume.h"
#include "featureintersection.h"

namespace rw {
namespace collision {

struct rwc_FeatureIntersectionPrism;

unsigned int FixUpTriangleResult(const GPTriangle &triangle, rw::math::vpu::Vector3 &resNormal, bool rev, rwc_FeatureIntersectionPrism &fip, float edgeCosBendNormalThreshold, float convexityEpsilon, FixupReason *reason, float *edgeCosOut, float *dotOut);

float FindBestSeparatingDir(rw::math::vpu::Vector3 &bestSepDir, const GPInstance &gp1, const GPInstance &gp2);

/**
  \brief Computes the separation of two primitives along a direction: the larger of the two gaps
  between their projected intervals (negative when the intervals overlap).
  \param dir     The direction to project on.
  \param gp1     The first primitive.
  \param gp2     The second primitive.
  \param result  Receives the separation.
  \return        True where the larger gap is the one with gp1 on the positive side of gp2.
*/
// 0x82D06178
inline rw::math::vpu::MaskScalar ComputeSeparation(const rw::math::vpu::Vector3 &dir, const GPInstance &gp1, const GPInstance &gp2, rw::math::vpu::VecFloat &result)
{
    Interval interval1;
    Interval interval2;
    gp1.GetInterval(dir, interval1);
    gp2.GetInterval(dir, interval2);

    rw::math::vpu::VecFloat sep1 = interval1.min - interval2.max;
    rw::math::vpu::VecFloat sep2 = interval2.min - interval1.max;
    rw::math::vpu::MaskScalar sep1Larger = rw::math::vpu::CompGreaterThan(sep1, sep2);
    result = rw::math::vpu::Select(sep1Larger, sep1, sep2);
    return sep1Larger;
}

/**
  \brief Best separating direction of a box and a triangle: the triangle-box direction with the
  primitives swapped, negated.
  \param bestSepDir  Receives the direction, pointing from gp1 to gp2.
  \param gp1         The box.
  \param gp2         The triangle.
  \return            The separation along bestSepDir.
*/
// 0x834168A0
inline rw::math::vpu::VecFloat FindBestSeparatingDirectionBoxTri(rw::math::vpu::Vector3 &bestSepDir, const GPInstance &gp1, const GPInstance &gp2)
{
    rw::math::vpu::VecFloat separation = FindBestSeparatingDirectionTriBox(bestSepDir, gp2, gp1);
    bestSepDir = -bestSepDir;
    return separation;
}

/**
  \brief Best separating direction of two spheres: the unit direction between their centres.
  \param bestSepDir  Receives the unit direction from the centre of gp1 to the centre of gp2.
  \param gp1         The first sphere.
  \param gp2         The second sphere.
  \return            The distance between the centres (0 when they coincide).
*/
// 0x83416900
inline rw::math::vpu::VecFloat FindBestSeparatingDirectionSphSph(rw::math::vpu::Vector3 &bestSepDir, const GPInstance &gp1, const GPInstance &gp2)
{
    return rw::math::vpu::NormalizeReturnMagnitude(gp2.Pos() - gp1.Pos(), bestSepDir);
}

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_SEPARATION_H

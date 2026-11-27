// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The best separating direction of a cylinder and another primitive for the primitive pair query:
/// candidate directions from the cylinder's axis and rims against the other primitive's faces,
/// edges and rims (rim to edge and rim to rim searches), and the candidate with the largest
/// separation of the two primitives.
///
/// RenderWare Physics 5.01. The rim searches follow the later eacollision_features
/// rimseparation.cpp (RimToEdge, RimToRim, ProjectOntoRim, ObjectiveFunction, NormalSeparation),
/// in this version's simpler form. Each function's opening brace is on its line in the original
/// source.

#include "rw/collision/cylinderquery.h"
#include "rw/collision/cylinder.h"
#include "rw/collision/volume.h"
#include "rw/collision/volumedata.h"
#include "rw/core/debug/debug.h"

namespace rw {
namespace collision {

using namespace rw::math::vpu;

/// The most separating direction candidates GetCandidates makes.
enum
{
    CANDIDATE_MAXCOUNT = 16
};










static VecFloat VEC_SMALL_FLOAT(2e-7f);
static VecFloat VEC_MIN_FLOAT(rw::math::MIN_FLOAT);
static VecFloat VEC_BIG_FLOAT(1e10f);





































/**
  \brief Adds the separating direction candidate of an infinite line (the cylinder axis) and an
         edge: their common perpendicular, or, when the nearest point of the edge's line lies
         beyond the edge, the perpendicular from the line to the nearer edge end.
  \param lineBase       A point on the line.
  \param lineDir        The direction of the line (unit length).
  \param edgeBase       The point on the edge's line the edge positions are measured from.
  \param edgeDir        The direction of the edge (unit length).
  \param edgeMiddle     The position of the edge's middle along edgeDir from edgeBase.
  \param edgeHalfLen    Half the length of the edge.
  \param candidateList  The candidate directions.
  \param nextCandidate  The number of candidates; incremented.
*/
// 0x8342A2D0
static void AddLineToEdgeCandidate(const Vector3 &lineBase, const Vector3 &lineDir, const Vector3 &edgeBase,
                                   const Vector3 &edgeDir, float edgeMiddle, float edgeHalfLen,
                                   Vector3 *candidateList, unsigned int &nextCandidate)
{
    Vector3 &candidate = candidateList[nextCandidate++];

    candidate = Cross(lineDir, edgeDir);
    VecFloat lenSq = MagnitudeSquared(candidate);
    if (lenSq < MIN_FLOAT)
    {
        // The edge is parallel to the line: the perpendicular from the line to the edge.
        Vector3 offset = lineBase - edgeBase;
        candidate = Cross(Cross(lineDir, offset), lineDir);
        lenSq = MagnitudeSquared(candidate);
        if (lenSq < MIN_FLOAT)
        {
            // The edge lies on the line.
            candidate = lineDir;
        }
        else
        {
            candidate *= InvSqrt(lenSq);
        }
    }
    else
    {
        // The position along the edge of the point nearest to the line, relative to the edge's middle.
        Vector3 planeNormal = Cross(lineDir, candidate);
        VecFloat edgeParam = Dot(planeNormal, lineBase - edgeBase) / Dot(planeNormal, edgeDir) - edgeMiddle;
        if (edgeParam > edgeHalfLen)
        {
            Vector3 edgeEnd = edgeBase + edgeDir * (edgeMiddle + edgeHalfLen);
            candidate = Cross(lineDir, Cross(edgeEnd, lineDir));
            candidate *= InvSqrt(MagnitudeSquared(candidate));
        }
        else if (edgeParam < -edgeHalfLen)
        {
            Vector3 edgeEnd = edgeBase + edgeDir * (edgeMiddle - edgeHalfLen);
            candidate = Cross(lineDir, Cross(edgeEnd, lineDir));
            candidate *= InvSqrt(MagnitudeSquared(candidate));
        }
        else
        {
            candidate *= InvSqrt(lenSq);
        }
    }
}









/**
  \brief Swaps two values.
*/
// 0x8342A950: Swap<rw::math::vpu::Vector3>
// 0x8342A968: Swap<rw::math::vpu::VecFloat>
template <typename T>
inline void Swap(T &a, T &b)
{
    T temp;
    temp = a;
    a = b;
    b = temp;
}






/**
  \brief Projects a point onto a rim (the circle at the edge of a disk).
  \param p       The point, relative to the center of the rim.
  \param center  The center of the rim.
  \param normal  The normal of the rim's disk (unit length).
  \param radius  The radius of the rim.
  \return        The point of the rim nearest to the point.
*/
// 0x8342A690
Vector3 ProjectOntoRim(const Vector3 &p, const Vector3 &center, const Vector3 &normal, const VecFloat &radius)
{
    Vector3 v = p - normal * Dot(p, normal);
    VecFloat len = MagnitudeSquared(v);
    v *= InvSqrtFast(len);
    // As the binary has it: the direction is scaled by the reciprocal length a second time unless
    // the point is on the rim's axis.
    v = Select(CompLessThan(len, VEC_MIN_FLOAT), v, v * InvSqrtFast(len));
    return center + v * radius;
}




/**
  \brief The objective function of the rim to rim search: zero when p1 is the point of rim 1
         nearest to p0.
  \param p0       The point of rim 0 nearest to p1.
  \param p1       A point of rim 1.
  \param center1  The center of rim 1.
  \param normal1  The normal of rim 1.
  \return         The signed distance of p0 from the plane through p1, center1 and normal1.
*/
// 0x8342A718
VecFloat ObjectiveFunction(const Vector3 &p0, const Vector3 &p1, const Vector3 &center1, const Vector3 &normal1)
{
    return Dot(p1 - center1, Cross(normal1, p0 - center1));
}







/**
  \brief The separating direction of two points found by the rim searches.
  \param low0        The point on the rim.
  \param low1        The point on the other feature.
  \param center      The center of the rim (used when the points coincide).
  \param normal      The normal of the rim (used when the points coincide).
  \param crossDir    A direction in the plane of the other feature (used when the points coincide).
  \param debugColor  The color of the debug line (no debug drawing in this build).
  \return            The unit direction from low0 to low1.
*/
// 0x8342A750
Vector3 NormalSeparation(const Vector3 &low0, const Vector3 &low1, const Vector3 &center, const Vector3 &normal,
                         const Vector3 &crossDir, int debugColor)
{
    Vector3 sepdir = low1 - low0;
    VecFloat len = MagnitudeSquared(sepdir);
    Vector3 sepdir2 = Cross(Cross(low0 - center, normal), crossDir);
    VecFloat len2 = MagnitudeSquared(sepdir2);
    return Select(CompLessThan(len, VEC_MIN_FLOAT), sepdir2 * InvSqrtFast(len2), sepdir * InvSqrtFast(len));
}























/**
  \brief The separating direction candidate of a rim and an edge: the direction of the shortest
         segment between them, found by a search between the edge's ends (a blend of bisection
         and the method of false position).
  \param center     The center of the rim.
  \param normal     The normal of the rim (unit length).
  \param radius     The radius of the rim.
  \param edgeStart  One end of the edge.
  \param edgeEnd    The other end of the edge.
  \return           The separating direction.
*/
// 0x8342A980
Vector3 RimToEdge(const Vector3 &center, const Vector3 &normal, const VecFloat &radius, const Vector3 &edgeStart,
                  const Vector3 &edgeEnd)
{
    Vector3 dir = edgeEnd - edgeStart;

    Vector3 low0, hi0;    // points on the rim
    Vector3 low1, hi1;    // points on the edge

    hi1 = edgeStart;
    low1 = edgeEnd;

    // Project the ends onto the rim and evaluate the objective function there.
    hi0 = ProjectOntoRim(hi1 - center, center, normal, radius);
    VecFloat hiFn = Dot(hi0 - hi1, dir);
    low0 = ProjectOntoRim(low1 - center, center, normal, radius);
    VecFloat lowFn = Dot(low0 - low1, dir);

    if (lowFn > hiFn)
    {
        Swap(hi0, low0);
        Swap(hi1, low1);
        Swap(hiFn, lowFn);
    }

    // Search between low1 and hi1: bisection first, linear interpolation later (beta).
    VecFloat beta = GetVecFloat_One();
    for (unsigned int i = 0; i < 10; ++i)
    {
        VecFloat alpha = hiFn / (hiFn - lowFn);
        alpha = (alpha + beta * GetVecFloat_Half()) / (beta + GetVecFloat_One());
        Vector3 mid1 = low1 * alpha + hi1 * (GetVecFloat_One() - alpha);

        Vector3 mid0 = ProjectOntoRim(mid1 - center, center, normal, radius);
        VecFloat midFn = Dot(mid0 - mid1, dir);

        // Keep the root bracketed.
        MaskScalar midFnNegative = CompLessThan(midFn, GetVecFloat_Zero());
        low1 = Select(midFnNegative, mid1, low1);
        low0 = Select(midFnNegative, mid0, low0);
        lowFn = Select(midFnNegative, midFn, lowFn);
        hi1 = Select(midFnNegative, hi1, mid1);
        hi0 = Select(midFnNegative, hi0, mid0);
        hiFn = Select(midFnNegative, hiFn, midFn);

        beta *= GetVecFloat_Half();
    }

    if (-lowFn < hiFn)
    {
        return NormalSeparation(low0, low1, center, normal, dir, 3);
    }
    else
    {
        return NormalSeparation(hi0, hi1, center, normal, dir, 3);
    }
}



























































































/**
  \brief The separating direction candidate of two rims: the direction of the shortest segment
         between them, found by a search on rim 1 (a blend of bisection and the method of false
         position).
  \param center0  The center of rim 0.
  \param normal0  The normal of rim 0 (unit length).
  \param radius0  The radius of rim 0.
  \param center1  The center of rim 1.
  \param normal1  The normal of rim 1 (unit length).
  \param radius1  The radius of rim 1.
  \param lineDir  The direction of the line where the rims' planes meet, normal0 x normal1 (unit
                  length).
  \param sepdir   Receives the separating direction (its sign is not defined).
  \return         false when the candidate is not needed: a point of either rim lies inside the
                  other, or no root is bracketed.
*/
// 0x8342ACA0
bool RimToRim(const Vector3 &center0, const Vector3 &normal0, const VecFloat &radius0, const Vector3 &center1,
              const Vector3 &normal1, const VecFloat &radius1, const Vector3 &lineDir, Vector3 &sepdir)
{
    VecFloat len, epsilon;

    // A scale dependent epsilon for "nearly zero" distances.
    epsilon = Min(radius0, radius1) * 1e-7f;

    if (epsilon < MIN_FLOAT)
    {
        return false;
    }

    Vector3 low0, low1;

    // The lowest point of rim 1 with respect to the face of rim 0, and the other way round.
    low1 = center1 + Cross(lineDir, normal1) * radius1;
    low0 = center0 - Cross(lineDir, normal0) * radius0;

    // low0 inside rim 1
    if (MagnitudeSquared(Cross(normal1, Cross(low0 - center1, normal1))) < radius1 * radius1)
    {
        return false;
    }

    // low1 inside rim 0
    if (MagnitudeSquared(Cross(normal0, Cross(low1 - center0, normal0))) < radius0 * radius0)
    {
        return false;
    }

    VecFloat skew = Dot(center0 - center1, lineDir);

    // The centers are nearly across the line from each other.
    if (Abs(skew) < epsilon)
    {
        low0 = ProjectOntoRim(low1 - center0, center0, normal0, radius0);
        low1 = ProjectOntoRim(low0 - center1, center1, normal1, radius1);

        sepdir = low1 - low0;
        len = MagnitudeSquared(sepdir);
        if (len > MIN_FLOAT)
        {
            sepdir *= InvSqrt(len);
        }
        else
        {
            sepdir = Normalize(Cross(normal0 + normal1, lineDir));
        }
        return true;
    }

    // The other end of the bracket that encloses the root.
    Vector3 hi0 = center0;
    Vector3 hi1;

    VecFloat sumrad = radius0 + radius1;
    len = MagnitudeSquared(center0 - center1);

    if (len < sumrad * sumrad && len > MIN_FLOAT)
    {
        VecFloat d, p;

        d = Sqrt(len);                 // distance between the centers
        p = (d + sumrad) * 0.5f;       // semi-perimeter of the triangle (d, r0, r1)
        // the height of the triangle is 2 * area / base
        len = 2.0f * Sqrt(p * (p - d) * (p - radius0) * (p - radius1)) / d;

        hi0 += (low0 - center0) * (len / radius0);
    }

    hi1 = ProjectOntoRim(hi0 - center1, center1, normal1, radius1);

    // Recalculate low0 from low1, and hi0 from hi1, by projecting onto rim 0.
    low0 = ProjectOntoRim(low1 - center0, center0, normal0, radius0);
    hi0 = ProjectOntoRim(hi1 - center0, center0, normal0, radius0);

    VecFloat lowFn = ObjectiveFunction(low0, low1, center1, normal1);
    VecFloat hiFn = ObjectiveFunction(hi0, hi1, center1, normal1);

    // low and hi must have different signs
    if (lowFn * hiFn > 0.0f)
    {
        // Try the root in the next quadrant (low1 reversed), else give up.
        low1 = center1 + center1 - low1;
        low0 = ProjectOntoRim(low1 - center0, center0, normal0, radius0);
        lowFn = ObjectiveFunction(low0, low1, center1, normal1);

        if (lowFn * hiFn > 0.0f)
        {
            return false;
        }
    }

    if (lowFn > hiFn)
    {
        Swap(hi0, low0);
        Swap(hi1, low1);
        Swap(hiFn, lowFn);
    }

    const unsigned int MAX_LOOP = 10;
    VecFloat beta = 1.0f;
    unsigned int i;

    for (i = 0; ; ++i, beta *= 0.5f)
    {
        if (-lowFn < hiFn)
        {
            if (lowFn > -epsilon || i == MAX_LOOP)
            {
                sepdir = NormalSeparation(low0, low1, center0, normal0, Cross(low1 - center1, normal1), 3);
                break;
            }
        }
        else
        {
            if (hiFn < epsilon || i == MAX_LOOP)
            {
                sepdir = NormalSeparation(hi0, hi1, center0, normal0, Cross(hi1 - center1, normal1), 3);
                break;
            }
        }

        VecFloat alpha = hiFn / (hiFn - lowFn);
        alpha = (alpha + beta * 0.5f) / (beta + 1.f);
        Vector3 mid1 = low1 * alpha + hi1 * (1.f - alpha);
        mid1 = center1 + Normalize(mid1 - center1) * radius1;

        Vector3 mid0 = ProjectOntoRim(mid1 - center0, center0, normal0, radius0);
        VecFloat midFn = ObjectiveFunction(mid0, mid1, center1, normal1);

        if (midFn < 0.0f)
        {
            low1 = mid1;
            low0 = mid0;
            lowFn = midFn;
        }
        else
        {
            hi1 = mid1;
            hi0 = mid0;
            hiFn = midFn;
        }
    }

    return true;
}






































































/**
  \brief Adds the separating direction candidate of a rim and an edge.
  \param center         The center of the rim.
  \param normal         The normal of the rim.
  \param radius         The radius of the rim.
  \param base           The point on the edge's line the edge positions are measured from.
  \param dir            The direction of the edge.
  \param edgeMiddle     The position of the edge's middle along dir from base.
  \param edgeHalfLen    Half the length of the edge.
  \param candidateList  The candidate directions.
  \param nextCandidate  The number of candidates; incremented.
*/
// 0x8342B6A0
void AddRimToEdgeCandidate(const Vector3 &center, const Vector3 &normal, const VecFloat &radius, const Vector3 &base,
                           const Vector3 &dir, float edgeMiddle, float edgeHalfLen, Vector3 *candidateList,
                           unsigned int &nextCandidate)
{
    Vector3 edgeStart = base + dir * (edgeMiddle + edgeHalfLen);
    Vector3 edgeEnd = base + dir * (edgeMiddle - edgeHalfLen);
    candidateList[nextCandidate++] = RimToEdge(center, normal, radius, edgeStart, edgeEnd);
}











/**
  \brief Adds the separating direction candidates of the rims of two cylinders: each end rim of
         one against each end rim of the other.
  \param gpCylinder     The first cylinder.
  \param gpCylinder2    The second cylinder.
  \param candidateList  The candidate directions.
  \param nextCandidate  The number of candidates; incremented for each candidate found.
*/
// 0x8342B760
void AddRimToRimCandidates(const GPCylinder &gpCylinder, const GPCylinder &gpCylinder2, Vector3 *candidateList,
                           unsigned int &nextCandidate)
{
    Vector3 lineDir = Cross(gpCylinder.Axis(), gpCylinder2.Axis());
    VecFloat lenSq = MagnitudeSquared(lineDir);
    if (lenSq > MIN_FLOAT)
    {
        lineDir *= InvSqrt(lenSq);

        VecFloat rad1 = gpCylinder.Radius();
        VecFloat rad2 = gpCylinder2.Radius();
        VecFloat halfHeight1 = gpCylinder.HalfHeight();
        VecFloat halfHeight2 = gpCylinder2.HalfHeight();
        Vector3 axis1 = gpCylinder.Axis();
        Vector3 axis2 = gpCylinder2.Axis();

        if (RimToRim(gpCylinder.Center() + axis1 * halfHeight1, axis1, rad1,
                     gpCylinder2.Center() + axis2 * halfHeight2, axis2, rad2, lineDir, candidateList[nextCandidate]))
        {
            ++nextCandidate;
        }
        if (RimToRim(gpCylinder.Center() - axis1 * halfHeight1, -axis1, rad1,
                     gpCylinder2.Center() + axis2 * halfHeight2, axis2, rad2, -lineDir, candidateList[nextCandidate]))
        {
            ++nextCandidate;
        }
        if (RimToRim(gpCylinder.Center() + axis1 * halfHeight1, axis1, rad1,
                     gpCylinder2.Center() - axis2 * halfHeight2, -axis2, rad2, -lineDir, candidateList[nextCandidate]))
        {
            ++nextCandidate;
        }
        if (RimToRim(gpCylinder.Center() - axis1 * halfHeight1, -axis1, rad1,
                     gpCylinder2.Center() - axis2 * halfHeight2, -axis2, rad2, lineDir, candidateList[nextCandidate]))
        {
            ++nextCandidate;
        }
    }
}

















/**
  \brief Collects the separating direction candidates of a cylinder and another primitive: the
         cylinder axis, the other's face normals, and the directions between the cylinder's rims
         or axis and the other's edges or rims.
  \param candidate   Receives the candidate directions (at most CANDIDATE_MAXCOUNT).
  \param gpCylinder  The cylinder.
  \param gpOther     The other primitive.
  \return            The number of candidates.
*/
// 0x8342BB08
static unsigned int GetCandidates(Vector3 *candidate, const GPCylinder &gpCylinder, const GPInstance &gpOther)
{
    unsigned int n = 0;

#line 765
    rwASSERT(gpCylinder.Type() == GPInstance::CYLINDER);

    candidate[n++] = gpCylinder.Axis();
    for (int i = 0; i < gpOther.mNumFaceNormals; ++i)
    {
        candidate[n++] = gpOther.FaceNormal(i);
    }

    if (gpOther.Type() == GPInstance::SPHERE)
    {
        // The direction from the axis to the sphere's center, perpendicular to the axis.
        Vector3 axis = gpCylinder.Axis();
        Vector3 perp = Cross(axis, gpOther.Pos() - gpCylinder.Pos());
        VecFloat lenSq = MagnitudeSquared(perp);
        if (lenSq < MIN_FLOAT)
        {
            // The center is on the axis: any direction perpendicular to it.
            const Vector3 axes[3] = { GetVector3_XAxis(), GetVector3_YAxis(), GetVector3_ZAxis() };
            perp = Cross(gpCylinder.Axis(), axes[gpCylinder.Axis().GetX() > 0.5f]);
            lenSq = MagnitudeSquared(perp);
        }
        perp *= InvSqrt(lenSq);
        candidate[n++] = Cross(gpCylinder.Axis(), perp);
    }

    if (gpOther.Type() == GPInstance::CYLINDER)
    {
        const GPCylinder &gpCylinder2 = static_cast<const GPCylinder &>(gpOther);
        Vector3 axis = gpCylinder2.Axis();
        VecFloat radius = gpCylinder2.Radius();
        Vector3 center = gpCylinder2.Center() + axis * gpCylinder2.HalfHeight();
        AddRimToEdgeCandidate(center, axis, radius, gpCylinder.Center(), gpCylinder.Axis(), 0.0f,
                              gpCylinder.HalfHeight(), candidate, n);
        center = gpCylinder2.Center() - axis * gpCylinder2.HalfHeight();
        AddRimToEdgeCandidate(center, axis, radius, gpCylinder.Center(), gpCylinder.Axis(), 0.0f,
                              gpCylinder.HalfHeight(), candidate, n);
        AddRimToRimCandidates(gpCylinder, gpCylinder2, candidate, n);
    }

    Vector3 axis = gpCylinder.Axis();
    VecFloat radius = gpCylinder.Radius();
    Vector3 center = gpCylinder.Center() + axis * gpCylinder.HalfHeight();

    if (gpOther.mNumEdgeDirections == 1)
    {
        // Capsule (or cylinder) segment: both rims and the axis against the segment.
        float hh = gpOther.mDimensions.GetComponent(0);
        AddRimToEdgeCandidate(center, axis, radius, gpOther.Pos(), gpOther.EdgeDirection(0), 0.0f, hh, candidate, n);
        center = gpCylinder.Center() - axis * gpCylinder.HalfHeight();
        AddRimToEdgeCandidate(center, -axis, radius, gpOther.Pos(), gpOther.EdgeDirection(0), 0.0f, hh, candidate, n);
        AddLineToEdgeCandidate(gpCylinder.Center(), axis, gpOther.Pos(), gpOther.EdgeDirection(0), 0.0f, hh, candidate, n);
    }
    else if (gpOther.Type() == GPInstance::BOX)
    {
        // Each rim against the three box edges at the corner nearest to the rim's center, and the
        // axis against the edges at the three corners nearest to the axis direction.
        Vector3 offset = center - gpOther.Pos();
        VecFloat h0 = gpOther.mDimensions.GetComponent(0);
        if (Dot(offset, gpOther.EdgeDirection(0)) < 0.0f)
        {
            h0 = -h0;
        }
        VecFloat h1 = gpOther.mDimensions.GetComponent(1);
        if (Dot(offset, gpOther.EdgeDirection(1)) < 0.0f)
        {
            h1 = -h1;
        }
        VecFloat h2 = gpOther.mDimensions.GetComponent(2);
        if (Dot(offset, gpOther.EdgeDirection(2)) < 0.0f)
        {
            h2 = -h2;
        }
        Vector3 corner = gpOther.EdgeDirection(0) * h0 + gpOther.EdgeDirection(1) * h1 + gpOther.EdgeDirection(2) * h2 + gpOther.Pos();
        AddRimToEdgeCandidate(center, axis, radius, corner, gpOther.EdgeDirection(0), -h0, gpOther.mDimensions.GetX(), candidate, n);
        AddRimToEdgeCandidate(center, axis, radius, corner, gpOther.EdgeDirection(1), -h1, gpOther.mDimensions.GetY(), candidate, n);
        AddRimToEdgeCandidate(center, axis, radius, corner, gpOther.EdgeDirection(2), -h2, gpOther.mDimensions.GetZ(), candidate, n);

        center = gpCylinder.Center() - axis * gpCylinder.HalfHeight();
        offset = center - gpOther.Pos();
        h0 = gpOther.mDimensions.GetComponent(0);
        if (Dot(offset, gpOther.EdgeDirection(0)) < 0.0f)
        {
            h0 = -h0;
        }
        h1 = gpOther.mDimensions.GetComponent(1);
        if (Dot(offset, gpOther.EdgeDirection(1)) < 0.0f)
        {
            h1 = -h1;
        }
        h2 = gpOther.mDimensions.GetComponent(2);
        if (Dot(offset, gpOther.EdgeDirection(2)) < 0.0f)
        {
            h2 = -h2;
        }
        corner = gpOther.EdgeDirection(0) * h0 + gpOther.EdgeDirection(1) * h1 + gpOther.EdgeDirection(2) * h2 + gpOther.Pos();
        AddRimToEdgeCandidate(center, axis, radius, corner, gpOther.EdgeDirection(0), -h0, gpOther.mDimensions.GetX(), candidate, n);
        AddRimToEdgeCandidate(center, axis, radius, corner, gpOther.EdgeDirection(1), -h1, gpOther.mDimensions.GetY(), candidate, n);
        AddRimToEdgeCandidate(center, axis, radius, corner, gpOther.EdgeDirection(2), -h2, gpOther.mDimensions.GetZ(), candidate, n);

        // The axis against the edges at the three corners next to the corner furthest along it.
        h0 = gpOther.mDimensions.GetComponent(0);
        if (Dot(axis, gpOther.EdgeDirection(0)) < 0.0f)
        {
            h0 = -h0;
        }
        h1 = gpOther.mDimensions.GetComponent(1);
        if (Dot(axis, gpOther.EdgeDirection(1)) < 0.0f)
        {
            h1 = -h1;
        }
        h2 = gpOther.mDimensions.GetComponent(2);
        if (Dot(axis, gpOther.EdgeDirection(2)) < 0.0f)
        {
            h2 = -h2;
        }
        corner = gpOther.EdgeDirection(0) * -h0 + gpOther.EdgeDirection(1) * h1 + gpOther.EdgeDirection(2) * h2 + gpOther.Pos();
        AddLineToEdgeCandidate(gpCylinder.Center(), axis, corner, gpOther.EdgeDirection(1), -h1, gpOther.mDimensions.GetY(), candidate, n);
        AddLineToEdgeCandidate(gpCylinder.Center(), axis, corner, gpOther.EdgeDirection(2), -h2, gpOther.mDimensions.GetZ(), candidate, n);
        corner = gpOther.EdgeDirection(0) * h0 - gpOther.EdgeDirection(1) * h1 + gpOther.EdgeDirection(2) * h2 + gpOther.Pos();
        AddLineToEdgeCandidate(gpCylinder.Center(), axis, corner, gpOther.EdgeDirection(2), -h2, gpOther.mDimensions.GetZ(), candidate, n);
        AddLineToEdgeCandidate(gpCylinder.Center(), axis, corner, gpOther.EdgeDirection(0), -h0, gpOther.mDimensions.GetX(), candidate, n);
        corner = gpOther.EdgeDirection(0) * h0 + gpOther.EdgeDirection(1) * h1 - gpOther.EdgeDirection(2) * h2 + gpOther.Pos();
        AddLineToEdgeCandidate(gpCylinder.Center(), axis, corner, gpOther.EdgeDirection(0), -h0, gpOther.mDimensions.GetX(), candidate, n);
        AddLineToEdgeCandidate(gpCylinder.Center(), axis, corner, gpOther.EdgeDirection(1), -h1, gpOther.mDimensions.GetY(), candidate, n);
    }
    else if (gpOther.Type() == GPInstance::TRIANGLE)
    {
        // Each rim against the three triangle edges, and the axis against them.
        const GPTriangle &gpTriangle = static_cast<const GPTriangle &>(gpOther);
        candidate[n++] = RimToEdge(center, axis, radius, gpTriangle.Vertex0(), gpTriangle.Vertex1());
        candidate[n++] = RimToEdge(center, axis, radius, gpTriangle.Vertex1(), gpTriangle.Vertex2());
        candidate[n++] = RimToEdge(center, axis, radius, gpTriangle.Vertex2(), gpTriangle.Vertex0());
        center = gpCylinder.Center() - axis * gpCylinder.HalfHeight();
        candidate[n++] = RimToEdge(center, axis, radius, gpTriangle.Vertex0(), gpTriangle.Vertex1());
        candidate[n++] = RimToEdge(center, axis, radius, gpTriangle.Vertex1(), gpTriangle.Vertex2());
        candidate[n++] = RimToEdge(center, axis, radius, gpTriangle.Vertex2(), gpTriangle.Vertex0());
        AddLineToEdgeCandidate(gpCylinder.Center(), axis, gpTriangle.Vertex0(), gpTriangle.EdgeDirection(0),
                               gpTriangle.EdgeLength(0) * 0.5f, gpTriangle.EdgeLength(0) * 0.5f, candidate, n);
        AddLineToEdgeCandidate(gpCylinder.Center(), axis, gpTriangle.Vertex1(), gpTriangle.EdgeDirection(1),
                               gpTriangle.EdgeLength(1) * 0.5f, gpTriangle.EdgeLength(1) * 0.5f, candidate, n);
        AddLineToEdgeCandidate(gpCylinder.Center(), axis, gpTriangle.Vertex2(), gpTriangle.EdgeDirection(2),
                               gpTriangle.EdgeLength(2) * 0.5f, gpTriangle.EdgeLength(2) * 0.5f, candidate, n);
    }

    return n;
}


















































/**
  \brief Chooses the candidate direction with the largest separation of the two primitives.
  \param bestSepDir     Receives the best direction, pointing from the cylinder to the other.
  \param candidate      The candidate directions.
  \param numCandidate   The number of candidates.
  \param gpCylinder     The cylinder.
  \param gpOther        The other primitive.
  \return               The separation along the best direction.
*/
// 0x8342A808
static VecFloat ChooseBestCandidate(Vector3 &bestSepDir, Vector3 *candidate, unsigned int numCandidate,
                                    const GPCylinder &gpCylinder, const GPInstance &gpOther)
{
    Interval intervals1[CANDIDATE_MAXCOUNT];
    Interval intervals2[CANDIDATE_MAXCOUNT];
    VecFloat bestSep = 0.0f;
    Vector3 *best = NULL;
    unsigned int reverse = 0;

    gpCylinder.GetIntervals(candidate, numCandidate, intervals1);
    gpOther.GetIntervals(candidate, numCandidate, intervals2);

    for (unsigned int i = 0; i < numCandidate; ++i)
    {
        unsigned int rev = 0;
        VecFloat sep = intervals2[i].min - intervals1[i].max;
        VecFloat sep2 = intervals1[i].min - intervals2[i].max;
        if (sep2 > sep)
        {
            sep = sep2;
            rev = 1;
        }
        if (best == NULL || sep > bestSep)
        {
            bestSep = sep;
            reverse = rev;
            best = &candidate[i];
        }
    }

    if (reverse)
    {
        bestSepDir = -*best;
    }
    else
    {
        bestSepDir = *best;
    }
    return bestSep;
}



















/**
  \brief Finds the best separating direction of a cylinder and another primitive.
  \param bestSepDir  Receives the best separating direction.
  \param gpCylinder  The cylinder.
  \param gpOther     The other primitive.
  \return            The separation along the direction.
*/
// 0x8342CE28
VecFloat FindBestSepDirWithCylinder(Vector3 &bestSepDir, const GPCylinder &gpCylinder, const GPInstance &gpOther)
{
    Vector3 candidate[CANDIDATE_MAXCOUNT];
    unsigned int numCandidate = GetCandidates(candidate, gpCylinder, gpOther);
#line 1046
    rwASSERT(numCandidate <= CANDIDATE_MAXCOUNT);
    return ChooseBestCandidate(bestSepDir, candidate, numCandidate, gpCylinder, gpOther);
}

} // namespace collision
} // namespace rw

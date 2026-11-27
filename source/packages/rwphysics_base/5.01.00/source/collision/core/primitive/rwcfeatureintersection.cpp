// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Feature intersection: the contact points of a pair of primitive features (points, edges and
/// faces) found by the primitive pair query, each feature extruded along the separating direction
/// (a prism).

#include "rw/collision/featureintersection.h"
#include "rw/collision/triangle.h"
#include "rw/collision/volume.h"
#include "rw/collision/volumedata.h"
#include "rw/core/debug/debug.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/mask4.h"
#include "rw/math/vpu/maskscalar.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/detail/mask4_operation_inline.h"
#include "rw/math/vpu/detail/maskscalar_operation_inline.h"
#include "rw/math/vpu/detail/matrix44_operation_inline.h"

// krGPMinimumAllowedClippingAngle is defined in rw/collision/volumedata.h: the binary has it next to
// krGPFeatureSimplificationThreshold, before the literals of <new>.


/// The most edges of a face FindFaceFacePrism handles.
enum
{
    MAX_EDGES = 8
};

/// FindFaceFacePrism crossover flags: the vertex lies outside an edge plane of the other face.
enum
{
    kOutside1 = 0x40000000,     ///< A vertex of face 1, outside an edge plane of face 2.
    kOutside2 = 0x20000000      ///< A vertex of face 2, outside an edge plane of face 1.
};

namespace rw {
namespace collision {

using namespace rw::math::vpu;










































/**
  \brief Contact of two point features: their points.
  \return  The number of contact points (1).
*/
// 0x8341A448
unsigned int FindPointPointPrism(rwc_FeatureIntersectionPrism &res, Vector3 *ptsOn1, Vector3 *ptsOn2, Feature &pf1, Feature &pf2, const Vector3 & /*sepDir*/)
{
    res.m_numpts = 1;
    *ptsOn1 = pf1.pt;
    *ptsOn2 = pf2.pt;
    return 1;
}
















/**
  \brief Contact of an edge and a point feature: the point, and its nearest point on the edge; the
         edge feature's region becomes that of the clamped point (one less at the base, one more
         at the end).
  \return  The number of contact points (1).
*/
// 0x8341A470
unsigned int FindEdgePointPrism(rwc_FeatureIntersectionPrism &res, Vector3 *ptsOn1, Vector3 *ptsOn2, Feature &ef, Feature &pf, const Vector3 & /*sepDir*/)
{
    res.m_numpts = 1;
    *ptsOn1 = pf.pt;
    *ptsOn2 = pf.pt;
    ef.region = ef.region - ef.edges[0].constrain_point(*ptsOn1) + 2;
    return 1;
}















/**
  \brief The overlap of two intervals.
  \param overlap  Receives the larger minimum and the smaller maximum.
  \return         Whether the overlap is not empty (its maximum above its minimum).
*/
// 0x8341A4D8
unsigned int FindIntervalOverlap(Interval &overlap, const Interval &i1, const Interval &i2)
{
    overlap.min = (i1.min > i2.min) ? i1.min : i2.min;
    overlap.max = (i1.max < i2.max) ? i1.max : i2.max;
    return overlap.max > overlap.min;
}






/**
  \brief The point where a ray meets a plane.
  \return  rayBase + rayDir * t, t = (planeBase - rayBase).planeNormal / rayDir.planeNormal.
*/
// 0x8341A550
Vector3 IntersectRayWithPlane(const Vector3 &rayBase, const Vector3 &rayDir, const Vector3 &planeBase, const Vector3 &planeNormal)
{
    const VecFloat t = Reciprocal(Dot(rayDir, planeNormal)) * Dot(planeBase - rayBase, planeNormal);
    return rayBase + rayDir * t;
}








/**
  \brief Moves a point to its projection on a ray's line.
*/
// 0x8341A5A0
void ConstrainPointToRay(Vector3 &inputPoint, const Vector3 &rayBase, const Vector3 &rayDir)
{
    inputPoint = rayBase + rayDir * Dot(inputPoint - rayBase, rayDir);
}

















/**
  \brief Contact of two edge features. Skew edges touch at one point: the point of edge 1 where it
         crosses the plane through edge 2 and their common normal, constrained to both edges.
         Parallel edges touch along the overlap of their projections on the edge direction more
         perpendicular to the separating direction: two points on each edge; without overlap, the
         nearest end points.
  \return  1.
*/
// 0x8341A5C0
unsigned int FindEdgeEdgePrism(rwc_FeatureIntersectionPrism &res, Vector3 *ptsOn1, Vector3 *ptsOn2, Feature &ef1, Feature &ef2, const Vector3 &sepDir)
{
    Vector3 normal = Cross(ef1.edges[0].dir, ef2.edges[0].dir);
    const VecFloat normalLengthSq = MagnitudeSquared(normal);
    if (static_cast<float>(normalLengthSq) > rw::math::EPSILON)
    {
        normal *= InvSqrt(normalLengthSq);

        // Where edge 1 crosses the plane that contains edge 2 and the common normal.
        const Vector3 plane2 = Cross(normal, ef2.edges[0].dir);
        const float e1_plane2_rate = Dot(ef1.edges[0].dir, plane2);
        const float e1_plane2_dist = Dot(ef2.edges[0].base - ef1.edges[0].base, plane2);
#line 233
        rwASSERT(Abs(e1_plane2_rate) > rw::math::EPSILON);
        float t1 = e1_plane2_dist / e1_plane2_rate;
        if (t1 < 0.0f)
        {
            t1 = 0.0f;
        }
        if (t1 > ef1.edges[0].length)
        {
            t1 = ef1.edges[0].length;
        }

        res.m_numpts = 1;
        *ptsOn2 = ef1.edges[0].base + ef1.edges[0].dir * VecFloat(t1);
        ef2.region = ef2.region - ef2.edges[0].constrain_point(*ptsOn2) + 2;
        *ptsOn1 = *ptsOn2;
        ef1.region = ef1.region - ef1.edges[0].constrain_point(*ptsOn1) + 2;
        return 1;
    }

    // Parallel edges: project both on the edge direction more perpendicular to the separating
    // direction.
    Vector3 dir = ef2.edges[0].dir;
    if (Abs(static_cast<float>(Dot(sepDir, ef1.edges[0].dir))) < Abs(static_cast<float>(Dot(sepDir, dir))))
    {
        dir = ef1.edges[0].dir;
    }

    const float baseProj1 = Dot(dir, ef1.edges[0].base);
    const float endpointProj1 = Dot(dir, ef1.edges[0].endpoint());
    const float baseProj2 = Dot(dir, ef2.edges[0].base);
    const float endpointProj2 = Dot(dir, ef2.edges[0].endpoint());
    const Interval i1(baseProj1, endpointProj1);
    const Interval i2(baseProj2, endpointProj2);
    Interval overlap;
    if (FindIntervalOverlap(overlap, i1, i2))
    {
        // The ends of the overlap, moved along the separating direction onto the plane of each edge
        // that contains the separating direction's perpendicular, then onto the edges.
        const Vector3 n1 = Normalize(Cross(Cross(sepDir, ef1.edges[0].dir), ef1.edges[0].dir));
        const Vector3 n2 = Normalize(Cross(Cross(sepDir, ef2.edges[0].dir), ef2.edges[0].dir));
        const Vector3 overlapMin = dir * overlap.min;
        const Vector3 overlapMax = dir * overlap.max;
        ptsOn1[0] = IntersectRayWithPlane(overlapMin, sepDir, ef1.edges[0].base, n1);
        ptsOn1[1] = IntersectRayWithPlane(overlapMax, sepDir, ef1.edges[0].base, n1);
        ptsOn2[0] = IntersectRayWithPlane(overlapMin, sepDir, ef2.edges[0].base, n2);
        ptsOn2[1] = IntersectRayWithPlane(overlapMax, sepDir, ef2.edges[0].base, n2);
        ConstrainPointToRay(ptsOn1[0], ef1.edges[0].base, ef1.edges[0].dir);
        ConstrainPointToRay(ptsOn1[1], ef1.edges[0].base, ef1.edges[0].dir);
        ConstrainPointToRay(ptsOn2[0], ef2.edges[0].base, ef2.edges[0].dir);
        ConstrainPointToRay(ptsOn2[1], ef2.edges[0].base, ef2.edges[0].dir);
        res.m_numpts = 2;
        return 1;
    }

    // No overlap: the facing end points of the two edges.
    res.m_numpts = 1;
    if (i2.min > i1.min)
    {
        if (baseProj1 > endpointProj1)
        {
            *ptsOn1 = ef1.edges[0].base;
            ef1.region--;
        }
        else
        {
            *ptsOn1 = ef1.edges[0].endpoint();
            ef1.region++;
        }
        if (baseProj2 < endpointProj2)
        {
            *ptsOn2 = ef2.edges[0].base;
            ef2.region--;
            return 1;
        }
        else
        {
            *ptsOn2 = ef2.edges[0].endpoint();
            ef2.region++;
            return 1;
        }
    }
    else
    {
        if (baseProj1 < endpointProj1)
        {
            *ptsOn1 = ef1.edges[0].base;
            ef1.region--;
        }
        else
        {
            *ptsOn1 = ef1.edges[0].endpoint();
            ef1.region++;
        }
        if (baseProj2 > endpointProj2)
        {
            *ptsOn2 = ef2.edges[0].base;
            ef2.region--;
            return 1;
        }
        else
        {
            *ptsOn2 = ef2.edges[0].endpoint();
            ef2.region++;
            return 1;
        }
    }
}



















































/**
  \brief Contact of a face and a point feature: the point, and its projection along the separating
         direction onto the face plane, moved back inside the face across its most constraining
         edge (the edge plane the projection lies furthest outside of); the face feature's region
         then becomes that of the point on that edge.
  \return  The number of contact points (1).
*/
// 0x8341AD30
unsigned int FindFacePointPrism(rwc_FeatureIntersectionPrism &res, Vector3 *ptsOnF, Vector3 *ptsOnP, Feature &ff, Feature &pf, const Vector3 &sepDir)
{
    res.m_numpts = 1;
    int mce = -1;
    float mce_dp = 0.0f;
    Vector3 nearestOnF = pf.pt + sepDir * Dot(sepDir, ff.edges[0].base - pf.pt);
    for (int i = 0; i < ff.numedges; i++)
    {
        const float dp = Dot(ff.edges[i].pn, nearestOnF - ff.edges[i].base);
        if (mce < 0 || dp > mce_dp)
        {
            mce_dp = dp;
            mce = i;
        }
    }
    if (mce_dp > 0.0f)
    {
        nearestOnF -= ff.edges[mce].pn * VecFloat(mce_dp);
        ff.region += ff.edges[mce].constrain_point(nearestOnF) + 2 * mce;
    }
    *ptsOnF = nearestOnF;
    *ptsOnP = pf.pt;
    return 1;
}























/**
  \brief Moves a point inside the prism of a face extruded along prismDir, across the most
         constraining edge plane (the one the point lies furthest outside of).
  \param pt  The point; receives the constrained point.
  \return    The region of the constrained point (0 when the point is inside the prism).
*/
// 0x8341AE68
static unsigned int FaceConstrainPoint(const Feature &ff, const Vector3 &prismDir, Vector3 &pt)
{
    int mce = -1;
    unsigned int region = 0;
    VecFloat mce_dp = VecFloat(0.0f);
    Vector3 mce_plane_normal;
    for (int i = 0; i < ff.numedges; i++)
    {
        Vector3 planeNormal = Cross(prismDir, ff.edges[i].dir);
        const VecFloat lengthSq = MagnitudeSquared(planeNormal);
        if (static_cast<float>(lengthSq) > rw::math::EPSILON)
        {
            planeNormal *= InvSqrt(lengthSq);
        }
        const VecFloat dp = Dot(planeNormal, pt - ff.edges[i].base);
        if (mce < 0 || mce_dp > dp)
        {
            mce_dp = dp;
            mce = i;
            mce_plane_normal = planeNormal;
        }
    }
    if (VecFloat(0.0f) > mce_dp)
    {
        pt -= mce_plane_normal * mce_dp;
        region = ff.edges[mce].constrain_point(pt) + 2 * mce;
    }
    return region;
}


















/**
  \brief Clips an edge feature to the prism of a face extruded along prismDir: each edge plane of
         the face (skipping edges nearly parallel to prismDir) cuts the edge's parameter range.
         An edge parallel to an edge plane and outside it is not clipped; that plane is returned
         as the constraining plane.
  \param t_beg             Receives the start of the edge's parameter range inside the prism.
  \param t_end             Receives the end of the range.
  \param constrainingBase  Receives a point of the plane the edge lies outside of, if any.
  \param constrainingDir   Receives that plane's normal.
  \return                  Whether some part of the edge is inside the prism.
*/
// 0x8341B000
static unsigned int ClipEdgeWithFacePrism(const Feature &ff, const Feature &ef, const Vector3 &prismDir, float &t_beg, float &t_end, Vector3 &constrainingBase, Vector3 &constrainingDir)
{
    unsigned int outside = 0;
    t_beg = 0.0f;
    t_end = ef.edges[0].length;
    for (int i = 0; i < ff.numedges; i++)
    {
        Vector3 planeNormal = Cross(prismDir, ff.edges[i].dir);
        if (static_cast<float>(Magnitude(planeNormal)) < krGPMinimumAllowedClippingAngle)
        {
            continue;
        }
        planeNormal = Normalize(planeNormal);

        const float rate = Dot(ef.edges[0].dir, planeNormal);
        const float dist = Dot(ff.edges[i].base - ef.edges[0].base, planeNormal);
        if (Abs(rate) < krGPFeatureSimplificationThreshold)
        {
            // The edge is parallel to this edge plane: entirely inside or entirely outside it.
            if (dist > 0.0f)
            {
                constrainingDir = planeNormal;
                outside = 1;
                constrainingBase = ff.edges[i].base;
            }
            continue;
        }

        const float t = dist / rate;
        if (rate > 0.0f)
        {
            if (t > t_beg)
            {
                t_beg = t;
            }
            if (t_beg > t_end)
            {
                t_beg = t_end;
                outside = 1;
                break;
            }
        }
        else
        {
            if (t < t_end)
            {
                t_end = t;
            }
            if (t_end < t_beg)
            {
                t_end = t_beg;
                outside = 1;
                break;
            }
        }
    }
    return outside == 0;
}





























/**
  \brief Contact of a face and an edge feature. The edge clipped to the face's prism gives two
         points, projected along the separating direction onto the face plane. An edge outside
         the prism but parallel to the edge plane it is outside of gives two points on that plane
         (and a contact normal override when they are off the edge); otherwise one point.
  \return  1.
*/
// 0x8341C650
unsigned int FindFaceEdgePrism(rwc_FeatureIntersectionPrism &res, Vector3 *ptsOnF, Vector3 *ptsOnE, Feature &ff, Feature &ef, const Vector3 &sepDir)
{
    float t_beg;
    float t_end;
    Vector3 constrainingBase;
    Vector3 constrainingDir;
    if (ClipEdgeWithFacePrism(ff, ef, sepDir, t_beg, t_end, constrainingBase, constrainingDir))
    {
        res.m_numpts = 2;
        ptsOnE[0] = ef.edges[0].base + ef.edges[0].dir * VecFloat(t_beg);
        ptsOnE[1] = ef.edges[0].base + ef.edges[0].dir * VecFloat(t_end);
        {
            // Along the separating direction onto the face plane.
            float t = static_cast<float>(Dot(ff.edges[0].base - ptsOnE[0], ff.ownNormal)) / static_cast<float>(Dot(sepDir, ff.ownNormal));
            ptsOnF[0] = ptsOnE[0] + sepDir * VecFloat(t);
            t = static_cast<float>(Dot(ff.edges[0].base - ptsOnE[1], ff.ownNormal)) / static_cast<float>(Dot(sepDir, ff.ownNormal));
            ptsOnF[1] = ptsOnE[1] + sepDir * VecFloat(t);
        }
        return 1;
    }

    if (t_end - t_beg > krGPMinimumAllowedClippingAngle)
    {
        // The edge is parallel to the edge plane it lies outside of: its unclipped range, projected
        // onto the face plane and then onto that edge plane.
        t_end -= t_beg;
        res.m_numpts = 2;
        Vector3 base = ef.edges[0].base + sepDir * Dot(sepDir, ff.edges[0].base - ef.edges[0].base);
        base += constrainingDir * Dot(constrainingDir, constrainingBase - base);
        ptsOnF[0] = base + ef.edges[0].dir * VecFloat(t_beg);
        ptsOnF[1] = ptsOnF[0] + ef.edges[0].dir * VecFloat(t_end);
        const unsigned int region0 = FaceConstrainPoint(ff, sepDir, ptsOnF[0]);
        const unsigned int region1 = FaceConstrainPoint(ff, sepDir, ptsOnF[1]);
        ff.region += (region0 > region1 ? region0 : region1) & ~1u;
        ptsOnE[0] = ptsOnF[0];
        ptsOnE[1] = ptsOnF[1];
        ef.edges[0].constrain_point(ptsOnE[0]);
        ef.edges[0].constrain_point(ptsOnE[1]);
        if (Magnitude(ptsOnF[0] - ptsOnE[0]) > rw::math::MIN_FLOAT)
        {
            // The face points are off the edge: the contact normal is the direction from the edge
            // to them, perpendicular to the edge.
            res.normalOverride = 1;
            res.normal = Cross(ef.edges[0].dir, Cross(ptsOnF[0] - ptsOnE[0], ef.edges[0].dir));
            res.normal = Normalize(res.normal);
            return 1;
        }
    }
    else
    {
        res.m_numpts = 1;
        *ptsOnE = ef.edges[0].base + ef.edges[0].dir * VecFloat(t_beg);
        *ptsOnF = *ptsOnE + sepDir * Dot(sepDir, ff.edges[0].base - *ptsOnE);
        ff.region += FaceConstrainPoint(ff, sepDir, *ptsOnF);
        *ptsOnE = *ptsOnF;
        ef.region = ef.region - ef.edges[0].constrain_point(*ptsOnE) + 2;
    }
    return 1;
}



























































/**
  \brief Contact of two faces that do not overlap in the separating direction, from a point p1 of
         face 1 and an edge e2 of face 2 that are closest: when e2 runs along one of the two edges
         of face 1 at p1, the overlap of the two edges (one or two point pairs); otherwise point p1
         and its nearest point on e2. Both features' regions are set accordingly.
  \param p1  The index of the point (the start of edge p1) of face 1.
  \param e2  The index of the edge of face 2.
  \return    The number of contact points (1 or 2).
*/
// 0x8341B210
static int FindFaceFaceNonOverlapPrism(Vector3 *ptsOn1, Vector3 *ptsOn2, Feature &ff1, Feature &ff2, int p1, int e2)
{
    // The edge of face 1 ending at p1, or else the one starting there, if it is parallel to e2.
    int e1 = (p1 != 0) ? p1 - 1 : ff1.numedges - 1;
    if (!(krGPFeatureSimplificationThreshold > Abs(Dot(ff1.edges[e1].pn, ff2.edges[e2].dir))))
    {
        e1 = p1;
        if (!(krGPFeatureSimplificationThreshold > Abs(Dot(ff1.edges[e1].pn, ff2.edges[e2].dir))))
        {
            // Point p1 against edge e2.
            ff1.region = 2 * p1 + 1;
            ff2.region = 2 * (e2 + 1);
            float t = Dot(ff2.edges[e2].dir, ff1.edges[p1].base - ff2.edges[e2].base);
            if (t < rw::math::MIN_FLOAT)
            {
                ff2.region--;
                t = 0.0f;
            }
            else if (t > ff2.edges[e2].length)
            {
                ff2.region++;
                t = ff2.edges[e2].length;
            }
            *ptsOn1 = ff1.edges[p1].base;
            *ptsOn2 = ff2.edges[e2].base + ff2.edges[e2].dir * t;
            return 1;
        }
    }

    // Edge e1 along edge e2 (they run in opposite directions): t is the base of e2 on e1.
    ff1.region = 2 * (e1 + 1);
    ff2.region = 2 * (e2 + 1);
    const float t = Dot(ff1.edges[e1].dir, ff2.edges[e2].base - ff1.edges[e1].base);
    if (t < rw::math::MIN_FLOAT)
    {
        // Only the bases touch.
        *ptsOn1 = ff1.edges[e1].base;
        *ptsOn2 = ff2.edges[e2].base;
        ff1.region--;
        ff2.region--;
        return 1;
    }
    if (rw::math::MIN_FLOAT > ff1.edges[e1].length + ff2.edges[e2].length - t)
    {
        // Only the end points touch.
        *ptsOn1 = ff1.edges[e1].endpoint();
        *ptsOn2 = ff2.edges[e2].endpoint();
        ff1.region++;
        ff2.region++;
        return 1;
    }

    // The overlap: its two ends on both edges.
    if (rw::math::MIN_FLOAT > ff1.edges[e1].length - t)
    {
        ptsOn1[0] = ff1.edges[e1].endpoint();
        ptsOn2[0] = ff2.edges[e2].base - ff2.edges[e2].dir * (ff1.edges[e1].length - t);
    }
    else
    {
        ptsOn1[0] = ff1.edges[e1].base + ff1.edges[e1].dir * t;
        ptsOn2[0] = ff2.edges[e2].base;
    }
    if (rw::math::MIN_FLOAT > ff2.edges[e2].length - t)
    {
        ptsOn1[1] = ff1.edges[e1].base - ff1.edges[e1].dir * (ff2.edges[e2].length - t);
        ptsOn2[1] = ff2.edges[e2].endpoint();
    }
    else
    {
        ptsOn1[1] = ff1.edges[e1].base;
        ptsOn2[1] = ff2.edges[e2].base + ff2.edges[e2].dir * t;
    }
    return 2;
}



























/**
  \brief Contact of two faces: the vertices of each face inside the other's prism (all edge planes),
         projected onto the other face's plane, and the points where the edges of face 1 cross
         the edge planes of face 2 through edges of face 2 that cross face 1's edge planes. With
         none of these, the faces do not overlap: the closest point/edge pair (the largest
         separation of a vertex from an edge plane) gives the contact through
         FindFaceFaceNonOverlapPrism, and the direction between its points becomes the contact
         normal.
  \return  1.
*/
// 0x8341CA60
unsigned int FindFaceFacePrism(rwc_FeatureIntersectionPrism &res, Vector3 *ptsOn1, Vector3 *ptsOn2, Feature &ff1, Feature &ff2, const Vector3 & /*sepDir*/)
{
    res.m_numpts = 0;
    int sep_e = 0;
    int sep_p = 0;
    int sep_kind = 0;

    // Per vertex/edge flags: bit i, edge k of face 2 crosses edge plane i of face 1;
    // kOutside1/kOutside2, the vertex lies outside an edge plane of the other face.
    unsigned int crossover[MAX_EDGES];
    const int j = (ff1.numedges > ff2.numedges) ? ff1.numedges : ff2.numedges;



    rwASSERTM(j <= MAX_EDGES, ("Too many edges."));
    for (int k = 0; k < j; k++)
    {
        crossover[k] = 0;
    }

    // The vertices of face 2 against the edge planes of face 1.
    float sep_dist = -rw::math::MAX_FLOAT;
    unsigned int edgeBit = 1;
    for (int i = 0; i < ff1.numedges; i++, edgeBit <<= 1)
    {
        int prev = ff2.numedges - 1;
        int nearest = prev;
        float prevDist = Dot(ff1.edges[i].pn, ff2.edges[prev].base - ff1.edges[i].base);
        float minDist = prevDist;
        for (int k = 0; k < ff2.numedges; k++)
        {
            const float d = Dot(ff1.edges[i].pn, ff2.edges[k].base - ff1.edges[i].base);
            if (d < minDist)
            {
                minDist = d;
                nearest = k;
            }
            if (d > 0.0f)
            {
                crossover[k] |= kOutside2;
            }
            if (d * prevDist <= 0.0f)
            {
                crossover[prev] |= edgeBit;
            }
            prevDist = d;
            prev = k;
        }
        if (minDist > sep_dist)
        {
            sep_dist = minDist;
            sep_e = nearest;
            sep_p = i;
            sep_kind = 1;
        }
    }

    for (int k = 0; k < ff2.numedges; k++)
    {
        if (!(crossover[k] & kOutside2))
        {
            ptsOn2[res.m_numpts] = ff2.edges[k].base;
            ptsOn1[res.m_numpts] = ptsOn2[res.m_numpts] + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - ptsOn2[res.m_numpts]);
            res.m_numpts++;
        }
    }
    if (res.m_numpts == ff2.numedges)
    {
        // Face 2 lies inside face 1's prism.
        return 1;
    }

    // The vertices and edges of face 1 against the edge planes of face 2.
    for (int k = 0; k < ff2.numedges; k++)
    {
        int prev = ff1.numedges - 1;
        int nearest = prev;
        float prevDist = Dot(ff2.edges[k].pn, ff1.edges[prev].base - ff2.edges[k].base);
        float minDist = prevDist;
        for (int i = 0; i < ff1.numedges; i++)
        {
            const float d = Dot(ff2.edges[k].pn, ff1.edges[i].base - ff2.edges[k].base);
            if (d < minDist)
            {
                minDist = d;
                nearest = i;
            }
            if (d > 0.0f)
            {
                crossover[i] |= kOutside1;
            }
            if (d * prevDist <= 0.0f && (crossover[k] & (1 << prev)) && Abs(prevDist - d) > rw::math::MIN_FLOAT)
            {
                // Edge prev of face 1 crosses edge plane k, and edge k crosses edge plane prev.
                ptsOn1[res.m_numpts] = ff1.edges[prev].base + ff1.edges[prev].dir * ((1.0f / (prevDist - d)) * (ff1.edges[prev].length * prevDist));
                ptsOn2[res.m_numpts] = ptsOn1[res.m_numpts] + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - ptsOn1[res.m_numpts]);
                res.m_numpts++;
            }
            prevDist = d;
            prev = i;
        }
        if (minDist > sep_dist)
        {
            sep_dist = minDist;
            sep_e = nearest;
            sep_p = k;
            sep_kind = 2;
        }
    }

    for (int i = 0; i < ff1.numedges; i++)
    {
        if (!(crossover[i] & kOutside1))
        {
            ptsOn1[res.m_numpts] = ff1.edges[i].base;
            ptsOn2[res.m_numpts] = ptsOn1[res.m_numpts] + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - ptsOn1[res.m_numpts]);
            res.m_numpts++;
        }
    }

    if (res.m_numpts == 0)
    {
        // No overlap: the vertex and edge plane of largest separation.
#line 993
        rwASSERT(sep_dist > -EPSILON);
        rwASSERT(sep_kind > 0);
        if (sep_kind == 1)
        {
            res.m_numpts = FindFaceFaceNonOverlapPrism(ptsOn2, ptsOn1, ff2, ff1, sep_e, sep_p);
        }
        else
        {
            res.m_numpts = FindFaceFaceNonOverlapPrism(ptsOn1, ptsOn2, ff1, ff2, sep_e, sep_p);
        }
        const Vector3 diff = ptsOn2[0] - ptsOn1[0];
        float dist = Magnitude(diff);
        if (dist > rw::math::MIN_FLOAT)
        {
            res.normal = diff / VecFloat(dist);
            res.normalOverride = 1;
        }
    }
    return 1;
}

/**
  \brief Whether edge 2 crosses the edge plane of edge 1 (the plane through edge 1 with normal pn)
         at a point inside edge 1, both edges extruded along the query direction.
  \param intersection  Receives the point where edge 2's line crosses the plane.
  \return              The mask of the intersection: edge 2 not parallel to the plane, the
                       crossing inside edge 2 and inside edge 1.
*/
// 0x8341B778
MaskScalar ExtrudedEdgesIntersectNew(Vector3 &res, const FeatureEdge &e1, const FeatureEdge &e2, const Vector3 & /*extrusion_dir*/)
{
    const VecFloat zero = GetVecFloat_Zero();
    const VecFloat rate = Dot(e2.dir, e1.pn);
    const VecFloat dist = Dot(e1.base - e2.base, e1.pn);
    MaskScalar result = CompGreaterThan(Abs(rate), VEC_EPSILON);
    res = e2.base + e2.dir * (Reciprocal(rate) * dist);
    const VecFloat t = Dot(res - e1.base, e1.dir);
    result = And(And(result, Not(Or(CompLessThan(dist * rate, zero), CompGreaterThan(Abs(dist), Abs(e2.length * rate))))),
                 Not(Or(CompLessThan(t, zero), CompGreaterThan(t, e1.length))));
    return result;
}









































/**
  \brief Whether a point lies inside the prism of a triangular face (inside its 3 edge planes).
  \param res    Receives the point projected along extrusion_dir onto the face plane.
  \param edges  The 3 edges of the face.
  \return       The mask of the point being inside all three edge planes.
*/
// 0x8341B858
MaskScalar ExtrudedPointPolygonIntersection3Edge(Vector3 &res, const Vector3 &point, const FeatureEdge *edges, const Vector3 &extrusion_dir)
{
    const VecFloat zero = GetVecFloat_Zero();
    res = point + extrusion_dir * Dot(extrusion_dir, edges[0].base - point);
    MaskScalar result = CompLessThan(Dot(edges[0].pn, point - edges[0].base), zero);
    result = And(result, CompLessThan(Dot(edges[1].pn, point - edges[1].base), zero));
    result = And(result, CompLessThan(Dot(edges[2].pn, point - edges[2].base), zero));
    return result;
}

/**
  \brief Whether a point lies inside the prism of a quadrilateral face (inside its 4 edge planes).
  \param res    Receives the point projected along extrusion_dir onto the face plane, or zero when
                it is outside.
  \param edges  The 4 edges of the face.
  \return       The mask of the point being inside all four edge planes.
*/
// 0x8341B8E8
MaskScalar ExtrudedPointPolygonIntersection4Edge(Vector3 &res, const Vector3 &point, const FeatureEdge *edges, const Vector3 &extrusion_dir)
{
    const VecFloat zero = GetVecFloat_Zero();
    MaskScalar result = CompLessThan(Dot(edges[0].pn, point - edges[0].base), zero);
    result = And(result, CompLessThan(Dot(edges[1].pn, point - edges[1].base), zero));
    result = And(result, CompLessThan(Dot(edges[2].pn, point - edges[2].base), zero));
    result = And(result, CompLessThan(Dot(edges[3].pn, point - edges[3].base), zero));
    res = Select(result, point + extrusion_dir * Dot(extrusion_dir, edges[0].base - point), GetVector3_Zero());
    return result;
}









/**
  \brief Four points at once (structure of arrays) against the prism of a triangular face: the
         points are projected along extrusion_dir onto the plane of edge 0's base, then tested
         against the 3 edge planes (lanes 0 to 2 of the edge bases and plane normals).
  \param resX  Receives the x of the projected points (resY, resZ: y and z).
  \return      The mask of the points inside all three edge planes.
*/
// 0x8341D100
Mask4 ExtrudedPointPolygonIntersection4Point3Edge(Vector4 &resX, Vector4 &resY, Vector4 &resZ, const Vector4 &pointX, const Vector4 &pointY, const Vector4 &pointZ, const Vector4 &edgeBaseX, const Vector4 &edgeBaseY, const Vector4 &edgeBaseZ, const Vector4 &edgePlaneX, const Vector4 &edgePlaneY, const Vector4 &edgePlaneZ, const Vector3 &extrusion_dir)
{
    const Vector4 zero = GetVector4_Zero();
    const Vector4 d = (edgeBaseX.X() - pointX) * extrusion_dir.X() + (edgeBaseY.X() - pointY) * extrusion_dir.Y() + (edgeBaseZ.X() - pointZ) * extrusion_dir.Z();
    resX = pointX + d * extrusion_dir.X();
    resY = pointY + d * extrusion_dir.Y();
    resZ = pointZ + d * extrusion_dir.Z();
    return And(And(CompLessThan((resX - edgeBaseX.X()) * edgePlaneX.X() + (resY - edgeBaseY.X()) * edgePlaneY.X() + (resZ - edgeBaseZ.X()) * edgePlaneZ.X(), zero),
                   CompLessThan((resX - edgeBaseX.Y()) * edgePlaneX.Y() + (resY - edgeBaseY.Y()) * edgePlaneY.Y() + (resZ - edgeBaseZ.Y()) * edgePlaneZ.Y(), zero)),
               CompLessThan((resX - edgeBaseX.Z()) * edgePlaneX.Z() + (resY - edgeBaseY.Z()) * edgePlaneY.Z() + (resZ - edgeBaseZ.Z()) * edgePlaneZ.Z(), zero));
}






















































/**
  \brief Four points at once against the prism of a quadrilateral face: as
         ExtrudedPointPolygonIntersection4Point3Edge with the 4 edge planes (lanes 0 to 3).
  \return  The mask of the points inside all four edge planes.
*/
// 0x8341D280
Mask4 ExtrudedPointPolygonIntersection4Point4Edge(Vector4 &resX, Vector4 &resY, Vector4 &resZ, const Vector4 &pointX, const Vector4 &pointY, const Vector4 &pointZ, const Vector4 &edgeBaseX, const Vector4 &edgeBaseY, const Vector4 &edgeBaseZ, const Vector4 &edgePlaneX, const Vector4 &edgePlaneY, const Vector4 &edgePlaneZ, const Vector3 &extrusion_dir)
{
    const Vector4 zero = GetVector4_Zero();
    const Vector4 d = (edgeBaseX.X() - pointX) * extrusion_dir.X() + (edgeBaseY.X() - pointY) * extrusion_dir.Y() + (edgeBaseZ.X() - pointZ) * extrusion_dir.Z();
    resX = pointX + d * extrusion_dir.X();
    resY = pointY + d * extrusion_dir.Y();
    resZ = pointZ + d * extrusion_dir.Z();
    return And(And(And(CompLessThan((resX - edgeBaseX.X()) * edgePlaneX.X() + (resY - edgeBaseY.X()) * edgePlaneY.X() + (resZ - edgeBaseZ.X()) * edgePlaneZ.X(), zero),
                       CompLessThan((resX - edgeBaseX.Y()) * edgePlaneX.Y() + (resY - edgeBaseY.Y()) * edgePlaneY.Y() + (resZ - edgeBaseZ.Y()) * edgePlaneZ.Y(), zero)),
                   CompLessThan((resX - edgeBaseX.Z()) * edgePlaneX.Z() + (resY - edgeBaseY.Z()) * edgePlaneY.Z() + (resZ - edgeBaseZ.Z()) * edgePlaneZ.Z(), zero)),
               CompLessThan((resX - edgeBaseX.W()) * edgePlaneX.W() + (resY - edgeBaseY.W()) * edgePlaneY.W() + (resZ - edgeBaseZ.W()) * edgePlaneZ.W(), zero));
}



















































/**
  \brief Contact of a quadrilateral face and a triangular face, vectorized: the crossings of each
         edge pair, then the vertices of each face inside the other's prism (four at a time),
         each projected onto both face planes.
  \return  Whether any contact point was found (otherwise FindFaceFacePrism handles the pair).
*/
// 0x8341D440
unsigned int FindFaceFacePrism4x3(rwc_FeatureIntersectionPrism &res, Vector3 *ptsOn1, Vector3 *ptsOn2, Feature &ff1, Feature &ff2, const Vector3 &sepDir)
{
    unsigned int numPoints = 0;

    // Each edge of face 2 against the edge plane of each edge of face 1.
    Vector3 intersectionPoints[12];
    MaskScalar isEdgeIntersecting[12];
    Vector3 xpt;
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            isEdgeIntersecting[i * 3 + j] = ExtrudedEdgesIntersectNew(xpt, ff1.edges[i], ff2.edges[j], sepDir);
            intersectionPoints[i * 3 + j] = xpt;
        }
    }
    Mask4IntUnion areEdgesIntersecting[12];
    for (int i = 0; i < 12; i++)
    {
        areEdgesIntersecting[i].mask = isEdgeIntersecting[i].mV;
    }
    Vector3 ptsOn1Temp[12];
    Vector3 ptsOn2Temp[12];
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            ptsOn1Temp[i * 3 + j] = intersectionPoints[i * 3 + j] + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - intersectionPoints[i * 3 + j]);
            ptsOn2Temp[i * 3 + j] = intersectionPoints[i * 3 + j] + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - intersectionPoints[i * 3 + j]);
        }
    }
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            if (areEdgesIntersecting[i * 3 + j].i[0])
            {
                ptsOn1[numPoints] = ptsOn1Temp[i * 3 + j];
                ptsOn2[numPoints] = ptsOn2Temp[i * 3 + j];
                numPoints++;
            }
        }
    }

    {
        // The 4 vertices of face 1 against the 3 edge planes of face 2.
        Matrix44 points(ff1.edges[0].base.GetVector(), ff1.edges[1].base.GetVector(), ff1.edges[2].base.GetVector(), ff1.edges[3].base.GetVector());
        points = Transpose(points);
        Matrix44 edgeBases(ff2.edges[0].base.GetVector(), ff2.edges[1].base.GetVector(), ff2.edges[2].base.GetVector(), GetVector4_Zero().GetVector());
        edgeBases = Transpose(edgeBases);
        Matrix44 edgePlanes(ff2.edges[0].pn.GetVector(), ff2.edges[1].pn.GetVector(), ff2.edges[2].pn.GetVector(), GetVector4_Zero().GetVector());
        edgePlanes = Transpose(edgePlanes);
        Vector4 resX;
        Vector4 resY;
        Vector4 resZ;
        const Mask4 arePointsIntersecting = ExtrudedPointPolygonIntersection4Point3Edge(resX, resY, resZ, points.XAxis(), points.YAxis(), points.ZAxis(),
                                                                                        edgeBases.XAxis(), edgeBases.YAxis(), edgeBases.ZAxis(),
                                                                                        edgePlanes.XAxis(), edgePlanes.YAxis(), edgePlanes.ZAxis(), sepDir);
        points = Transpose(Matrix44(resX, resY, resZ, GetVector4_One()));
        Mask4IntUnion arePointsIntersectingUnion;
        arePointsIntersectingUnion.mask = arePointsIntersecting.mV;
        const Vector3 point0(points.XAxis().GetVector());
        const Vector3 point1(points.YAxis().GetVector());
        const Vector3 point2(points.ZAxis().GetVector());
        const Vector3 point3(points.WAxis().GetVector());
        const Vector3 point0On1 = point0 + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - point0);
        const Vector3 point0On2 = point0 + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - point0);
        const Vector3 point1On1 = point1 + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - point1);
        const Vector3 point1On2 = point1 + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - point1);
        const Vector3 point2On1 = point2 + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - point2);
        const Vector3 point2On2 = point2 + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - point2);
        const Vector3 point3On1 = point3 + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - point3);
        const Vector3 point3On2 = point3 + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - point3);
        if (arePointsIntersectingUnion.i[0])
        {
            ptsOn1[numPoints] = point0On1;
            ptsOn2[numPoints] = point0On2;
            numPoints++;
        }
        if (arePointsIntersectingUnion.i[1])
        {
            ptsOn1[numPoints] = point1On1;
            ptsOn2[numPoints] = point1On2;
            numPoints++;
        }
        if (arePointsIntersectingUnion.i[2])
        {
            ptsOn1[numPoints] = point2On1;
            ptsOn2[numPoints] = point2On2;
            numPoints++;
        }
        if (arePointsIntersectingUnion.i[3])
        {
            ptsOn1[numPoints] = point3On1;
            ptsOn2[numPoints] = point3On2;
            numPoints++;
        }
    }

    {
        // The 3 vertices of face 2 against the 4 edge planes of face 1.
        Matrix44 points(ff2.edges[0].base.GetVector(), ff2.edges[1].base.GetVector(), ff2.edges[2].base.GetVector(), GetVector4_Zero().GetVector());
        points = Transpose(points);
        Matrix44 edgeBases(ff1.edges[0].base.GetVector(), ff1.edges[1].base.GetVector(), ff1.edges[2].base.GetVector(), ff1.edges[3].base.GetVector());
        edgeBases = Transpose(edgeBases);
        Matrix44 edgePlanes(ff1.edges[0].pn.GetVector(), ff1.edges[1].pn.GetVector(), ff1.edges[2].pn.GetVector(), ff1.edges[3].pn.GetVector());
        edgePlanes = Transpose(edgePlanes);
        Vector4 resX;
        Vector4 resY;
        Vector4 resZ;
        const Mask4 arePointsIntersecting = ExtrudedPointPolygonIntersection4Point4Edge(resX, resY, resZ, points.XAxis(), points.YAxis(), points.ZAxis(),
                                                                                        edgeBases.XAxis(), edgeBases.YAxis(), edgeBases.ZAxis(),
                                                                                        edgePlanes.XAxis(), edgePlanes.YAxis(), edgePlanes.ZAxis(), sepDir);
        points = Transpose(Matrix44(resX, resY, resZ, GetVector4_One()));
        Mask4IntUnion arePointsIntersectingUnion;
        arePointsIntersectingUnion.mask = arePointsIntersecting.mV;
        const Vector3 point0(points.XAxis().GetVector());
        const Vector3 point1(points.YAxis().GetVector());
        const Vector3 point2(points.ZAxis().GetVector());
        const Vector3 point0On1 = point0 + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - point0);
        const Vector3 point0On2 = point0 + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - point0);
        const Vector3 point1On1 = point1 + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - point1);
        const Vector3 point1On2 = point1 + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - point1);
        const Vector3 point2On1 = point2 + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - point2);
        const Vector3 point2On2 = point2 + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - point2);
        if (arePointsIntersectingUnion.i[0])
        {
            ptsOn1[numPoints] = point0On1;
            ptsOn2[numPoints] = point0On2;
            numPoints++;
        }
        if (arePointsIntersectingUnion.i[1])
        {
            ptsOn1[numPoints] = point1On1;
            ptsOn2[numPoints] = point1On2;
            numPoints++;
        }
        if (arePointsIntersectingUnion.i[2])
        {
            ptsOn1[numPoints] = point2On1;
            ptsOn2[numPoints] = point2On2;
            numPoints++;
        }
    }

    res.m_numpts = numPoints;
    return numPoints != 0;
}

/**
  \brief Contact of two quadrilateral faces, vectorized: as FindFaceFacePrism4x3 with 4 edges on
         both faces.
  \return  Whether any contact point was found (otherwise FindFaceFacePrism handles the pair).
*/
// 0x8341DBF8
unsigned int FindFaceFacePrism4x4(rwc_FeatureIntersectionPrism &res, Vector3 *ptsOn1, Vector3 *ptsOn2, Feature &ff1, Feature &ff2, const Vector3 &sepDir)
{
    unsigned int numPoints = 0;

    // Each edge of face 2 against the edge plane of each edge of face 1.
    Vector3 intersectionPoints[16];
    MaskScalar isEdgeIntersecting[16];
    Vector3 xpt;
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            isEdgeIntersecting[i * 4 + j] = ExtrudedEdgesIntersectNew(xpt, ff1.edges[i], ff2.edges[j], sepDir);
            intersectionPoints[i * 4 + j] = xpt;
        }
    }
    Mask4IntUnion areEdgesIntersecting[16];
    for (int i = 0; i < 16; i++)
    {
        areEdgesIntersecting[i].mask = isEdgeIntersecting[i].mV;
    }
    Vector3 ptsOn1Temp[16];
    Vector3 ptsOn2Temp[16];
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            ptsOn1Temp[i * 4 + j] = intersectionPoints[i * 4 + j] + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - intersectionPoints[i * 4 + j]);
            ptsOn2Temp[i * 4 + j] = intersectionPoints[i * 4 + j] + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - intersectionPoints[i * 4 + j]);
        }
    }
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            if (areEdgesIntersecting[i * 4 + j].i[0])
            {
                ptsOn1[numPoints] = ptsOn1Temp[i * 4 + j];
                ptsOn2[numPoints] = ptsOn2Temp[i * 4 + j];
                numPoints++;
            }
        }
    }

    {
        // The 4 vertices of face 1 against the 4 edge planes of face 2.
        Matrix44 points(ff1.edges[0].base.GetVector(), ff1.edges[1].base.GetVector(), ff1.edges[2].base.GetVector(), ff1.edges[3].base.GetVector());
        points = Transpose(points);
        Matrix44 edgeBases(ff2.edges[0].base.GetVector(), ff2.edges[1].base.GetVector(), ff2.edges[2].base.GetVector(), ff2.edges[3].base.GetVector());
        edgeBases = Transpose(edgeBases);
        Matrix44 edgePlanes(ff2.edges[0].pn.GetVector(), ff2.edges[1].pn.GetVector(), ff2.edges[2].pn.GetVector(), ff2.edges[3].pn.GetVector());
        edgePlanes = Transpose(edgePlanes);
        Vector4 resX;
        Vector4 resY;
        Vector4 resZ;
        const Mask4 arePointsIntersecting = ExtrudedPointPolygonIntersection4Point4Edge(resX, resY, resZ, points.XAxis(), points.YAxis(), points.ZAxis(),
                                                                                        edgeBases.XAxis(), edgeBases.YAxis(), edgeBases.ZAxis(),
                                                                                        edgePlanes.XAxis(), edgePlanes.YAxis(), edgePlanes.ZAxis(), sepDir);
        points = Transpose(Matrix44(resX, resY, resZ, GetVector4_One()));
        Mask4IntUnion arePointsIntersectingUnion;
        arePointsIntersectingUnion.mask = arePointsIntersecting.mV;
        const Vector3 point0(points.XAxis().GetVector());
        const Vector3 point1(points.YAxis().GetVector());
        const Vector3 point2(points.ZAxis().GetVector());
        const Vector3 point3(points.WAxis().GetVector());
        const Vector3 point0On1 = point0 + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - point0);
        const Vector3 point0On2 = point0 + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - point0);
        const Vector3 point1On1 = point1 + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - point1);
        const Vector3 point1On2 = point1 + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - point1);
        const Vector3 point2On1 = point2 + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - point2);
        const Vector3 point2On2 = point2 + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - point2);
        const Vector3 point3On1 = point3 + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - point3);
        const Vector3 point3On2 = point3 + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - point3);
        if (arePointsIntersectingUnion.i[0])
        {
            ptsOn1[numPoints] = point0On1;
            ptsOn2[numPoints] = point0On2;
            numPoints++;
        }
        if (arePointsIntersectingUnion.i[1])
        {
            ptsOn1[numPoints] = point1On1;
            ptsOn2[numPoints] = point1On2;
            numPoints++;
        }
        if (arePointsIntersectingUnion.i[2])
        {
            ptsOn1[numPoints] = point2On1;
            ptsOn2[numPoints] = point2On2;
            numPoints++;
        }
        if (arePointsIntersectingUnion.i[3])
        {
            ptsOn1[numPoints] = point3On1;
            ptsOn2[numPoints] = point3On2;
            numPoints++;
        }
    }

    {
        // The 4 vertices of face 2 against the 4 edge planes of face 1.
        Matrix44 points(ff2.edges[0].base.GetVector(), ff2.edges[1].base.GetVector(), ff2.edges[2].base.GetVector(), ff2.edges[3].base.GetVector());
        points = Transpose(points);
        Matrix44 edgeBases(ff1.edges[0].base.GetVector(), ff1.edges[1].base.GetVector(), ff1.edges[2].base.GetVector(), ff1.edges[3].base.GetVector());
        edgeBases = Transpose(edgeBases);
        Matrix44 edgePlanes(ff1.edges[0].pn.GetVector(), ff1.edges[1].pn.GetVector(), ff1.edges[2].pn.GetVector(), ff1.edges[3].pn.GetVector());
        edgePlanes = Transpose(edgePlanes);
        Vector4 resX;
        Vector4 resY;
        Vector4 resZ;
        const Mask4 arePointsIntersecting = ExtrudedPointPolygonIntersection4Point4Edge(resX, resY, resZ, points.XAxis(), points.YAxis(), points.ZAxis(),
                                                                                        edgeBases.XAxis(), edgeBases.YAxis(), edgeBases.ZAxis(),
                                                                                        edgePlanes.XAxis(), edgePlanes.YAxis(), edgePlanes.ZAxis(), sepDir);
        points = Transpose(Matrix44(resX, resY, resZ, GetVector4_One()));
        Mask4IntUnion arePointsIntersectingUnion;
        arePointsIntersectingUnion.mask = arePointsIntersecting.mV;
        const Vector3 point0(points.XAxis().GetVector());
        const Vector3 point1(points.YAxis().GetVector());
        const Vector3 point2(points.ZAxis().GetVector());
        const Vector3 point3(points.WAxis().GetVector());
        const Vector3 point0On1 = point0 + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - point0);
        const Vector3 point0On2 = point0 + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - point0);
        const Vector3 point1On1 = point1 + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - point1);
        const Vector3 point1On2 = point1 + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - point1);
        const Vector3 point2On1 = point2 + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - point2);
        const Vector3 point2On2 = point2 + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - point2);
        const Vector3 point3On1 = point3 + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - point3);
        const Vector3 point3On2 = point3 + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - point3);
        if (arePointsIntersectingUnion.i[0])
        {
            ptsOn1[numPoints] = point0On1;
            ptsOn2[numPoints] = point0On2;
            numPoints++;
        }
        if (arePointsIntersectingUnion.i[1])
        {
            ptsOn1[numPoints] = point1On1;
            ptsOn2[numPoints] = point1On2;
            numPoints++;
        }
        if (arePointsIntersectingUnion.i[2])
        {
            ptsOn1[numPoints] = point2On1;
            ptsOn2[numPoints] = point2On2;
            numPoints++;
        }
        if (arePointsIntersectingUnion.i[3])
        {
            ptsOn1[numPoints] = point3On1;
            ptsOn2[numPoints] = point3On2;
            numPoints++;
        }
    }

    res.m_numpts = numPoints;
    return numPoints != 0;
}

/**
  \brief Contact of two faces of up to 4 edges each, unrolled: the crossings of each edge pair,
         then the vertices of each face inside the other's prism, each projected onto both face
         planes.
  \return  Whether any contact point was found.
*/
// 0x8341B9A8
unsigned int FindFaceFacePrismNew(rwc_FeatureIntersectionPrism &res, Vector3 *ptsOn1, Vector3 *ptsOn2, Feature &ff1, Feature &ff2, const Vector3 &sepDir)
{
    // Each edge of face 2 against the edge plane of each edge of face 1 (index 4 * i + j).
    Vector3 xpt1, xpt2, xpt3, xpt4, xpt5, xpt6, xpt7, xpt8, xpt9, xpt10, xpt11, xpt12, xpt13, xpt14, xpt15, xpt16;
    MaskScalar isEdgeIntersecting[16] =
    {
        ExtrudedEdgesIntersectNew(xpt1, ff1.edges[0], ff2.edges[0], sepDir),
        ExtrudedEdgesIntersectNew(xpt2, ff1.edges[0], ff2.edges[1], sepDir),
        ExtrudedEdgesIntersectNew(xpt3, ff1.edges[0], ff2.edges[2], sepDir),
        ExtrudedEdgesIntersectNew(xpt4, ff1.edges[0], ff2.edges[3], sepDir),
        ExtrudedEdgesIntersectNew(xpt5, ff1.edges[1], ff2.edges[0], sepDir),
        ExtrudedEdgesIntersectNew(xpt6, ff1.edges[1], ff2.edges[1], sepDir),
        ExtrudedEdgesIntersectNew(xpt7, ff1.edges[1], ff2.edges[2], sepDir),
        ExtrudedEdgesIntersectNew(xpt8, ff1.edges[1], ff2.edges[3], sepDir),
        ExtrudedEdgesIntersectNew(xpt9, ff1.edges[2], ff2.edges[0], sepDir),
        ExtrudedEdgesIntersectNew(xpt10, ff1.edges[2], ff2.edges[1], sepDir),
        ExtrudedEdgesIntersectNew(xpt11, ff1.edges[2], ff2.edges[2], sepDir),
        ExtrudedEdgesIntersectNew(xpt12, ff1.edges[2], ff2.edges[3], sepDir),
        ExtrudedEdgesIntersectNew(xpt13, ff1.edges[3], ff2.edges[0], sepDir),
        ExtrudedEdgesIntersectNew(xpt14, ff1.edges[3], ff2.edges[1], sepDir),
        ExtrudedEdgesIntersectNew(xpt15, ff1.edges[3], ff2.edges[2], sepDir),
        ExtrudedEdgesIntersectNew(xpt16, ff1.edges[3], ff2.edges[3], sepDir)
    };
    Vector3 intersectionPoints[16] =
    {
        xpt1, xpt2, xpt3, xpt4, xpt5, xpt6, xpt7, xpt8, xpt9, xpt10, xpt11, xpt12, xpt13, xpt14, xpt15, xpt16
    };
    unsigned int numPoints = 0;
    for (int i = 0; i < ff1.numedges; i++)
    {
        for (int j = 0; j < ff2.numedges; j++)
        {
            if (Vector3(isEdgeIntersecting[i * 4 + j].mV) != GetVector3_Zero())
            {
                ptsOn1[numPoints] = intersectionPoints[i * 4 + j] + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - intersectionPoints[i * 4 + j]);
                ptsOn2[numPoints] = intersectionPoints[i * 4 + j] + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - intersectionPoints[i * 4 + j]);
                numPoints++;
            }
        }
    }

    // The vertices of face 1 against the prism of face 2 (results 0 to 3), and the vertices of
    // face 2 against the prism of face 1 (results 4 to 7).
    if (ff2.numedges == 3)
    {
        isEdgeIntersecting[0] = ExtrudedPointPolygonIntersection3Edge(xpt1, ff1.edges[0].base, ff2.edges, sepDir);
        isEdgeIntersecting[1] = ExtrudedPointPolygonIntersection3Edge(xpt2, ff1.edges[1].base, ff2.edges, sepDir);
        isEdgeIntersecting[2] = ExtrudedPointPolygonIntersection3Edge(xpt3, ff1.edges[2].base, ff2.edges, sepDir);
        isEdgeIntersecting[3] = ExtrudedPointPolygonIntersection3Edge(xpt4, ff1.edges[3].base, ff2.edges, sepDir);
    }
    else if (ff2.numedges == 4)
    {
        isEdgeIntersecting[0] = ExtrudedPointPolygonIntersection4Edge(xpt1, ff1.edges[0].base, ff2.edges, sepDir);
        isEdgeIntersecting[1] = ExtrudedPointPolygonIntersection4Edge(xpt2, ff1.edges[1].base, ff2.edges, sepDir);
        isEdgeIntersecting[2] = ExtrudedPointPolygonIntersection4Edge(xpt3, ff1.edges[2].base, ff2.edges, sepDir);
        isEdgeIntersecting[3] = ExtrudedPointPolygonIntersection4Edge(xpt4, ff1.edges[3].base, ff2.edges, sepDir);
    }
    if (ff1.numedges == 3)
    {
        isEdgeIntersecting[4] = ExtrudedPointPolygonIntersection3Edge(xpt5, ff2.edges[0].base, ff1.edges, sepDir);
        isEdgeIntersecting[5] = ExtrudedPointPolygonIntersection3Edge(xpt6, ff2.edges[1].base, ff1.edges, sepDir);
        isEdgeIntersecting[6] = ExtrudedPointPolygonIntersection3Edge(xpt7, ff2.edges[2].base, ff1.edges, sepDir);
        isEdgeIntersecting[7] = ExtrudedPointPolygonIntersection3Edge(xpt8, ff2.edges[3].base, ff1.edges, sepDir);
    }
    else if (ff1.numedges == 4)
    {
        isEdgeIntersecting[4] = ExtrudedPointPolygonIntersection4Edge(xpt5, ff2.edges[0].base, ff1.edges, sepDir);
        isEdgeIntersecting[5] = ExtrudedPointPolygonIntersection4Edge(xpt6, ff2.edges[1].base, ff1.edges, sepDir);
        isEdgeIntersecting[6] = ExtrudedPointPolygonIntersection4Edge(xpt7, ff2.edges[2].base, ff1.edges, sepDir);
        isEdgeIntersecting[7] = ExtrudedPointPolygonIntersection4Edge(xpt8, ff2.edges[3].base, ff1.edges, sepDir);
    }
    intersectionPoints[0] = xpt1;
    intersectionPoints[1] = xpt2;
    intersectionPoints[2] = xpt3;
    intersectionPoints[3] = xpt4;
    intersectionPoints[4] = xpt5;
    intersectionPoints[5] = xpt6;
    intersectionPoints[6] = xpt7;
    intersectionPoints[7] = xpt8;
    for (int i = 0; i < ff1.numedges; i++)
    {
        if (Vector3(isEdgeIntersecting[i].mV) != GetVector3_Zero())
        {
            ptsOn1[numPoints] = intersectionPoints[i] + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - intersectionPoints[i]);
            ptsOn2[numPoints] = intersectionPoints[i] + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - intersectionPoints[i]);
            numPoints++;
        }
    }
    for (int i = 4; i < ff2.numedges + 4; i++)
    {
        if (Vector3(isEdgeIntersecting[i].mV) != GetVector3_Zero())
        {
            ptsOn1[numPoints] = intersectionPoints[i] + ff1.ownNormal * Dot(ff1.ownNormal, ff1.edges[0].base - intersectionPoints[i]);
            ptsOn2[numPoints] = intersectionPoints[i] + ff2.ownNormal * Dot(ff2.ownNormal, ff2.edges[0].base - intersectionPoints[i]);
            numPoints++;
        }
    }

    res.m_numpts = numPoints;
    return numPoints != 0;
}

/**
  \brief The contact points of two features (points, edges or faces: 0, 1 or more edges), by the
         feature pair function for their kinds. Face pairs of a quadrilateral and a triangle or
         two quadrilaterals try the vectorized versions first.
  \param res     Receives the contact points (m_ptsOn1 on feature 1, m_ptsOn2 on feature 2).
  \param sepDir  The separating direction of the features.
  \return        The result of the pair function.
*/
// 0x8341E420
unsigned int FindFeatureIntersectionPrism(rwc_FeatureIntersectionPrism &res, Feature &f1, Feature &f2, const Vector3 &sepDir)
{
    const int numEdges1 = f1.numedges;
    const int numEdges2 = f2.numedges;
    if (numEdges1 + numEdges2 == 0)
    {
        return FindPointPointPrism(res, res.m_ptsOn1, res.m_ptsOn2, f1, f2, sepDir);
    }
    if (numEdges1 * numEdges2 == 0)
    {
        // A point and an edge or a face.
        if (numEdges1 == 0)
        {
            if (numEdges2 == 1)
            {
                return FindEdgePointPrism(res, res.m_ptsOn2, res.m_ptsOn1, f2, f1, sepDir);
            }
            return FindFacePointPrism(res, res.m_ptsOn2, res.m_ptsOn1, f2, f1, sepDir);
        }
        if (numEdges1 == 1)
        {
            return FindEdgePointPrism(res, res.m_ptsOn1, res.m_ptsOn2, f1, f2, sepDir);
        }
        return FindFacePointPrism(res, res.m_ptsOn1, res.m_ptsOn2, f1, f2, sepDir);
    }
    if (numEdges1 == 1 && numEdges2 == 1)
    {
        return FindEdgeEdgePrism(res, res.m_ptsOn1, res.m_ptsOn2, f1, f2, sepDir);
    }
    if (numEdges1 == 1)
    {
        return FindFaceEdgePrism(res, res.m_ptsOn2, res.m_ptsOn1, f2, f1, sepDir);
    }
    if (numEdges2 == 1)
    {
        return FindFaceEdgePrism(res, res.m_ptsOn1, res.m_ptsOn2, f1, f2, sepDir);
    }

    unsigned int result = 0;
    if (numEdges1 == 4 && numEdges2 == 3)
    {
        result = FindFaceFacePrism4x3(res, res.m_ptsOn1, res.m_ptsOn2, f1, f2, sepDir);
    }
    else if (numEdges1 == 3 && numEdges2 == 4)
    {
        result = FindFaceFacePrism4x3(res, res.m_ptsOn2, res.m_ptsOn1, f2, f1, sepDir);
    }
    else if (numEdges1 == 4 && numEdges2 == 4)
    {
        result = FindFaceFacePrism4x4(res, res.m_ptsOn1, res.m_ptsOn2, f1, f2, sepDir);
    }
    if (result == 0)
    {
        // Not one of those, or the vectorized version failed.
        result = FindFaceFacePrism(res, res.m_ptsOn1, res.m_ptsOn2, f1, f2, sepDir);
    }
    return result;
}

} // namespace collision
} // namespace rw

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The triangle collision volume: bounding box, generalized primitive instance (GPTriangle
/// intervals and maximum features), the fat triangle / line segment test with its region walk
/// (FatTriangleLineSegIntersect, rwc_TriangleNearestPoint), line segment intersection and its
/// volume function table.
///
/// RenderWare Physics 5.01. Written as the reference (rwcollision_volumes 6.14.00 rwctriangle.cpp
/// and deprecated/rwclinetriangle.cpp) where this version matches; the GPTriangle feature code has
/// no reference. Each function's opening brace is on its line in the original source (blank
/// stretches keep that layout).

#include "rw/collision/capsule.h"
#include "rw/collision/sphere.h"
#include "rw/collision/triangle.h"
#include "rw/collision/volumedata.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/detail/xbox2/matrix44affine_operation_platform_inline.h"

#include <new>
#include <time.h>

namespace rw {
namespace collision {

using namespace rw::math::vpu;
using rw::math::fpu::EPSILON;
using rw::math::fpu::MINIMUM_RECIPROCAL;

/// The bounding box of the collision library (the template has no shorter name in this version).
typedef AABBoxTemplate<Matrix44Affine,Vector3,AABBoxMemoryDumpPolicy> AABBox;

/// The volume function table of the triangle volume (Volume::vTableArray[VOLUMETYPETRIANGLE]).
/// The member functions are const and the table's slots are not: only a reinterpret_cast converts them
/// (the slot typedefs of Volume are not accessible here).
Volume::VTable globalTriangleVTable =
{
    VOLUMETYPETRIANGLE,
    reinterpret_cast<unsigned int (Volume::*)(const Matrix44Affine *, unsigned int, AABBox &)>(&TriangleVolume::GetBBox),
    reinterpret_cast<Vector3 (Volume::*)()>(&TriangleVolume::GetBBoxDiag),
    reinterpret_cast<unsigned int (Volume::*)(const Vector3 &, Interval &)>(&TriangleVolume::GetInterval),
    reinterpret_cast<unsigned int (Volume::*)(unsigned int, const Vector3 &, Feature &)>(&TriangleVolume::GetMaximumFeature),
    reinterpret_cast<unsigned int (Volume::*)(GPInstance &, const Matrix44Affine *)>(&TriangleVolume::CreateGPInstance),
    reinterpret_cast<unsigned int (Volume::*)(const Vector3 &, const Vector3 &, const Matrix44Affine *, VolumeLineSegIntersectResult &, const float)>(&TriangleVolume::LineSegIntersect),
    static_cast<void (Volume::*)()>(&TriangleVolume::Release),
    "TriangleVolume",
    0
};

/**
  \brief Gets an axis aligned bounding box for the volume.

  The bounding box of the volume is transformed by the volume relative transform and by the input
  parent transform if it is not NULL. The transformations may translate and/or rotate the bbox
  which may increase the size of the bbox.
  \param tm     parent transformation to applied to the result bbox. May be NULL.
  \param tight  if true, a slower more precise algorithm may be used to compute the bbox.
  \param bBox   reference to a bbox to store the result.
  \return TRUE on success
*/
// 0x834213F0






































unsigned int TriangleVolume::GetBBox(const Matrix44Affine *tm, unsigned int /*tight*/, AABBox &bBox) const
{
    Matrix44Affine otm;

    if (tm)
    {
        otm.xAxis = TransformPoint(transform.xAxis, *tm);
        otm.yAxis = TransformPoint(transform.yAxis, *tm);
        otm.zAxis = TransformPoint(transform.zAxis, *tm);
    }
    else
    {
        otm = transform;
    }

    bBox.m_min = Min(otm.xAxis, Min(otm.yAxis, otm.zAxis));
    bBox.m_max = Max(otm.xAxis, Max(otm.yAxis, otm.zAxis));

    // Unaligned vector load removes a LHS
    VecFloat radiusVec(__vspltw(__lvlx(&GetRadius(), 0), 0));

    // Fatten by radius
    bBox.m_min -= radiusVec;
    bBox.m_max += radiusVec;

    return TRUE;
}

/**
  \brief Gets the diagonal of the volume's bounding box in the parent space.
  \return The extent of the three vertices, fattened by the radius.
*/
// 0x834214C8






Vector3 TriangleVolume::GetBBoxDiag() const
{
    Vector3 min = Min(transform.xAxis, Min(transform.yAxis, transform.zAxis));
    Vector3 max = Max(transform.xAxis, Max(transform.yAxis, transform.zAxis));

    // Unaligned vector load removes a LHS
    VecFloat radiusVec(__vspltw(__lvlx(&GetRadius(), 0), 0));

    // Fatten by radius
    min -= radiusVec;
    max += radiusVec;

    return max - min;
}

/**
  \brief Gets the bounding box of the instance: not implemented for triangles (the function only
  checks the type).
*/
// 0x83421510










void GPTriangle::GetBBox(AABBox & /*bbox*/) const
{

    rwASSERT(Type() == GPInstance::TRIANGLE);
}

/**
  \brief Gets the feature of the triangle furthest in a direction.

  Nearly along the normal the feature is the face (its three edges, wound by the side of the face
  dir points to and by ccw). Otherwise it is the vertex furthest along dir, or one of the two edges
  at that vertex when the edge is nearly perpendicular to dir (the more perpendicular one first).
  The edge planes are then built for the query direction.
  \param ccw      Counter-clockwise winding of the face edges.
  \param dir      The direction.
  \param feature  Receives the feature.
*/
// 0x83421B58


void GPTriangle::GetMaximumFeature(unsigned int ccw, const Vector3 &dir, Feature &feature) const
{

    rwASSERT(Type() == GPInstance::TRIANGLE);

    const float dp = Dot(dir, Normal());

    if (rw::math::fpu::Abs(dp) > 0.95f)
    {
        // Face feature: the three edges, in the winding of the side dir points to.
        if ((dp < 0.0f) == ccw)
        {
            feature.edges[0] = FeatureEdge(Vertex0(), EdgeDirection(0), EdgeLength(0));
            feature.edges[1] = FeatureEdge(Vertex2(), EdgeDirection(1), EdgeLength(1));
            feature.edges[2] = FeatureEdge(Vertex1(), EdgeDirection(2), EdgeLength(2));
            feature.region = 8;
        }
        else
        {
            feature.edges[0] = FeatureEdge(Vertex0(), -EdgeDirection(2), EdgeLength(2));
            feature.edges[1] = FeatureEdge(Vertex1(), -EdgeDirection(1), EdgeLength(1));
            feature.edges[2] = FeatureEdge(Vertex2(), -EdgeDirection(0), EdgeLength(0));
            feature.region = 0;
        }
        feature.ownNormal = Normal();
        feature.numedges = 3;
    }
    else
    {
        // The vertex furthest along dir, and how perpendicular each edge is to dir.
        const VecFloat d0 = Dot(dir, Vertex0());
        const VecFloat d1 = Dot(dir, Vertex1());
        const VecFloat d2 = Dot(dir, Vertex2());
        const VecFloat e0 = Abs(Dot(dir, EdgeDirection(0)));
        const VecFloat e1 = Abs(Dot(dir, EdgeDirection(1)));
        const VecFloat e2 = Abs(Dot(dir, EdgeDirection(2)));

        // Edge 0 runs from vertex 0 to vertex 2, edge 1 from vertex 2 to vertex 1 and edge 2 from
        // vertex 1 to vertex 0.
        if (d0 > d1 && d0 > d2)
        {
            if (e0 < krGPFeatureSimplificationThreshold && e0 < e2)
            {
                feature.edges[0] = FeatureEdge(Vertex0(), EdgeDirection(0), EdgeLength(0));
                feature.numedges = 1;
            }
            else if (e2 < krGPFeatureSimplificationThreshold)
            {
                feature.edges[0] = FeatureEdge(Vertex1(), EdgeDirection(2), EdgeLength(2));
                feature.numedges = 1;
            }
            else
            {
                feature.numedges = 0;
                feature.pt = Vertex0();
            }
        }
        else if (d1 > d2)
        {
            if (e1 < krGPFeatureSimplificationThreshold && e1 < e2)
            {
                feature.edges[0] = FeatureEdge(Vertex2(), EdgeDirection(1), EdgeLength(1));
                feature.numedges = 1;
            }
            else if (e2 < krGPFeatureSimplificationThreshold)
            {
                feature.edges[0] = FeatureEdge(Vertex1(), EdgeDirection(2), EdgeLength(2));
                feature.numedges = 1;
            }
            else
            {
                feature.numedges = 0;
                feature.pt = Vertex1();
            }
        }
        else
        {
            if (e0 < krGPFeatureSimplificationThreshold && e0 < e1)
            {
                feature.edges[0] = FeatureEdge(Vertex0(), EdgeDirection(0), EdgeLength(0));
                feature.numedges = 1;
            }
            else if (e1 < krGPFeatureSimplificationThreshold)
            {
                feature.edges[0] = FeatureEdge(Vertex2(), EdgeDirection(1), EdgeLength(1));
                feature.numedges = 1;
            }
            else
            {
                feature.numedges = 0;
                feature.pt = Vertex2();
            }
        }
    }

    feature.BuildEdgePlanes(ccw, dir);
}

/**
  \brief Gets the extent of the triangle along a direction (the fatness is not included).
  \param dir       The direction.
  \param interval  Receives the minimum and maximum of the vertices projected on dir.
*/
// 0x83421578






















void GPTriangle::GetInterval(const Vector3 &dir, Interval &interval) const
{

    rwASSERT(Type() == GPInstance::TRIANGLE);

    const VecFloat d0 = Dot(dir, Vertex0());
    const VecFloat d1 = Dot(dir, Vertex1());
    const VecFloat d2 = Dot(dir, Vertex2());

    interval.min = Min(Min(d0, d1), d2);
    interval.max = Max(Max(d0, d1), d2);
}

/**
  \brief Gets the extents of the triangle along several directions (the fatness is not included).
  \param dirs       The directions.
  \param numDirs    The number of directions.
  \param intervals  Receives the interval of each direction.
*/
// 0x83421620













void GPTriangle::GetIntervals(const Vector3 *dirs, unsigned int numDirs, Interval *intervals) const
{

    rwASSERT(Type() == GPInstance::TRIANGLE);

    for (unsigned int i = 0; i < numDirs; i++)
    {
        const VecFloat d0 = Dot(dirs[i], Vertex0());
        const VecFloat d1 = Dot(dirs[i], Vertex1());
        const VecFloat d2 = Dot(dirs[i], Vertex2());

        intervals[i].min = Min(Min(d0, d1), d2);
        intervals[i].max = Max(Max(d0, d1), d2);
    }
}

/**
  \internal
  \brief Create the generalized primitive instance data.

  This precomputes some data that is used for the generalized primitive intersection test.
  The face direction and three edge directions are computed in world coordinates, the radius, and
  several virtual function pointers are loaded into the instance structure (see
  GPTriangle::Initialize).
  \param instance  output generalized primitive instance data.
  \param tm        parent transformation to applied to the volume. May be NULL.
  \return TRUE on success.
*/
// 0x83422128





















unsigned int TriangleVolume::CreateGPInstance(GPInstance &instance, const Matrix44Affine *tm) const
{
    Matrix44 mtx = GetMatrix44_Identity();
    if (tm)
    {
        mtx = Matrix44(*tm);
    }

    Vector3 v0 = transform.xAxis;
    Vector3 v1 = transform.yAxis;
    Vector3 v2 = transform.zAxis;
    Vector3 normal;
    GetNormal(normal, NULL);

    if (tm)
    {
        v0 = TransformPoint(v0, mtx);
        v1 = TransformPoint(v1, mtx);
        v2 = TransformPoint(v2, mtx);
        normal = TransformVector(normal, mtx);
    }

    // initialize GP instance
    GPTriangle *triangle = static_cast<GPTriangle *>(&instance);
    triangle->Initialize(v0, v1, v2, GetRadius(), GetFlags(), GetEdgeCos(0), GetEdgeCos(1), GetEdgeCos(2), reinterpret_cast<unsigned int>(this), 0, normal);

    return TRUE;
}

/**
  \brief Gets the extent of the volume along a direction: not supported by the triangle volume
  (the GPTriangle does it).
  \return TRUE.
*/
// 0x834216F8







unsigned int TriangleVolume::GetInterval(const Vector3 & /*dir*/, Interval & /*interval*/) const
{
    return TRUE;
}

/**
  \brief Gets the maximum feature of the volume: the three edges of the triangle.
  \param feature  Receives the edges (their plane normals are not set).
  \return TRUE.
*/
// 0x83421700




unsigned int TriangleVolume::GetMaximumFeature(unsigned int /*ccw*/, const Vector3 & /*dir*/, Feature &feature) const
{
    const Vector3 p0 = transform.xAxis;
    const Vector3 p1 = transform.yAxis;
    const Vector3 p2 = transform.zAxis;

    feature.edges[0] = FeatureEdge(p0, p1);
    feature.edges[1] = FeatureEdge(p1, p2);
    feature.edges[2] = FeatureEdge(p2, p0);
    feature.numedges = 3;
    return TRUE;
}

/**
  \internal
  \brief rwc_TriangleNearestPoint computes nearest point on triangle to inPoint.

  This algorithm is based on the paper by David Eberly at
  http://www.magic-software.com/Documentation/pt3tri3.pdf

  \note This computes the point nearest to inPoint on the triangle defined by the three point
  (v0,v1,v2). The region number is returned, and the point on the triangle nearest to inPoint is
  returned. This does not return the distance because it is just as efficient for the caller to
  compute it.
  \param outPoint  point on triangle nearest to inPoint
  \param outU      parametric coordinates of the outPoint on the triangle
  \param outV      parametric coordinates of the outPoint on the triangle
  \param inPoint   input point
  \param v0        a triangle vertex
  \param v1        a triangle vertex
  \param v2        a triangle vertex
  \return Returns region number, see rwc_Region enum.

  For example, if the nearest point is on the edge connecting v1 and v2, then the region would be 5
  and the u+v would equal 1. The value of outPoint is always v0*(1-u-v)+v1*u+v2*v which is the same
  as v0+e0*u+e1*v.
*/
// 0x83421878
















static rwc_Region rwc_TriangleNearestPoint(Vector3 &outPoint, float &outU, float &outV, const Vector3 &inPoint, const Vector3 &v0, const Vector3 &v1, const Vector3 &v2)
{
    Vector3 bp, edge0, edge1;
    float a, b, c, d, e;
    float det, s, t;
    float num, den;
    unsigned int nf;
    rwc_Region region;

    edge0 = v1 - v0;
    edge1 = v2 - v0;
    bp = v0 - inPoint;

    a = Dot(edge0, edge0);
    b = Dot(edge0, edge1);
    c = Dot(edge1, edge1);
    d = Dot(edge0, bp);
    e = Dot(edge1, bp);

    // The triangle is parameterized by s[0,det] along edge0 and t[0,det] along edge1. We compute
    // the nearest point (s,t) and then looking at the values of s and t, we can tell what region
    // the point is in.

    det = a*c - b*b;
    s = b*e - c*d;
    t = b*d - a*e;

    if (det < MINIMUM_RECIPROCAL)
    {
        // This is special code to handle triangles with zero area.
        // Just choose the longest side.

        num = a - 2*b + c;      // this is dot(edge2,edge2)
        if (a > c)
        {
            nf = (a > num ? 0u : 2u);
        }
        else
        {
            nf = (c > num ? 1u : 2u);
        }
    }
    else if (s+t > det)
    {
        if (s < 0.0f)
        {
            nf = (c+e < b+d ? 1u : 2u);
        }
        else if (t < 0.0f)
        {
            nf = (a+d < b+e ? 0u : 2u);
        }
        else
        {
            nf = (2u);
        }
    }
    else if (s < 0.0f)
    {
        nf = (-e > 0.0f ? 1u : 0u);
    }
    else if (t < 0.0f)
    {
        nf = (-d > 0.0f ? 0u : 1u);
    }
    else
    {
        nf = 3;
    }

    // Having determined which feature is nearest to the point, normalize (s,t) to the range [0,1]
    // such that s+t <= 1.

    switch (nf)
    {
    case 0:                  // nearest point is on edge0
        if (d >= 0.0f)
        {
            s = 0.0f;
            region = rwc_REGION_VERT0;
        }
        else if (-d >= a)
        {
            s = 1.0f;
            region = rwc_REGION_VERT1;
        }
        else
        {
            s = -d/a;
            region = rwc_REGION_EDGE0;
        }
        t = 0.0f;

        break;
    case 1:                  // nearest point is on edge1
        s = 0.0f;

        if (e >= 0.0f)
        {
            t = 0.0f;
            region = rwc_REGION_VERT0;
        }
        else if (-e >= c)
        {
            t = 1.0f;
            region = rwc_REGION_VERT2;
        }
        else
        {
            t = -e/c;
            region = rwc_REGION_EDGE1;
        }
        break;
    case 2:                  // nearest point is on edge2
        num = c + e - b - d;
        if (num <= 0.0f)
        {
            s = 0.0f;
            t = 1.0f;
            region = rwc_REGION_VERT2;
        }
        else
        {
            den = a - 2*b + c;
            if (num >= den)
            {
                s = 1.0f;
                t = 0.0f;
                region = rwc_REGION_VERT1;
            }
            else
            {
                s = num/den;
                t = 1.0f - s;
                region = rwc_REGION_EDGE2;
            }
        }
        break;
    default:                 // nearest point is interior
        num = Reciprocal(det);
        s *= num;
        t *= num;
        region = rwc_REGION_FACE;
        break;
    }

    // Convert the parameterized point (s,t) to an actual 3D point, and return the region number.

    outU = s;
    outV = t;
    outPoint = v0 + edge0 * VecFloat(s) + edge1 * VecFloat(t);

    return region;
}

/**
  \internal
  \brief The sum of the absolute values of the elements of a vector.
*/
// 0x834222D0










static float rwc_SumAbs(const Vector3 &v)
{
    const Vector3 absV = Abs(v);
    return static_cast<float>(absV.GetX()) + static_cast<float>(absV.GetY()) + static_cast<float>(absV.GetZ());
}

/**
  \internal
  \brief Test whether a fat triangle is intersected by a line segment.

  On entry you must set the result.normal to the triangle normal. If the function returns true, the
  result position is set to the intersection position. The result normal is the surface normal of
  the volume at the point of intersection. The result lineParam is the parametric distance from
  lineStart to intersection. The result volParam (x,y) is the barycentric coordinates of the point
  of nearest point on the triangle to the point of intersection. The volParam(z) is the penetration
  distance of lineStart into the trangle, squared.
  \param result     input: You must set the normal, output: the result of the test.
  \param lineStart  The origin of the line segment.
  \param lineDelta  The offset to the end of the line segment.
  \param v0         Triangle vertex 0
  \param v1         Triangle vertex 1
  \param v2         Triangle vertex 2
  \param radius     Triangle fatness
  \return TRUE if the segment intersects the volume.
*/
// 0x83422310













unsigned int FatTriangleLineSegIntersect(VolumeLineSegIntersectResult &result, const Vector3 &lineStart, const Vector3 &lineDelta, const Vector3 &v0, const Vector3 &v1, const Vector3 &v2, float radius)
{
    Vector3 a, b, d, s, t, axd, dxb, bxa;
    float u, v, w, det, invdet, sign, q, r;
    rwc_Region region;
    unsigned int regionCount = 5;
    Fraction distA, distB;
    int iA;

    result.lineParam = 0.0f;

    s  = lineStart - v0;
    d = lineDelta;

    a = v1 - v0;
    b = v2 - v0;

    // calc determinant = a*(dxb) = b*(axd) = d*(bxa)

    dxb = Cross(d, b);
    det = Dot(a, dxb);
    sign = 1.0f;

    if (det < 0.0f)
    {
        det = -det;
        sign = -1.0f;
    }

    // Test if lineStart is beyond the back face

    r = sign * static_cast<float>(Dot(result.normal, s));
    if (r < -radius)
    {
        return FALSE;
    }

    // calc barycentric coordinates and test in range
    // this also rejects cases where line is parallel to triangle face and is outside of the triangle slab

    u = sign * static_cast<float>(Dot(s, dxb));
    q = radius * rwc_SumAbs(dxb);

    if (u < -q || u > det + q)
    {
        return FALSE;
    }

    axd = Cross(a, d);
    v = sign * static_cast<float>(Dot(s, axd));
    r = radius * rwc_SumAbs(axd);

    if (v < -r || v > det + r || u + v > det + q + r)
    {
        return FALSE;
    }

    // Test for intersection with near face of fat triangle
    // If det < MINIMUM_RECIPROCAL, the line is parallel to triangle face, and we already know from previous check
    // that it must be inside the triangle slab

    if (det > MINIMUM_RECIPROCAL)
    {
        t = s - result.normal * VecFloat(radius * sign);
        bxa = Cross(b, a);
        w = -sign * static_cast<float>(Dot(t, bxa));

        if (w > det)
        {
            // Line delta is not long enough to reach the near face

            return FALSE;
        }

        if (w >= 0.0f)
        {
            // Advance the lineParam to the front face plane

            invdet = Reciprocal(det);
            result.lineParam += w * invdet;

            u = sign * static_cast<float>(Dot(t, dxb));

            if (u >= 0.0f && u <= det)
            {
                v = sign * static_cast<float>(Dot(t, axd));

                if (v >= 0.0f && u + v <= det)
                {
                    // We hit the flat front face

                    result.position = lineStart + d * VecFloat(result.lineParam);
                    result.normal *= VecFloat(sign);
                    result.volParam.Set(u * invdet, v * invdet, 0.0f);
                    return TRUE;
                }
            }

            s += d * VecFloat(result.lineParam);
            d *= VecFloat(1.0f - result.lineParam);
        }
    }

    // If we arrive here it means that the line is near the triangle, but doesn't hit
    // the front face. We first determine if the lineStart is between the flat faces.
    // If so, return, else begin region walk to test the curved parts.

    s += v0;            // this means s = lineStart + lineDelta*lineParam

    region = rwc_TriangleNearestPoint(t, u, v, s, v0, v1, v2);

    // test if s is inside the fat triangle
    w = radius*radius - static_cast<float>(MagnitudeSquared(s - t));
    if (w > 0.0f)
    {
        result.position = s;
        result.normal = s - t;
        result.normal = Normalize(result.normal);
        result.volParam.Set(u, v, w);
        return TRUE;
    }

    if (region == rwc_REGION_FACE)    // face region, no walking is needed.
    {
        result.position = s;

        if (det < 0.0f)
        {
            result.normal *= VecFloat(-1.0f);
        }
        result.volParam.Set(u, v, 0.0f);
        return TRUE;
    }

    // Begin region walk

    while (regionCount--)
    {
        if (region <= rwc_REGION_VERT2)        // vertex region
        {
            iA = rwcSphereLineSegIntersect(&distA, s, d, t, radius);

            if (iA < 0)      // d is pointing AWAY from the sphere
            {
                return FALSE;
            }

            // At this point we know that the line hits the sphere, or it misses it but is pointing
            // toward it (iA==0). The vertex region is actually a wedge of a sphere, like a piece of
            // an orange, sectioned off by two planes which are perpendicular to the two edge
            // vectors. If we have a hit (iA==1) then we check that the distance to the
            // intersection is less than the distance to either plane.

            // Compute e0,e1 the two edges adjacent to the current vertex
            switch (region)
            {
            case rwc_REGION_VERT0:
                a = v1 - v0;
                b = v2 - v0;
                break;
            case rwc_REGION_VERT1:
                a = v0 - v1;
                b = v2 - v1;
                break;
            default:
                a = v0 - v2;
                b = v1 - v2;
            }

            // compare region exit distance
            if ((distB.den = Dot(d, a)) > MINIMUM_RECIPROCAL &&
                (distB.num = Dot(t - s, a)) > 0.0f &&
                (iA == 0 || !FracLT(distA, distB)))
            {
                distA = distB;
                iA = (region + 6)/2;  // go to edge region
            }

            // test the other edge region
            if ((distB.den = Dot(d, b)) > MINIMUM_RECIPROCAL &&
                (distB.num = Dot(t - s, b)) > 0.0f &&
                (iA == 0 || !FracLT(distA, distB)))
            {
                distA = distB;
                iA = (region + 9)/2;  // go to edge region
            }

            if (iA == 0)
            {
                return FALSE;
            }

            if (iA > 2)             // walk to edge region 3, 4, or 5
            {
                region = rwc_Region(iA);
            }
            else            // Hits fat vertex first. We are done.
            {
                w = distA.num*rw::math::fpu::Reciprocal(distA.den);
                result.lineParam += w - w * result.lineParam;
                result.position = s + d*VecFloat(w);
                result.normal = result.position - t;
                result.normal *= Reciprocal(VecFloat(radius));
                result.volParam.Set(
                    float(region==rwc_REGION_VERT1),
                    float(region==rwc_REGION_VERT2), 0.0f);
                break;                                         //  BREAK LOOP
            }
        }
        else                        // edge region
        {
            switch (region)
            {
            case rwc_REGION_EDGE0:
                t = v0;
                a = v1-v0;
                break;
            case rwc_REGION_EDGE1:
                t = v0;
                a = v2-v0;
                break;
            default:
                t = v1;
                a = v2-v1;
            }

            iA = rwcCylinderLineSegIntersect(&distA, s, d, t, a, MagnitudeSquared(a), radius, 0, 0);

            if (iA < 0)   // d points AWAY from the edge tube
            {
                return FALSE;
            }

            // compare to region exit distance

            if ((distB.den = Dot(d, a)) > MINIMUM_RECIPROCAL &&
                (distB.num = Dot(t + a - s, a)) > 0.0f &&
                (iA == 0 || !FracLT(distA, distB)))
            {
                region = rwc_Region(region / 2);       // go to vertex region
                t += a;
                distA = distB;
                iA = 1;
            }
            else
            {
                if ((distB.den *= -1.0f) > MINIMUM_RECIPROCAL &&
                    (distB.num = Dot(s - t, a)) > 0.0f &&
                    (iA == 0 || !FracLT(distA, distB)))
                {
                    region = rwc_Region((region - 3) / 2);     // go to vertex region
                    distA = distB;
                    iA = 1;
                }
            }

            if (iA == 0)
            {
                return FALSE;
            }
            // Hits fattened edge first. We are done.
            if (region > rwc_REGION_VERT2)
            {
                w = distA.num*rw::math::fpu::Reciprocal(distA.den);
                result.lineParam += w - w * result.lineParam;
                s += d*VecFloat(w);
                r = MagnitudeSquared(a);
                q = Dot(s - t, a) * Reciprocal(r);
                b = t + a*VecFloat(q);
                result.normal = s - b;
                result.normal *= Reciprocal(VecFloat(radius));
                result.position = s;
                if (region==rwc_REGION_EDGE0)
                {
                    result.volParam.Set(q, 0.0f, 0.0f);
                }
                else if (region==rwc_REGION_EDGE1)
                {
                    result.volParam.Set(0.0f, q, 0.0f);
                }
                else
                {
                    result.volParam.Set(1.0f - q, q, 0.0f);
                }
                break;                                         //  BREAK LOOP
            }
        }


        // push the point forward to the next region

        w = distA.num*rw::math::fpu::Reciprocal(distA.den);
        result.lineParam += w * (1.0f - result.lineParam);
        s += d*VecFloat(w);
        d *= VecFloat(1.0f - w);

        if (w > 1.0f)
        {
            return FALSE;
        }



        rwASSERT(result.lineParam < 1.1f);

    }   // END REGION WALK LOOP

    return TRUE;
}

/**
  \brief Test whether a triangle is intersected by a line segment.

  This returns the location of the intersection point in world space, the normal of the volume
  surface at the point of intersection, and the parametric distance of the intersection from the
  start of the line. A fat test sets the normal before the test (FatTriangleLineSegIntersect needs
  it) and moves the position back onto the triangle's surface; a thin test computes the normal of a
  hit.
  \param result     This will be set to the result of the test.
  \param lineStart  The origin of the line segment.
  \param lineDelta  The offset to the end of the line segment.
  \param v0         Triangle vertex 0
  \param v1         Triangle vertex 1
  \param v2         Triangle vertex 2
  \param fatness    The fatness of the triangle and line.
  \return TRUE if the segment intersects the triangle.
*/
// 0x83422E98









unsigned int TriangleLineSegIntersect(VolumeLineSegIntersectResult &result, const Vector3 &lineStart, const Vector3 &lineDelta, const Vector3 &v0, const Vector3 &v1, const Vector3 &v2, const float fatness)
{
    unsigned int hit;

    if (fatness == 0.0f)
    {
        hit = ThinTriangleLineSegIntersect(result, lineStart, lineDelta, v0, v1, v2);
        if (hit)
        {
            // compute the normal
            Cross(v0 - v1, v0 - v2, result.normal);
            result.normal = Normalize(result.normal);
        }
    }
    else
    {
        // compute the normal
        Cross(v0 - v1, v0 - v2, result.normal);
        result.normal = Normalize(result.normal);

        hit = FatTriangleLineSegIntersect(result, lineStart, lineDelta, v0, v1, v2, fatness);
        if (hit)
        {
            result.position -= result.normal * fatness;
        }
    }

    return hit;
}

/**
  \brief Test whether a triangle volume is intersected by a line segment.

  This returns the location of the intersection point in world space, the normal of the volume
  surface at the point of intersection, and the parametric distance of the intersection from the
  start of the line.
  \param pt1      The origin of the line segment.
  \param pt2      The end of the line segment.
  \param tm       Transformation Matrix of the parent reference frame.
  \param result   This will be set to the result of the test.
  \param fatness  The fatness of the line.
  \return TRUE if the segment intersects the volume.
*/
// 0x83423038






















unsigned int TriangleVolume::LineSegIntersect(const Vector3 &pt1, const Vector3 &pt2, const Matrix44Affine *tm, VolumeLineSegIntersectResult &result, const float fatness) const
{
    Vector3 v0, v1, v2;
    GetPoints(v0, v1, v2, tm);

    return TriangleLineSegIntersect(result, pt1, pt2 - pt1, v0, v1, v2, fatness);
}

} // namespace collision
} // namespace rw

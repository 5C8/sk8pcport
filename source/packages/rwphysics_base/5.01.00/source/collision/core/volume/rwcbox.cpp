// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The box collision volume: initialization, bounding box, generalized primitive instance (GPBox
/// intervals and maximum features) and line segment intersection, and its volume function table.
///
/// RenderWare Physics 5.01. Written as the reference (rwcollision_volumes 6.14.00 rwcbox.cpp and
/// deprecated/rwclineplane.cpp) where this version matches; the GPBox feature code and the region
/// walk of LineSegIntersect have no reference. Each function's opening brace is on its line in the
/// original source (blank stretches keep that layout).

#include "rw/collision/box.h"
#include "rw/collision/capsule.h"
#include "rw/collision/sphere.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/detail/xbox2/matrix44affine_operation_platform_inline.h"

#include <new>
#include <time.h>

namespace rw {
namespace collision {

using namespace rw::math::vpu;

/**
  \internal
  \brief This macro maps integers (0, 1, 2) into (1, 2, 0).
*/
#define rwc_NextMod3(i) ((1<<(i))&3)

/// The bounding box of the collision library (the template has no shorter name in this version).
typedef AABBoxTemplate<Matrix44Affine,Vector3,AABBoxMemoryDumpPolicy> AABBox;

/// The volume function table of the box volume (Volume::vTableArray[VOLUMETYPEBOX]).
/// The member functions are const and the table's slots are not: only a reinterpret_cast converts them
/// (the slot typedefs of Volume are not accessible here).
Volume::VTable globalBoxVTable =
{
    VOLUMETYPEBOX,
    reinterpret_cast<unsigned int (Volume::*)(const Matrix44Affine *, unsigned int, AABBox &)>(&BoxVolume::GetBBox),
    reinterpret_cast<Vector3 (Volume::*)()>(&BoxVolume::GetBBoxDiag),
    reinterpret_cast<unsigned int (Volume::*)(const Vector3 &, Interval &)>(&BoxVolume::GetInterval),
    reinterpret_cast<unsigned int (Volume::*)(unsigned int, const Vector3 &, Feature &)>(&BoxVolume::GetMaximumFeature),
    reinterpret_cast<unsigned int (Volume::*)(GPInstance &, const Matrix44Affine *)>(&BoxVolume::CreateGPInstance),
    reinterpret_cast<unsigned int (Volume::*)(const Vector3 &, const Vector3 &, const Matrix44Affine *, VolumeLineSegIntersectResult &, const float)>(&BoxVolume::LineSegIntersect),
    static_cast<void (Volume::*)()>(&BoxVolume::Release),
    "BoxVolume",
    0
};

/**
  \brief Constructs a box volume in a resource.
  \param resource    The memory (16-byte aligned, the size of a Volume).
  \param dimensions  The half lengths of the box along X, Y and Z.
  \return            The volume, or NULL when the resource has no memory.
*/
// 0x834206D0
BoxVolume *BoxVolume::Initialize(const rw::Resource &resource, const Vector3 &dimensions)




























{

    rwASSERTALIGN(resource.GetMemoryResource(), rwcVOLUMEALIGNMENT);
    return new (resource.GetMemoryResource()) BoxVolume(dimensions);
}

/**
  \brief Constructs a box volume in a resource.
  \param resource  The memory (16-byte aligned, the size of a Volume).
  \param halfX     The half length of the box along X.
  \param halfY     The half length of the box along Y.
  \param halfZ     The half length of the box along Z.
  \return          The volume, or NULL when the resource has no memory.
*/
// 0x83420768
BoxVolume *BoxVolume::Initialize(const rw::Resource &resource, float halfX, float halfY, float halfZ)



{

    rwASSERTALIGN(resource.GetMemoryResource(), rwcVOLUMEALIGNMENT);
    return new (resource.GetMemoryResource()) BoxVolume(Vector3(halfX, halfY, halfZ));
}

/**
  \brief Gets the bounding box of the instance: not implemented for boxes (the function only checks
  the type).
*/
// 0x8341E780
void GPBox::GetBBox(AABBox & /*bbox*/) const







{

    rwASSERT(Type() == GPInstance::BOX);
}

/**
  \brief Gets the feature of the box furthest in a direction: the face whose normal is nearly
  parallel to the direction (two face normals nearly perpendicular to it), else the edge along the
  one nearly perpendicular face normal, else the vertex.
  \param ccw      The winding of the face edges: counter-clockwise seen along dir when nonzero.
  \param dir      The direction.
  \param feature  Receives the feature: four edges and the face normal for a face, one edge for an
                  edge, the point for a vertex.
*/
// 0x8341EC00
void GPBox::GetMaximumFeature(unsigned int ccw, const Vector3 &dir, Feature &feature) const





{

    rwASSERT(Type() == GPInstance::BOX);

    // The signs of the two other axes at each corner of a face, in winding order.
    static float axis_corner_signs[4][2] = {{1.0f, 1.0f}, {1.0f, -1.0f}, {-1.0f, -1.0f}, {-1.0f, 1.0f}};
    // The featureStep0/featureStep1 entries (+ or - half length) of each corner of a face.
    static int axis_corner_index[4][2] = {{0, 0}, {0, 1}, {1, 1}, {1, 0}};
    // The two other axes of each axis.
    static int other_dir_indices[3][2] = {{1, 2}, {0, 2}, {0, 1}};

    Vector3 maxPt = GetVector3_Zero();
    float maxDot = 0.0f;
    int numPerpendicular = 0;
    int faceAxis = 0;
    int edgeAxis = 0;
    int i;

    // Count the face normals nearly perpendicular to dir.
    for (i = 0; i < 3; i++)
    {
        float dot = Dot(dir, FaceNormal(i));
        if (rw::math::fpu::Abs(dot) < 0.2f)
        {
            numPerpendicular++;
            edgeAxis = i;
        }
        else
        {
            faceAxis = i;
        }
    }

    if (numPerpendicular == 2)
    {
        // Face feature: the face of faceAxis on the side of dir.
        const Vector3 &normal = mFaceNormals[faceAxis];
        const float dot = Dot(normal, dir);
        float sign = (dot > 0.0f) ? 1.0f : -1.0f;
        Vector3 faceCenter = Center() + normal * (HalfSize(faceAxis) * sign);

        // The other two axes of axis 1 (0, 2) are not in cyclic order: flip its winding.
        if (faceAxis == 1)
        {
            sign = -sign;
        }

        const int dir0 = other_dir_indices[faceAxis][0];
        const int dir1 = other_dir_indices[faceAxis][1];
        Vector3 featureStep0[2];
        Vector3 featureStep1[2];
        Vector3 directions[4];
        Vector3 planeNormals[4];
        float lengths[2];

        featureStep0[0] = FaceNormal(dir0) * HalfSize(dir0);
        featureStep0[1] = FaceNormal(dir0) * -HalfSize(dir0);
        featureStep1[0] = FaceNormal(dir1) * HalfSize(dir1);
        featureStep1[1] = FaceNormal(dir1) * -HalfSize(dir1);

        // The edge directions around the face, and the edge plane normals (the edge direction
        // crossed with the extrusion direction, normalized).
        directions[0] = -FaceNormal(dir1);
        directions[1] = -FaceNormal(dir0);
        directions[2] = FaceNormal(dir1);
        directions[3] = FaceNormal(dir0);

        if (ccw)
        {
            float lengthSq;

            planeNormals[2] = Cross(directions[2], dir);
            lengthSq = MagnitudeSquared(planeNormals[2]);
            if (lengthSq > rw::math::fpu::EPSILON)
            {
                planeNormals[2] *= InvSqrt(lengthSq);
            }

            planeNormals[3] = Cross(directions[3], dir);
            lengthSq = MagnitudeSquared(planeNormals[3]);
            if (lengthSq > rw::math::fpu::EPSILON)
            {
                planeNormals[3] *= InvSqrt(lengthSq);
            }
        }
        else
        {
            float lengthSq;

            planeNormals[2] = Cross(dir, directions[2]);
            lengthSq = MagnitudeSquared(planeNormals[2]);
            if (lengthSq > rw::math::fpu::EPSILON)
            {
                planeNormals[2] *= InvSqrt(lengthSq);
            }

            planeNormals[3] = Cross(dir, directions[3]);
            lengthSq = MagnitudeSquared(planeNormals[3]);
            if (lengthSq > rw::math::fpu::EPSILON)
            {
                planeNormals[3] *= InvSqrt(lengthSq);
            }
        }
        planeNormals[0] = -planeNormals[2];
        planeNormals[1] = -planeNormals[3];

        lengths[0] = HalfSize(dir1) * 2.0f;
        lengths[1] = HalfSize(dir0) * 2.0f;

        if ((sign < 0.0f) == ccw)
        {
            for (i = 0; i < 4; i++)
            {
                feature.edges[i] = FeatureEdge(faceCenter + featureStep0[axis_corner_index[i][0]] + featureStep1[axis_corner_index[i][1]],
                                               directions[i], planeNormals[i], lengths[i & 1]);
            }
        }
        else
        {
            // The same edges reversed: in the opposite order, from the other corner, in the opposite direction.
            for (i = 0; i < 4; i++)
            {
                feature.edges[3 - i] = FeatureEdge(faceCenter + featureStep0[axis_corner_index[(i + 1) & 3][0]] + featureStep1[axis_corner_index[(i + 1) & 3][1]],
                                                   directions[(i + 2) & 3], planeNormals[(i + 2) & 3], lengths[i & 1]);
            }
        }

        feature.ownNormal = normal * VecFloat(-sign);
        feature.numedges = 4;
        feature.region = 0;
        return;
    }

    if (numPerpendicular == 1)
    {
        // Edge feature: the edge along edgeAxis at the corner of the other two axes furthest along dir.
        const int dir0 = other_dir_indices[edgeAxis][0];
        const int dir1 = other_dir_indices[edgeAxis][1];
        int maxIndex = -1;

        for (i = 0; i < 4; i++)
        {
            Vector3 corner = Center() + FaceNormal(dir0) * (HalfSize(dir0) * axis_corner_signs[i][0])
                                      + FaceNormal(dir1) * (HalfSize(dir1) * axis_corner_signs[i][1]);
            float dot = Dot(corner, dir);
            if (maxIndex < 0 || dot > maxDot)
            {
                maxPt = corner;
                maxDot = dot;
                maxIndex = i;
            }
        }

        const Vector3 halfEdge = FaceNormal(edgeAxis) * HalfSize(edgeAxis);
        feature.edges[0] = FeatureEdge(maxPt - halfEdge, maxPt + halfEdge);
        feature.numedges = 1;
        feature.region = 0;
    }
    else
    {
        // Vertex feature: the corner furthest along dir.
        int maxIndex = -1;

        for (i = 0; i < 8; i++)
        {
            float sign0 = (i < 4) ? -1.0f : 1.0f;
            Vector3 corner = Center() + FaceNormal(0) * (HalfSize(0) * sign0)
                                      + FaceNormal(1) * (HalfSize(1) * axis_corner_signs[i & 3][0])
                                      + FaceNormal(2) * (HalfSize(2) * axis_corner_signs[i & 3][1]);
            float dot = Dot(corner, dir);
            if (maxIndex < 0 || dot > maxDot)
            {
                maxPt = corner;
                maxDot = dot;
                maxIndex = i;
            }
        }

        feature.pt = maxPt;
        feature.numedges = 0;
        feature.region = 0;
    }
}

/**
  \brief Gets the extent of the box along a direction.
  \param dir       The direction.
  \param interval  Receives the minimum and maximum of the box projected on dir.
*/
// 0x8341E7E8
void GPBox::GetInterval(const Vector3 &dir, Interval &interval) const













{

    rwASSERT(Type() == GPInstance::BOX);

    interval.min = interval.max = Dot(Center(), dir);

    // The half lengths projected on dir.
    float half_extent = Abs(HalfSize(0) * Dot(FaceNormal(0), dir).GetFloat())
                 + Abs(HalfSize(1) * Dot(FaceNormal(1), dir).GetFloat())
                 + Abs(HalfSize(2) * Dot(FaceNormal(2), dir).GetFloat());

    interval.min -= half_extent;
    interval.max += half_extent;
}

/**
  \brief Gets the extents of the box along several directions.
  \param dirs       The directions.
  \param numDirs    The number of directions.
  \param intervals  Receives the interval of each direction.
*/
// 0x8341F5D8
void GPBox::GetIntervals(const Vector3 *dirs, unsigned int numDirs, Interval *intervals) const












{

    rwASSERT(Type() == GPInstance::BOX);

    // The face normals scaled by the half lengths: the box extent along d is the sum of their |Dot|.
    const Vector3 dimensions = HalfSizeDimensionsVec();
    const Vector3 axis0 = FaceNormal(0) * dimensions.GetX();
    const Vector3 axis1 = FaceNormal(1) * dimensions.GetY();
    const Vector3 axis2 = FaceNormal(2) * dimensions.GetZ();

    for (unsigned int i = 0; i < numDirs; i++)
    {
        const VecFloat center = Dot(dirs[i], Center());
        const VecFloat extent = Abs(Dot(axis0, dirs[i])) + Abs(Dot(axis1, dirs[i])) + Abs(Dot(axis2, dirs[i]));
        intervals[i].min = center - extent;
        intervals[i].max = center + extent;
    }
}

/**
  \brief Creates the generalized primitive instance data: the box center, face directions,
  dimensions and radius in world space.
  \param instance  Receives the GPBox.
  \param tm        The parent transform, or NULL.
  \return          TRUE.
*/
// 0x8341F6F0
unsigned int BoxVolume::CreateGPInstance(GPInstance &instance, const Matrix44Affine *tm) const












































































































































































{
    Matrix44Affine otm;

    if (tm)
    {
        otm = transform * (*tm);
    }
    else
    {
        otm = transform;
    }

    // initialize GP instance
    GPBox *box = static_cast<GPBox *>(&instance);
    box->Initialize(otm.wAxis, otm.xAxis, otm.yAxis, otm.zAxis, GetDimensions(), GetRadius(), GetFlags(), reinterpret_cast<unsigned int>(this), 0);

    return TRUE;
}

/**
  \brief Gets the extent of the volume along a direction: not supported by the box volume (the
  GPBox does it).
  \return TRUE.
*/
// 0x8341E9F0
unsigned int BoxVolume::GetInterval(const Vector3 & /*dir*/, Interval & /*interval*/) const










{

    return TRUE;
}

/**
  \brief Gets the maximum feature of the volume in a direction: not supported by the box volume (the
  GPBox does it); gives the volume's position as a vertex.
  \param feature  Receives the volume's position as a point feature.
  \return TRUE.
*/
// 0x8341E9F8
unsigned int BoxVolume::GetMaximumFeature(unsigned int /*ccw*/, const Vector3 & /*dir*/, Feature &feature) const



{


    feature.numedges = 0;
    feature.pt = transform.wAxis;

    return TRUE;
}

/**
  \internal
  \brief Utility for intersecting a line segment with an axis-aligned plane side (half-space).

  Returns intersect distance (scaled by the length of the segment).
  \note This value will be accurate only if there is an intersection.
  If there is an intersection, then dist.den > minRecip and num >= 0.
  \param dist   Intersect parametric distance (returned as a fraction with positive denominator).
  \param orig_i Start of line segment, i-th coordinate
  \param seg_i  displacement of end of line segment i-th coordinate from orig_i.
  \param sign   1 if the normal points in the axis' positive direction, -1 otherwise
  \param disp   The plane displacement, equal to dot product of normal and a point in the plane.
  \return 1 if the segment intersects the volume, -1 if it does not intersect and the distance to
  the volume is not decreasing at orig, in the seg direction.  Returns zero otherwise.
  \see rwcCylinderLineSegIntersect, rwcSphereLineSegIntersect
*/
// 0x8341EA20
int rwcPlaneLineSegIntersect(Fraction *dist, float orig_i, float seg_i, float sign, float disp)











{

    rwASSERT(dist);
    float c;

    //  Surface intersect:
    //  p = o + t*r
    //  (p-p0).n = R  (R = radius)
    //  o.n + t*r.n - p0.n = R
    //  t = (R + (p0-o).n)/r.n


    c = orig_i*sign - disp;

    if (c <= 0.0f)        // Segment origin lies inside of plane
    {
        dist->num = 0.0f;
        dist->den = 1.0f;
        return 1;
    }

    // Segment origin lies outside of plane
    dist->num = c;

    dist->den = -seg_i*sign;

    if (dist->den < rw::math::fpu::MINIMUM_RECIPROCAL || dist->den < c * rw::math::fpu::MINIMUM_RECIPROCAL)
    {
        return -1;      // seg is pointing away from plane
    }

    // return 1=plane is hit, and 0=plane is too far away.
#line 707
    return c < dist->den;
}

/**
  \brief Test whether a fat box volume is intersected by a line segment.

  This returns the location of the intersection point in world space, the normal of the volume
  surface at the point of intersection, and the parametric distance of the intersection from the
  start of the line.

  \par Implementation
  The fat box is the box with a sphere at each corner, a cylinder along each edge and a slab on
  each face. The segment is mapped into box space and walked through the voronoi regions of the box
  it crosses: in a vertex region (outside the box on all three axes) it is tested against the corner
  sphere, in an edge region (inside on one axis) against the edge cylinder, in a face region (inside
  on two axes) against the face plane. When the segment leaves a region before it hits that region's
  surface, it is advanced to the region boundary and the walk goes on in the next region.
  A start point inside the box hits the face it is nearest to.
  \param inPt1    The origin of the line segment.
  \param inPt2    The end of the line segment.
  \param tm       Transformation Matrix of the parent reference frame.
  \param result   This will be set to the result of the test.
  \param fatness  The fatness of the line.
  \return TRUE if the segment intersects the volume.
*/
// 0x8341F828
unsigned int BoxVolume::LineSegIntersect(const Vector3 &inPt1, const Vector3 &inPt2, const Matrix44Affine *tm, VolumeLineSegIntersectResult &result, const float fatness) const











{
    Matrix44Affine invTm, mtx;
    Vector3 pt1, pt2, seg, center, normal;
    float hh[3];
    float boxP[3];      // the region of the point on each axis: -1 below the box, 0 inside, 1 above
    float signN[3];     // the direction of the segment on each axis
    float fatRadius;
    float distance;
    Fraction distP;
    unsigned int numInside = 0;     // the number of axes on which the point is inside the box
    int axis = 0;                   // the edge axis (1 inside) or the face axis (2 inside)
    float maxDist = -rw::math::fpu::MAX_FLOAT;
    int maxAxis = 0;
    float maxSign = 1.0f;
    unsigned int regionCount = 6;   // the walk crosses at most this many regions
    unsigned int i;

    hh[0] = boxData.hx;
    hh[1] = boxData.hy;
    hh[2] = boxData.hz;
    fatRadius = radius + fatness;

    // Map line ends into box space
    if (tm)
    {
        mtx = invTm = transform * (*tm);
    }
    else
    {
        invTm = transform;
    }
    invTm = InverseOfMatrixWithOrthonormal3x3(invTm);
    pt1 = TransformPoint(inPt1, invTm);
    pt2 = TransformPoint(inPt2, invTm);
    seg = pt2 - pt1;

    // Find the region of the start point, and the face it is nearest to when it is inside.
    for (i = 0; i < 3; i++)
    {
        const float p = pt1[i];
        const float s = seg[i];

        signN[i] = (s >= 0.0f) ? 1.0f : -1.0f;

        if (-hh[i] - p > maxDist)
        {
            maxDist = -hh[i] - p;
            maxAxis = static_cast<int>(i);
            maxSign = -1.0f;
        }
        if (p - hh[i] > maxDist)
        {
            maxDist = p - hh[i];
            maxAxis = static_cast<int>(i);
            maxSign = 1.0f;
        }

        if (p < -hh[i])
        {
            boxP[i] = -1.0f;
        }
        else if (p > hh[i])
        {
            boxP[i] = 1.0f;
        }
        else
        {
            // Inside on one axis: an edge region along it; on two: the face region of the third.
            numInside++;
            if (numInside == 1)
            {
                axis = static_cast<int>(i);
            }
            else if (numInside == 2)
            {
                axis = 3 - axis - static_cast<int>(i);
            }
            boxP[i] = 0.0f;
        }
    }

    result.lineParam = 0.0f;
    result.v = this;

    for (;;)
    {
        if (numInside == 3)
        {
            // The start point is inside the box: the normal of the nearest face.
            normal = GetVector3_Zero();
            normal.SetComponent(maxAxis, maxSign);
            break;
        }

        if (numInside == 2)
        {
            // Face region: the face plane, pushed out by the radius.
            int exitAxis = axis;
            int res = rwcPlaneLineSegIntersect(&distP, pt1[axis], seg[axis], boxP[axis], hh[axis] + fatRadius);
            if (res < 0)
            {
                return FALSE;
            }
            if (res > 0 && distP.num == 0.0f)
            {
                normal = GetVector3_Zero();
                normal.SetComponent(axis, boxP[axis]);
                break;
            }

            // Leaving the face region through the side of another axis.
            for (int j = rwc_NextMod3(axis); j != axis; j = rwc_NextMod3(j))
            {
                if (signN[j] != 0.0f)
                {
                    Fraction distF;
                    int resF = rwcPlaneLineSegIntersect(&distF, pt1[j], seg[j], -signN[j], -hh[j]);
                    if (resF > 0 && (res <= 0 || !FracLT(distP, distF)))
                    {
                        exitAxis = j;
                        res = resF;
                        distP = distF;
                    }
                }
            }
            if (res <= 0)
            {
                return FALSE;
            }
            if (exitAxis == axis)
            {
                // The face is hit.
                distance = distP.num / distP.den;
                result.lineParam += distance;
                normal = GetVector3_Zero();
                normal.SetComponent(axis, boxP[axis]);
                pt1 = pt1 + seg * VecFloat(distance);
                break;
            }

            // Into the edge region between this face and the side.
            axis = 3 - exitAxis - axis;
            boxP[exitAxis] = signN[exitAxis];
            numInside = 1;
        }
        else
        {
            center = Vector3(boxP[0] * hh[0], boxP[1] * hh[1], boxP[2] * hh[2]);

            if (numInside == 0)
            {
                // Vertex region: the corner sphere.
                int res = rwcSphereLineSegIntersect(&distP, pt1, seg, center, fatRadius);
                if (res < 0)
                {
                    return FALSE;
                }
                if (fatRadius > 0.0f)
                {
                    if (res > 0 && distP.num == 0.0f)
                    {
                        normal = Normalize(pt1 - center);
                        break;
                    }
                }
                else
                {
                    res = 0;
                }

                // Leaving the vertex region into the edge region of another axis.
                axis = -1;
                for (i = 0; i < 3; i++)
                {
                    if (signN[i] * boxP[i] < 0.0f)
                    {
                        Fraction distF;
                        int resF = rwcPlaneLineSegIntersect(&distF, pt1[i], seg[i], boxP[i], hh[i]);
                        if (resF > 0 && (res <= 0 || !FracLT(distP, distF)))
                        {
                            axis = static_cast<int>(i);
                            res = resF;
                            distP = distF;
                        }
                    }
                }
                if (res <= 0)
                {
                    return FALSE;
                }
                if (axis < 0)
                {
                    // The sphere is hit.
                    distance = distP.num / distP.den;
                    result.lineParam += distance;
                    pt1 = pt1 + seg * VecFloat(distance);
                    normal = (pt1 - center) * Reciprocal(fatRadius);
                    break;
                }
                boxP[axis] = 0.0f;
                numInside = 1;
            }
            else
            {
                // Edge region: the edge cylinder.
                Vector3 A(static_cast<float>(axis == 0), static_cast<float>(axis == 1), static_cast<float>(axis == 2));
                Fraction distQ;
                int exitAxis = axis;
                int res = rwcCylinderLineSegIntersect(&distP, pt1, seg, center, A, 1.0f, fatRadius, FALSE, FALSE);
                if (res < 0)
                {
                    return FALSE;
                }
                if (fatRadius > 0.0f)
                {
                    if (res > 0 && distP.num == 0.0f)
                    {
                        normal = pt1 - center;
                        normal.SetComponent(axis, 0.0f);
                        normal = Normalize(normal);
                        break;
                    }
                }
                else
                {
                    res = 0;
                }

                // Leaving the edge region through the end of the edge (into a vertex region) ...
                const float segAxis = seg[axis];
                const float ptAxis = pt1[axis];
                const float sign = (segAxis > 0.0f) ? 1.0f : -1.0f;
                distQ.den = segAxis * sign;
                distQ.num = -(ptAxis * sign - hh[axis]);
                if (distQ.den < rw::math::fpu::MIN_FLOAT)
                {
                    distQ.den = 1.0f;
                }
                int resQ = (distQ.num <= distQ.den);

                // ... or through the side of another axis (into a face region).
                for (int j = rwc_NextMod3(axis); j != axis; j = rwc_NextMod3(j))
                {
                    if (signN[j] * boxP[j] < 0.0f)
                    {
                        Fraction distF;
                        int resF = rwcPlaneLineSegIntersect(&distF, pt1[j], seg[j], boxP[j], hh[j]);
                        if (resF > 0 && (resQ <= 0 || !FracLT(distQ, distF)))
                        {
                            exitAxis = j;
                            resQ = resF;
                            distQ = distF;
                        }
                    }
                }

                if (res > 0 && (resQ <= 0 || !FracLT(distQ, distP)))
                {
                    // The cylinder is hit.
                    distance = distP.num / distP.den;
                    result.lineParam += distance;
                    pt1 = pt1 + seg * VecFloat(distance);
                    normal = pt1 - center;
                    normal.SetComponent(axis, 0.0f);
                    normal = normal * Reciprocal(fatRadius);
                    break;
                }
                if (resQ <= 0)
                {
                    return FALSE;
                }
                if (exitAxis == axis)
                {
                    numInside = 0;
                    boxP[exitAxis] = signN[exitAxis];
                }
                else
                {
                    numInside = 2;
                    axis = 3 - exitAxis - axis;
                    boxP[exitAxis] = 0.0f;
                }
                distP = distQ;
            }
        }

        // Advance to the region boundary.
        regionCount--;
        distance = distP.num / distP.den;
        result.lineParam += distance;
        pt1 = pt1 + seg * VecFloat(distance);
        seg = pt2 - pt1;

        if (regionCount == 0)
        {
#line 1069
            rwASSERTM(regionCount, ("Region walk failed"));
            return FALSE;
        }
    }

    // Transform result back into world space
    if (tm)
    {
        result.position = TransformPoint(pt1, mtx);
        result.normal = TransformVector(normal, mtx);
    }
    else
    {
        result.position = TransformPoint(pt1, transform);
        result.normal = TransformVector(normal, transform);
    }
    result.position -= result.normal * fatness;
    result.volParam = Vector3(boxP[0], boxP[1], boxP[2]);

    return TRUE;
}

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
// 0x83420468
unsigned int BoxVolume::GetBBox(const Matrix44Affine *tm, unsigned int /*tight*/, AABBox &bBox) const



































{
    Matrix44Affine otm;

    if (tm)
    {
        otm = transform * (*tm);
    }
    else
    {
        otm = transform;
    }

    // Unaligned vector loads removes LHS
    VecFloat boxHalfX(__vspltw(__lvlx(&boxData.hx, 0), 0));
    VecFloat boxHalfY(__vspltw(__lvlx(&boxData.hy, 0), 0));
    VecFloat boxHalfZ(__vspltw(__lvlx(&boxData.hz, 0), 0));
    VecFloat radiusVec(__vspltw(__lvlx(&GetRadius(), 0), 0));

    // Get half extent of transformed box
    Vector3 diag = Abs(otm.xAxis) * boxHalfX
                 + Abs(otm.yAxis) * boxHalfY
                 + Abs(otm.zAxis) * boxHalfZ;

    // Fatten by radius
    diag += radiusVec;

    bBox.Set(otm.wAxis - diag, otm.wAxis + diag);
    return TRUE;
}

/**
  \brief Gets the diagonal of the volume's bounding box in the parent space.
  \return The extent of the box (with its radius) transformed by the volume's relative transform.
*/
// 0x8341EB28
Vector3 BoxVolume::GetBBoxDiag() const



































{
    // Unaligned vector loads removes LHS
    VecFloat boxHalfX(__vspltw(__lvlx(&boxData.hx, 0), 0));
    VecFloat boxHalfY(__vspltw(__lvlx(&boxData.hy, 0), 0));
    VecFloat boxHalfZ(__vspltw(__lvlx(&boxData.hz, 0), 0));
    VecFloat radiusVec(__vspltw(__lvlx(&GetRadius(), 0), 0));

    // Get half extent of transformed box
    Vector3 diag = Abs(transform.xAxis) * boxHalfX
                 + Abs(transform.yAxis) * boxHalfY
                 + Abs(transform.zAxis) * boxHalfZ;
    diag += radiusVec;
    diag *= GetVecFloat_Two();
    return diag;
}

} // namespace collision
} // namespace rw

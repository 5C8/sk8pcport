// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The cylinder collision volume: initialization, bounding box, generalized primitive instance
/// (GPCylinder intervals and maximum features), line segment intersection (thin and fat, with the
/// line / torus test of the rounded rims) and its volume function table.
///
/// RenderWare Physics 5.01. Written as the reference (rwcollision_volumes 6.14.00 rwccylinder.cpp,
/// deprecated/rwclinecylinder.cpp and deprecated/rwclinetorus.cpp) where this version matches; the
/// GPCylinder feature and interval code has no reference. Each function's opening brace is on its
/// line in the original source (blank stretches keep that layout).

#include "rw/collision/aalineclipper.h"
#include "rw/collision/capsule.h"
#include "rw/collision/cylinder.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/detail/xbox2/matrix44affine_operation_platform_inline.h"

#include <new>
#include <time.h>

namespace rw {
namespace collision {

using namespace rw::math::vpu;
using rw::math::fpu::MAX_FLOAT;
using rw::math::fpu::MIN_FLOAT;
using rw::math::fpu::SQRT_HALF;

/// The bounding box of the collision library (the template has no shorter name in this version).
typedef AABBoxTemplate<Matrix44Affine,Vector3,AABBoxMemoryDumpPolicy> AABBox;

/// The volume function table of the cylinder volume (Volume::vTableArray[VOLUMETYPECYLINDER]).
/// The member functions are const and the table's slots are not: only a reinterpret_cast converts them
/// (the slot typedefs of Volume are not accessible here).
Volume::VTable globalCylinderVTable =
{
    VOLUMETYPECYLINDER,
    reinterpret_cast<unsigned int (Volume::*)(const Matrix44Affine *, unsigned int, AABBox &)>(&CylinderVolume::GetBBox),
    reinterpret_cast<Vector3 (Volume::*)()>(&CylinderVolume::GetBBoxDiag),
    reinterpret_cast<unsigned int (Volume::*)(const Vector3 &, Interval &)>(&CylinderVolume::GetInterval),
    reinterpret_cast<unsigned int (Volume::*)(unsigned int, const Vector3 &, Feature &)>(&CylinderVolume::GetMaximumFeature),
    reinterpret_cast<unsigned int (Volume::*)(GPInstance &, const Matrix44Affine *)>(&CylinderVolume::CreateGPInstance),
    reinterpret_cast<unsigned int (Volume::*)(const Vector3 &, const Vector3 &, const Matrix44Affine *, VolumeLineSegIntersectResult &, const float)>(&CylinderVolume::LineSegIntersect),
    static_cast<void (Volume::*)()>(&CylinderVolume::Release),
    "CylinderVolume",
    0
};

/**
  \brief Initializes a CylinderVolume at the given memory location.
  \param resource     Memory resource (16-byte aligned, the size of a Volume).
  \param innerRadius  Inner radius (the radius of the flat end caps).
  \param hh           Cylinder's half-height.
  \param outerRadius  Outer radius (fatness).
  \return             A pointer to the new CylinderVolume, or NULL when the resource has no memory.
*/
// 0x83423980






CylinderVolume *CylinderVolume::Initialize(const rw::Resource &resource, float innerRadius, float hh, float outerRadius)
{

    rwASSERTALIGN(resource.GetMemoryResource(), rwcVOLUMEALIGNMENT);
    return new (resource.GetMemoryResource()) CylinderVolume(innerRadius, hh, outerRadius);
}

/**
  \brief Gets an axis aligned bounding box for the volume.

  The bounding box of the volume is transformed by the volume relative transform and by the input
  parent transform if it is not NULL. The transformations may translate and/or rotate the bbox
  which may increase the size of the bbox.
  \param tm     parent transformation to applied to the result bbox. May be NULL.
  \param tight  if true, the extent of the rims along each axis is used, else the radius of the
                sphere around the cylinder.
  \param bBox   reference to a bbox to store the result.
  \return TRUE on success
*/
// 0x83423A38





unsigned int CylinderVolume::GetBBox(const Matrix44Affine *tm, unsigned int tight, AABBox &bBox) const
{
    float r = GetInnerRadius();
    float hh = GetHalfHeight();
    float fatness = GetRadius();

    Matrix44Affine otm = transform;
    if (tm)
    {
        otm = otm * (*tm);
    }
    const Vector3 axis = otm.zAxis;
    Vector3 f;

    const float fatHalfHeight = fatness + hh;
    const float fatRadius = fatness + r;

    if (!tight)
    {
        // The bounding sphere of the cylinder.
        const float sphereRadius = Sqrt(fatHalfHeight * fatHalfHeight + fatRadius * fatRadius);
        f = Vector3(sphereRadius, sphereRadius, sphereRadius);
    }
    else
    {
        // Per axis: the rim radius times the sine of the axis angle, plus the projected half height.
        f.SetX(Sqrt(Abs(1.0f - axis.X() * axis.X())) * fatRadius + Abs(axis.X()) * fatHalfHeight);
        f.SetY(Sqrt(Abs(1.0f - axis.Y() * axis.Y())) * fatRadius + Abs(axis.Y()) * fatHalfHeight);
        f.SetZ(Sqrt(Abs(1.0f - axis.Z() * axis.Z())) * fatRadius + Abs(axis.Z()) * fatHalfHeight);
    }

    bBox.Set(otm.wAxis - f, otm.wAxis + f);
    return TRUE;
}

/**
  \brief Gets the diagonal of the volume's bounding box in the volume's own space.
  \return Twice (inner radius, inner radius, half height).
*/
// 0x83423278

Vector3 CylinderVolume::GetBBoxDiag() const
{
    Vector3 f;
    float r = GetInnerRadius();
    float hh = GetHalfHeight();

    f = Vector3(r, r, hh);

    return GetVecFloat_Two() * f;
}

/**
  \brief Gets the bounding box of the instance: not implemented for cylinders (the function only
  checks the type).
*/
// 0x834232B8



void GPCylinder::GetBBox(AABBox & /*bbox*/) const
{

    rwASSERT(Type() == GPInstance::CYLINDER);
}

/**
  \brief Gets the feature of the cylinder furthest in a direction.

  The direction is taken into the cylinder's frame (x and y along face normals 2 and 1, z along
  the axis). Nearly along the axis the feature is the end cap on that side, as an octagon of 8
  edges; nearly perpendicular to the axis it is the side line of the cylinder on the side of the
  direction (one edge); in between it is the point of the facing rim that is furthest along the
  direction. The feature is then transformed back to world space.
  \param ccw      Counter-clockwise winding of the face edges (reversed for the bottom cap).
  \param dir      The direction.
  \param feature  Receives the feature.
*/
// 0x83424B20

void GPCylinder::GetMaximumFeature(unsigned int ccw, const Vector3 &dir, Feature &feature) const
{

    rwASSERT(Type() == GPInstance::CYLINDER);

    const Matrix44Affine mtx(FaceNormal(2), FaceNormal(1), FaceNormal(0), Center());
    Vector3 vec = TransformVector(dir, InverseOfMatrixWithOrthonormal3x3(mtx));
    const Vector3 normal(0.0f, 0.0f, 1.0f);
    const float z = vec.GetZ();

    if (rw::math::fpu::Abs(z) > 0.9998f)
    {
        // Face feature: the end cap on the side of dir, as an octagon.
        feature.ownNormal = normal;
        float h = HalfHeight();
        if (z < 0.0f)
        {
            // The bottom cap: its normal and height are negated and its winding reversed.
            ccw = !ccw;
            h = Negate(h);
            feature.ownNormal = -feature.ownNormal;
        }

        const float r = Radius();
        const float diagonal = r * SQRT_HALF;
        Vector3 points[8] =
        {
            Vector3(0.0f, r, h),
            Vector3(diagonal, diagonal, h),
            Vector3(r, 0.0f, h),
            Vector3(diagonal, -diagonal, h),
            Vector3(0.0f, -r, h),
            Vector3(-diagonal, -diagonal, h),
            Vector3(-r, 0.0f, h),
            Vector3(-diagonal, diagonal, h)
        };

        for (unsigned int i = 0; i < 8; i++)
        {
            Vector3 from, edge, planeNormal;
            if (ccw)
            {
                from = points[7 - i];
                edge = points[(6 - i) & 7] - from;
                planeNormal = Cross(edge, normal);
            }
            else
            {
                from = points[i];
                edge = points[(i + 1) & 7] - from;
                planeNormal = Cross(normal, edge);
            }

            VecFloat mag = MagnitudeSquared(edge);

















            rwASSERTM(mag > MIN_FLOAT, ("Cylinder radius %g is too small", r));
            VecFloat length = Sqrt(mag);
            feature.edges[i] = FeatureEdge(from, edge / length, planeNormal / length, length);
        }
        feature.numedges = 8;
    }
    else if (rw::math::fpu::Abs(z) > 0.02f)
    {
        // Vertex feature: the point of the facing rim furthest along dir.
        Vector3 from = vec;
        from.SetZ(0.0f);
        from = Normalize(from);
        from *= Radius();
        from.SetZ(HalfHeight());
        if (z < 0.0f)
        {
            from.SetZ(-from.Z());
        }
        feature.pt = from;
        feature.ownNormal = vec;
        feature.numedges = 0;
    }
    else
    {
        // Edge feature: the side line of the cylinder on the side of dir. The radial direction is
        // normalized from vec itself (its z is small here), not from its flattened copy.
        Vector3 from = vec;
        from.SetZ(0.0f);
        from = Normalize(vec) * Radius();
        from.SetZ(HalfHeight());
        Vector3 to = from;
        to.SetZ(-HalfHeight());
        float length = Magnitude(from - to);
        feature.edges[0] = FeatureEdge(from, Normalize(to - from), length);
        feature.numedges = 1;
        feature.ownNormal = vec;
    }

    // Back to world space.
    feature.ownNormal = TransformVector(feature.ownNormal, mtx);
    feature.pt = TransformPoint(feature.pt, mtx);
    for (int i = 0; i < feature.numedges; i++)
    {
        feature.edges[i].base = TransformPoint(feature.edges[i].base, mtx);
        feature.edges[i].dir = TransformVector(feature.edges[i].dir, mtx);
        feature.edges[i].pn = TransformVector(feature.edges[i].pn, mtx);
    }
}

/**
  \brief Gets the extent of the cylinder along a direction (the fatness is not included).
  \param dir       The direction.
  \param interval  Receives the minimum and maximum of the cylinder projected on dir.
*/
// 0x83423DD8

















void GPCylinder::GetInterval(const Vector3 &dir, Interval &interval) const
{

    rwASSERT(Type() == GPInstance::CYLINDER);

    // The half height and the rim radius projected on dir.
    const float dp = Dot(Axis(), dir);
    const float half_extent = HalfHeight() * rw::math::fpu::Abs(dp) + Radius() * Sqrt(rw::math::fpu::Abs(1.0f - dp * dp));
    const float center = Dot(Center(), dir);

    interval.min = center - rw::math::fpu::Abs(half_extent);
    interval.max = center + rw::math::fpu::Abs(half_extent);
}

/**
  \brief Gets the extents of the cylinder along several directions (the fatness is not included).
  \param dirs       The directions.
  \param numDirs    The number of directions.
  \param intervals  Receives the interval of each direction.
*/
// 0x83423F80










void GPCylinder::GetIntervals(const Vector3 *dirs, unsigned int numDirs, Interval *intervals) const
{

    rwASSERT(Type() == GPInstance::CYLINDER);

    for (unsigned int i = 0; i < numDirs; i++)
    {
        const float dp = Dot(Axis(), dirs[i]);
        const float half_extent = HalfHeight() * rw::math::fpu::Abs(dp) + Radius() * Sqrt(rw::math::fpu::Abs(1.0f - dp * dp));
        const float center = Dot(Center(), dirs[i]);

        intervals[i].min = center - rw::math::fpu::Abs(half_extent);
        intervals[i].max = center + rw::math::fpu::Abs(half_extent);
    }
}

/**
  \internal
  \brief Create the generalized primitive instance data.

  This precomputes some data that is used for the generalized primitive intersection test.
  The cylinder axis is stored as an edge direction in world coordinates, the radius, and several
  virtual function pointers are loaded into the instance structure. The face normals store the z, y
  and x directions of the transform.
  \param instance  output generalized primitive instance data.
  \param tm        parent transformation to applied to the volume. May be NULL.
  \return TRUE on success.
*/
// 0x83423320







unsigned int CylinderVolume::CreateGPInstance(GPInstance &instance, const Matrix44Affine *tm) const
{
    Matrix44Affine otm;

    if (tm)
    {
        otm = Mult(transform, *tm);
    }
    else
    {
        otm = transform;
    }

    // initialize GP instance
    GPCylinder *cylinder = static_cast<GPCylinder *>(&instance);
    cylinder->Initialize(otm.wAxis, GetInnerRadius(), otm.zAxis, GetHalfHeight(), GetRadius(), GetFlags(), reinterpret_cast<unsigned int>(this), 0, otm.yAxis, otm.xAxis);

    return TRUE;
}

/**
  \brief Gets the extent of the volume along a direction: not supported by the cylinder volume
  (the GPCylinder does it).
  \return TRUE.
*/
// 0x83423438








unsigned int CylinderVolume::GetInterval(const Vector3 & /*dir*/, Interval & /*interval*/) const
{
    return TRUE;
}

/**
  \brief Gets the maximum feature of the volume: the cylinder axis as one edge (this older code
  takes the axis along the transform's Y axis; the GPCylinder uses Z).
  \param feature  Receives the axis segment as an edge feature.
  \return TRUE.
*/
// 0x83423440




unsigned int CylinderVolume::GetMaximumFeature(unsigned int /*ccw*/, const Vector3 & /*dir*/, Feature &feature) const
{
    feature.edges[0] = FeatureEdge(transform.wAxis + transform.yAxis * VecFloat(GetHalfHeight()),
                                   transform.wAxis - transform.yAxis * VecFloat(GetHalfHeight()));

    feature.numedges = 1;
    return TRUE;
}

#define RWC_QUARTIC_ROOT_MAX_ITERATION 50
#define RWC_QUARTIC_ROOT_TOLERANCE (float)1e-6

/**
  \brief Method for solving quartic roots using newton's method.

  This will attempt to converge on a parameter which makes the quartic function zero.
  It will only attempt to find a single root, and will just return the first thing that it finds.

  \par Implementation
  This method will iteratively try to converge on one of the roots to within
  RWC_QUARTIC_ROOT_TOLERANCE. If it hasn't found the root in RWC_QUARTIC_ROOT_MAX_ITERATION
  iterations, then it will return false.
  \param coefficients  The coefficients to the quartic, e.g. coefficients[4] * x^4 + coefficients[3] * x^3, etc
  \param root          (out) This gets set to the value of x that gives a root (if a root is found)
  \return TRUE if a root can be found, FALSE if not
*/
// 0x83423518




unsigned int SolveQuarticRoots(float coefficients[5], float &root)
{
    float t = 0.0f;
    float num = MAX_FLOAT;

    float derivatives[4];
    derivatives[3] = 4.0f * coefficients[4];
    derivatives[2] = 3.0f * coefficients[3];
    derivatives[1] = 2.0f * coefficients[2];
    derivatives[0] = coefficients[1];

    int count = 0;
    while (rw::math::fpu::Abs(num) > RWC_QUARTIC_ROOT_TOLERANCE && count < RWC_QUARTIC_ROOT_MAX_ITERATION)
    {
        num = (coefficients[4] * Pow(t, 4.0f))
            + (coefficients[3] * Pow(t, 3.0f))
            + (coefficients[2] * Pow(t, 2.0f))
            + (coefficients[1] * t)
            +  coefficients[0];

        float denom = derivatives[3] * Pow(t, 3.0f)
            + (derivatives[2] * Pow(t, 2.0f))
            + (derivatives[1] * t)
            +  derivatives[0];

        t += - (num/denom) * (((float)RWC_QUARTIC_ROOT_MAX_ITERATION - (float)count)/(float)RWC_QUARTIC_ROOT_MAX_ITERATION);
        count++;
    }
    root = t;
    return static_cast<unsigned int>(rw::math::fpu::Abs(num) < 0.001f);
}

/**
  \brief Test whether a torus is intersected by a line segment.

  This assumes that the torus is lying in the x-y plane and is centered at the origin, so the line
  orig and dir must be in torus space. It returns whether the line intersects, and if it does then
  dist gets set to the parameter of the line at the first intersection. The actual point in world
  space can be found using p = o + td (o = line origin, t = line param, d = line direction).

  \par Implementation
  The method works by computing the coefficients of the line-torus equation (which is a quartic),
  then solving it using a polynomial root solver.
  \param dist         Gets set to the line parameter
  \param orig         The origin of the line in torus space
  \param dir          The line direction in torus space
  \param majorRadius  The outer radius of the torus (the circle about which the minor circle is swept)
  \param minorRadius  The inner radius of the torus (the circle which is swept)
  \return TRUE if the segment intersects the torus.
*/
// 0x83424160









int rwcTorusLineSegIntersect(float &dist, const Vector3 &orig, const Vector3 &dir, float majorRadius, float minorRadius)
{
    dist = 0.0f;

    // compute coefficients of quartic polynomial
    float fRo2 = majorRadius*majorRadius;
    float fRi2 = minorRadius*minorRadius;
    float fDD = Dot(dir, dir);
    float fDE = Dot(orig, dir);
    float fVal = Dot(orig, orig) - (fRo2 + fRi2);

    float coefficients[5];
    coefficients[0] = fVal*fVal - ((float)4.0)*fRo2*(fRi2 -
                      orig.GetZ()*orig.GetZ());
    coefficients[1] = ((float)4.0)*fDE*fVal +
                      ((float)8.0)*fRo2*dir.GetZ()*orig.GetZ();
    coefficients[2] = ((float)2.0)*fDD*fVal + ((float)4.0)*fDE*fDE +
                      ((float)4.0)*fRo2*dir.GetZ()*dir.GetZ();
    coefficients[3] = ((float)4.0)*fDD*fDE;
    coefficients[4] = fDD*fDD;

    if (SolveQuarticRoots(coefficients, dist))
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

/**
  \brief Test whether a cylinder volume is intersected by a line segment.

  This returns the location of the intersection point in world space, the normal of the volume
  surface at the point of intersection, and the parametric distance of the intersection from the
  start of the line. A cylinder or line with fatness takes the fat test (with the rounded rims),
  else the thin one.
  \param pt1      The origin of the line segment.
  \param pt2      The end of the line segment.
  \param tm       Transformation Matrix of the parent reference frame.
  \param result   This will be set to the result of the test.
  \param fatness  The fatness of the line.
  \return TRUE if the segment intersects the volume.
*/
// 0x83425E88


























unsigned int CylinderVolume::LineSegIntersect(const Vector3 &pt1, const Vector3 &pt2, const Matrix44Affine *tm, VolumeLineSegIntersectResult &result, float fatness) const
{
    if (GetRadius() + fatness == 0.0f)
    {
        return ThinLineSegIntersect(pt1, pt2, tm, result);
    }
    return FatLineSegIntersect(pt1, pt2, tm, result, fatness);
}

/**
  \brief Test whether a fat cylinder volume is intersected by a fat line segment.

  This returns the location of the intersection point in world space, the normal of the volume
  surface at the point of intersection, and the parametric distance of the intersection from the
  start of the line. For example, if the line is 10 units long, and intersects the volume 8 units
  from the start, then the \e lineParam is 0.8.

  \par Implementation
  The algorithm first culls any lines that are entirely on the far side of either end cap. It then
  checks whether the line intersects the endcaps, then finally checks whether the line intersects
  the cylinder body. The worst case is if the line intersects with the fat rim of the cylinder,
  which is effectively a torus and is quite expensive to compute.
  \param inPt1    The origin of the line segment.
  \param inPt2    The end of the line segment.
  \param tm       Transformation Matrix of the parent reference frame.
  \param result   This will be set to the result of the test.
  \param fatness  The padding added around the cylinder
  \return TRUE if the segment intersects the volume.
*/
// 0x83425300















unsigned int CylinderVolume::FatLineSegIntersect(const Vector3 &inPt1, const Vector3 &inPt2, const Matrix44Affine *tm, VolumeLineSegIntersectResult &result, float fatness) const
{
    Vector3 pt1, pt2, rayDirection;
    Vector3 zero(0.0f, 0.0f, 0.0f);
    Vector3 zAxis(0.0f, 0.0f, 1.0f);
    Matrix44Affine invTm, mtx;
    float halfHeight, radiusSquared, totalFatness;

    result.v = static_cast<const Volume *>(this);

    // Map line ends into cylinder space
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

    halfHeight = GetHalfHeight();
    rayDirection = pt2 - pt1;
    radiusSquared = GetInnerRadius() * GetInnerRadius();
    totalFatness = fatness + GetRadius();

    // Check whether both points of the line are on the same side as one of the ends, if so, no collision
    if (pt1.GetZ() > halfHeight + totalFatness && pt2.GetZ() > halfHeight + totalFatness)
    {
        return 0;
    }

    if (pt1.GetZ() < -halfHeight - totalFatness && pt2.GetZ() < -halfHeight - totalFatness)
    {
        return 0;
    }

    // If the start point is outside of the cylinder and the direction is pointing away from it, then it can't collide
    Vector3 pt1ToCylinder = transform.wAxis - pt1;
    Vector3 tmpPt1 = pt1;
    tmpPt1.SetZ(0.0f);
    if (MagnitudeSquared(tmpPt1) > (radiusSquared + totalFatness) && Dot(pt1ToCylinder, rayDirection) < 0.0f)
    {
        return 0;
    }

    unsigned int foundContact = FALSE;
    unsigned int possibleTorusContact = FALSE;
    Vector3 axis = zAxis;

    if (rayDirection.GetZ() > 0.0f)
    {
        axis = -axis;
    }
    // Project the line onto the end cap plane and check the squared distance to see if it's inside the circle
    float lineParam = ((halfHeight + totalFatness) - (Dot(axis, pt1))) / (Dot(axis, rayDirection));
    Vector3 planeIntersection = pt1 + (lineParam * rayDirection);
    float distSquared = (planeIntersection.GetX() * planeIntersection.GetX()) + (planeIntersection.GetY() * planeIntersection.GetY());
    if (distSquared < (radiusSquared * 1.001))
    {
        // We've hit the end cap
        result.position = planeIntersection;
        result.lineParam = lineParam;
        result.normal = axis;
        foundContact = TRUE;
    }
    else if (distSquared < (totalFatness + GetInnerRadius()) * (totalFatness + GetInnerRadius()))
    {
        // We didn't hit the flat part of the cylinder cap, but we might have hit the rounded rim
        // Save this till last - it's very expensive
        possibleTorusContact = TRUE;
    }

    // Check if we have made contact with the cylinder body
    if (!foundContact)
    {
        Fraction dist;
        if (rwcCylinderLineSegIntersect(&dist, pt1, rayDirection, zero, zAxis, 1.0f, GetInnerRadius() + totalFatness, FALSE, FALSE) == 1)
        {
            // It's hit the theoretical infinitely long cylinder somewhere, so check if it's within our finitely sized cylinder
            float lineParamBody = dist.num / dist.den;
            Vector3 cylinderIntersection = pt1 + (lineParamBody * rayDirection);
            if (cylinderIntersection.GetZ() < halfHeight && cylinderIntersection.GetZ() > -halfHeight)
            {
                // We've hit the cylinder body
                result.position = cylinderIntersection;
                result.lineParam = lineParamBody;
                result.normal = cylinderIntersection;
                result.normal.SetZ(0.0f);
                result.normal = Normalize(result.normal);
                foundContact = TRUE;
            }
            else if (cylinderIntersection.GetZ() < (halfHeight + totalFatness) && cylinderIntersection.GetZ() > -(halfHeight + totalFatness))
            {
                // We might have hit the torus
                possibleTorusContact = TRUE;

                // It's possible that we might be looking at the wrong torus, so reset the axis based on the
                // cylinder intersection to make sure
                if (cylinderIntersection.GetZ() > 0.0f)
                {
                    axis = zAxis;
                }
                else
                {
                    axis = -zAxis;
                }
            }
        }
    }

    // If we might have hit a torus earlier then do the expensive torus intersection test
    if (possibleTorusContact)
    {
        // Clip the line to the torus's aabb to improve precision
        Vector3 lineOrigTorusSpace = pt1 - (axis * halfHeight);
        AABBox torusBB = AABBox(Vector3(-GetInnerRadius() - totalFatness, -GetInnerRadius() - totalFatness, -totalFatness),
                                Vector3(GetInnerRadius() + totalFatness, GetInnerRadius() + totalFatness, totalFatness));
        torusBB.m_max *= 1.5f;
        torusBB.m_min *= 1.5f;
        AALineClipper clipper(lineOrigTorusSpace, lineOrigTorusSpace + rayDirection, torusBB);
        float pa1 = 0.0f;
        float pa2 = 1.0f;
        if (clipper.ClipToAABBox(pa1, pa2, torusBB))
        {
            float lineParamTorus = 0.0f;
            Vector3 from, dir;
            from = lineOrigTorusSpace + pa1 * rayDirection;
            dir = (pa2 - pa1) * rayDirection;
            if (rwcTorusLineSegIntersect(lineParamTorus, from, dir, GetInnerRadius(), totalFatness) == 1)
            {
                // We've hit the torus
                if (lineParamTorus < result.lineParam || !foundContact)
                {
                    result.lineParam = pa1 + (lineParamTorus * (pa2 - pa1));
                    result.position = pt1 + (result.lineParam * rayDirection);

                    Vector3 centreToOuter = result.position - (axis * halfHeight);
                    centreToOuter.SetZ(0.0f);
                    centreToOuter = (centreToOuter / Magnitude(centreToOuter)) * GetInnerRadius();
                    Vector3 innerEdgeToOuterPoint = (result.position - (axis * halfHeight)) - centreToOuter;
                    result.normal = Normalize(innerEdgeToOuterPoint);
                    foundContact = TRUE;
                }
            }
        }
    }

    // Transform result back into world space
    if (tm)
    {
        result.position = TransformPoint(result.position, mtx);
        result.normal = TransformVector(result.normal, mtx);
    }
    else
    {
        result.position = TransformPoint(result.position, transform);
        result.normal = TransformVector(result.normal, transform);
    }

    result.position -= result.normal * fatness;

    return foundContact;
}

/**
  \brief Test whether a cylinder volume is intersected by a line segment.

  This returns the location of the intersection point in world space, the normal of the volume
  surface at the point of intersection, and the parametric distance of the intersection from the
  start of the line. For example, if the line is 10 units long, and intersects the volume 8 units
  from the start, then the \e lineParam is 0.8.

  \par Implementation
  The algorithm first culls any lines that are entirely on the far side of either end cap. It then
  checks whether the line intersects the endcaps, then finally checks whether the line intersects
  the cylinder body.
  \param inPt1   The origin of the line segment.
  \param inPt2   The end of the line segment.
  \param tm      Transformation Matrix of the parent reference frame.
  \param result  This will be set to the result of the test.
  \return TRUE if the segment intersects the volume.
*/
// 0x834243A0













unsigned int CylinderVolume::ThinLineSegIntersect(const Vector3 &inPt1, const Vector3 &inPt2, const Matrix44Affine *tm, VolumeLineSegIntersectResult &result) const
{
    Vector3 pt1, pt2, rayDirection;
    Vector3 zero(0.0f, 0.0f, 0.0f);
    Vector3 zAxis(0.0f, 0.0f, 1.0f);
    Matrix44Affine invTm, mtx;
    float halfHeight, radiusSquared;

    result.v = static_cast<const Volume *>(this);

    // Map line ends into cylinder space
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

    halfHeight = GetHalfHeight();
    rayDirection = pt2 - pt1;
    radiusSquared = GetInnerRadius() * GetInnerRadius();

    // Check whether both points of the line are on the same side as one of the ends, if so, no collision
    if (pt1.GetZ() > halfHeight && pt2.GetZ() > halfHeight)
    {
        return 0;
    }

    if (pt1.GetZ() < -halfHeight && pt2.GetZ() < -halfHeight)
    {
        return 0;
    }

    // If the start point is outside of the cylinder and the direction is pointing away from it, then it can't collide
    Vector3 pt1ToCylinder = transform.wAxis - pt1;
    pt1ToCylinder.SetZ(0.0f);
    Vector3 tmpPt1 = pt1;
    tmpPt1.SetZ(0.0f);
    if (MagnitudeSquared(tmpPt1) > radiusSquared && Dot(pt1ToCylinder, rayDirection) < 0.0f)
    {
        return 0;
    }

    unsigned int foundContact = FALSE;

    // Check for collisions with the end caps only if the points are on either side of the end cap's plane
    if (pt1.GetZ() > halfHeight || pt1.GetZ() < -halfHeight)
    {
        Vector3 axis = zAxis;
        if (rayDirection.GetZ() > 0.0f)
        {
            axis = -axis;
        }
        // Project the line onto the end cap plane and check the squared distance to see if it's inside the circle
        float lineParam = (halfHeight - (Dot(axis, pt1))) / (Dot(axis, rayDirection));
        Vector3 planeIntersection = pt1 + (lineParam * rayDirection);
        float distSquared = (planeIntersection.GetX() * planeIntersection.GetX()) + (planeIntersection.GetY() * planeIntersection.GetY());
        if (distSquared < radiusSquared)
        {
            // We've hit the end cap
            result.position = planeIntersection;
            result.lineParam = lineParam;
            result.normal = axis;
            foundContact = TRUE;
        }
    }

    // Finally, check if we have made contact with the cylinder body
    if (!foundContact)
    {
        Fraction dist;
        if (rwcCylinderLineSegIntersect(&dist, pt1, rayDirection, zero, zAxis, 1.0f, GetInnerRadius(), FALSE, FALSE) == 1)
        {
            // It's hit the theoretical infinitely long cylinder somewhere, so check if it's within our finitely sized cylinder
            float lineParam = dist.num / dist.den;
            Vector3 cylinderIntersection = pt1 + (lineParam * rayDirection);
            if (cylinderIntersection.GetZ() < halfHeight && cylinderIntersection.GetZ() > -halfHeight)
            {
                // We've hit the cylinder body
                result.position = cylinderIntersection;
                result.lineParam = lineParam;
                result.normal = cylinderIntersection;
                result.normal.SetZ(0.0f);
                result.normal = Normalize(result.normal);
                foundContact = TRUE;
            }
            else
            {
                // No collision
                return 0;
            }
        }
        else
        {
            // No collision
            return 0;
        }
    }

    // Transform result back into world space
    if (tm)
    {
        result.position = TransformPoint(result.position, mtx);
        result.normal = TransformVector(result.normal, mtx);
    }
    else
    {
        result.position = TransformPoint(result.position, transform);
        result.normal = TransformVector(result.normal, transform);
    }

    return 1;
}

} // namespace collision
} // namespace rw

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The sphere collision volume: initialization, bounding box, generalized primitive instance
/// (GPSphere intervals and maximum feature), line segment intersection and the line segment /
/// sphere test rwcSphereLineSegIntersect, and its volume function table.
///
/// RenderWare Physics 5.01. Written as the reference (rwcollision_volumes 6.14.00 rwcsphere.cpp
/// and deprecated/rwclinesphere.cpp) where this version matches; LineSegIntersect is this version's
/// (rwcSphereLineSegIntersect, then the normal from the hit point). Each function's opening brace
/// is on its line in the original source (blank stretches keep that layout).

#include "rw/collision/sphere.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/detail/xbox2/matrix44affine_operation_platform_inline.h"

#include <new>
#include <time.h>

namespace rw {
namespace collision {

using namespace rw::math::vpu;
using rw::math::fpu::MINIMUM_RECIPROCAL;

/// The bounding box of the collision library (the template has no shorter name in this version).
typedef AABBoxTemplate<Matrix44Affine,Vector3,AABBoxMemoryDumpPolicy> AABBox;

/// The volume function table of the sphere volume (Volume::vTableArray[VOLUMETYPESPHERE]).
/// The member functions are const and the table's slots are not: only a reinterpret_cast converts them
/// (the slot typedefs of Volume are not accessible here).
Volume::VTable globalSphereVTable =
{
    VOLUMETYPESPHERE,
    reinterpret_cast<unsigned int (Volume::*)(const Matrix44Affine *, unsigned int, AABBox &)>(&SphereVolume::GetBBox),
    reinterpret_cast<Vector3 (Volume::*)()>(&SphereVolume::GetBBoxDiag),
    reinterpret_cast<unsigned int (Volume::*)(const Vector3 &, Interval &)>(&SphereVolume::GetInterval),
    reinterpret_cast<unsigned int (Volume::*)(unsigned int, const Vector3 &, Feature &)>(&SphereVolume::GetMaximumFeature),
    reinterpret_cast<unsigned int (Volume::*)(GPInstance &, const Matrix44Affine *)>(&SphereVolume::CreateGPInstance),
    reinterpret_cast<unsigned int (Volume::*)(const Vector3 &, const Vector3 &, const Matrix44Affine *, VolumeLineSegIntersectResult &, const float)>(&SphereVolume::LineSegIntersect),
    static_cast<void (Volume::*)()>(&SphereVolume::Release),
    "SphereVolume",
    0
};

/**
  \brief Initializes a SphereVolume of a specified radius at the given memory location.
  \param resource  Memory resource (16-byte aligned, the size of a Volume).
  \param r         Fatness radius.
  \return          A pointer to the new SphereVolume, or NULL when the resource has no memory.
*/
// 0x83420E80





























SphereVolume *SphereVolume::Initialize(const rw::Resource &resource, float r)
{

    rwASSERTALIGN(resource.GetMemoryResource(), rwcVOLUMEALIGNMENT);
    return new (resource.GetMemoryResource()) SphereVolume(r);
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
// 0x83420928





unsigned int SphereVolume::GetBBox(const Matrix44Affine *tm, unsigned int /*tight*/, AABBox &bBox) const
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

    // Unaligned vector load removes a LHS
    VecFloat radiusVec(__vspltw(__lvlx(&GetRadius(), 0), 0));

    bBox.m_min = otm.wAxis - radiusVec;
    bBox.m_max = otm.wAxis + radiusVec;

    return TRUE;
}

/**
  \brief Gets the diagonal of the volume's bounding box.
  \return The diameter of the sphere in x, y and z.
*/
// 0x83420F20





Vector3 SphereVolume::GetBBoxDiag() const
{
    // Unaligned vector load removes a LHS
    VecFloat radiusVec(__vspltw(__lvlx(&GetRadius(), 0), 0));

    VecFloat f = GetVecFloat_Two() * radiusVec;

    return Vector3(f, f, f);
}

/**
  \brief This function does nothing.
*/
// 0x834209B0











void GPSphere::GetBBox(AABBox & /*bbox*/) const
{

    rwASSERT(Type() == GPInstance::SPHERE);
}

/**
  \brief Gets the feature of the sphere furthest in a direction: always its center.
  \param feature  Receives the center as a point feature.
*/
// 0x83420A18










void GPSphere::GetMaximumFeature(unsigned int /*ccw*/, const Vector3 & /*dir*/, Feature &feature) const
{

    rwASSERT(Type() == GPInstance::SPHERE);
    feature.pt = Center();
    feature.numedges = 0;
    feature.region = 0;
}

/**
  \brief Gets the extent of the sphere's center along a direction (the radius is the fatness).
  \param dir       The direction.
  \param interval  Receives the projection of the center as both ends.
*/
// 0x83420A98













void GPSphere::GetInterval(const Vector3 &dir, Interval &interval) const
{

    rwASSERT(Type() == GPInstance::SPHERE);
    interval.min = interval.max = Dot(dir, Center());
}

/**
  \brief Gets the extents of the sphere's center along several directions.
  \param dirs       The directions.
  \param numDirs    The number of directions.
  \param intervals  Receives one interval per direction.
*/
// 0x83420B18












void GPSphere::GetIntervals(const Vector3 *dirs, unsigned int numDirs, Interval *intervals) const
{

    rwASSERT(Type() == GPInstance::SPHERE);
    for (unsigned int i = 0; i < numDirs; i++)
    {
        intervals[i].min = intervals[i].max = Dot(dirs[i], Center());
    }
}

/**
  \internal
  \brief Create the generalized primitive instance data.

  This precomputes some data that is used for the generalized primitive intersection test.
  The radius, and several virtual function pointers are loaded into the instance structure.

  \param instance  output generalized primitive instance data.
  \param tm        parent transformation to applied to the volume. May be NULL.
  \return TRUE on success.
*/
// 0x83420BC8





unsigned int SphereVolume::CreateGPInstance(GPInstance &instance, const Matrix44Affine *tm) const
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
    GPSphere *sphere = static_cast<GPSphere *>(&instance);
    sphere->Initialize(otm.wAxis, GetRadius(), GetFlags(), reinterpret_cast<unsigned int>(this), 0);

    return TRUE;
}

/**
  \brief Gets the extent of the volume along a direction: not implemented for spheres.
  \return TRUE always (the interval is not set).
*/
// 0x83420C88










unsigned int SphereVolume::GetInterval(const Vector3 & /*dir*/, Interval & /*interval*/) const
{
    return TRUE;
}

/**
  \brief Gets the feature of the sphere furthest in a direction: its center.
  \param feature  Receives the center as a point feature.
  \return TRUE always.
*/
// 0x83420C90





unsigned int SphereVolume::GetMaximumFeature(unsigned int /*ccw*/, const Vector3 & /*dir*/, Feature &feature) const
{
    feature.numedges = 0;
    feature.pt = transform.wAxis;
    return TRUE;
}

/**
  \brief Test whether a sphere volume is intersected by a line segment.

  This returns the location of the intersection point in world space, the normal of the volume
  surface at the point of intersection, and the parametric distance of the intersection from the
  start of the line.

  \param pt1      The origin of the line segment.
  \param pt2      The end of the line segment.
  \param mtx      Transformation Matrix of the parent reference frame.
  \param result   This will be set to the result of the test.
  \param fatness  How fat the line is.
  \return TRUE if the segment intersects the volume.
*/
// 0x83420F58













unsigned int SphereVolume::LineSegIntersect(const Vector3 &pt1, const Vector3 &pt2, const Matrix44Affine *mtx, VolumeLineSegIntersectResult &result, const float fatness) const
{
    Vector3 spherePos;

    if (mtx)
    {
        spherePos = TransformPoint(transform.wAxis, *mtx);
    }
    else
    {
        spherePos = transform.wAxis;
    }

    result.v = this;

    Vector3 seg = pt2 - pt1;
    float fatRadius = radius + fatness;
    Fraction dist;

    if (rwcSphereLineSegIntersect(&dist, pt1, seg, spherePos, fatRadius) <= 0)
    {
        return FALSE;
    }

    result.lineParam = dist.num / dist.den;
    result.position = pt1 + seg * VecFloat(result.lineParam);
    result.normal = result.position - spherePos;

    if (dist.num > 0.0f)
    {
        // The hit point is on the surface: the normal is the radius vector over the radius.
        result.normal *= Reciprocal(VecFloat(__vspltw(__lvlx(&fatRadius, 0), 0)));
    }
    else if (Magnitude(result.normal) > VecFloat(__vspltw(__lvlx(&MIN_FLOAT, 0), 0)))
    {
        // The segment starts inside the sphere.
        result.normal = Normalize(result.normal);
    }

    result.position -= result.normal * fatness;

    return TRUE;
}

/**
  \brief Utility for intersecting a line segment with a sphere.

  If dist == NULL, then the function returns true iff orig is inside the volume.

  \param dist    Intersect distance (returned as a fraction).
  \param orig    Start of line segment
  \param seg     displacement of end of line segment from \e orig.
  \param center  The sphere's center.
  \param radius  The sphere's radius.
  \return 1 if the segment intersects the volume, -1 if it does not intersect and the segment points
          away from the sphere, else 0.
*/
// 0x83420CB8

























int rwcSphereLineSegIntersect(Fraction *dist, const Vector3 &orig, const Vector3 &seg, const Vector3 &center, const float radius)
{
    Vector3 D, xp;
    float rr, ds, dd, ss, arg, drMr2;

    /*  Surface intersect:
        p = o + t*r
        |p-p0|^2 = R^2
        |r|^2*t^2 - 2*(p0-o).r*t + |p0-o|^2 - R^2 = 0
     */

    D = center - orig;
    dd = Dot(D, D);
    rr = radius*radius;


    rwASSERT(dist);

    if (dd < rr)
    {   // Segment origin lies inside sphere
        dist->num = 0.0f;
        dist->den = 1.0f;
        return 1;
    }

    // Segment origin lies outside of sphere
    ds = Dot(D, seg);
    if (ds <= 0)
    {   // Segment is tangent to or points away from sphere
        return -1;
    }

    ss = Dot(seg, seg);
    xp = Cross(D, seg);

    //  Use the formula (D x S)^2 = DD*SS - (DS)^2

    arg = -static_cast<float>(Dot(xp, xp)) + ss * rr;

    if (arg < 0)
    {   // Ray does not intersect sphere
        return 0;
    }

    drMr2 = ds - ss;
    if (drMr2 > 0 && drMr2*drMr2 > arg)
    {
        // Segment does not reach sphere
        return 0;
    }

    dist->num = ds - rw::math::fpu::Sqrt(arg);
    dist->den = ss;

    rwASSERT(ss >= MINIMUM_RECIPROCAL);

    return 1;
}

} // namespace collision
} // namespace rw

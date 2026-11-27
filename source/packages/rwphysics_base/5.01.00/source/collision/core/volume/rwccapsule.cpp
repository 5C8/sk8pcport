// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The capsule collision volume: initialization, bounding box, generalized primitive instance
/// (GPCapsule intervals and maximum features), line segment intersection and the infinite tube
/// intersection rwcCylinderLineSegIntersect, and its volume function table.
///
/// RenderWare Physics 5.01. Written as the reference (rwcollision_volumes 6.14.00 rwccapsule.cpp
/// and deprecated/rwclinecylinder.cpp) where this version matches; the GPCapsule feature code and
/// the region walk of LineSegIntersect have no reference. Each function's opening brace is on its
/// line in the original source (blank stretches keep that layout).

#include "rw/collision/capsule.h"
#include "rw/collision/sphere.h"
#include "rw/collision/volumedata.h"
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

/// The volume function table of the capsule volume (Volume::vTableArray[VOLUMETYPECAPSULE]).
/// The member functions are const and the table's slots are not: only a reinterpret_cast converts them
/// (the slot typedefs of Volume are not accessible here).
Volume::VTable globalCapsuleVTable =
{
    VOLUMETYPECAPSULE,
    reinterpret_cast<unsigned int (Volume::*)(const Matrix44Affine *, unsigned int, AABBox &)>(&CapsuleVolume::GetBBox),
    reinterpret_cast<Vector3 (Volume::*)()>(&CapsuleVolume::GetBBoxDiag),
    reinterpret_cast<unsigned int (Volume::*)(const Vector3 &, Interval &)>(&CapsuleVolume::GetInterval),
    reinterpret_cast<unsigned int (Volume::*)(unsigned int, const Vector3 &, Feature &)>(&CapsuleVolume::GetMaximumFeature),
    reinterpret_cast<unsigned int (Volume::*)(GPInstance &, const Matrix44Affine *)>(&CapsuleVolume::CreateGPInstance),
    reinterpret_cast<unsigned int (Volume::*)(const Vector3 &, const Vector3 &, const Matrix44Affine *, VolumeLineSegIntersectResult &, const float)>(&CapsuleVolume::LineSegIntersect),
    static_cast<void (Volume::*)()>(&CapsuleVolume::Release),
    "CapsuleVolume",
    0
};

/**
  \brief Initializes a CapsuleVolume of specified radius and halfHeight at the given memory location.
  \param resource  Memory resource (16-byte aligned, the size of a Volume).
  \param r         Fatness radius.
  \param hh        Capsule's half-height.
  \return          A pointer to the new CapsuleVolume, or NULL when the resource has no memory.
*/
// 0x83410F80
CapsuleVolume *CapsuleVolume::Initialize(const rw::Resource &resource, float r, float hh)






{

    rwASSERTALIGN(resource.GetMemoryResource(), rwcVOLUMEALIGNMENT);
    return new (resource.GetMemoryResource()) CapsuleVolume(r, hh);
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
// 0x83411030
unsigned int CapsuleVolume::GetBBox(const Matrix44Affine *tm, unsigned int /*tight*/, AABBox &bBox) const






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
    VecFloat hh(__vspltw(__lvlx(&GetHalfHeight(), 0), 0));
    VecFloat radiusVec(__vspltw(__lvlx(&GetRadius(), 0), 0));

    // Fatness of bbox
    Vector3 f = Abs(otm.zAxis) * hh + radiusVec;

    // Offset by position
    bBox.Set(otm.wAxis - f, otm.wAxis + f);
    return TRUE;
}

/**
  \brief Gets the diagonal of the volume's bounding box in the parent space.
  \return The extent of the capsule (with its radius) transformed by the volume's relative transform.
*/
// 0x83410A70
Vector3 CapsuleVolume::GetBBoxDiag() const








{
    // Unaligned vector load removes a LHS
    VecFloat hh(__vspltw(__lvlx(&GetHalfHeight(), 0), 0));
    VecFloat radiusVec(__vspltw(__lvlx(&GetRadius(), 0), 0));

    // Fatness of bbox
    Vector3 f = Abs(transform.zAxis) * hh + radiusVec;
    return GetVecFloat_Two() * f;
}

/**
  \brief Gets the bounding box of the instance: not implemented for capsules (the function only
  checks the type).
*/
// 0x83410AB8
void GPCapsule::GetBBox(AABBox & /*bbox*/) const











{

    rwASSERT(Type() == GPInstance::CAPSULE);
}

/**
  \brief Gets the feature of the capsule furthest in a direction: the axis segment when the axis is
  nearly perpendicular to the direction, else the end point of the axis on the side of the direction.
  \param dir      The direction.
  \param feature  Receives the feature: one edge, or the point.
*/
// 0x834110E0
void GPCapsule::GetMaximumFeature(unsigned int /*ccw*/, const Vector3 &dir, Feature &feature) const









{

    rwASSERT(Type() == GPInstance::CAPSULE);

    const Vector3 axis = Axis();
    const VecFloat halfHeight = HalfHeight();
    const float dp = Dot(axis, dir);

    if (rw::math::fpu::Abs(dp) < 0.05f)
    {
        // Edge feature: the axis segment.
        const Vector3 halfAxis = axis * halfHeight;
        feature.edges[0] = FeatureEdge(Center() + halfAxis, Center() - halfAxis);
        feature.numedges = 1;
        feature.region = 0;
    }
    else
    {
        // Vertex feature: the end of the axis on the side of dir.
        if (dp > 0.0f)
        {
            feature.pt = Center() + axis * halfHeight;
        }
        else
        {
            feature.pt = Center() - axis * halfHeight;
        }
        feature.numedges = 0;
        feature.region = 0;
    }
}

/**
  \brief Gets the extent of the capsule axis along a direction (the radius is the instance's fatness).
  \param dir       The direction.
  \param interval  Receives the minimum and maximum of the axis segment projected on dir.
*/
// 0x83411290
void GPCapsule::GetInterval(const Vector3 &dir, Interval &interval) const










{

    rwASSERT(Type() == GPInstance::CAPSULE);

    interval.min = interval.max = Dot(Center(), dir);

    // The half height projected on dir.
    float half_extent = rw::math::fpu::Abs(Dot(Axis(), dir).GetFloat()) * HalfHeight().GetFloat();

    interval.min -= half_extent;
    interval.max += half_extent;
}

/**
  \brief Gets the extents of the capsule axis along several directions.
  \param dirs       The directions.
  \param numDirs    The number of directions.
  \param intervals  Receives the interval of each direction.
*/
// 0x834113A8
void GPCapsule::GetIntervals(const Vector3 *dirs, unsigned int numDirs, Interval *intervals) const












{

    rwASSERT(Type() == GPInstance::CAPSULE);

    for (unsigned int i = 0; i < numDirs; i++)
    {
        intervals[i].min = intervals[i].max = Dot(Center(), dirs[i]);

        float half_extent = rw::math::fpu::Abs(Dot(Axis(), dirs[i]).GetFloat()) * HalfHeight().GetFloat();

        intervals[i].min -= half_extent;
        intervals[i].max += half_extent;
    }
}

/**
  \internal
  \brief Create the generalized primitive instance data.

  This precomputes some data that is used for the generalized primitive intersection test.
  The capsule axis is stored as an edge direction in world coordinates, the radius, and several
  virtual function pointers are loaded into the instance structure.
  \param instance  output generalized primitive instance data.
  \param tm        parent transformation to applied to the volume. May be NULL.
  \return TRUE on success.
*/
// 0x83410B50
unsigned int CapsuleVolume::CreateGPInstance(GPInstance &instance, const Matrix44Affine *tm) const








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
    GPCapsule *capsule = static_cast<GPCapsule *>(&instance);
    capsule->Initialize(otm.wAxis, GetRadius(), otm.zAxis, GetHalfHeight(), GetFlags(), reinterpret_cast<unsigned int>(this), 0);

    return TRUE;
}

/**
  \brief Gets the extent of the volume along a direction: not supported by the capsule volume (the
  GPCapsule does it).
  \return TRUE.
*/
// 0x83410C58
unsigned int CapsuleVolume::GetInterval(const Vector3 & /*dir*/, Interval & /*interval*/) const









{

    return TRUE;
}

/**
  \brief Gets the maximum feature of the volume: the capsule axis as one edge (this older code takes
  the axis along the transform's Y axis; the GPCapsule uses Z).
  \param feature  Receives the axis segment as an edge feature.
  \return TRUE.
*/
// 0x83410C60
unsigned int CapsuleVolume::GetMaximumFeature(unsigned int /*ccw*/, const Vector3 & /*dir*/, Feature &feature) const




{



    feature.edges[0] = FeatureEdge(transform.wAxis + transform.yAxis * VecFloat(capsuleData.hh),
                                   transform.wAxis - transform.yAxis * VecFloat(capsuleData.hh));

    feature.numedges = 1;
    return TRUE;
}

/**
  \brief Test whether a capsule volume is intersected by a line segment.

  This returns the location of the intersection point in world space, the normal of the volume
  surface at the point of intersection, and the parametric distance of the intersection from the
  start of the line.

  \par Implementation
  The segment is mapped into capsule space (the axis along Z) and walked through the regions of the
  capsule it crosses: beyond a cap (outside the slab between the cap planes) it is tested against
  the cap sphere, between the caps against the infinite tube around the axis. When the segment
  leaves a region before it hits that region's surface, it is advanced to the cap plane and the walk
  goes on in the next region.
  \param inPt1    The origin of the line segment.
  \param inPt2    The end of the line segment.
  \param tm       Transformation Matrix of the parent reference frame.
  \param result   This will be set to the result of the test.
  \param fatness  The fatness of the line.
  \return TRUE if the segment intersects the volume.
*/
// 0x834114F0
unsigned int CapsuleVolume::LineSegIntersect(const Vector3 &inPt1, const Vector3 &inPt2, const Matrix44Affine *tm, VolumeLineSegIntersectResult &result, const float fatness) const










{
    Vector3 zero(0.0f, 0.0f, 0.0f);
    Vector3 zAxis(0.0f, 0.0f, 1.0f);
    Matrix44Affine invTm, mtx;
    Vector3 pt1, pt2, seg, center;
    float hh;
    float fatRadius;
    float distance;
    float z;            // the start point along the axis
    float segZ;         // the segment along the axis
    float capP;         // the region along the axis: -1 below the bottom cap, 0 between the caps, 1 above the top cap
    Fraction distP, distS, distC;
    unsigned int regionCount = 3;   // the walk crosses at most this many regions

    result.v = this;

    // Map line ends into capsule space
    if (tm)
    {
        mtx = invTm = transform * (*tm);
    }
    else
    {
        invTm = transform;
    }
    invTm = InverseOfMatrixWithOrthonormal3x3(invTm);
    hh = capsuleData.hh;
    fatRadius = radius + fatness;
    pt1 = TransformPoint(inPt1, invTm);
    pt2 = TransformPoint(inPt2, invTm);
    seg = pt2 - pt1;

    z = pt1.GetZ();
    if (z > hh)
    {
        capP = 1.0f;
    }
    else if (z < -hh)
    {
        capP = -1.0f;
    }
    else
    {
        capP = 0.0f;
    }

    result.position = pt1;
    result.lineParam = 0.0f;

    for (;;)
    {
        segZ = seg.GetZ();
        distP.num = 0.0f;
        distP.den = 0.0f;

        if (capP != 0.0f)
        {
            // Beyond a cap: the cap sphere.
            center = Vector3(0.0f, 0.0f, capP * hh);
            int res = rwcSphereLineSegIntersect(&distS, result.position, seg, center, fatRadius);
            if (res > 0 && distS.num == 0.0f)
            {
                // The start point is inside the sphere.
                result.position = pt1;
                result.normal = pt1 - center;
                result.normal = Normalize(result.normal);
                break;
            }

            // Leaving through the cap plane into the region between the caps.
            int resP = 0;
            if (segZ * capP < 0.0f)
            {
                const float posZ = result.position.GetZ();
                distP.den = -(segZ * capP);
                distP.num = posZ * capP - hh;
                resP = (distP.num <= distP.den);
            }

            if (res > 0 && (resP <= 0 || FracLT(distS, distP)))
            {
                // The sphere is hit.
                distance = distS.num / distS.den;
                result.lineParam += distance;
                result.position = result.position + seg * VecFloat(distance);
                result.normal = result.position - center;
                result.normal = Reciprocal(fatRadius) * result.normal;
                break;
            }
            if (resP <= 0)
            {
                return FALSE;
            }
            capP = 0.0f;
        }
        else
        {
            // Between the caps: the tube around the axis.
            int res = rwcCylinderLineSegIntersect(&distC, result.position, seg, zero, zAxis, 1.0f, fatRadius, FALSE, FALSE);
            if (res <= 0)
            {
                return FALSE;
            }
            if (distC.num == 0.0f)
            {
                // The start point is inside the tube.
                result.normal = result.position - zero;
                result.normal += zAxis * -Dot(result.normal, zAxis);
                result.normal = Normalize(result.normal);
                break;
            }

            // Leaving through the cap plane the segment points at, into the region beyond it.
            const float axisPos = Dot(result.position, zAxis);
            capP = (segZ >= 0.0f) ? 1.0f : -1.0f;
            distP.den = segZ * capP;
            distP.num = -axisPos * capP + hh;

            if (!(distP.num <= distP.den && FracLT(distP, distC)))
            {
                // The tube is hit.
                distance = distC.num / distC.den;
                capP = 0.0f;
                result.lineParam += distance;
                result.position = result.position + seg * VecFloat(distance);
                result.normal = result.position - zero;
                result.normal += zAxis * -Dot(result.normal, zAxis);
                result.normal = Reciprocal(fatRadius) * result.normal;
                break;
            }
        }

        // Advance to the cap plane.
        distance = distP.num / distP.den;
        regionCount--;
        result.lineParam += distance;
        result.position = result.position + seg * VecFloat(distance);
        seg = pt2 - result.position;

        if (regionCount == 0)
        {
#line 520
            rwASSERTM(regionCount, ("Region walk failed"));
            return FALSE;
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
    result.volParam = Vector3(capP, segZ, z);

    return TRUE;
}

/**
  \internal
  \brief This computes the intersection of a line segment with an infinite tube.

  Optionally returns intersect distance (scaled by the length of the segment). The distance is
  represented as a \e Fraction object for performance reasons to avoid using division as long as
  possible. If the numerator of the fraction is 0 the orig is inside the tube, otherwise
  t=num/den and p = orig + t*seg is the point of entry (or exit, when invert=TRUE).

  \par Implementation
  Finding the point of intersection of a line and a tube requires finding the roots of a quadratic
  equation. If the roots are imaginary, the line does not intersect. Otherwise there may be up to
  two roots, one for the point of entry, and the other for the point of exit.
  \param dist          Output parametric distance from orig to the point of entry or exit.
  \param orig          Start of segment
  \param seg           End of segment relative to orig
  \param center        Middle of tube
  \param axis          Tube axis vector
  \param axisLengthSq  Length squared of tube axis vector
  \param radius        Radius of tube
  \param invert        FALSE=return entry pt, TRUE=return exit point
  \param ignoreInside  When orig is inside the tube: FALSE=return orig, TRUE=return neg dist.
  \return true 1=intersect, 0=near miss, -1=far miss.
  \see rwcPlaneLineSegIntersect, rwcSphereLineSegIntersect
*/
// 0x83410D38
int rwcCylinderLineSegIntersect(Fraction *dist, const Vector3 &orig, const Vector3 &seg, const Vector3 &center, const Vector3 &axis, float axisLengthSq, float radius, unsigned int invert, unsigned int ignoreInside)







{
    Vector3 D, sxa, dxa;
    float a, b, c1, c2, arg, drMr2;
    float s;

    /*  Surface intersect:
        p = orig + t*seg
        x = p - center
        a = axis
        |x - (x.a).a|^2 = R^2
        D = center - orig
        (|s|^2 - (s.a)^2)t^2 - 2(s.D - s.a*D.a)t + |D|^2 - (D.a)^2 - R^2 = 0
        a*t^2 - 2b*t + c = 0
        t = (b +/- sqrt(b*b - a*c)) / a

        The c is separated into c1-c2 to avoid numerical roundoff problems.

        Note these maths identities:
        (a x b)^2 = aa*bb - (ab)^2
        (a x b)*(c x d) = ac*bd - ad*bc
    */
#line 611
    D = center - orig;
    dxa = Cross(D, axis);
    c1 = Dot(dxa, dxa);
    c2 = axisLengthSq*radius*radius;

#line 617
    rwASSERT(dist);

    if (c1 < c2 && !ignoreInside)
    {   // Segment origin lies inside(outside) cylinder
        dist->num = 0.0f;
        dist->den = 1.0f;
        return 1;
    }

    sxa = Cross(seg, axis);
    b = Dot(dxa, sxa);

    if (!invert && b <= 0)
    {   // Segment is tangent to or points away from cylinder
        return -1;
    }

    // Segment origin lies outside(inside) of cylinder
    a = Dot(sxa, sxa);
    arg = (b*b - a*c1) + a*c2;
    if (arg < 0)
    {   // Ray does not intersect cylinder
        return 0;
    }

    drMr2 = b - a;
    if ((!invert && drMr2 >= 0 && drMr2*drMr2 >= arg) ||
        (invert && (drMr2 >= 0 || drMr2*drMr2 <= arg)))
    {
        // Segment does not reach cylinder
        return 0;
    }

    s = invert ? -1.0f : 1.0f;
    dist->num = b - s*rw::math::fpu::Sqrt(arg);
    dist->den = a;

#line 655
    rwASSERT(a >= MINIMUM_RECIPROCAL);
    return 1;
}

} // namespace collision
} // namespace rw

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The function below was emitted by the compiler (PDB: compiler generated, no source line): the
// implicit copy assignment of the collision feature edge (rw/collision/volume.h).
// 0x83410B20: rw::collision::FeatureEdge::operator=(const rw::collision::FeatureEdge &) (compiler-generated)

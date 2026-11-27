// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The collision Volume, the generalized primitive instances (GPInstance) and the feature, edge and
/// interval types the primitive queries use.
///
/// RenderWare Physics 5.01: one header for what the later rwcollision_volumes splits into
/// volume.h and deprecated/feature.h, gpinstance.h; the bodies follow those references where this
/// version matches (the Volume here holds a VTable pointer instead of its type). The #line
/// directives give the asserts the line numbers the binary passes (their places in the original
/// header).

#ifndef RW_COLLISION_VOLUME_H
#define RW_COLLISION_VOLUME_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aabbox.h"
#include "rw/core/arena/arena.h"
#include "volumedata.h"
#include "rw/core/debug/debug.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/maskscalar.h"
#include "rw/math/vpu/vector3plus.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/scalar_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"

#include <time.h>

namespace rw {
namespace collision {

class Aggregate;
struct AABBoxMemoryDumpPolicy;
struct Interval;
struct VolRef;
struct VolumeLineSegIntersectResult;

/// Memory alignment requirement for the initialization of a Volume (that of a Vector3).
#ifndef rwcVOLUMEALIGNMENT
#define rwcVOLUMEALIGNMENT  (16)
#endif

/// FLT_EPSILON in a vector: below it a squared length counts as zero.
static rw::math::vpu::VecFloat VEC_EPSILON(rw::math::fpu::EPSILON);

/// The memory dump policy interface of the bounding boxes (no members).
struct AABBoxUMemoryDumpPolicyInterface
{
};

/// The type-specific data of a Volume: it has one member of each kind (aggregate pointer, box half
/// sizes, capsule half height, cylinder half height and inner radius, triangle edge cosines).
struct AggregateSpecificData
{
    Aggregate *agg;
};

struct BoxSpecificData
{
    float hx;
    float hy;
    float hz;
};

/// Clustered mesh flags: compressed vertices and normals, cluster index size, one-sided triangles.
enum CMFlags
{
    CMFLAG_INT16VERTEX = 1,
    CMFLAG_INT16NORMAL = 2,
    CMFLAG_20BITCLUSTERINDEX = 4,
    CMFLAG_ONESIDED = 16,
    CMFLAG_FORCEENUMSIZEINT = 2147483647,
};

struct CapsuleSpecificData
{
    float hh;
};

/// Where a cylinder keeps its half height and radius in a size vector.
enum CylinderBoxSizeIndex
{
    HALFHEIGHT_INDEX = 0,
    RADIUS_INDEX = 1,
    CYLINDERBOXSIZEINDEX_FORCEENUMSIZEINT = 2147483647,
};

struct CylinderSpecificData
{
    float hh;
    float innerRadius;
};

/// A parametric edge of a primitive feature: base point, unit direction, length and the unit
/// vector pn perpendicular to the edge and to the feature query direction.
struct FeatureEdge
{
    rw::math::vpu::Vector3 base;
    rw::math::vpu::Vector3 dir;
    rw::math::vpu::Vector3 pn;
    rw::math::vpu::VecFloat length;

    /**
      \brief An edge from its base point, unit direction, perpendicular and length.
    */
    // 0x8341E630
    FeatureEdge(const rw::math::vpu::Vector3 &newbase, const rw::math::vpu::Vector3 &newdir, const rw::math::vpu::Vector3 &newpn, const rw::math::vpu::VecFloat &newlength)
    : base(newbase),
      dir(newdir),
      pn(newpn),
      length(newlength)
    {
    }

    /**
      \brief An edge from its base point, unit direction and length (pn is left unset).
    */
    // 0x8341A2F0
    FeatureEdge(const rw::math::vpu::Vector3 &newbase, const rw::math::vpu::Vector3 &newdir, const rw::math::vpu::VecFloat &newlength)
    : base(newbase),
      dir(newdir),
      length(newlength)
    {
    }

    /**
      \brief The edge from p1 to p2; a degenerate edge (squared length not above VEC_EPSILON) gets a
             zero length and direction.
      \param p1  The base point.
      \param p2  The end point.
    */
    // 0x834107B0
    FeatureEdge(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2)
    {
        base = p1;
        const rw::math::vpu::Vector3 delta = p2 - p1;
        const rw::math::vpu::VecFloat lengthSq = rw::math::vpu::MagnitudeSquared(delta);
        const rw::math::vpu::MaskScalar nonZero = rw::math::vpu::CompGreaterThan(lengthSq, VEC_EPSILON);
        length = rw::math::vpu::Select(nonZero, rw::math::vpu::SqrtFast(lengthSq), rw::math::vpu::GetVecFloat_Zero());
        dir = rw::math::vpu::Select(nonZero, delta * rw::math::vpu::ReciprocalFast(length), rw::math::vpu::GetVector3_Zero());
    }

    // 0x82D05B18
    FeatureEdge()
    {
    }

    /**
      \brief Compute pn, the unit cross product of the edge direction and the feature query
             direction (zero when they are parallel).
      \param extrusion_dir  The direction of the feature query.
    */
    // 0x834211F8
    void build_plane(const rw::math::vpu::Vector3 &extrusion_dir)
    {
        pn = rw::math::vpu::Cross(dir, extrusion_dir);
        const rw::math::vpu::VecFloat lengthSq = rw::math::vpu::MagnitudeSquared(pn);
        pn *= rw::math::vpu::Select(rw::math::vpu::CompGreaterThan(lengthSq, VEC_EPSILON), rw::math::vpu::InvSqrtFast(lengthSq), rw::math::vpu::GetVecFloat_Zero());
    }

    /**
      \brief The end point of the edge.
      \return  base + dir * length.
    */
    // 0x8341A318
    rw::math::vpu::Vector3 endpoint() const
    {
        return base + dir * length;
    }

    rw::math::vpu::Vector3 midpoint() const;

    /**
      \brief Move a point to the nearest point of the edge: project it on the edge line and clamp
             it to the segment.
      \param pt  The point; receives the nearest point on the edge.
      \return    The clamping region: 1 the base point, 2 inside the edge, 3 the end point.
    */
    // 0x8341A338
    unsigned int constrain_point(rw::math::vpu::Vector3 &pt) const
    {
        const rw::math::vpu::VecFloat pt_t = rw::math::vpu::Dot(pt - base, dir);
        if (pt_t < 0.0f)
        {
            pt = base;
            return 1;
        }
        if (pt_t > length)
        {
            pt = endpoint();
            return 3;
        }
        pt = base + dir * pt_t;
        return 2;
    }
};

/// A feature (point, edge or face) of a primitive returned from a collision calculation: a face is
/// bounded by up to MAXEDGECOUNT edges.
struct Feature
{
    enum
    {
        MAXEDGECOUNT = 8,
    };

    unsigned int region;
    FeatureEdge edges[8];
    rw::math::vpu::Vector3 ownNormal;
    rw::math::vpu::Vector3 pt;
    int numedges;

    rw::math::vpu::Vector3 Center();

    int MappedType();

    void BuildEdgePlanes(const rw::math::vpu::Vector3 &);

    /**
      \brief Build the edge plane vector of each edge (the boundaries of the voronoi region of a
             face).
      \param ccw            Counter-clockwise winding; when it is false the extrusion_dir is negated.
      \param extrusion_dir  The direction of the feature query.
    */
    // 0x83421278
    void BuildEdgePlanes(unsigned int ccw, const rw::math::vpu::Vector3 &extrusion_dir)
    {
        if (ccw)
        {
            for (int i = 0; i < numedges; i++)
            {
                edges[i].build_plane(extrusion_dir);
            }
        }
        else
        {
            for (int i = 0; i < numedges; i++)
            {
                edges[i].build_plane(-extrusion_dir);
            }
        }
    }
};

/// Why a triangle contact normal was fixed up (edge cosines, back faces, one-sided triangles).
enum FixupReason
{
    NO_REASON = 0,
    CONCAVE_ABOVETHRESHOLD = 1,
    CONVEX_LESSTHANEDGECOS = 2,
    FACE_BACKFACE = 3,
    TRIANGLE_WITHOUT_EDGECOS_DATA = 4,
    TWO_SIDED_TRIANGLE = 5,
    VERTEX = 6,
};

/// A ratio num / den, compared without dividing (FracLT).
struct Fraction
{
    float num;
    float den;
};

/// A plane: unit normal and distance from the origin.
class Plane
{
    rw::math::vpu::Vector3Plus m_data;

public:
    Plane(const rw::math::vpu::Vector3 &, float);

    Plane();

    rw::math::vpu::Vector3 GetNormal();

    float GetDistance();

    void SetDistance(float);

    void SetNormal(const rw::math::vpu::Vector3 &);

    void Transform(const rw::math::vpu::Matrix44Affine &);

    unsigned int PointTest(const rw::math::vpu::Vector3 &);

    unsigned int SphereTest(const rw::math::vpu::Vector3 &, float);
};

/// The six planes of a view volume, for sphere and box culling.
class Frustum
{
public:
    enum PlaneIndex
    {
        PLANE_NA = 0,
        PLANE_FRONT = 0,
        PLANE_BACK = 1,
        PLANE_LEFT = 2,
        PLANE_RIGHT = 3,
        PLANE_TOP = 4,
        PLANE_BOTTOM = 5,
        PLANE_MAX = 6,
        PLANE_FORCEENUMSIZEINT = 2147483647,
    };

private:
    Plane m_planes[6];

public:
    Frustum();

    void SetPlane(unsigned int, const Plane &);

    Plane GetPlane(unsigned int);

    const Plane &GetPlane(unsigned int) const;

    void TransformPlanes(const rw::math::vpu::Matrix44Affine &);

    unsigned int IsSphereInFrustum(const rw::math::vpu::Vector3 &, float);

    unsigned int IsBoxInFrustum(const rw::math::vpu::Vector3 *);
};

/// A generalized primitive instance: a sphere, capsule, triangle, box or cylinder in world space
/// (position, face normals, edge directions, dimensions, fatness) with the methods of its type
/// (sVolumeMethods) for the primitive pair queries. The derived structs only add the accessors and
/// the Initialize of their type.
struct GPInstance
{
    enum VolumeType
    {
        UNUSED = 0,
        SPHERE = 1,
        CAPSULE = 2,
        TRIANGLE = 3,
        BOX = 4,
        CYLINDER = 5,
        NUMINTERNALTYPES = 6,
        FORCEENUMSIZEINT = 2147483647,
    };

    enum VolumeFlag
    {
        FLAG_TRIANGLEONESIDED = 16,
        FLAG_TRIANGLEEDGE0CONVEX = 32,
        FLAG_TRIANGLEEDGE1CONVEX = 64,
        FLAG_TRIANGLEEDGE2CONVEX = 128,
        FLAG_TRIANGLEUSEEDGECOS = 256,
        FLAG_TRIANGLEVERT0DISABLE = 512,
        FLAG_TRIANGLEVERT1DISABLE = 1024,
        FLAG_TRIANGLEVERT2DISABLE = 2048,
        FLAG_TRIANGLEDEFAULT = 480,
        FLAG_TRIANGLEOLDMASK = 240,
        FLAG_FORCEENUMSIZEINT = 2147483647,
    };

    typedef void (GPInstance::*GetMaximumFeatureFn)(unsigned int, const rw::math::vpu::Vector3 &, Feature &);
    typedef void (GPInstance::*GetIntervalFn)(const rw::math::vpu::Vector3 &, Interval &);
    typedef void (GPInstance::*GetIntervalsFn)(const rw::math::vpu::Vector3 *, unsigned int, Interval *);
    typedef void (GPInstance::*GetBBoxFn)(AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &);
    struct VolumeMethods
    {
        void (GPInstance::*mGetMaximumFeature)(unsigned int, const rw::math::vpu::Vector3 &, Feature &);
        void (GPInstance::*mGetInterval)(const rw::math::vpu::Vector3 &, Interval &);
        void (GPInstance::*mGetIntervals)(const rw::math::vpu::Vector3 *, unsigned int, Interval *);
        void (GPInstance::*mGetBBox)(AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &);
    };

    struct ContactPoints
    {
        struct PointPair
        {
            rw::math::vpu::Vector3 p1;
            rw::math::vpu::Vector3 p2;
        };

        unsigned int volumeTag1;
        unsigned int volumeTag2;
        unsigned int userTag1;
        unsigned int userTag2;
        unsigned int numPoints;
        rw::math::vpu::Vector3 normal;
        GPInstance::ContactPoints::PointPair pointPairs[8];
    };

    static GPInstance::VolumeMethods sVolumeMethods[6];
    rw::math::vpu::Vector3 mPos;
    rw::math::vpu::Vector3 mFaceNormals[3];
    rw::math::vpu::Vector3 mEdgeDirections[3];
    rw::math::vpu::Vector3 mDimensions;
    float mFatness;
    unsigned int mVolumeTag;
    unsigned int mUserTag;
    unsigned char mNumFaceNormals;
    unsigned char mNumEdgeDirections;
    GPInstance::VolumeType mVolumeType;
    unsigned int mFlags;
    float mEdgeData[3];
    GPInstance::VolumeMethods mVolumeMethods;

    // 0x82D05B28
    GPInstance()
    : mVolumeType(UNUSED)
    {
    }

    // 0x83410870
    GPInstance::VolumeMethods *GetVolumeMethods(GPInstance::VolumeType volumeType)
    {
        return &GPInstance::sVolumeMethods[volumeType];
    }

    // 0x82D05B38
    GPInstance::VolumeType Type() const
    {
        return mVolumeType;
    }

    // 0x82D05B48
    unsigned int Flags() const
    {
        return mFlags;
    }

    // 0x82D05B58
    rw::math::vpu::Vector3 Pos() const
    {
        return mPos;
    }

    // 0x82D05B68
    rw::math::vpu::Vector3 FaceNormal(unsigned int index) const
    {
        return mFaceNormals[index];
    }

    // 0x82D05B88
    rw::math::vpu::Vector3 EdgeDirection(unsigned int index) const
    {
        return mEdgeDirections[index];
    }

    // 0x82D05BA8
    const float &Fatness() const
    {
        return mFatness;
    }

    rw::math::vpu::VecFloat FatnessVec() const;

    /**
      \brief Get the maximum feature of the primitive in a direction, through the method of its type.
    */
    // 0x82D05BB8
    void GetMaximumFeature(unsigned int ccw, const rw::math::vpu::Vector3 &dir, Feature &feature) const
    {
#line 682
        rwASSERT(Type() > GPInstance::UNUSED);
        rwASSERT(Type() < GPInstance::NUMINTERNALTYPES);
        (const_cast<GPInstance *>(this)->*mVolumeMethods.mGetMaximumFeature)(ccw, dir, feature);
    }

    /**
      \brief Get the extent of the primitive along a direction, through the method of its type.
    */
    // 0x82D05CD0
    void GetInterval(const rw::math::vpu::Vector3 &dir, Interval &interval) const
    {
#line 691
        rwASSERT(Type() > GPInstance::UNUSED);
        rwASSERT(Type() < GPInstance::NUMINTERNALTYPES);
        (const_cast<GPInstance *>(this)->*mVolumeMethods.mGetInterval)(dir, interval);
    }

    /**
      \brief Get the extents of the primitive along several directions, through the method of its
             type.
    */
    // 0x83428E08
    void GetIntervals(const rw::math::vpu::Vector3 *dirs, unsigned int numDirs, Interval *intervals) const
    {
#line 700
        rwASSERT(Type() > GPInstance::UNUSED);
        rwASSERT(Type() < GPInstance::NUMINTERNALTYPES);
        (const_cast<GPInstance *>(this)->*mVolumeMethods.mGetIntervals)(dirs, numDirs, intervals);
    }

    void GetBBox(AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &) const;

protected:
    // 0x83410848
    void SetPos(const rw::math::vpu::Vector3 &pos)
    {
        mPos = pos;
    }

    // 0x834120E8
    void SetFaceNormal(unsigned int index, const rw::math::vpu::Vector3 &normal)
    {
        mFaceNormals[index] = normal;
    }

    // 0x83410858
    void SetEdgeDirection(unsigned int index, const rw::math::vpu::Vector3 &edgeDirection)
    {
        mEdgeDirections[index] = edgeDirection;
    }

    // 0x83412100
    void SetEdgeData(unsigned int index, float data)
    {
        mEdgeData[index] = data;
    }

    // 0x83416858
    const float &EdgeData(unsigned int index) const
    {
        return mEdgeData[index];
    }
};

/// A fat box as a GPInstance: three face normals (also its edge directions) and half sizes.
struct GPBox : public GPInstance
{
    /**
      \brief Set up the instance as a fat box.
    */
    // 0x8341E6B0
    void Initialize(const rw::math::vpu::Vector3 &center, const rw::math::vpu::Vector3 &faceNormal0, const rw::math::vpu::Vector3 &faceNormal1, const rw::math::vpu::Vector3 &faceNormal2, const rw::math::vpu::Vector3 &dimensions, const float &fatness, unsigned int volumeFlags, unsigned int volumeTag, unsigned int userTag)
    {
        // configure as box
        GPInstance::VolumeType type = GPInstance::BOX;
        mVolumeType = type;
        mNumFaceNormals = 3;
        mNumEdgeDirections = 3;

        // tags for identification
        mVolumeTag = volumeTag;
        mUserTag = userTag;

        // set center, face normals, edge directions, dimensions and fatness
        SetPos(center);
        SetFaceNormal(0, faceNormal0);
        SetEdgeDirection(0, faceNormal0);
        SetFaceNormal(1, faceNormal1);
        SetEdgeDirection(1, faceNormal1);
        SetFaceNormal(2, faceNormal2);
        SetEdgeDirection(2, faceNormal2);
        SetDimensions(dimensions);
        mFatness = fatness;
        mFlags = volumeFlags;

        mVolumeMethods = *GetVolumeMethods(type);
    }

    // 0x8341E660
    rw::math::vpu::Vector3 Center() const
    {
        return Pos();
    }

    // 0x8341E670
    rw::math::vpu::VecFloat HalfSize(unsigned int index) const
    {
        return mDimensions.GetComponent(static_cast<int>(index));
    }

    // 0x8341E690
    rw::math::vpu::Vector3 HalfSizeDimensionsVec() const
    {
        return mDimensions;
    }

    void GetBBox(AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &formal) const;

    void GetMaximumFeature(unsigned int ccw, const rw::math::vpu::Vector3 &dir, Feature &feature) const;

    void GetInterval(const rw::math::vpu::Vector3 &dir, Interval &interval) const;

    void GetIntervals(const rw::math::vpu::Vector3 *dirs, unsigned int numDirs, Interval *intervals) const;

private:
    // 0x8341E6A0
    void SetDimensions(const rw::math::vpu::Vector3 &dimensions)
    {
        mDimensions = dimensions;
    }

public:
    GPBox();
};

/// A capsule as a GPInstance: center, axis (edge direction 0), half height and radius (fatness).
struct GPCapsule : public GPInstance
{
    /**
      \brief Set up the instance as a capsule.
    */
    // 0x834108A8
    void Initialize(const rw::math::vpu::Vector3 &center, const float &radius, const rw::math::vpu::Vector3 &axis, const float &halfHeight, unsigned int volumeFlags, unsigned int volumeTag, unsigned int userTag)
    {
        // configure as capsule
        mVolumeType = GPInstance::CAPSULE;
        mNumFaceNormals = 0;
        mNumEdgeDirections = 1;

        // tags for identification
        mVolumeTag = volumeTag;
        mUserTag = userTag;

        // set center, radius, axis direction and half height
        SetPos(center);
        mFatness = radius;
        SetEdgeDirection(0, axis);
        mDimensions.SetX(halfHeight);
        mFlags = volumeFlags;

        mVolumeMethods = *GetVolumeMethods(Type());
    }

    // 0x83410888
    rw::math::vpu::Vector3 Center() const
    {
        return Pos();
    }

    const float &Radius() const;

    rw::math::vpu::VecFloat RadiusVec() const;

    // 0x83410898
    rw::math::vpu::Vector3 Axis() const
    {
        return EdgeDirection(0);
    }

    // 0x83410F68
    rw::math::vpu::VecFloat HalfHeight() const
    {
        return mDimensions.GetX();
    }

    void GetBBox(AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &formal) const;

    void GetMaximumFeature(unsigned int formal, const rw::math::vpu::Vector3 &dir, Feature &feature) const;

    void GetInterval(const rw::math::vpu::Vector3 &dir, Interval &interval) const;

    void GetIntervals(const rw::math::vpu::Vector3 *dirs, unsigned int numDirs, Interval *intervals) const;

    GPCapsule();
};

/// A fat cylinder as a GPInstance: center, axis, half height and radius, and two face normals.
struct GPCylinder : public GPInstance
{
    /**
      \brief Set up the instance as a fat cylinder.
    */
    // 0x83423100
    void Initialize(const rw::math::vpu::Vector3 &center, const float &radius, const rw::math::vpu::Vector3 &axis, const float &halfHeight, const float &fatness, unsigned int volumeFlags, unsigned int volumeTag, unsigned int userTag, const rw::math::vpu::Vector3 &faceNormal0, const rw::math::vpu::Vector3 &faceNormal1)
    {
        // configure as cylinder
        mVolumeType = GPInstance::CYLINDER;
        mNumFaceNormals = 1;
        mNumEdgeDirections = 1;

        // tags for identification
        mVolumeTag = volumeTag;
        mUserTag = userTag;

        // set center, axis, face normals, dimensions and fatness
        SetPos(center);
        SetEdgeDirection(0, axis);
        SetFaceNormal(0, axis);
        SetFaceNormal(1, faceNormal0);
        SetFaceNormal(2, faceNormal1);
        mDimensions.SetX(halfHeight);
        mDimensions.SetY(radius);
        mFatness = fatness;
        mFlags = volumeFlags;

        mVolumeMethods = *GetVolumeMethods(Type());
    }

    // 0x834230E0
    rw::math::vpu::Vector3 Center() const
    {
        return Pos();
    }

    // 0x83423950
    rw::math::vpu::VecFloat Radius() const
    {
        return mDimensions.GetY();
    }

    // 0x834230F0
    rw::math::vpu::Vector3 Axis() const
    {
        return EdgeDirection(0);
    }

    // 0x83423968
    rw::math::vpu::VecFloat HalfHeight() const
    {
        return mDimensions.GetX();
    }

    void GetBBox(AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &formal) const;

    void GetMaximumFeature(unsigned int ccw, const rw::math::vpu::Vector3 &dir, Feature &feature) const;

    void GetInterval(const rw::math::vpu::Vector3 &dir, Interval &interval) const;

    void GetIntervals(const rw::math::vpu::Vector3 *dirs, unsigned int numDirs, Interval *intervals) const;

    GPCylinder();
};

/// A sphere as a GPInstance: center and radius (fatness).
struct GPSphere : public GPInstance
{
    /**
      \brief Set up the instance as a sphere.
    */
    // 0x83420868
    void Initialize(const rw::math::vpu::Vector3 &center, const float &radius, unsigned int volumeFlags, unsigned int volumeTag, unsigned int userTag)
    {
        // configure as sphere
        mVolumeType = GPInstance::SPHERE;
        mNumFaceNormals = 0;
        mNumEdgeDirections = 0;

        // tags for identification
        mVolumeTag = volumeTag;
        mUserTag = userTag;

        // set center, radius and flags
        SetPos(center);
        mFatness = radius;
        mFlags = volumeFlags;

        mVolumeMethods = *GetVolumeMethods(Type());
    }

    // 0x83420858
    rw::math::vpu::Vector3 Center() const
    {
        return Pos();
    }

    const float &Radius() const;

    void GetBBox(AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &formal) const;

    void GetMaximumFeature(unsigned int, const rw::math::vpu::Vector3 &, Feature &feature) const;

    void GetInterval(const rw::math::vpu::Vector3 &dir, Interval &interval) const;

    void GetIntervals(const rw::math::vpu::Vector3 *dirs, unsigned int numDirs, Interval *intervals) const;

    GPSphere();
};

inline rw::math::vpu::Vector3 NormalizeReturnMagnitude3Fast(rw::math::vpu::Vector3 &v1, rw::math::vpu::Vector3 &v2, rw::math::vpu::Vector3 &v3);

/// A fat triangle as a GPInstance: vertex 0 in mPos, the normal and vertices 1 and 2 in the face
/// normals, the unit edge directions with their lengths in mDimensions, the edge cosines in the
/// edge data.
struct GPTriangle : public GPInstance
{
    /**
      \brief Set up the instance as a fat triangle.
      \param p1, p2, p3   The vertices.
      \param edgeCosine0  The cosines of the angles at the three edges (to the neighbour triangles).
      \param normal       The unit face normal.
    */
    // 0x834132C8
    void Initialize(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const rw::math::vpu::Vector3 &p3, const float &fatness, unsigned int volumeFlags, float edgeCosine0, float edgeCosine1, float edgeCosine2, unsigned int volumeTag, unsigned int userTag, const rw::math::vpu::Vector3 &normal)
    {
        // configure as triangle
        GPInstance::VolumeType type = GPInstance::TRIANGLE;
        mVolumeType = type;
        mNumFaceNormals = 1;
        mNumEdgeDirections = 3;

        // tags for identification
        mVolumeTag = volumeTag;
        mUserTag = userTag;

        // set vertices and fatness
        SetPos(p1);
        SetFaceNormal(1, p2);
        SetFaceNormal(2, p3);
        mFatness = fatness;

        // set normal and edge & vertex connectivity info
        SetFaceNormal(0, normal);
        SetEdgeCosines(edgeCosine0, edgeCosine1, edgeCosine2);
        mFlags = volumeFlags;

        // calculate edge directions
        rw::math::vpu::Vector3 edgeDirection0 = p3 - p1;
        rw::math::vpu::Vector3 edgeDirection1 = p2 - p3;
        rw::math::vpu::Vector3 edgeDirection2 = p1 - p2;

        // calculate normalized edge directions & store edge lengths
        mDimensions = NormalizeReturnMagnitude3Fast(edgeDirection0, edgeDirection1, edgeDirection2);

        SetEdgeDirection(0, edgeDirection0);
        SetEdgeDirection(1, edgeDirection1);
        SetEdgeDirection(2, edgeDirection2);

        mVolumeMethods = *GetVolumeMethods(type);
    }

    void Initialize(const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &, const float &, unsigned int, const rw::math::vpu::Vector3 &, unsigned int, unsigned int, const rw::math::vpu::Vector3 &);

    void Initialize(const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &, const float &, unsigned int, const rw::math::vpu::Vector3 &, unsigned int, unsigned int);

    // 0x82D05DE0
    rw::math::vpu::Vector3 Normal() const
    {
        return FaceNormal(0);
    }

    // 0x82D05DF8
    rw::math::vpu::Vector3 Vertex0() const
    {
        return Pos();
    }

    // 0x82D05E08
    rw::math::vpu::Vector3 Vertex1() const
    {
        return FaceNormal(1);
    }

    // 0x82D05E20
    rw::math::vpu::Vector3 Vertex2() const
    {
        return FaceNormal(2);
    }

    // 0x834213C8
    rw::math::vpu::VecFloat EdgeLength(unsigned int index) const
    {
        return mDimensions.GetComponent(static_cast<int>(index));
    }

    void GetEdgeLengths(rw::math::vpu::VecFloat &, rw::math::vpu::VecFloat &, rw::math::vpu::VecFloat &) const;

    // 0x83416868
    rw::math::vpu::Vector3 EdgeCosines() const
    {
        return rw::math::vpu::Vector3(EdgeData(0), EdgeData(1), EdgeData(2));
    }

    void GetBBox(AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &formal) const;

    void GetMaximumFeature(unsigned int ccw, const rw::math::vpu::Vector3 &dir, Feature &feature) const;

    void GetInterval(const rw::math::vpu::Vector3 &dir, Interval &interval) const;

    void GetIntervals(const rw::math::vpu::Vector3 *dirs, unsigned int numDirs, Interval *intervals) const;

private:
    // 0x83412110
    void SetEdgeCosines(float edgeCosine0, float edgeCosine1, float edgeCosine2)
    {
        SetEdgeData(0, edgeCosine0);
        SetEdgeData(1, edgeCosine1);
        SetEdgeData(2, edgeCosine2);
    }

    void SetEdgeCosines(const rw::math::vpu::Vector3 &);
};

/// The extent of a volume projected on a direction.
struct Interval
{
    rw::math::vpu::VecFloat min;
    rw::math::vpu::VecFloat max;
    float padding[2];

    /**
      \brief The interval between two values, in either order.
    */
    // 0x8341A3F0
    Interval(const rw::math::vpu::VecFloat &a, const rw::math::vpu::VecFloat &b)
    {
        min = rw::math::vpu::Select(rw::math::vpu::CompLessThan(a, b), a, b);
        max = rw::math::vpu::Select(rw::math::vpu::CompLessThan(a, b), b, a);
    }

    // 0x82D05B20
    Interval()
    {
    }
};

/// A vector mask viewed as four integers.
union Mask4IntUnion
{
    __vector4 mask;
    int i[4];
};

/// Tags of the axis-aligned normals.
enum SpecialNormalTags
{
    NORMAL_NA = -1,
    NORMAL_POSX = 250,
    NORMAL_NEGX = 251,
    NORMAL_POSY = 252,
    NORMAL_NEGY = 253,
    NORMAL_POSZ = 254,
    NORMAL_NEGZ = 255,
    NORMAL_INVALID = 999,
    NORMAL_FORCEENUMSIZEINT = 2147483647,
};

struct SphereSpecificData
{
    void *nothing;
};

/// The triangle feature (face, edge or vertex) a contact lies on.
enum TriangleFeatureType
{
    TFT_FACE = 0,
    TFT_EDGE0 = 1,
    TFT_EDGE1 = 2,
    TFT_VERT1 = 3,
    TFT_EDGE2 = 4,
    TFT_VERT0 = 5,
    TFT_VERT2 = 6,
    TFT_FORCEENUMSIZEINT = 2147483647,
};

struct TriangleSpecificData
{
    float edgeCos0;
    float edgeCos1;
    float edgeCos2;
};

/// Clustered mesh unit data: the edge angle and convexity bits of an edge code, and the unit types
/// with the optional data a unit carries.
enum UnitEdgeFlags
{
    EDGEFLAG_ANGLEZERO = 26,
    EDGEFLAG_ANGLEMASK = 31,
    EDGEFLAG_EDGECONVEX = 32,
    EDGEFLAG_VERTEXDISABLE = 64,
    EDGEFLAG_EDGEUNMATCHED = 128,
};

enum UnitTypeAndFlags
{
    UNITTYPE_OLDTRIANGLE = 0,
    UNITTYPE_TRIANGLE = 1,
    UNITTYPE_QUAD = 2,
    UNITTYPE_TRILIST = 3,
    UNITTYPE_MASK = 15,
    UNITFLAG_NORMAL = 16,
    UNITFLAG_EDGEANGLE = 32,
    UNITFLAG_GROUPID = 64,
    UNITFLAG_SURFACEID = 128,
    UNITFLAG_USEOLDTRI = 255,
    UNITFLAG_FORCEENUMSIZEINT = 2147483647,
};

/// Volume references paired for the primitive tests: one volume against several, or two volumes.
struct VolRef1xN
{
    VolRef *vRef1;
    unsigned int vRefsNCount;
    unsigned int volumesSwapped;
    VolRef *vRefsN[1];
};

struct VolRefPair
{
    VolRef *vRef1;
    VolRef *vRef2;
};

/// Volume flags: enabled, triangle normal dirty, triangle one-sided, edge convexity, vertex disable.
enum VolumeFlag
{
    VOLUMEFLAG_ISENABLED = 1,
    VOLUMEFLAG_TRIANGLENORMALISDIRTY = 2,
    VOLUMEFLAG_TRIANGLEONESIDED = 16,
    VOLUMEFLAG_TRIANGLEEDGE0CONVEX = 32,
    VOLUMEFLAG_TRIANGLEEDGE1CONVEX = 64,
    VOLUMEFLAG_TRIANGLEEDGE2CONVEX = 128,
    VOLUMEFLAG_TRIANGLEUSEEDGECOS = 256,
    VOLUMEFLAG_TRIANGLEVERT0DISABLE = 512,
    VOLUMEFLAG_TRIANGLEVERT1DISABLE = 1024,
    VOLUMEFLAG_TRIANGLEVERT2DISABLE = 2048,
    VOLUMEFLAG_TRIANGLEDEFAULT = 481,
    VOLUMEFLAG_FORCEENUMSIZEINT = 2147483647,
};

/// The volume types: the primitives and the aggregate.
enum VolumeType
{
    VOLUMETYPENULL = 0,
    VOLUMETYPESPHERE = 1,
    VOLUMETYPECAPSULE = 2,
    VOLUMETYPETRIANGLE = 3,
    VOLUMETYPEBOX = 4,
    VOLUMETYPECYLINDER = 5,
    VOLUMETYPEAGGREGATE = 6,
    VOLUMETYPENUMINTERNALTYPES = 7,
    VOLUMETYPEFORCEENUMSIZEINT = 2147483647,
};

/**
A collision volume: a primitive (sphere, capsule, triangle, box, cylinder) or an aggregate of
volumes, placed by its transform relative to its parent frame. The type-specific methods are
reached through the VTable of its type (vTableArray, filled by InitializeVTable).
*/
class Volume
{
    typedef unsigned int (Volume::*GetBBoxFn)(const rw::math::vpu::Matrix44Affine *, unsigned int, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &);
    typedef rw::math::vpu::Vector3 (Volume::*GetBBoxDiagFn)();
    typedef unsigned int (Volume::*GetIntervalFn)(const rw::math::vpu::Vector3 &, Interval &);
    typedef unsigned int (Volume::*GetMaximumFeatureFn)(unsigned int, const rw::math::vpu::Vector3 &, Feature &);
    typedef unsigned int (Volume::*CreateGPInstanceFn)(GPInstance &, const rw::math::vpu::Matrix44Affine *);
    typedef unsigned int (Volume::*LineSegIntersectFn)(const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &, const rw::math::vpu::Matrix44Affine *, VolumeLineSegIntersectResult &, const float);
    typedef void (Volume::*ReleaseFn)();
public:
    struct VTable
    {
        VolumeType typeID;
        unsigned int (Volume::*getBBox)(const rw::math::vpu::Matrix44Affine *, unsigned int, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &);
        rw::math::vpu::Vector3 (Volume::*getBBoxDiag)();
        unsigned int (Volume::*getInterval)(const rw::math::vpu::Vector3 &, Interval &);
        unsigned int (Volume::*getMaximumFeature)(unsigned int, const rw::math::vpu::Vector3 &, Feature &);
        unsigned int (Volume::*createGPInstance)(GPInstance &, const rw::math::vpu::Matrix44Affine *);
        unsigned int (Volume::*lineSegIntersect)(const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &, const rw::math::vpu::Matrix44Affine *, VolumeLineSegIntersectResult &, const float);
        void (Volume::*release)();
        const char *name;
        unsigned int flags;
    };

    static Volume::VTable *vTableArray[7];
protected:
    rw::math::vpu::Matrix44Affine transform;
    Volume::VTable *vTable;
    // The type-specific data: one union at offset 68 in the PDB (sizeof(Volume) is 96).
    union
    {
        AggregateSpecificData aggregateData;
        SphereSpecificData sphereData;
        CapsuleSpecificData capsuleData;
        TriangleSpecificData triangleData;
        BoxSpecificData boxData;
        CylinderSpecificData cylinderData;
        unsigned int sizeOfTargetPointer[2];
    };
    float radius;
    unsigned int groupID;
    unsigned int surfaceID;
    unsigned int m_flags;

    /**
      \brief Construct a volume of a type, enabled, at the identity relative transform, with radius,
             group and surface 0. A subclass Initialize sets the rest.
      \param type  The volume type; its VTable must be registered.
    */
    // 0x829E71A0
    Volume(VolumeType type)
    {
#line 1434
        rwASSERT(Volume::vTableArray && Volume::vTableArray[type]);
        vTable = Volume::vTableArray[type];
        radius = 0.0f;
        groupID = 0;
        surfaceID = 0;
        m_flags = VOLUMEFLAG_ISENABLED;
        transform = rw::math::vpu::GetMatrix44Affine_Identity();
    }

public:
    // 0x82EB6CD0
    Volume()
    {
    }

    /**
      \brief Release the volume through the method of its type.
    */
    // 0x82D14B80
    void Release()
    {
        (this->*vTable->release)();
    }

    // 0x82A1C8E8
    VolumeType GetType() const
    {
        return vTable->typeID;
    }

    const char *GetTypeName();

    /**
      \brief Get the radius of the volume: the geometric radius of a sphere or capsule, the fatness
             added to the geometry of the other types.
    */
    // 0x82A1C910
    const float &GetRadius() const
    {
        return radius;
    }

    /**
      \brief Set the radius (fatness) of the volume.
      \param rad  The radius; it must not be negative.
    */
    // 0x82D6F970
    void SetRadius(float rad)
    {
#line 1677
        rwASSERT(rad >= 0.0f);
        radius = rad;
    }

    // 0x82D05E38
    unsigned int GetGroup() const
    {
        return groupID;
    }

    // 0x82A5F888
    void SetGroup(unsigned int group)
    {
        groupID = group;
    }

    // 0x82D05E48
    unsigned int GetSurface() const
    {
        return surfaceID;
    }

    // 0x829E72C0
    void SetSurface(unsigned int surface)
    {
        surfaceID = surface;
    }

    /**
      \brief Whether collision with the volume is enabled.
      \return  The VOLUMEFLAG_ISENABLED bit of the flags.
    */
    // 0x82A5F898
    unsigned int IsEnabled() const
    {
        return m_flags & VOLUMEFLAG_ISENABLED;
    }

    /**
      \brief Enable or disable collision with the volume.
    */
    // 0x82A5F8A8
    void SetEnabled(unsigned int whetherEnabled)
    {
        if (whetherEnabled)
        {
            m_flags |= VOLUMEFLAG_ISENABLED;
        }
        else
        {
            m_flags &= ~VOLUMEFLAG_ISENABLED;
        }
    }

    // 0x829E72D0
    unsigned int GetFlags() const
    {
        return m_flags;
    }

    // 0x829E72E0
    void SetFlags(unsigned int newflags)
    {
        m_flags = newflags;
    }

    // 0x82A1C950
    rw::math::vpu::Matrix44Affine *GetRelativeTransform()
    {
        return &transform;
    }

    // 0x82B54510
    const rw::math::vpu::Matrix44Affine *GetRelativeTransform() const
    {
        return &transform;
    }

    /**
      \brief Get the axis-aligned bounding box of the volume, through the method of its type.
      \param tm     The transform of the parent frame, or NULL.
      \param tight  Whether to fit the box around the rotated volume.
      \param bBox   Receives the bounding box.
      \return       Whether the volume has a bounding box.
    */
    // 0x82D05E58
    unsigned int GetBBox(const rw::math::vpu::Matrix44Affine *tm, unsigned int tight, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bBox) const
    {
        return (const_cast<Volume *>(this)->*vTable->getBBox)(tm, tight, bBox);
    }

    // 0x83439AF0
    rw::math::vpu::Vector3 GetBBoxDiag() const
    {
        return (const_cast<Volume *>(this)->*vTable->getBBoxDiag)();
    }

    /**
      \brief Create the generalized primitive instance of the volume, through the method of its type.
      \param instance  Receives the instance.
      \param tm        The transform of the parent frame, or NULL.
    */
    // 0x82D05E70
    unsigned int CreateGPInstance(GPInstance &instance, const rw::math::vpu::Matrix44Affine *tm) const
    {
        return (const_cast<Volume *>(this)->*vTable->createGPInstance)(instance, tm);
    }

    /**
      \brief Intersect a line segment with the volume (primitives only).
      \param pt1, pt2  The end points of the segment.
      \param tm        The transform of the parent frame, or NULL.
      \param result    Receives the intersection.
      \param fatness   The fatness of the line.
      \return          Whether the line hits the volume; a disabled volume is never hit.
    */
    // 0x8340DFC0
    unsigned int LineSegIntersect(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, const rw::math::vpu::Matrix44Affine *tm, VolumeLineSegIntersectResult &result, const float fatness) const
    {
#line 1944
        rwASSERTM(vTable->lineSegIntersect, ("This is not a Primitive volume"));
        if (!IsEnabled())
        {
            return 0;
        }
        return (const_cast<Volume *>(this)->*vTable->lineSegIntersect)(pt1, pt2, tm, result, fatness);
    }

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    static unsigned int InitializeVTable();

    static unsigned int ReleaseVTable();

    // (operator=: compiler-generated, as the PDB has it)
};

/// The regions of a triangle: vertices, edges and face.
enum rwc_Region
{
    rwc_REGION_VERT0 = 0,
    rwc_REGION_VERT1 = 1,
    rwc_REGION_VERT2 = 2,
    rwc_REGION_EDGE0 = 3,
    rwc_REGION_EDGE1 = 4,
    rwc_REGION_EDGE2 = 5,
    rwc_REGION_FACE = 6,
    rwc_REGION_FORCEENUMSIZEINT = 2147483647,
};

/**
  \brief Normalize three vectors and return their lengths.
  \param v1, v2, v3  The vectors; each is replaced by its unit vector.
  \return            The lengths of v1, v2 and v3 in x, y and z.
*/
// 0x834131A8
inline rw::math::vpu::Vector3 NormalizeReturnMagnitude3Fast(rw::math::vpu::Vector3 &v1, rw::math::vpu::Vector3 &v2, rw::math::vpu::Vector3 &v3)
{
    rw::math::vpu::VecFloat magSquared1 = rw::math::vpu::MagnitudeSquared(v1);
    rw::math::vpu::VecFloat magSquared2 = rw::math::vpu::MagnitudeSquared(v2);
    rw::math::vpu::VecFloat magSquared3 = rw::math::vpu::MagnitudeSquared(v3);

    rw::math::vpu::Vector3 magnitudesInv(rw::math::vpu::InvSqrtFast(magSquared1), rw::math::vpu::InvSqrtFast(magSquared2), rw::math::vpu::InvSqrtFast(magSquared3));

    v1 *= magnitudesInv.GetX();
    v2 *= magnitudesInv.GetY();
    v3 *= magnitudesInv.GetZ();

    return rw::math::vpu::Vector3(rw::math::vpu::GetVecFloat_One() / magnitudesInv.GetX(),
                                  rw::math::vpu::GetVecFloat_One() / magnitudesInv.GetY(),
                                  rw::math::vpu::GetVecFloat_One() / magnitudesInv.GetZ());
}

/**
  \brief Whether f1 < f2, compared as f1.num * f2.den < f2.num * f1.den.
  \note  The denominators must have the same sign.
*/
// 0x83410950
inline unsigned int FracLT(const Fraction &f1, const Fraction &f2)
{
#line 1267
    rwASSERT(f1.den * f2.den > 0.0f);
    return f1.num * f2.den < f2.num * f1.den;
}

/// A volume primitive with its world transform: the output of the bounding box overlap refinement
/// and the input of the primitive collision tests.
struct VolRef
{
    const Volume *volume;
    rw::math::vpu::Matrix44Affine *tm;
    rw::math::vpu::Matrix44Affine tmContents;
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> bBox;
    unsigned int tag;
    unsigned char numTagBits;
};

/// Result of Volume::LineSegIntersect and VolumeLineQuery: the volume hit, the intersection point,
/// normal and parametric locations, and the leaf primitive that was hit (vRef).
struct VolumeLineSegIntersectResult
{
    const Volume *v;
    rw::math::vpu::Vector3 position;
    rw::math::vpu::Vector3 normal;
    rw::math::vpu::Vector3 volParam;
    float lineParam;
    VolRef vRef;
};

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_VOLUME_H

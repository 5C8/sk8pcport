// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The triangle collision volume and the line segment / triangle intersection.
///
/// Written as the reference (rwcollision_volumes 6.14.00 triangle.h and deprecated/linetriangle.h)
/// where this version matches: here the triangle has no fatness radius, the Volume constructor
/// takes only the type, and the normal is computed without an assert. The #line directives give the
/// asserts the line numbers the binary passes (their places in the original header).

#ifndef RW_COLLISION_TRIANGLE_H
#define RW_COLLISION_TRIANGLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "volume.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"

#include <new>
#include <time.h>

namespace rw {
namespace collision {

struct rwc_FeatureIntersectionPrism;

/// The volume function table of the triangle volume (defined in rwctriangle.cpp).
extern Volume::VTable globalTriangleVTable;

/**
\brief A triangle volume: a Volume of type VOLUMETYPETRIANGLE.

The three corners are kept in the x, y and z axes of the volume transform and the normal in its w
axis (recomputed when VOLUMEFLAG_TRIANGLENORMALISDIRTY is set); the edge cosines are the
type-specific data.
*/
class TriangleVolume : public Volume
{
protected:
    /**
    \brief Triangle constructor.
    \param p1  First vertex.
    \param p2  Second vertex.
    \param p3  Third vertex.
    */
    // 0x829E7420
    TriangleVolume(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const rw::math::vpu::Vector3 &p3)
        : Volume(VOLUMETYPETRIANGLE)
    {
        m_flags = VOLUMEFLAG_TRIANGLEDEFAULT;
        SetPoints(p1, p2, p3);
        SetEdgeCos(-1.0f, -1.0f, -1.0f);
    }

public:
    static rw::ResourceDescriptor GetResourceDescriptor(const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &);

    static rw::ResourceDescriptor GetResourceDescriptor();

    /**
    \brief Initializes a TriangleVolume at the given memory location.
    \param resource  Memory resource.
    \param p1        First vertex.
    \param p2        Second vertex.
    \param p3        Third vertex.
    \return          A pointer to the new TriangleVolume.
    */
    // 0x829EAF58
    static TriangleVolume *Initialize(const rw::Resource &resource, const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const rw::math::vpu::Vector3 &p3)
    {
#line 239
        rwASSERTALIGN(resource.GetMemoryResource(), rwcVOLUMEALIGNMENT);
        return new (resource.GetMemoryResource()) TriangleVolume(p1, p2, p3);
    }

    /**
    \brief Gets the triangle's normal: the cross product (p1 - p0) x (p2 - p0) scaled to unit
           length, pointing out of the counter-clockwise face.
    \param normal  Reference to the output structure.
    \param tm      Optional parent transformation to be applied to the result. May be NULL.
    */
    // 0x82D06408
    void GetNormal(rw::math::vpu::Vector3 &normal, const rw::math::vpu::Matrix44Affine *tm) const
    {
        // If the normal is invalid, then compute the normal using the cross product of the edges
        // and store the normal for future reference so we don't have to compute it again.
        rw::math::vpu::Vector3 tmpNormal = transform.GetW();
        if (m_flags & VOLUMEFLAG_TRIANGLENORMALISDIRTY)
        {
            rw::math::vpu::Vector3 n = rw::math::vpu::Cross(transform.YAxis() - transform.XAxis(),
                                                            transform.ZAxis() - transform.XAxis());
            rw::math::vpu::VecFloat len2 = rw::math::vpu::MagnitudeSquared(n);
            n = rw::math::vpu::Select(rw::math::vpu::CompGreaterThan(len2, VEC_EPSILON), n * rw::math::vpu::InvSqrtFast(len2), n);
            const_cast<TriangleVolume *>(this)->m_flags &= ~VOLUMEFLAG_TRIANGLENORMALISDIRTY;
            const_cast<TriangleVolume *>(this)->transform.SetW(n);
            tmpNormal = n;
        }
        if (tm)
        {
            tmpNormal = TransformVector(tmpNormal, *tm);
        }
        normal = tmpNormal;
    }

    /**
    \brief Gets the triangle's vertices.
    \param p1  Reference to the output structure for the first vertex.
    \param p2  Reference to the output structure for the second vertex.
    \param p3  Reference to the output structure for the third vertex.
    \param tm  Optional parent transformation to be applied to the result. May be NULL.
    */
    // 0x82A1CEB8
    void GetPoints(rw::math::vpu::Vector3 &p1, rw::math::vpu::Vector3 &p2, rw::math::vpu::Vector3 &p3, const rw::math::vpu::Matrix44Affine *tm) const
    {
        if (tm)
        {
            p1 = TransformPoint(transform.XAxis(), *tm);
            p2 = TransformPoint(transform.YAxis(), *tm);
            p3 = TransformPoint(transform.ZAxis(), *tm);
        }
        else
        {
            p1 = transform.XAxis();
            p2 = transform.YAxis();
            p3 = transform.ZAxis();
        }
    }

    /**
    \brief Sets the triangle's vertices and marks the normal for recalculation.
    \param p1  The first vertex.
    \param p2  The second vertex.
    \param p3  The third vertex, in counter clockwise order.
    */
    // 0x829E73C8
    void SetPoints(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const rw::math::vpu::Vector3 &p3)
    {
        transform.XAxis() = p1;
        transform.YAxis() = p2;
        transform.ZAxis() = p3;
        m_flags |= VOLUMEFLAG_TRIANGLENORMALISDIRTY;
    }

    /**
    \brief Get the edgecos value for an edge: the cosine of the angle between the normals of the
           two mesh triangles that share the edge.
    \param i  The edge index: e0 is the edge between p0 and p1, e1 is p1 to p2, e2 is p2 to p0.
    \return   The edgecos of the edge.
    */
    // 0x82D06510
    float GetEdgeCos(unsigned int i) const
    {
#line 282
        rwASSERTM(i < 3, ("Bad parameter to TriangleVolume::GetEdgeCos"));
        return i == 0 ? triangleData.edgeCos0 : i == 1 ? triangleData.edgeCos1 : triangleData.edgeCos2;
    }

    rw::math::vpu::Vector3 GetEdgeCosVector() const;

    /**
    \brief Set the edgecos values for the edges (used for culling edge contacts).
    \param ec0  The edgecos value for edge0 (p0 to p1).
    \param ec1  The edgecos value for edge1 (p1 to p2).
    \param ec2  The edgecos value for edge2 (p2 to p0).
    */
    // 0x829E7408
    void SetEdgeCos(float ec0, float ec1, float ec2)
    {
        triangleData.edgeCos0 = ec0;
        triangleData.edgeCos1 = ec1;
        triangleData.edgeCos2 = ec2;
    }

    unsigned int GetBBox(const rw::math::vpu::Matrix44Affine *tm, unsigned int tight, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bBox) const;

    rw::math::vpu::Vector3 GetBBoxDiag() const;

    unsigned int CreateGPInstance(GPInstance &instance, const rw::math::vpu::Matrix44Affine *tm) const;

    unsigned int GetInterval(const rw::math::vpu::Vector3 &, Interval &) const;

    unsigned int GetMaximumFeature(unsigned int, const rw::math::vpu::Vector3 &, Feature &feature) const;

    unsigned int LineSegIntersect(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, const rw::math::vpu::Matrix44Affine *tm, VolumeLineSegIntersectResult &result, const float fatness) const;

    // 0x834213E8
    void Release()
    {
    }
};

unsigned int FindFeatureIntersectionPrism(rwc_FeatureIntersectionPrism &res, Feature &f1, Feature &f2, const rw::math::vpu::Vector3 &sepDir);

unsigned int FatTriangleLineSegIntersect(VolumeLineSegIntersectResult &result, const rw::math::vpu::Vector3 &lineStart, const rw::math::vpu::Vector3 &lineDelta, const rw::math::vpu::Vector3 &v0, const rw::math::vpu::Vector3 &v1, const rw::math::vpu::Vector3 &v2, float radius);

unsigned int TriangleLineSegIntersect(VolumeLineSegIntersectResult &result, const rw::math::vpu::Vector3 &lineStart, const rw::math::vpu::Vector3 &lineDelta, const rw::math::vpu::Vector3 &v0, const rw::math::vpu::Vector3 &v1, const rw::math::vpu::Vector3 &v2, const float fatness);

/// The tolerance used by ThinTriangleLineSegIntersect to test if the line lies in the plane of the
/// triangle.
#define RTINTSECEPSILON (float)(1e-8)

/// The tolerance used by ThinTriangleLineSegIntersect to test if the line start point lies in the
/// plane of the triangle.
#define RTINTSECEDGEEPS (float)(1e-5)

/**
\brief Determines whether a line segment hits the front face of a triangle (one with no fatness
       radius, hence "thin"). The point of intersection, lineParam and volParam are returned in
       the result; the result normal and volume are not set. Intersection with the backface is
       ignored, and a line in the plane of the triangle gives false.
\param result     Output: the intersection position, lineParam and volParam.
\param lineStart  The starting point of the line.
\param lineDelta  The offset of the line from start to end.
\param v0         A corner of the triangle.
\param v1         A corner of the triangle.
\param v2         A corner of the triangle.
\return           TRUE if the line intersects the triangle.
*/
// 0x82D06600
inline unsigned int ThinTriangleLineSegIntersect(VolumeLineSegIntersectResult &result, const rw::math::vpu::Vector3 &lineStart, const rw::math::vpu::Vector3 &lineDelta, const rw::math::vpu::Vector3 &v0, const rw::math::vpu::Vector3 &v1, const rw::math::vpu::Vector3 &v2)
{
    rw::math::vpu::Vector3 edge1, edge2, tVec, pVec, qVec;
    float det;
    float lo, hi, u, t;

    u = t = 0.0f;

    // Find vectors for two edges sharing vert0
    edge1 = v1 - v0;
    edge2 = v2 - v0;

    // Begin calculating determinant - also used to calculate U parameter
    pVec = rw::math::vpu::Cross(lineDelta, edge2);

    // If determinant is near zero, ray lies in plane of triangle, if negative, triangle is backfacing
    det = rw::math::vpu::Dot(edge1, pVec);
    if (det > RTINTSECEPSILON)
    {
        // Calculate bounds for parameters with tolerance
        lo = -det * RTINTSECEDGEEPS;
        hi = det - lo;

        // Calculate U parameter and test bounds
        tVec = lineStart - v0;
        u = rw::math::vpu::Dot(tVec, pVec);
        if (u >= lo && u <= hi)
        {
            // Calculate V parameter and test bounds
            qVec = rw::math::vpu::Cross(tVec, edge1);
            t = rw::math::vpu::Dot(lineDelta, qVec);
            if (t >= lo && (u + t) <= hi)
            {
                // Calculate t, and make sure intersection is in bounds of line
                result.lineParam = rw::math::vpu::Dot(edge2, qVec);

                // Within bounds of line?
                if (result.lineParam >= lo && result.lineParam <= hi)
                {
                    hi = rw::math::vpu::Reciprocal(det);
                    result.lineParam *= hi;
                    result.position = lineStart + lineDelta * rw::math::vpu::VecFloat(result.lineParam);
                    result.volParam.Set(u * hi, t * hi, 0.0f);
                    return TRUE;
                }
            }
        }
    }
    return FALSE;
}

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_TRIANGLE_H

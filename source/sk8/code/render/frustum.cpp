// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render::Frustum: extracting the six clip planes from a view-projection matrix and testing
/// points, spheres and bounding boxes against them (FPU, rw::math and plain VMX versions).

#include "frustum.h"

#include "RenderView.h"

/// Lanes that are all ones when the box (bbMin, bbMax) lies wholly on the negative side of plane
/// (a __vector4 of normal and distance). The box's positive vertex takes the max corner where the
/// normal component is >= 0; vmsum3fp replicates its dot product with the normal into every lane,
/// so adding the plane itself leaves n.p + d in the w lane, which is the lane that is tested.
#define FRUSTUM_PLANE_OUTSIDE(bbMin, bbMax, plane, zero) \
    __vcmpgtfp(zero, __vaddfp(__vmsum3fp(__vsel(bbMin, bbMax, __vcmpgefp(plane, zero)), plane), plane))

/// The tests of FRUSTUM_PLANE_OUTSIDE against the six planes, or'ed together.
#define FRUSTUM_BOX_OUTSIDE(bbMin, bbMax, plane0, plane1, plane2, plane3, plane4, plane5, zero)     __vor(__vor(__vor(FRUSTUM_PLANE_OUTSIDE(bbMin, bbMax, plane0, zero),                       FRUSTUM_PLANE_OUTSIDE(bbMin, bbMax, plane1, zero)),                 __vor(FRUSTUM_PLANE_OUTSIDE(bbMin, bbMax, plane2, zero),                       FRUSTUM_PLANE_OUTSIDE(bbMin, bbMax, plane3, zero))),           __vor(FRUSTUM_PLANE_OUTSIDE(bbMin, bbMax, plane4, zero),                 FRUSTUM_PLANE_OUTSIDE(bbMin, bbMax, plane5, zero)))

namespace Sk8 {
namespace Render {

/**
  \brief Scales a plane so that its normal (x, y, z) has unit length.
  \param plane  The plane, normalized in place.
*/
// 0x82EFBE30
void Frustum::NormalizePlane(rw::math::vpu::Vector4 &plane)
{
    const float invLength = 1.0f / rw::math::vpu::Sqrt(plane.X() * plane.X() + plane.Y() * plane.Y() + plane.Z() * plane.Z());
    plane *= invLength;
}

/**
  \brief The corner of a bounding box farthest along a plane normal.
  \param BBox    The box.
  \param normal  The plane normal.
  \return        Per component the box's max where the normal component is >= 0, else its min.
*/
// 0x82EE99F0
rw::math::vpu::Vector4 Frustum::GetPositiveVertex(const pegasus::tAABB &BBox, rw::math::vpu::Vector4 &normal)
{
    return rw::math::vpu::Vector4(__vsel(BBox.m_Min.mV, BBox.m_Max.mV, __vcmpgefp(normal.mV, __vspltisw(0))));
}

/**
  \brief The corner of a bounding box farthest against a plane normal.
  \param BBox    The box.
  \param normal  The plane normal.
  \return        Per component the box's min where the normal component is >= 0, else its max.
*/
// 0x82EE9A20
rw::math::vpu::Vector4 Frustum::GetNegativeVertex(const pegasus::tAABB &BBox, rw::math::vpu::Vector4 &normal)
{
    return rw::math::vpu::Vector4(__vsel(BBox.m_Max.mV, BBox.m_Min.mV, __vcmpgefp(normal.mV, __vspltisw(0))));
}

/**
  \brief Sets up the frustum from the camera position and the combined view-projection matrix:
         each clip plane is the matrix's w column plus or minus its x, y or z column (row-vector
         convention), in the order left, right, top, bottom, near, far.
  \param camPosition  Camera position (used by the pixel size test).
  \param comboMatrix  View-projection matrix.
  \param bNormalize   Whether to give the plane normals unit length.
*/
// 0x82EFBF30
void Frustum::ComputeFrustum(const rw::math::vpu::Vector3 &camPosition, rw::math::vpu::Matrix44 &comboMatrix, bool bNormalize)
{
    m_CamPosition = rw::math::vpu::Vector4(camPosition.mV);
    m_CamPosition.W() = 1.0f;
    m_matrix44 = comboMatrix;

    const float *m = reinterpret_cast<const float *>(&comboMatrix);
    m_aFrustumPlane[0] = rw::math::vpu::Vector4(m[3] + m[0], m[7] + m[4], m[11] + m[8], m[15] + m[12]);    // left
    m_aFrustumPlane[1] = rw::math::vpu::Vector4(m[3] - m[0], m[7] - m[4], m[11] - m[8], m[15] - m[12]);    // right
    m_aFrustumPlane[2] = rw::math::vpu::Vector4(m[3] - m[1], m[7] - m[5], m[11] - m[9], m[15] - m[13]);    // top
    m_aFrustumPlane[3] = rw::math::vpu::Vector4(m[3] + m[1], m[7] + m[5], m[11] + m[9], m[15] + m[13]);    // bottom
    m_aFrustumPlane[4] = rw::math::vpu::Vector4(m[3] + m[2], m[7] + m[6], m[11] + m[10], m[15] + m[14]);   // near
    m_aFrustumPlane[5] = rw::math::vpu::Vector4(m[3] - m[2], m[7] - m[6], m[11] - m[10], m[15] - m[14]);   // far

    if (bNormalize == true)
    {
        NormalizePlane(m_aFrustumPlane[0]);
        NormalizePlane(m_aFrustumPlane[1]);
        NormalizePlane(m_aFrustumPlane[2]);
        NormalizePlane(m_aFrustumPlane[3]);
        NormalizePlane(m_aFrustumPlane[4]);
        NormalizePlane(m_aFrustumPlane[5]);
    }

    // Plain VMX copies of the planes for TestAABB_VMX and Cull_VMX, loaded with the unaligned
    // load sequence (two aligned loads permuted together).
    m_v4_aFrustumPlane[0] = __vperm(__lvx(&m_aFrustumPlane[0], 0), __lvx(&m_aFrustumPlane[0], 15), __lvsl(&m_aFrustumPlane[0], 0));
    m_v4_aFrustumPlane[1] = __vperm(__lvx(&m_aFrustumPlane[1], 0), __lvx(&m_aFrustumPlane[1], 15), __lvsl(&m_aFrustumPlane[1], 0));
    m_v4_aFrustumPlane[2] = __vperm(__lvx(&m_aFrustumPlane[2], 0), __lvx(&m_aFrustumPlane[2], 15), __lvsl(&m_aFrustumPlane[2], 0));
    m_v4_aFrustumPlane[3] = __vperm(__lvx(&m_aFrustumPlane[3], 0), __lvx(&m_aFrustumPlane[3], 15), __lvsl(&m_aFrustumPlane[3], 0));
    m_v4_aFrustumPlane[4] = __vperm(__lvx(&m_aFrustumPlane[4], 0), __lvx(&m_aFrustumPlane[4], 15), __lvsl(&m_aFrustumPlane[4], 0));
    m_v4_aFrustumPlane[5] = __vperm(__lvx(&m_aFrustumPlane[5], 0), __lvx(&m_aFrustumPlane[5], 15), __lvsl(&m_aFrustumPlane[5], 0));
}

/**
  \brief Tests a point against the frustum.
  \param pos  The point (w is used as given: the plane test is Dot4(plane, pos) + plane.w).
  \return     eFrustum_Inside when the point is on the positive side of every plane, else
              eFrustum_Outside.
*/
// 0x82EFC360
eFrustumIntersectFlags Frustum::TestPoint(const rw::math::vpu::Vector4 &pos) const
{
    for (int i = 0; i < 6; ++i)
    {
        const float distance = rw::math::vpu::Dot(pos, m_aFrustumPlane[i]) + m_aFrustumPlane[i].W();
        if (distance < 0.0f)
            return eFrustum_Outside;
    }

    return eFrustum_Inside;
}

/**
  \brief Tests a sphere against the frustum.
  \param Pos      Centre of the sphere.
  \param fRadius  Radius of the sphere.
  \return         eFrustum_Outside when the sphere is wholly outside one plane, else the flags of
                  the planes it crosses (eFrustum_Inside when it crosses none).
*/
// 0x82EFC3D0
eFrustumIntersectFlags Frustum::TestSphere(const rw::math::vpu::Vector4 &Pos, const float fRadius)
{
    int intersectFlags = eFrustum_Inside;

    for (int i = 0; i < 6; ++i)
    {
        const float distance = rw::math::vpu::Dot(rw::math::vpu::GetXYZ(Pos), rw::math::vpu::GetXYZ(m_aFrustumPlane[i]))
                             + m_aFrustumPlane[i].W();
        if (distance < -fRadius)
            return eFrustum_Outside;
        if (distance < fRadius)
            intersectFlags |= aIntersectFlag[i];
    }

    return (eFrustumIntersectFlags)intersectFlags;
}

/**
  \brief Tests a sphere against the frustum with the six plane distances computed up front, then
         culls it when its on-screen size is below the minimum pixel size.
  \param Pos      Centre of the sphere.
  \param fRadius  Radius of the sphere.
  \return         As TestSphere, and eFrustum_Outside also for a sphere smaller than
                  m_MinPixelSize pixels.
*/
// 0x82EFC460
eFrustumIntersectFlags Frustum::TestSphere_VMX(const rw::math::vpu::Vector4 &Pos, const float fRadius)
{
    const rw::math::vpu::Vector3 &centre = rw::math::vpu::GetXYZ(Pos);
    const float distance0 = rw::math::vpu::Dot(centre, rw::math::vpu::GetXYZ(m_aFrustumPlane[0])) + m_aFrustumPlane[0].W();
    const float distance1 = rw::math::vpu::Dot(centre, rw::math::vpu::GetXYZ(m_aFrustumPlane[1])) + m_aFrustumPlane[1].W();
    const float distance2 = rw::math::vpu::Dot(centre, rw::math::vpu::GetXYZ(m_aFrustumPlane[2])) + m_aFrustumPlane[2].W();
    const float distance3 = rw::math::vpu::Dot(centre, rw::math::vpu::GetXYZ(m_aFrustumPlane[3])) + m_aFrustumPlane[3].W();
    const float distance4 = rw::math::vpu::Dot(centre, rw::math::vpu::GetXYZ(m_aFrustumPlane[4])) + m_aFrustumPlane[4].W();
    const float distance5 = rw::math::vpu::Dot(centre, rw::math::vpu::GetXYZ(m_aFrustumPlane[5])) + m_aFrustumPlane[5].W();

    int intersectFlags = eFrustum_Inside;

    if (distance0 < -fRadius)
        return eFrustum_Outside;
    if (distance0 < fRadius)
        intersectFlags |= aIntersectFlag[0];

    if (distance1 < -fRadius)
        return eFrustum_Outside;
    if (distance1 < fRadius)
        intersectFlags |= aIntersectFlag[1];

    if (distance2 < -fRadius)
        return eFrustum_Outside;
    if (distance2 < fRadius)
        intersectFlags |= aIntersectFlag[2];

    // Binary bug, kept: the crossing test of plane 3 (bottom) uses the near plane's distance.
    if (distance3 < -fRadius)
        return eFrustum_Outside;
    if (distance4 < fRadius)
        intersectFlags |= aIntersectFlag[3];

    if (distance4 < -fRadius)
        return eFrustum_Outside;
    if (distance4 < fRadius)
        intersectFlags |= aIntersectFlag[4];

    if (distance5 < -fRadius)
        return eFrustum_Outside;
    if (distance5 < fRadius)
        intersectFlags |= aIntersectFlag[5];

    if ((float)GetPixelSize(Pos, fRadius) < m_MinPixelSize)
        return eFrustum_Outside;

    return (eFrustumIntersectFlags)intersectFlags;
}

/**
  \brief Tests a bounding box against the frustum with the box's positive vertex per plane.
  \param BBox  The box.
  \return      eFrustum_Outside when the box is wholly outside one plane, else eFrustum_Inside
               (crossed planes are not reported).
*/
// 0x82EFC6B0
eFrustumIntersectFlags Frustum::TestAABB(const pegasus::tAABB &BBox)
{
    const float distance0 = rw::math::vpu::Dot(rw::math::vpu::GetXYZ(GetPositiveVertex(BBox, m_aFrustumPlane[0])), rw::math::vpu::GetXYZ(m_aFrustumPlane[0])) + m_aFrustumPlane[0].W();
    const float distance1 = rw::math::vpu::Dot(rw::math::vpu::GetXYZ(GetPositiveVertex(BBox, m_aFrustumPlane[1])), rw::math::vpu::GetXYZ(m_aFrustumPlane[1])) + m_aFrustumPlane[1].W();
    const float distance2 = rw::math::vpu::Dot(rw::math::vpu::GetXYZ(GetPositiveVertex(BBox, m_aFrustumPlane[2])), rw::math::vpu::GetXYZ(m_aFrustumPlane[2])) + m_aFrustumPlane[2].W();
    const float distance3 = rw::math::vpu::Dot(rw::math::vpu::GetXYZ(GetPositiveVertex(BBox, m_aFrustumPlane[3])), rw::math::vpu::GetXYZ(m_aFrustumPlane[3])) + m_aFrustumPlane[3].W();
    const float distance4 = rw::math::vpu::Dot(rw::math::vpu::GetXYZ(GetPositiveVertex(BBox, m_aFrustumPlane[4])), rw::math::vpu::GetXYZ(m_aFrustumPlane[4])) + m_aFrustumPlane[4].W();
    const float distance5 = rw::math::vpu::Dot(rw::math::vpu::GetXYZ(GetPositiveVertex(BBox, m_aFrustumPlane[5])), rw::math::vpu::GetXYZ(m_aFrustumPlane[5])) + m_aFrustumPlane[5].W();

    if (distance0 < 0.0f)
        return eFrustum_Outside;
    if (distance1 < 0.0f)
        return eFrustum_Outside;
    if (distance2 < 0.0f)
        return eFrustum_Outside;
    if (distance3 < 0.0f)
        return eFrustum_Outside;
    if (distance4 < 0.0f)
        return eFrustum_Outside;
    if (distance5 < 0.0f)
        return eFrustum_Outside;

    return eFrustum_Inside;
}

/**
  \brief Tests a bounding box against the VMX copies of the planes, without branches.
  \param BBox  The box.
  \return      eFrustum_Outside when the box is wholly outside one plane, else eFrustum_Inside.
*/
// 0x82EE9A50
eFrustumIntersectFlags Frustum::TestAABB_VMX(const pegasus::tAABB &BBox)
{
    const __vector4 zero = __vspltisw(0);
    const __vector4 bbMin = BBox.m_Min.mV;
    const __vector4 bbMax = BBox.m_Max.mV;
    const __vector4 outside = FRUSTUM_BOX_OUTSIDE(bbMin, bbMax, m_v4_aFrustumPlane[0], m_v4_aFrustumPlane[1],
                                                    m_v4_aFrustumPlane[2], m_v4_aFrustumPlane[3],
                                                    m_v4_aFrustumPlane[4], m_v4_aFrustumPlane[5], zero);

    return outside.u[3] != 0 ? eFrustum_Outside : eFrustum_Inside;
}

/**
  \brief Culls meshes by their bounding boxes, four at a time, with the VMX copies of the planes.
  \param uiMshCnt      Number of meshes; a multiple of 4.
  \param m_vMeshBB     Bounding box of each mesh.
  \param m_vMeshCullBB Set per mesh: true when the box is wholly outside the frustum.
*/
// 0x82EFC878
// The binary's assert passes line 435 (the file had more code before this function).
#line 433
void Frustum::Cull_VMX(const unsigned int uiMshCnt, xcore::xvector<pegasus::tAABB,37,0> &m_vMeshBB, xcore::xvector<bool,37,0> &m_vMeshCullBB)
{
    XCORE_ASSERT(uiMshCnt % 4 == 0);

    for (unsigned int i = 0; i < uiMshCnt; i += 4)
    {
        const __vector4 zero = __vspltisw(0);
        const __vector4 bbMin0 = m_vMeshBB[i].m_Min.mV;
        const __vector4 bbMax0 = m_vMeshBB[i].m_Max.mV;
        const __vector4 bbMin1 = m_vMeshBB[i + 1].m_Min.mV;
        const __vector4 bbMax1 = m_vMeshBB[i + 1].m_Max.mV;
        const __vector4 bbMin2 = m_vMeshBB[i + 2].m_Min.mV;
        const __vector4 bbMax2 = m_vMeshBB[i + 2].m_Max.mV;
        const __vector4 bbMin3 = m_vMeshBB[i + 3].m_Min.mV;
        const __vector4 bbMax3 = m_vMeshBB[i + 3].m_Max.mV;

        const __vector4 plane0 = m_v4_aFrustumPlane[0];
        const __vector4 plane1 = m_v4_aFrustumPlane[1];
        const __vector4 plane2 = m_v4_aFrustumPlane[2];
        const __vector4 plane3 = m_v4_aFrustumPlane[3];
        const __vector4 plane4 = m_v4_aFrustumPlane[4];
        const __vector4 plane5 = m_v4_aFrustumPlane[5];

        const __vector4 outside0 = FRUSTUM_BOX_OUTSIDE(bbMin0, bbMax0, plane0, plane1, plane2, plane3, plane4, plane5, zero);
        const __vector4 outside1 = FRUSTUM_BOX_OUTSIDE(bbMin1, bbMax1, plane0, plane1, plane2, plane3, plane4, plane5, zero);
        const __vector4 outside2 = FRUSTUM_BOX_OUTSIDE(bbMin2, bbMax2, plane0, plane1, plane2, plane3, plane4, plane5, zero);
        const __vector4 outside3 = FRUSTUM_BOX_OUTSIDE(bbMin3, bbMax3, plane0, plane1, plane2, plane3, plane4, plane5, zero);

        m_vMeshCullBB[i] = outside0.u[3] != 0;
        m_vMeshCullBB[i + 1] = outside1.u[3] != 0;
        m_vMeshCullBB[i + 2] = outside2.u[3] != 0;
        m_vMeshCullBB[i + 3] = outside3.u[3] != 0;
    }
}

} // namespace Render
} // namespace Sk8

#undef FRUSTUM_BOX_OUTSIDE
#undef FRUSTUM_PLANE_OUTSIDE

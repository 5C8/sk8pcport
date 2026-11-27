// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render::Frustum: view frustum of a render view, used to cull bounding boxes, spheres and points.

#ifndef RENDER_FRUSTUM_H
#define RENDER_FRUSTUM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xvector.h"   // xcore::xvector (Cull_VMX)
#include "pegasus/pegasus.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/detail/matrix44_type_inline.h"   // Matrix44() (the constructor inlines it)
#include "rw/math/vpu/detail/vector4_operation_inline.h" // Magnitude, operator- (GetPixelSize)

#include <xboxmath.h>

namespace Sk8 {
namespace Render {

/// Planes of the view frustum a bounding volume is outside of (eFrustum_Inside: none).
enum eFrustumIntersectFlags
{
    eFrustum_Inside = 0,
    eFrustum_Top = 1,
    eFrustum_Bottom = 2,
    eFrustum_Left = 4,
    eFrustum_Right = 8,
    eFrustum_Near = 16,
    eFrustum_Far = 32,
    eFrustum_Outside = 64,
};

/// View frustum (384 bytes): the six clip planes (rw::math and plain VMX copies), the camera position and the
/// projection scale m_H (half the viewport width over tan(fov / 2)) that turns a sphere's radius and distance into
/// an on-screen size in pixels for minimum-pixel-size culling.
struct Frustum
{
private:
    float m_matrix[16];
    rw::math::vpu::Matrix44 m_matrix44;
    rw::math::vpu::Vector4 m_aFrustumPlane[6];
    float m_H;
    float m_MinPixelSize;
    rw::math::vpu::Vector4 m_CamPosition;
    __vector4 m_v4_aFrustumPlane[6];
    eFrustumIntersectFlags aIntersectFlag[6];

public:
    // 0x82EF2980
    Frustum()
    : m_MinPixelSize(19.0f)
    {
        // The intersection flag reported for each plane, in the order of m_aFrustumPlane.
        aIntersectFlag[0] = eFrustum_Left;
        aIntersectFlag[1] = eFrustum_Right;
        aIntersectFlag[2] = eFrustum_Top;
        aIntersectFlag[3] = eFrustum_Bottom;
        aIntersectFlag[4] = eFrustum_Near;
        aIntersectFlag[5] = eFrustum_Far;
    }

    /**
      \brief Sets the projection scale m_H from the viewport width and the field of view.
      \param width  Viewport width in pixels.
      \param fov    Field of view across the viewport width, in radians.
    */
    // 0x82EF29D0
    void CalculateH(float width, float fov)
    {
        XMVECTOR tanHalfFov = XMVectorTan(XMVectorReplicate(fov * 0.5f));

        // A zero tangent (no field of view) would divide by zero: fall back to a fixed scale.
        if (tanHalfFov.x != 0.0f)
            m_H = width / tanHalfFov.x * 0.5f;
        else
            m_H = 10.0f;
    }

    void ComputeFrustum(const rw::math::vpu::Vector3 &camPosition, rw::math::vpu::Matrix44 &comboMatrix, bool bNormalize);

    eFrustumIntersectFlags TestAABB(const pegasus::tAABB &BBox);

    eFrustumIntersectFlags TestAABB_VMX(const pegasus::tAABB &BBox);

    eFrustumIntersectFlags TestPoint(const rw::math::vpu::Vector4 &pos) const;

    eFrustumIntersectFlags TestSphere(const rw::math::vpu::Vector4 &Pos, const float fRadius);

    eFrustumIntersectFlags TestSphere_VMX(const rw::math::vpu::Vector4 &Pos, const float fRadius);

    void Cull_VMX(const unsigned int uiMshCnt, xcore::xvector<pegasus::tAABB,37,0> &m_vMeshBB, xcore::xvector<bool,37,0> &m_vMeshCullBB);

    // 0x82C1D3C0
    void SetMinPixelCullSize(unsigned int minPixelCount)
    {
        m_MinPixelSize = (float)minPixelCount;
    }

private:
    void NormalizePlane(rw::math::vpu::Vector4 &plane);

    rw::math::vpu::Vector4 GetNegativeVertex(const pegasus::tAABB &BBox, rw::math::vpu::Vector4 &normal);

    rw::math::vpu::Vector4 GetPositiveVertex(const pegasus::tAABB &BBox, rw::math::vpu::Vector4 &normal);

    /**
      \brief Approximate on-screen size of a bounding sphere.
      \param objPosition  Centre of the sphere.
      \param objRadius    Radius of the sphere.
      \return             The projected radius in pixels; m_H when the near side of the sphere is no farther from the
                          camera than its radius.
    */
    // 0x82EF2A88
    int GetPixelSize(const rw::math::vpu::Vector4 &objPosition, float objRadius)
    {
        float pixelSize = m_H;
        float distanceToCamera = rw::math::vpu::Magnitude(objPosition - m_CamPosition);
        float nearDistance = distanceToCamera - objRadius;

        // Perspective projection of the radius at the near side of the sphere: m_H * objRadius / nearDistance,
        // multiplied first as in the binary (one expression is reassociated by the compiler).
        if (nearDistance > objRadius)
        {
            pixelSize *= objRadius;
            pixelSize /= nearDistance;
        }
        return (int)pixelSize;
    }
};

} // namespace Render
} // namespace Sk8

#endif // RENDER_FRUSTUM_H

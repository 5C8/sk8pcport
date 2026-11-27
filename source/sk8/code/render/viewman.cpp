// (c) Electronic Arts. All Rights Reserved.
/// \file
/// ViewCamera matrices (view, projection, their product and transposes) and the ViewMan cameras.
#include "frustum.h"
#include "graphicsman.h"
#include "renderman.h"
#include "RenderView.h"
#include "rw/math/vpu/detail/matrix44_operation_inline.h"

#include <d3dx9math.h>
#if !defined(EA_PLATFORM_XENON)
#include "sk8pc/options.h"   // hud_spread (PC)
#endif

namespace Sk8 {
namespace Render {

/**
  \brief Sets a right-handed view matrix looking from eye towards lookAt (perspective cameras only).
  \param lookAt  The point looked at.
  \param eye     The camera position.
  \param up      The up direction.
*/
// 0x82EE88D0
#line 20
void ViewCamera::SetLookAt(const rw::math::vpu::Vector4 &lookAt, const rw::math::vpu::Vector4 &eye, const rw::math::vpu::Vector4 &up)
{
    // The debug and game cameras only; the screen cameras are locked.
    XCORE_ASSERT(mType == CAMERA_TYPE_PERSP);
    XCORE_ASSERT(!mLocked);

    // The camera's axes: z points from the target back to the eye.
    const rw::math::vpu::Vector4 zAxis = rw::math::vpu::Normalize(eye - lookAt);
    const rw::math::vpu::Vector4 xAxis = rw::math::vpu::Normalize(rw::math::vpu::CrossXYZ(up, zAxis));
    const rw::math::vpu::Vector4 yAxis = rw::math::vpu::CrossXYZ(zAxis, xAxis);

    // The translation row is built in memory (an XMVECTOR's float lanes): first the identity's (0, 0, 0, 1).
    __vector4 translation;
    translation.x = 0.0f;
    translation.y = 0.0f;
    translation.z = 0.0f;
    translation.w = 1.0f;
    mV = rw::math::vpu::Transpose(rw::math::vpu::Matrix44(xAxis, yAxis, zAxis, rw::math::vpu::Vector4(translation)));
    const rw::math::vpu::Vector4 negEye = -eye;
    translation.z = rw::math::vpu::Dot(negEye, zAxis).mV.x;
    translation.y = rw::math::vpu::Dot(negEye, yAxis).mV.x;
    translation.x = rw::math::vpu::Dot(negEye, xAxis).mV.x;
    mV.wAxis = rw::math::vpu::Vector4(translation);

    mTV = rw::math::vpu::Transpose(mV);
    mVP = mV * mP;
    mTVP = rw::math::vpu::Transpose(mVP);
}

/**
  \brief Sets the view matrix.
  \param v  The view matrix.
*/
// 0x82EE8C18
#line 46
void ViewCamera::SetViewMatrix(const rw::math::vpu::Matrix44 &v)
{
    XCORE_ASSERT(!mLocked);
    mV = v;
    mTV = rw::math::vpu::Transpose(mV);
    mVP = mV * mP;
    mTVP = rw::math::vpu::Transpose(mVP);
}

/**
  \brief Sets a perspective projection (16:9 aspect, depth 0 at nearPlane to 1 at farPlane) and the frustum's
         size for the screen width.
  \param radians    The vertical field of view.
  \param nearPlane  The near plane distance.
  \param farPlane   The far plane distance.
*/
// 0x82EFB6A8
#line 58
void ViewCamera::SetPerspectiveMatrixRadians(float radians, float nearPlane, float farPlane)
{
#if !defined(EA_PLATFORM_XENON)
    SetPerspectiveMatrixRadiansAspect(radians, nearPlane, farPlane, ScreenAspect());
}

void ViewCamera::ProjectionAspect(float aspect, float *xAspect, float *yScale)
{
    const float base = 16.0f / 9.0f;
    if (!(aspect > 0.0f))
        aspect = base;
    // Within 0.5 % of 16:9 the console's projection, bit for bit.
    if (aspect >= base * 0.995f && aspect <= base * 1.005f)
        aspect = base;
    *xAspect = aspect > base ? aspect : base;
    *yScale = aspect < base ? aspect / base : 1.0f;
}

float ViewCamera::ScreenAspect()
{
    if (GfxMan == NULL || GfxMan->GetScreenHeight() == 0)
        return 16.0f / 9.0f;
    return (float)GfxMan->GetScreenWidth() / (float)GfxMan->GetScreenHeight();
}

void ViewCamera::LayoutToScreen(float *x, float *y, float *scale)
{
    if (GfxMan == NULL)
        return;
    const float w = (float)GfxMan->GetScreenWidth();
    const float h = (float)GfxMan->GetScreenHeight();
    if (w == 1280.0f && h == 720.0f)
        return;
    const float s = w * 720.0f >= h * 1280.0f ? h / 720.0f : w / 1280.0f;
    const float left = (1280.0f - w / s) * 0.5f;   // negative on a wider screen
    const float top = (720.0f - h / s) * 0.5f;     // negative on a narrower one
    float lx = *x;
    if (left < 0.0f && sk8pc::GetOptions().hudSpread)
    {
        if (lx < 640.0f - 256.0f)
            lx += left;
        else if (lx > 640.0f + 256.0f)
            lx -= left;
    }
    *x = (lx - left) * s;
    *y = (*y - top) * s;
    *scale *= s;
}

void ViewCamera::SetPerspectiveMatrixRadiansAspect(float radians, float nearPlane, float farPlane, float aspect)
{
#endif
    XCORE_ASSERT(!mLocked);

    XCORE_ASSERT(mType == CAMERA_TYPE_PERSP);

    // The scale is a linear stand-in for cot(fov / 2): 1 / (fov * 2 / pi); x is mirrored.
    const float fovScale = radians * 0.63661975f;
#if !defined(EA_PLATFORM_XENON)
    // PC: Hor+ above 16:9, Vert+ below it (ProjectionAspect); 16:9 is the console's matrix.
    float xAspect, yScale;
    ProjectionAspect(aspect, &xAspect, &yScale);
    mP = rw::math::vpu::Matrix44(rw::math::vpu::Vector4(xAspect == 16.0f / 9.0f ? -1.0f / (float)(fovScale * (16.0 / 9.0))
                                                                                : -1.0f / (fovScale * xAspect),
                                                        0.0f, 0.0f, 0.0f),
                                 rw::math::vpu::Vector4(0.0f, yScale / fovScale, 0.0f, 0.0f),
#else
    mP = rw::math::vpu::Matrix44(rw::math::vpu::Vector4(-1.0f / (float)(fovScale * (16.0 / 9.0)), 0.0f, 0.0f, 0.0f),
                                 rw::math::vpu::Vector4(0.0f, 1.0f / fovScale, 0.0f, 0.0f),
#endif
                                 rw::math::vpu::Vector4(0.0f, 0.0f, farPlane / (farPlane - nearPlane), 1.0f),
                                 rw::math::vpu::Vector4(0.0f, 0.0f, (nearPlane * farPlane) / (nearPlane - farPlane), 0.0f));
    mTP = rw::math::vpu::Transpose(mP);
    mVP = mV * mP;
    mTVP = rw::math::vpu::Transpose(mVP);

    mNearPlane = nearPlane;
    mFarPlane = farPlane;
    mFOVRadians = radians;
    mFrustum.CalculateH((float)GfxMan->GetScreenWidth(), radians);
}

/**
  \brief Sets the projection matrix.
  \param p  The projection matrix.
*/
// 0x82EE8D98
#line 86
void ViewCamera::SetProjectionMatrix(const rw::math::vpu::Matrix44 &p)
{
    XCORE_ASSERT(!mLocked);
    mP = p;
    mTP = rw::math::vpu::Transpose(mP);
    mVP = mV * mP;
    mTVP = rw::math::vpu::Transpose(mVP);
}

/**
  \brief Sets an orthographic projection of a rectangle (y from top to bottom).
  \param left       Left edge.
  \param right      Right edge.
  \param top        Top edge.
  \param bottom     Bottom edge.
  \param nearPlane  The near plane distance.
  \param farPlane   The far plane distance.
*/
// 0x82EE8F18
#line 97
void ViewCamera::SetOrthoMatrix(float left, float right, float top, float bottom, float nearPlane, float farPlane)
{
    XCORE_ASSERT(!mLocked);
    D3DXMatrixOrthoOffCenterLH(reinterpret_cast<D3DXMATRIX *>(&mP), left, right, bottom, top, nearPlane, farPlane);
    mTP = rw::math::vpu::Transpose(mP);
    mVP = mV * mP;
    mTVP = rw::math::vpu::Transpose(mVP);
}

/**
  \brief Sets an orthographic projection of the screen in pixels.
  \param nearPlane  The near plane distance.
  \param farPlane   The far plane distance.
*/
// 0x82EFB990
void ViewCamera::SetOrthoMatrixScreenSpace(float nearPlane, float farPlane)
{
    SetOrthoMatrix(0.0f, (float)GfxMan->GetScreenWidth(), 0.0f, (float)GfxMan->GetScreenHeight(), nearPlane, farPlane);
}

/**
  \brief The cameras and the default device parameters (widescreen, high definition).
*/
// 0x82EFBA10
ViewMan::ViewMan()
    : mDeviceParameters(renderengine::Device::Parameters::DISPLAYTYPE_DEFAULT)
{
    mIsWidescreen = true;
    mIsHighDef = true;
}

// 0x82EE90D0
ViewMan::~ViewMan()
{
}

/**
  \brief Sets up the cameras: the orthographic unit square, screen (with depth 0 to 10000 or 0 to 1) and
         identity cameras (the first three locked), a debug perspective camera that the game viewport cameras
         copy, and the Apt cameras (copies of the screen camera). The screen camera is current.
*/
// 0x82F0D898
void ViewMan::Init()
{
    rw::math::vpu::Matrix44 identity;
    identity.SetIdentity();

    static const rw::math::vpu::Vector4 zero(0.0f, 0.0f, 0.0f, 1.0f);
    static const rw::math::vpu::Vector4 eye(0.0f, 0.0f, -40.0f, 1.0f);
    static const rw::math::vpu::Vector4 up(0.0f, 1.0f, 0.0f, 1.0f);

    mCameras[CAMERAIDX_DEBUGIDENTITY].SetType(CAMERA_TYPE_ORTHO);
    mCameras[CAMERAIDX_DEBUGIDENTITY].SetViewMatrix(identity);
    mCameras[CAMERAIDX_DEBUGIDENTITY].SetProjectionMatrix(identity);

    mCameras[CAMERAIDX_ORTHO_01].SetType(CAMERA_TYPE_ORTHO);
    mCameras[CAMERAIDX_ORTHO_01].SetViewMatrix(identity);
    mCameras[CAMERAIDX_ORTHO_01].SetOrthoMatrix01(0.0f, 10000.0f);

    mCameras[CAMERAIDX_ORTHO_SCREENSPACE].SetType(CAMERA_TYPE_ORTHO);
    mCameras[CAMERAIDX_ORTHO_SCREENSPACE].SetViewMatrix(identity);
    mCameras[CAMERAIDX_ORTHO_SCREENSPACE].SetOrthoMatrixScreenSpace(0.0f, 10000.0f);

    mCameras[CAMERAIDX_ORTHO_SCREENSPACE_01DEPTH].SetType(CAMERA_TYPE_ORTHO);
    mCameras[CAMERAIDX_ORTHO_SCREENSPACE_01DEPTH].SetViewMatrix(identity);
    mCameras[CAMERAIDX_ORTHO_SCREENSPACE_01DEPTH].SetOrthoMatrixScreenSpace(0.0f, 1.0f);

    mCameras[CAMERAIDX_DEBUGPERSP].SetType(CAMERA_TYPE_PERSP);
    mCameras[CAMERAIDX_DEBUGPERSP].SetLookAt(zero, eye, up);
    mCameras[CAMERAIDX_DEBUGPERSP].SetPerspectiveMatrixDegrees(60.0f, 1.0f, 10000.0f);

    mCameras[CAMERAIDX_GAMEVIEWPORT1] = mCameras[CAMERAIDX_GAMEVIEWPORT2] = mCameras[CAMERAIDX_DEBUGPERSP];
    mCameras[CAMERAIDX_APT_SCREENSCAMERA] = mCameras[CAMERAIDX_ORTHO_SCREENSPACE];
    mCameras[CAMERAIDX_APT_MOVIECAMERA] = mCameras[CAMERAIDX_ORTHO_SCREENSPACE];

    mCameras[CAMERAIDX_ORTHO_01].Lock();
    mCameras[CAMERAIDX_ORTHO_SCREENSPACE].Lock();
    mCameras[CAMERAIDX_ORTHO_SCREENSPACE_01DEPTH].Lock();

    SetCurrentCameraIndex(CAMERAIDX_ORTHO_SCREENSPACE);
}

// 0x82EE9338
void ViewMan::Purge()
{
}

// 0x82EE9340
void ViewMan::ResetView()
{
}

} // namespace Render
} // namespace Sk8

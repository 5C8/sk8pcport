// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::FECamera: the front end's scene camera, pushed to the camera manager as its front-end frame.
#include "fecamera.h"

#include "camera/cameramanager.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "sim/sim.h"

namespace Sk8 {
namespace FE {

// 0x83812230
FECamera::FECamera()
{
    mEnabled = false;
    Clear();
}

// 0x83812288
FECamera::~FECamera()
{
    mEnabled = false;
}

/**
  \brief Resets the view parameters: zero field of view, near plane, rotation and pitch, camera at the origin.
*/
// 0x838122B0
void FECamera::Clear()
{
    mFOV = 0.0f;
    mNearPlane = 0.0f;
    mRotation = 0.0f;
    mPitch = 0.0f;
    mPosition = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
}

/**
  \brief While the camera is enabled, builds its matrix (yaw, then pitch, then the position) and hands the
         frame to the camera manager as the front-end camera.
*/
// 0x83812360
void FECamera::UpdateCameraPosition()
{
    if (mEnabled)
    {
        Sk8::Camera::CameraFrame frame;

        rw::math::vpu::Matrix44Affine fecam;
        fecam.SetIdentity();
        fecam = rw::math::vpu::RotateAroundYAxis(fecam, mRotation);
        fecam = rw::math::vpu::RotateAroundXAxis(fecam, mPitch);
        fecam = rw::math::vpu::Matrix44AffineTranslate(fecam, mPosition);

        frame.SetMatrix(fecam);
        frame.SetNearPlane(mNearPlane);
        frame.SetFOV(mFOV);

        Sk8::Camera::CameraManager &cameraMan = TheSimulation::Get().GetCameraManager();
        cameraMan.SetFrontEndCameraFrame(frame);
    }
}

/**
  \brief Switches the camera manager to the front-end camera and enables this camera.
*/
// 0x83812468
void FECamera::Start()
{
    Sk8::Camera::CameraManager &cameraMan = TheSimulation::Get().GetCameraManager();
    cameraMan.StartFrontEnd();
    mEnabled = true;
}

/**
  \brief Disables this camera and ends the camera manager's front-end mode.
*/
// 0x838124B0
void FECamera::Quit()
{
    mEnabled = false;
    Sk8::Camera::CameraManager &cameraMan = TheSimulation::Get().GetCameraManager();
    cameraMan.EndFrontEnd();
}

} // namespace FE
} // namespace Sk8

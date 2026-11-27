// (c) Electronic Arts. All Rights Reserved.

/// \file
/// FECamera: the front end's scene camera (field of view, near plane, position, rotation and pitch).

#ifndef FE_CAC_FECAMERA_H
#define FE_CAC_FECAMERA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vector3_type_inline.h"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace FE {

/// A camera the front end places in its 3D scenes (Create-a-Character): it holds the view
/// parameters and pushes them to the game camera while enabled.
class FECamera
{
protected:
    float mFOV;
    float mNearPlane;
    float mRotation;
    float mPitch;
    bool mEnabled;
    rw::math::vpu::Vector3 mPosition;

public:
    FECamera();

    virtual ~FECamera();

    void Clear();

    void Start();

    void Quit();

    void UpdateCameraPosition();

    void SetFOV(float fov)
    {
        mFOV = fov;
    }

    void SetNearPlane(float np)
    {
        mNearPlane = np;
    }

    void SetPosition(rw::math::vpu::Vector3 cameraPosition)
    {
        mPosition = cameraPosition;
    }

    void SetRotation(float rotation)
    {
        mRotation = rotation;
    }

    void SetPitch(float pitch)
    {
        mPitch = pitch;
    }
};

} // namespace FE
} // namespace Sk8

#endif // FE_CAC_FECAMERA_H

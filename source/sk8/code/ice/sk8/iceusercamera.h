// (c) Electronic Arts. All Rights Reserved.

/// \file
/// User_ICECamera: the ICE camera of the game (the presentation's camera).

#ifndef ICE_SK8_ICEUSERCAMERA_H
#define ICE_SK8_ICEUSERCAMERA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicecamera.h"
#include "ice/sk8/iceuseranchor.h"

namespace ICE {

struct Matrix4;
struct Vector3;

} // namespace ICE

/// The game's implementation of the ICE camera: it works on the camera of the presentation (Presentation::mCameraPresentation):
/// SetCameraMatrix converts an ICE matrix to the game's axes and sets it, GetFieldOfView returns the ICE field of view
/// in 65536ths of a turn (degrees * 182.04), GetPosition and GetDirection read the camera matrix back as ICE vectors.
class User_ICECamera : public ICECamera
{
public:
    User_ICECamera(int viewID);

    User_ICECamera();

    virtual ~User_ICECamera();

    virtual void Reset();

    virtual void SetSimTimeMultiplier(float multiplier);

    virtual void SetFieldOfView(unsigned short fov);

    virtual unsigned short GetFieldOfView() const;

    virtual void SetCameraMatrix(const ICE::Matrix4 &worldCamera, float t);

    virtual const ICE::Vector3 *GetPosition() const;

    virtual const ICE::Vector3 *GetDirection() const;

    virtual void SetFadeColor(float r, float g, float b, float a);

    virtual void SetLetterBox(float f);

    virtual void SetDepthOfField(float f);

    virtual void SetFocalDistance(float f);

    virtual void SetDOFFalloff(float f);

    virtual void SetDOFMaxIntensity(float f);

    virtual void SetTargetDistance(float f);

private:
    void Init();
};

#endif // ICE_SK8_ICEUSERCAMERA_H

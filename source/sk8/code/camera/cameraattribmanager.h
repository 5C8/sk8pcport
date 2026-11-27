// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CameraAttribManager, owner of the camera attribute collections and the GameCameraParameters
/// read from them.

#ifndef CAMERA_CAMERAATTRIBMANAGER_H
#define CAMERA_CAMERAATTRIBMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "camera/controllers/game/gamecameraparameters.h"
#include "generated/attribsys/classes/camera.h"
#include "generated/attribsys/classes/camera_compass.h"
#include "generated/attribsys/classes/camera_grinddetector.h"
#include "generated/attribsys/classes/camera_lag_profile.h"
#include "generated/attribsys/classes/camera_positioner.h"
#include "generated/attribsys/classes/camera_shake.h"
#include "generated/attribsys/classes/camera_tracker.h"
#include "generated/attribsys/classes/rendering.h"
#include "interfaces/inotifiable.h"
#include "singletons/thepausemanager.h"

namespace Attrib {
namespace Types {

struct Matrix;

} // namespace Types
} // namespace Attrib

namespace Sk8 {
namespace Camera {

/// Opens the camera attribute collections (editor, dynamics, rig, trackers, lag profiles, shake, compass,
/// positioner, rendering), watches them for changes and copies their values into GameCameraParameters
/// on the next Update after a change.
class CameraAttribManager : public Sk8::IAttributeChangedNotifiable
{
    GameCameraParameters mParameters;
    Attrib::Gen::camera mAttribsEditor;
    Attrib::Gen::camera mAttribsDynamics;
    Attrib::Gen::camera_grinddetector mAttribsGrindDetector;
    Attrib::Gen::camera mAttribsRigConfig;
    Attrib::Gen::camera_shake mAttribsShake;
    Attrib::Gen::camera mAttribsSubjectTracker;
    Attrib::Gen::camera mAttribsRigDrives;
    Attrib::Gen::camera mAttribsRotation;
    Attrib::Gen::camera_lag_profile mAttribsPushLag;
    Attrib::Gen::camera_lag_profile mAttribsPumpLag;
    Attrib::Gen::camera_tracker mAttribsTrackerElevation;
    Attrib::Gen::camera_tracker mAttribsTrackerHeading;
    Attrib::Gen::camera_tracker mAttribsTrackerPan;
    Attrib::Gen::camera_tracker mAttribsTrackerTilt;
    Attrib::Gen::camera_compass mAttribsCameraCompass;
    Attrib::Gen::camera_positioner mAttribsCameraPositioner;
    Attrib::Gen::rendering mAttribsRenderingDefault;
    bool mChanged;

public:
    CameraAttribManager();

    virtual ~CameraAttribManager();

    const GameCameraParameters *GetGameCameraParameters() const
    {
        return &mParameters;
    }

    virtual void OnAttributeChangedNotify(unsigned __int64);

    void Update();

private:
    void Init();

    void Exit();

    void ReadAttribs();

    static rw::math::vpu::Matrix44 GetMatrix44FromAttrib(const Attrib::Types::Matrix &mtxIn);
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CAMERAATTRIBMANAGER_H

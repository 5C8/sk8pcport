// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CameraAttribManager: the camera attribute collections and the GameCameraParameters read from them.

#include "cameraattribmanager.h"

#include "main/skater_attribsys.h"
#include "physics/phystypes.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/print.h"

#include <string.h>

typedef SingletonHolder<Sk8::AttribSys, DynamicMemorySingletonTypeTraits<Sk8::AttribSys> > AttribSysSingleton;

// Collection keys (Attrib::StringToKey of the collection names).
#define CAMERA_EDITOR_KEY           0x844B635FFF81B46Aull   // "editor"
#define CAMERA_DYNAMICS_KEY         0x31734B9D0805149Bull   // "dynamics"
#define CAMERA_RIG_CONFIG_KEY       0xEF79FFF962A2CDA7ull   // "rig_config"
#define CAMERA_SUBJECT_TRACKER_KEY  0xE17CEE78AD9DE326ull   // "subject_tracker"
#define CAMERA_RIG_DRIVES_KEY       0xD2FA0BA9EC4466DAull   // "rig_drives"
#define CAMERA_ROTATION_KEY         0x42BC873EB2C53253ull   // "rotation"
#define CAMERA_PUSH_KEY             0x06110C5BD81CDF44ull   // "push"
#define CAMERA_PUMP_KEY             0x6CE7D771F9B45AB0ull   // "pump"
#define CAMERA_ELEVATION_KEY        0xA2CDDB169AC95646ull   // "elevation"
#define CAMERA_HEADING_KEY          0xA9AB94B7E6B62C22ull   // "heading"
#define CAMERA_PAN_KEY              0x5F2BD817E868A0FEull   // "pan"
#define CAMERA_TILT_KEY             0xD0C2E4C8C3C1D6F4ull   // "tilt"
#define CAMERA_DEFAULT_KEY          0xD7EDBD362D7D2152ull   // "default"

namespace Sk8 {
namespace Camera {

/**
  \brief Default-constructs the attribute instances, then opens the collections (Init).
*/
// 0x82997588
#line 22
CameraAttribManager::CameraAttribManager()
{
    Init();
}

// 0x82997878
#line 27
CameraAttribManager::~CameraAttribManager()
{
    Exit();
}

/**
  \brief Opens every camera attribute collection and registers for change notification on them.
*/
// 0x82982400
#line 32
void CameraAttribManager::Init()
{
    XCORE_PRINT("Camera", "sizeof(GameCameraParameters) = %d", sizeof(GameCameraParameters));
    mChanged = true;

    mAttribsEditor = Attrib::Gen::camera(CAMERA_EDITOR_KEY, 0);
    mAttribsDynamics = Attrib::Gen::camera(CAMERA_DYNAMICS_KEY, 0);
    mAttribsGrindDetector = Attrib::Gen::camera_grinddetector(CAMERA_DEFAULT_KEY, 0);
    mAttribsRigConfig = Attrib::Gen::camera(CAMERA_RIG_CONFIG_KEY, 0);
    mAttribsSubjectTracker = Attrib::Gen::camera(CAMERA_SUBJECT_TRACKER_KEY, 0);
    mAttribsShake = Attrib::Gen::camera_shake(CAMERA_DEFAULT_KEY, 0);
    mAttribsRigDrives = Attrib::Gen::camera(CAMERA_RIG_DRIVES_KEY, 0);
    mAttribsRotation = Attrib::Gen::camera(CAMERA_ROTATION_KEY, 0);
    mAttribsPushLag = Attrib::Gen::camera_lag_profile(CAMERA_PUSH_KEY, 0);
    mAttribsPumpLag = Attrib::Gen::camera_lag_profile(CAMERA_PUMP_KEY, 0);
    mAttribsTrackerElevation = Attrib::Gen::camera_tracker(CAMERA_ELEVATION_KEY, 0);
    mAttribsTrackerHeading = Attrib::Gen::camera_tracker(CAMERA_HEADING_KEY, 0);
    mAttribsTrackerPan = Attrib::Gen::camera_tracker(CAMERA_PAN_KEY, 0);
    mAttribsTrackerTilt = Attrib::Gen::camera_tracker(CAMERA_TILT_KEY, 0);
    mAttribsCameraCompass = Attrib::Gen::camera_compass(CAMERA_DEFAULT_KEY, 0);
    mAttribsCameraPositioner = Attrib::Gen::camera_positioner(CAMERA_DEFAULT_KEY, 0);
    mAttribsRenderingDefault = Attrib::Gen::rendering(CAMERA_DEFAULT_KEY, 0);

    // The rig drives collection is not watched (as in the binary).
    Sk8::AttribSys &attribSys = AttribSysSingleton::Get();
    attribSys.AddKeyNotification(CAMERA_EDITOR_KEY, this);
    attribSys.AddKeyNotification(CAMERA_DYNAMICS_KEY, this);
    attribSys.AddKeyNotification(CAMERA_DEFAULT_KEY, this);
    attribSys.AddKeyNotification(CAMERA_RIG_CONFIG_KEY, this);
    attribSys.AddKeyNotification(CAMERA_SUBJECT_TRACKER_KEY, this);
    attribSys.AddKeyNotification(CAMERA_DEFAULT_KEY, this);
    attribSys.AddKeyNotification(CAMERA_ROTATION_KEY, this);
    attribSys.AddKeyNotification(CAMERA_PUSH_KEY, this);
    attribSys.AddKeyNotification(CAMERA_PUMP_KEY, this);
    attribSys.AddKeyNotification(CAMERA_ELEVATION_KEY, this);
    attribSys.AddKeyNotification(CAMERA_HEADING_KEY, this);
    attribSys.AddKeyNotification(CAMERA_PAN_KEY, this);
    attribSys.AddKeyNotification(CAMERA_TILT_KEY, this);
    attribSys.AddKeyNotification(CAMERA_DEFAULT_KEY, this);
    attribSys.AddKeyNotification(CAMERA_DEFAULT_KEY, this);
    attribSys.AddKeyNotification(CAMERA_DEFAULT_KEY, this);
}

/**
  \brief Unregisters the change notifications Init registered.
*/
// 0x82982BD8
#line 83
void CameraAttribManager::Exit()
{
    Sk8::AttribSys &attribSys = AttribSysSingleton::Get();
    attribSys.RemoveKeyNotification(CAMERA_EDITOR_KEY, this);
    attribSys.RemoveKeyNotification(CAMERA_DYNAMICS_KEY, this);
    attribSys.RemoveKeyNotification(CAMERA_DEFAULT_KEY, this);
    attribSys.RemoveKeyNotification(CAMERA_RIG_CONFIG_KEY, this);
    attribSys.RemoveKeyNotification(CAMERA_SUBJECT_TRACKER_KEY, this);
    attribSys.RemoveKeyNotification(CAMERA_DEFAULT_KEY, this);
    attribSys.RemoveKeyNotification(CAMERA_ROTATION_KEY, this);
    attribSys.RemoveKeyNotification(CAMERA_PUSH_KEY, this);
    attribSys.RemoveKeyNotification(CAMERA_PUMP_KEY, this);
    attribSys.RemoveKeyNotification(CAMERA_ELEVATION_KEY, this);
    attribSys.RemoveKeyNotification(CAMERA_HEADING_KEY, this);
    attribSys.RemoveKeyNotification(CAMERA_PAN_KEY, this);
    attribSys.RemoveKeyNotification(CAMERA_TILT_KEY, this);
    attribSys.RemoveKeyNotification(CAMERA_DEFAULT_KEY, this);
    attribSys.RemoveKeyNotification(CAMERA_DEFAULT_KEY, this);
    attribSys.RemoveKeyNotification(CAMERA_DEFAULT_KEY, this);
}

/**
  \brief Rereads the parameters when an attribute changed since the last update.
*/
// 0x82997978
#line 105
void CameraAttribManager::Update()
{
    if (mChanged)
    {
        ReadAttribs();
    }
}

// 0x82962F68
#line 113
void CameraAttribManager::OnAttributeChangedNotify(unsigned __int64)
{
    mChanged = true;
}

/**
  \brief Copies the attribute values into the GameCameraParameters.
*/
// 0x82982EB8
#line 120
void CameraAttribManager::ReadAttribs()
{
    mParameters.mHeadingChangeResponseSpeed = mAttribsDynamics.HeadingChangeResponseSpeed();
    mParameters.mMirroringSpeed = mAttribsDynamics.MirroringSpeed();
    mParameters.mTurningCentredDeadzone = mAttribsDynamics.TurningCentredDeadzone();
    mParameters.mCollisionInterpolationDuration = mAttribsDynamics.CollisionInterpolationDuration();
    mParameters.mPumpingMinAcceleration = mAttribsDynamics.PumpingMinAcceleration();
    mParameters.mAvoidanceLookahead = mAttribsDynamics.AvoidanceLookahead();
    mParameters.mAvoidanceSmoothing = mAttribsDynamics.AvoidanceSmoothing();
    mParameters.mAvoidanceEaseOut = mAttribsDynamics.AvoidanceEaseOut();
    mParameters.mDutchInterpolationSpeed = mAttribsDynamics.DutchInterpolationSpeed();
    mParameters.mBlendFunction = mAttribsDynamics.BlendFunction();

    const float nearClipMin = mAttribsDynamics.NearClipMin();
    const float nearClipMax = mAttribsDynamics.NearClipMax();
    const float transitionTime = mAttribsDynamics.NearClipTransitionTime();



    XCORE_ASSERT(transitionTime > 0.f);
    mParameters.mNearClippingDistanceMin = nearClipMin;
    mParameters.mNearClippingDistanceMax = nearClipMax;
    // change of the near clipping distance per update
    mParameters.mNearClippingDistanceStep = (nearClipMax - nearClipMin) * (kUpdateTime / transitionTime);

    mParameters.mGrindMinLookaheadDistance = mAttribsGrindDetector.MinLookaheadDistance();
    mParameters.mGrindMaxLookaheadDistance = mAttribsGrindDetector.MaxLookaheadDistance();
    mParameters.mGrindLookaheadTime = mAttribsGrindDetector.LookaheadTime();
    mParameters.mGrindFrustumAngleHorizontal = mAttribsGrindDetector.FrustumAngleHorizontal();
    mParameters.mGrindFrustumAngleVertical = mAttribsGrindDetector.FrustumAngleVertical();
    mParameters.mGrindMaxRelativeAngle = mAttribsGrindDetector.MaxRelativeAngle();

    mParameters.mShakeGrindMagnitude = mAttribsShake.GrindMagnitude();
    mParameters.mShakeOneShotMagnitude = mAttribsShake.OneShotMagnitude();
    mParameters.mShakeOneShotMinVelocity = mAttribsShake.OneShotMinVelocity();
    mParameters.mShakeOneShotMaxVelocity = mAttribsShake.OneShotMaxVelocity();
    mParameters.mShakeOneShotFrequency = mAttribsShake.OneShotFrequency();
    mParameters.mShakeOneShotDecay = mAttribsShake.OneShotDecay();
    mParameters.mShakeAmplitudeCurve = GetMatrix44FromAttrib(mAttribsShake.AmplitudeCurve());
    mParameters.mShakeAmplitudeMin = mAttribsShake.AmplitudeMin();
    mParameters.mShakeAmplitudeMax = mAttribsShake.AmplitudeMax();
    mParameters.mShakeAmplitudeTopSkaterSpeed = mAttribsShake.AmplitudeTopSkaterSpeed();
    mParameters.mShakeFrequencyCurve = GetMatrix44FromAttrib(mAttribsShake.FrequencyCurve());
    mParameters.mShakeFrequencyMin = mAttribsShake.FrequencyMin();
    mParameters.mShakeFrequencyMax = mAttribsShake.FrequencyMax();
    mParameters.mShakeFrequencyTopSkaterSpeed = mAttribsShake.FrequencyTopSkaterSpeed();
    mParameters.mShakeDataFPS = mAttribsShake.DataFPS();
    mParameters.mShakeTranslationMultiplier = mAttribsShake.TranslationMultiplier();
    mParameters.mShakeRotationMultiplier = mAttribsShake.RotationMultiplier();
    mParameters.mShakeDutchMultiplier = mAttribsShake.DutchMultiplier();

    mParameters.mRigYOffset = mAttribsRigConfig.YOffset();

    mParameters.mHeadingSpeedClamp = mAttribsTrackerHeading.SpeedClamp();
    mParameters.mHeadingAccelerationClampMin = mAttribsTrackerHeading.AccelerationClampMin();
    mParameters.mHeadingAccelerationClampMax = mAttribsTrackerHeading.AccelerationClampMax();
    mParameters.mHeadingDeltaUmbra = mAttribsTrackerHeading.DeltaUmbra();
    mParameters.mHeadingDeltaPenumbra = mAttribsTrackerHeading.DeltaPenumbra();

    mParameters.mElevationSpeedClamp = mAttribsTrackerElevation.SpeedClamp();
    mParameters.mElevationAccelerationClampMin = mAttribsTrackerElevation.AccelerationClampMin();
    mParameters.mElevationAccelerationClampMax = mAttribsTrackerElevation.AccelerationClampMax();
    mParameters.mElevationDeltaUmbra = mAttribsTrackerElevation.DeltaUmbra();
    mParameters.mElevationDeltaPenumbra = mAttribsTrackerElevation.DeltaPenumbra();

    mParameters.mTrackerSubjectAccelerationForMaxSmoothing = mAttribsSubjectTracker.SubjectTrackerAccelerationForMaxSmoothing();
    mParameters.mTrackerSubjectSmoothingDuration = mAttribsSubjectTracker.SubjectTrackerSmoothingDuration();
    mParameters.mTrackerSubjectMaxSpeed = mAttribsSubjectTracker.SubjectTrackerMaxSpeed();
    mParameters.mTrackerSubjectMaxAcceleration = mAttribsSubjectTracker.SubjectTrackerMaxAcceleration();

    mParameters.mPushLagDuration = mAttribsPushLag.Duration();
    mParameters.mPushLagMaxSmoothing = mAttribsPushLag.MaxSmoothing();
    mParameters.mPushLagCurve = mAttribsPushLag.Curve();

    mParameters.mPumpLagDuration = mAttribsPumpLag.Duration();
    mParameters.mPumpLagMaxSmoothing = mAttribsPumpLag.MaxSmoothing();
    mParameters.mPumpLagCurve = mAttribsPumpLag.Curve();

    mParameters.mPanUmbra = mAttribsRotation.PanUmbra();
    mParameters.mPanPenumbra = mAttribsRotation.PanPenumbra();
    mParameters.mPanSmoothingCurve = mAttribsRotation.PanSmoothingCurve();
    mParameters.mPanMinSmoothing = mAttribsRotation.PanMinSmoothing();

    mParameters.mTiltSpeedClamp = mAttribsTrackerTilt.SpeedClamp();
    mParameters.mTiltAccelerationClampMin = mAttribsTrackerTilt.AccelerationClampMin();
    mParameters.mTiltAccelerationClampMax = mAttribsTrackerTilt.AccelerationClampMax();
    mParameters.mTiltDeltaUmbra = mAttribsTrackerTilt.DeltaUmbra();
    mParameters.mTiltDeltaPenumbra = mAttribsTrackerTilt.DeltaPenumbra();
    mParameters.mTiltSmoothingMin = mAttribsTrackerTilt.SmoothingMin();
    mParameters.mTiltSmoothingMax = mAttribsTrackerTilt.SmoothingMax();

    mParameters.mPanSpeedClamp = mAttribsTrackerPan.SpeedClamp();
    mParameters.mPanAccelerationClampMin = mAttribsTrackerPan.AccelerationClampMin();
    mParameters.mPanAccelerationClampMax = mAttribsTrackerPan.AccelerationClampMax();
    mParameters.mPanDeltaUmbra = mAttribsTrackerPan.DeltaUmbra();
    mParameters.mPanDeltaPenumbra = mAttribsTrackerPan.DeltaPenumbra();
    mParameters.mPanSmoothingMin = mAttribsTrackerPan.SmoothingMin();
    mParameters.mPanSmoothingMax = mAttribsTrackerPan.SmoothingMax();

    mParameters.mCompassTimeBeforeAutoLineup = mAttribsCameraCompass.TimeBeforeAutoLineup();
    mParameters.mCompassAutoLineupSpeed = mAttribsCameraCompass.AutoLineupSpeed();
    mParameters.mCompassMinDeadzoneSpeed = mAttribsCameraCompass.MinDeadzoneSpeed();
    mParameters.mCompassMaxDeadzoneSpeed = mAttribsCameraCompass.MaxDeadzoneSpeed();
    mParameters.mCompassMaxDeadzoneSize = mAttribsCameraCompass.MaxDeadzoneSize();
    mParameters.mCompassDeadzoneSizeSmoothing = mAttribsCameraCompass.DeadzoneSizeSmoothing();

    mParameters.mPositionerDistanceSmoothing = mAttribsCameraPositioner.DistanceSmoothing();
    mParameters.mPositionerMinDistance = mAttribsCameraPositioner.MinDistance();
    mParameters.mPositionerMinDistanceDuringWipeout = mAttribsCameraPositioner.MinDistanceDuringWipeout();

    mChanged = false;
}

/**
  \brief Converts an attribute matrix (16 floats, row by row) to a Matrix44.
  \param mtxIn  The attribute matrix.
  \return       The same matrix as a Matrix44.
*/
// 0x829726E0
#line 246
rw::math::vpu::Matrix44 CameraAttribManager::GetMatrix44FromAttrib(const Attrib::Types::Matrix &mtxIn)
{
    return rw::math::vpu::Matrix44(mtxIn.m[0], mtxIn.m[1], mtxIn.m[2], mtxIn.m[3],
                                   mtxIn.m[4], mtxIn.m[5], mtxIn.m[6], mtxIn.m[7],
                                   mtxIn.m[8], mtxIn.m[9], mtxIn.m[10], mtxIn.m[11],
                                   mtxIn.m[12], mtxIn.m[13], mtxIn.m[14], mtxIn.m[15]);
}

} // namespace Camera
} // namespace Sk8

// No PDB source line; formerly in the generator's copy of the unit file (camera_lib.cpp).
namespace Sk8 {
namespace Camera {

// Camera tuning values (.data 0x8445E704..0x8445E738); no code in the binary reads them.
float kNearClippingDist = 0.1f;
float kBlendHeightMinSpeedSqr = 1.3f;
float kHeadingUmbra = 15.0f;
float kHeadingPenumbra = 30.0f;

} // namespace Camera
} // namespace Sk8

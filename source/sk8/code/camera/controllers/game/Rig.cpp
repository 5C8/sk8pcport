// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Rig: the game camera's rig, which follows the skater with heading, elevation, subject and
/// stance trackers and drives the logical camera positioner (collision avoidance, shot choice).

#include "rig.h"

#include "breadcrumbmanager.h"
#include "gamecameraparameters.h"
#include "LogicalCameraPositioner.h"
#include "pathevaluator.h"
#include "debug/debugoverlay.h"
#include "debug/pathtracer.h"
#include "entity/actor.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "physics/physicsisland.h"
#include "physics/physicsworld.h"
#include "render/renderman.h"
#include "render/scenegraph.h"
#include "rw/collision/volumelinequery.h"
#include "rw/math/vpu/detail/matrix33_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"
#include "scaffold/core/math/euler.h"
#include "sim/sim.h"

#include <xboxmath.h>

// Rig.cpp is compiled in the camera_lib bulk build after CameraManager.cpp, whose static console
// variables kbEnableMultithreadedCamera (debug drawing only when the camera runs on the main thread)
// and kbShowDebugInfo it uses.

SK8_MOD_highcam(namespace Mods { namespace HighCam { bool ElevationCorrection(const Sk8::Camera::Rig *rig, const Sk8::Camera::LogicalCameraPositioner *positioner, float armLength, float &arm, float &bias); } })  // MOD(highcam) HC15
namespace Sk8 {
namespace Camera {

float gInitialisationTime = 0.100000001f;
float gCollisionAvoidanceOffTime = 2.0f;
float kPushMinDist = 2.5f;
float kPushMaxDist = 3.0f;

} // namespace Camera
} // namespace Sk8

static cVarBoolRef kbHeavyweightHardCutForAllCameras("Camera", "kbHeavyweightHardCutForAllCameras", "Do heavyweight hard cut checking for all cameras", false, NULL);
static cVarBoolRef kbAvoidanceElevationEnabled("Camera_Avoidance", "kbAvoidanceElevationEnabled", "Avoidance elevation enabled", false, NULL);
static cVarBoolRef kbInterleaveAvoidance("Camera_Avoidance", "kbInterleaveAvoidance", "Interleave avoidance", true, NULL);
static cVarBoolRef kbEnableCollisionAvoidance("Camera_Avoidance", "kbEnableCollisionAvoidance", "Enable collision avoidance", true, NULL);
static cVarBoolRef kbShotChoiceDebug("Camera_Debug", "kbShotChoiceDebug", "Show shot choice debug", false, NULL);
static cVarBoolRef kbShowTrackerDebug("Camera_Debug", "kbShowTrackerDebug", "Show tracker debug", false, NULL);
static cVarBoolRef kbShowAvoidancePosition("Camera_Debug", "kbShowAvoidancePosition", "Show position (avoidance)", false, NULL);
static cVarBoolRef kbShowIntendedPosition("Camera_Debug", "kbShowIntendedPosition", "Show position (intended)", false, NULL);
static cVarBoolRef kbShowShotHeading("Camera_Debug", "kbShowShotHeading", "Show shot heading", false, NULL);
static cVarBoolRef kbShowTrajectoryInfo("Camera_Debug", "kbShowTrajectoryInfo", "Show trajectory info", false, NULL);
static cVarBoolRef kbShowAvoidanceDebug("Camera_Debug", "kbShowAvoidanceDebug", "Show avoidance debug", false, NULL);
static cVarBoolRef kbShowAvoidanceMeter("Camera_Debug", "kbShowAvoidanceMeter", "Show avoidance meter", false, NULL);
static cVarBoolRef kbShowCameraPathActual("Camera_Debug", "kbShowCameraPathActual", "Show camera path", false, NULL);
static cVarBoolRef kbHeadingAccClamp("Camera_Dynamics", "kbHeadingAccClamp", "Heading acceleration clamping", true, NULL);
static cVarBoolRef kbHeadingSpeedClamp("Camera_Dynamics", "kbHeadingSpeedClamp", "Heading speed clamping", true, NULL);
static cVarBoolRef kbHeadingSmoothing("Camera_Dynamics", "kbHeadingSmoothing", "Heading smoothing", true, NULL);
static cVarBoolRef kbElevationAccClamp("Camera_Dynamics", "kbElevationAccClamp", "Elevation acceleration clamping", true, NULL);
static cVarBoolRef kbElevationSpeedClamp("Camera_Dynamics", "kbElevationSpeedClamp", "Elevation speed clamping", true, NULL);
static cVarBoolRef kbElevationSmoothing("Camera_Dynamics", "kbElevationSmoothing", "Elevation smoothing", true, NULL);
static cVarBoolRef kbPitchAccClamp("Camera_Dynamics", "kbPitchAccClamp", "Pitch acceleration clamping", true, NULL);
static cVarBoolRef kbPitchSpeedClamp("Camera_Dynamics", "kbPitchSpeedClamp", "Pitch speed clamping", false, NULL);
static cVarBoolRef kbPitchSmoothing("Camera_Dynamics", "kbPitchSmoothing", "Pitch smoothing", true, NULL);
static cVarBoolRef kbYawAccClamp("Camera_Dynamics", "kbYawAccClamp", "Yaw acceleration clamping", true, NULL);
static cVarBoolRef kbYawSpeedClamp("Camera_Dynamics", "kbYawSpeedClamp", "Yaw speed clamping", false, NULL);
static cVarBoolRef kbYawSmoothing("Camera_Dynamics", "kbYawSmoothing", "Yaw smoothing", true, NULL);
static cVarFloatRef kInsignificantSpeed("Camera_Dynamics_Settings", "kInsignificantSpeed", "Insignificant speed", 0.15f, 0.0, 0.5, NULL);

namespace Sk8 {
namespace Camera {

/// The update time the rig's perceptual trackers are created with (one 60 Hz frame).
#define RIG_TRACKER_UPDATE_TIME (1.0f / 60.0f)

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

/**
  \brief Creates the rig: its logical camera positioner, breadcrumbs, path evaluators, trackers and
         the debug path tracer (added to the scene graph), then resets it.
  \param parameters      The game camera's tuning.
  \param avoidanceType   How the rig avoids collisions; the positioner avoids any but none.
  \param buffer          Octree line query buffer the positioner's arm tests use.
  \param lineQuery       Line query the positioner's arm tests use.
*/
// 0x829A2050
Rig::Rig(const GameCameraParameters *parameters, Rig::AvoidanceType avoidanceType, Sk8::Physics::OctreeLineQueryBuffer &buffer, rw::collision::VolumeLineQuery *lineQuery)
    : mOctreeLineQueryBuffer(buffer)
{
    mLineQuery = lineQuery;
    mParameters = parameters;
    mLogicalCameraPositioner = new (kMemCategory_Camera, "LogicalCameraPositioner", EA::Allocator::MEM_PERM) LogicalCameraPositioner(mParameters, buffer, lineQuery, avoidanceType != eAvoidanceType_None);
    mBreadcrumbManager = new (kMemCategory_Camera, "BreadcrumbManager", EA::Allocator::MEM_PERM) BreadcrumbManager(2);
    mCamPlayerData = new (kMemCategory_Camera, "CamPlayerData", EA::Allocator::MEM_PERM) CamPlayerData;
    mPathEvaluatorDesired = new (kMemCategory_Camera, "PathEvaluator", EA::Allocator::MEM_PERM) PathEvaluator();
    mPathEvaluatorTuckIn = new (kMemCategory_Camera, "PathEvaluator", EA::Allocator::MEM_PERM) PathEvaluator();
    mTrackerHeading = new (kMemCategory_Camera, "AI::AnglePerceptualTracker", EA::Allocator::MEM_PERM) Sk8::AI::PerceptualTracker<Math::Angle,Math::Angle,float,float>(RIG_TRACKER_UPDATE_TIME, Math::Angle(), 0.0f);
    mTrackerElevation = new (kMemCategory_Camera, "AI::AnglePerceptualTracker", EA::Allocator::MEM_PERM) Sk8::AI::PerceptualTracker<Math::Angle,Math::Angle,float,float>(RIG_TRACKER_UPDATE_TIME, Math::Angle(), 0.0f);
    mTrackerPitch = new (kMemCategory_Camera, "AI::AnglePerceptualTracker", EA::Allocator::MEM_PERM) Sk8::AI::PerceptualTracker<Math::Angle,Math::Angle,float,float>(RIG_TRACKER_UPDATE_TIME, Math::Angle(), 0.0f);
    mTrackerYaw = new (kMemCategory_Camera, "AI::AnglePerceptualTracker", EA::Allocator::MEM_PERM) Sk8::AI::PerceptualTracker<Math::Angle,Math::Angle,float,float>(RIG_TRACKER_UPDATE_TIME, Math::Angle(), 0.0f);
    mTrackerSubject = new (kMemCategory_Camera, "AI::Vector3PerceptualTracker", EA::Allocator::MEM_PERM) Sk8::AI::PerceptualTracker<rw::math::vpu::Vector3,const rw::math::vpu::Vector3 &,rw::math::vpu::Vector3,const rw::math::vpu::Vector3 &>(RIG_TRACKER_UPDATE_TIME, rw::math::vpu::GetVector3_Zero(), rw::math::vpu::GetVector3_Zero());
    // The stance offset tracker is a float tracker, allocated under the angle trackers' name.
    mTrackerStanceOffset = new (kMemCategory_Camera, "AI::AnglePerceptualTracker", EA::Allocator::MEM_PERM) Sk8::AI::PerceptualTracker<float,float,float,float>(RIG_TRACKER_UPDATE_TIME, 0.0f, 0.0f);
    mPathTracerActual = new (kMemCategory_Camera, "Debug::PathTracer", EA::Allocator::MEM_PERM) Sk8::Debug::PathTracer(240);
    Sk8::Render::RenderMan::Get()->TemporaryGetSceneGraph().Add(mPathTracerActual);
    mAvoidanceType = avoidanceType;
    Reset();
}

/**
  \brief Takes the path tracer out of the scene graph and frees what the constructor allocated
         (the heading and elevation trackers are not freed).
*/
// 0x829A4CC0
Rig::~Rig()
{
    Sk8::Render::RenderMan::Get()->TemporaryGetSceneGraph().Remove(mPathTracerActual);
    delete mPathTracerActual;
    delete mLogicalCameraPositioner;
    delete mBreadcrumbManager;
    delete mCamPlayerData;
    delete mPathEvaluatorDesired;
    delete mPathEvaluatorTuckIn;
    delete mTrackerPitch;
    delete mTrackerYaw;
    delete mTrackerSubject;
    delete mTrackerStanceOffset;
}

/**
  \brief Puts the rig back in its initial state: identity subject, heading PI (behind the
         skater), unit arm, no avoidance, trackers on the requested heading and elevation.
*/
// 0x8298FA28
void Rig::Reset()
{
    mSubjectVelocity = rw::math::vpu::GetVector3_Zero();
    mSubjectAngularVelocity = rw::math::vpu::GetVector3_Zero();
    mSubjectAcceleration = rw::math::vpu::GetVector3_Zero();
    mLastCameraPos = rw::math::vpu::GetVector3_Zero();
    mLastDesiredCameraPos = rw::math::vpu::GetVector3_Zero();
    mSubjectDummyMtx = rw::math::vpu::GetMatrix44Affine_Identity();
    mSubjectMatrix = mSubjectDummyMtx;
    mPreviousShotQuat = rw::math::vpu::Quaternion(rw::math::vpu::GetVector4_Zero());
    mTargetQuat = rw::math::vpu::Quaternion(rw::math::vpu::GetVector4_Zero());
    mHumanizedMtx = rw::math::vpu::GetMatrix33_Identity();
    mSubjectAccelerationScalar = 0.0f;
    mPhysOut = NULL;
    mSubjectAccelerationScalarLast = 0.0f;
    mCollisionInterpolationTime = 5.0f;
    mInitialisationTime = 2.0f;
    mIsInterpolating = false;
    mSubjectMatrixSet = false;
    mCompassNorthHeading = Math::Angle(0.0f);
    mBlendFromHeight = 0.0f;
    mBlendToHeight = 0.0f;
    mBlendToHeightDuration = 0.0f;
    mBlendToHeightElapsed = 0.0f;
    mRequestedHeight = 0.0f;
    mCollisionAvoidanceOffTime = 0.0f;
    mCollisionEnabled = true;
    mFollowSubjectInAir = false;
    mUpdateTrackersInstantly = true;
    mHeadingMirroringMultiplier = 1.0f;
    mFramingMirroringMultiplier = 1.0f;
    mReferenceHeight = 1000.0f;
    mInterpolatedHeight = 0.0f;
    mPushTime = 0.0f;
    mPumpTime = 0.0f;
    mReferenceHeightAtLaunch = rw::math::fpu::MAX_FLOAT;
    mRequestedHeading = Math::Angle(rw::math::fpu::PI);
    mPreAvoidanceHeading = mRequestedHeading;
    mCollisionHint = FULL_COLLISION;
    mDistance = 1.0f;
    mArmLength = 1.0f;
    mArmExtension = 0.0f;
    mRequestedElevation = Math::Angle(0.0f);
    mElevation = Math::Angle(0.0f);
    mPreAvoidanceElevation = Math::Angle(0.0f);
    mHeadingSpeed = 1.0f;
    mElevationSpeed = 1.0f;
    mPanSmoothing = 0.0f;
    mTiltSmoothing = 0.0f;
    mSubjectTrackerSmoothingTimer = 0.0f;
    mRoll = 0.0f;
    mAvoidanceAmount = 0.0f;
    mAvoidanceHeading = Math::Angle(0.0f);
    mAvoidanceElevation = Math::Angle(0.0f);
    mAvoidanceStrategy = AS_NONE;
    mVelocityCompassNorth = Math::Angle(0.0f);
    mSubjectStateTimer = 0.0f;
    mSubjectState = SS_ONGROUND;
    mSubjectStatePrevious = SS_ONGROUND;
    mUpdateCounter = 0;
    mCurrentPushIsValid = false;
    mIncline = Math::Angle(0.0f);
    mRequestedStanceOffset = 0.0f;
    mAvoidanceOverride = false;
    mUseAvoidanceElevation = false;
    mFakie = false;
    mIsCrouching = false;
    mBreadcrumbManager->SetMinimumDistance(1.0f);
    UpdateHeadingTrackerInstant();
    UpdateElevationTrackerInstant();
    mPathTracerActual->SetMinShotDistance(0.1f);
    mPathTracerActual->SetColorClampVel(12.0f);
    mPathTracerActual->SetColorSlow(xcore::tRGBA(1.0f, 0.5f, 0.0f, 1.0f));
    mPathTracerActual->SetColorFast(xcore::tRGBA(1.0f, 0.5f, 0.0f, 1.0f));
}

/**
  \brief Sets the physics output the rig reads the subject's state from.
  \param physOut  The skater's physics output.
*/
// 0x82969898
void Rig::SetPhysOut(const Sk8::Physics::PhysOut *physOut)
{
    mPhysOut = physOut;
}

/**
  \brief The offset of the rig's anchor from the subject matrix: the skeleton root's up axis
         scaled by the rig's height offset.
  \return The offset.
*/
// 0x8298FDB0
rw::math::vpu::Vector3 Rig::GetSubjectMatrixOffset() const
{
    return mPhysOut->GetSkeleton()->GetSkeletonRootMatrix().GetY() * GetYOffset();
}

/**
  \brief Sets the subject matrix; unless the skater is wiping out its position is raised along
         the skeleton root's up axis by the rig's height offset.
  \param mtx  The subject's (skater's) matrix.
*/
// 0x8298FE20: the asserts report lines 209 to 211.
void Rig::SetSubjectMatrix(const rw::math::vpu::Matrix44Affine &mtx)
{
#line 209
    XCORE_ASSERT_MSG(!Math::IsNaN(mtx.GetW().GetX()), "Float is NaN\n");
    XCORE_ASSERT_MSG(!Math::IsNaN(mtx.GetW().GetY()), "Float is NaN\n");
    XCORE_ASSERT_MSG(!Math::IsNaN(mtx.GetW().GetZ()), "Float is NaN\n");
    mSubjectMatrix = mtx;
    if (!mPhysOut->GetState()->GetIsWipingOut())
    {
        mSubjectMatrix.SetW(mtx.GetW() + mPhysOut->GetSkeleton()->GetSkeletonRootMatrix().GetY() * GetYOffset());
    }
    if (!mSubjectMatrixSet)
    {
        mSubjectMatrixSet = true;
    }
}


/**
  \brief Sets the subject's velocity; the change from the last one is its acceleration.
  \param velocity  The subject's velocity.
*/
// 0x829698A8
void Rig::SetSubjectVelocity(const rw::math::vpu::Vector3 &velocity)
{
    mSubjectAcceleration = velocity - mSubjectVelocity;
    mSubjectVelocity = velocity;
}

/**
  \brief Sets the subject's angular velocity.
  \param velocity  The subject's angular velocity.
*/
// 0x829698D8
void Rig::SetSubjectAngularVelocity(const rw::math::vpu::Vector3 &velocity)
{
    mSubjectAngularVelocity = velocity;
}

/**
  \brief Jumps the rig to the subject: the trackers and the positioner's anchor and distance are
         set to their targets, and the initialisation and avoidance-off timers restart.
*/
// 0x82990000
void Rig::Teleport()
{
    mUseAvoidanceElevation = false;
    UpdateHeadingTrackerInstant();
    UpdateElevationTrackerInstant();
    UpdateSubjectTrackerInstant();
    mReferenceHeight = mSubjectMatrix.GetW().GetY();
    mLogicalCameraPositioner->SetAnchorMatrix(mSubjectMatrix);
    mLogicalCameraPositioner->Teleport();
    mUpdateTrackersInstantly = true;
    mInitialisationTime = gInitialisationTime;
    mCollisionAvoidanceOffTime = gCollisionAvoidanceOffTime;
    mBlendToHeightDuration = 0.0f;
}

/**
  \brief The subject matrix.
  \return The subject matrix.
*/
// 0x829698F0
rw::math::vpu::Matrix44Affine Rig::GetSubjectMatrix()
{
    return mSubjectMatrix;
}

/**
  \brief The requested heading.
  \param avoidCollision  Unused.
  \return The requested heading.
*/
// 0x82969930
Math::Angle Rig::GetRequestedHeading(bool avoidCollision)
{
    return mRequestedHeading;
}

/**
  \brief Shows the heading, elevation, pitch and yaw trackers on screen (kbShowTrackerDebug).
*/
// 0x8299B020
void Rig::ShowTrackerDebug()
{
    if (kbShowTrackerDebug)
    {
        ShowAngularTrackerDebug("Heading", 400, 300, mTrackerHeading);
        ShowAngularTrackerDebug("Elevation", 400, 500, mTrackerElevation);
        ShowAngularTrackerDebug("Pitch", 400, 50, mTrackerPitch);
        ShowAngularTrackerDebug("Yaw", 700, 50, mTrackerYaw);
    }
}

/**
  \brief Prints an angle tracker's state in degrees: position and target, difference against
         umbra and penumbra, acceleration and velocity against their clamps (purple when
         clamped), smoothing and its range.
  \param name     Title line.
  \param x        Screen x of the text.
  \param y        Screen y above the first line (each line is 20 pixels lower).
  \param tracker  The tracker.
*/
// 0x82990178
void Rig::ShowAngularTrackerDebug(const char *name, int x, int y, const Sk8::AI::PerceptualTracker<Math::Angle,Math::Angle,float,float> *tracker)
{
    xcore::tRGBA clampedColour = xcore::tRGBA::kOrange;
    xcore::tRGBA unclampedColour = xcore::tRGBA::kPurple;
    const float position = tracker->GetValue();
    const float target = tracker->GetTarget();
    const float accelerationClamp = rw::math::fpu::RadToDeg(tracker->GetAccelerationClamp());
    const float speedClamp = rw::math::fpu::RadToDeg(tracker->GetSpeedClamp());
    const float acceleration = rw::math::fpu::RadToDeg(tracker->GetAcceleration());
    const float velocity = rw::math::fpu::RadToDeg(tracker->GetVelocity());
    const float difference = (tracker->GetValue() - tracker->GetTarget()).Degrees();
    const float umbra = rw::math::fpu::RadToDeg(tracker->GetUmbra());
    const float penumbra = rw::math::fpu::RadToDeg(tracker->GetPenumbra());
    const bool accelerationClamped = rw::math::fpu::Abs(acceleration) >= accelerationClamp;
    const bool velocityClamped = rw::math::fpu::Abs(velocity) >= speedClamp;
    const xcore::tRGBA rgba1 = accelerationClamped ? unclampedColour : clampedColour;
    const xcore::tRGBA rgba2 = velocityClamped ? unclampedColour : clampedColour;
    const float smoothing = tracker->GetSmoothing();
    const float smoothingMin = tracker->GetSmoothingMin();
    const float smoothingMax = tracker->GetSmoothingMax();
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

    if (!kbEnableMultithreadedCamera)
    {
        overlay.DrawText2D(x, y += 20, xcore::tRGBA::kOrange, false, name);
    }
    if (!kbEnableMultithreadedCamera)
    {
        overlay.DrawText2D(x, y += 20, xcore::tRGBA::kOrange, false, "pos = %0.2f tgt = %0.2f", position, target);
    }
    if (!kbEnableMultithreadedCamera)
    {
        overlay.DrawText2D(x, y += 20, xcore::tRGBA::kOrange, false, "dif = %0.2f u = %0.2f p = %0.2f", difference, umbra, penumbra);
    }
    if (!kbEnableMultithreadedCamera)
    {
        overlay.DrawText2D(x, y += 20, rgba1, false, "acc = %0.2f max = %0.2f", acceleration, accelerationClamp);
    }
    if (!kbEnableMultithreadedCamera)
    {
        overlay.DrawText2D(x, y += 20, rgba2, false, "vel = %0.2f max = %0.2f", velocity, speedClamp);
    }
    if (!kbEnableMultithreadedCamera)
    {
        overlay.DrawText2D(x, y += 20, xcore::tRGBA::kOrange, false, "smo = %0.2f (%0.2f..%0.2f)", smoothing, smoothingMin, smoothingMax);
    }
}

/**
  \brief Updates the rig for one frame: trackers (except in the editor, where they jump to their
         targets), collision avoidance, reference height, subject dummy, then the positioner.
  \param actor                   The subject (skater).
  \param dT                      The time step.
  \param editor                  True in the shot editor: no tracking, no avoidance.
  \param retryWhilstPositioning  Passed to the positioner.
*/
// 0x829AD520
void Rig::DoUpdate(const Sk8::Actor *actor, const float dT, const bool editor, const bool retryWhilstPositioning)
{
    ++mUpdateCounter;
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

    if (kbShowTrajectoryInfo)
    {
        if (!kbEnableMultithreadedCamera)
        {
            overlay.DrawSphere(mPhysOut->GetAir()->GetTrajStartPosition(), 0.1f, xcore::tRGBA::kGreen, xcore::tRGBA::kGreen, 1);
        }
        if (!kbEnableMultithreadedCamera)
        {
            overlay.DrawSphere(mPhysOut->GetAir()->GetTrajApex(), 0.1f, xcore::tRGBA::kOrange, xcore::tRGBA::kOrange, 1);
        }
        if (!kbEnableMultithreadedCamera)
        {
            overlay.DrawSphere(mPhysOut->GetAir()->GetTrajCollPosition(), 0.1f, xcore::tRGBA::kRed, xcore::tRGBA::kRed, 1);
        }
    }

    if (mInitialisationTime > 0.0f)
    {
        mInitialisationTime -= dT;
    }
    if (mCollisionAvoidanceOffTime > 0.0f)
    {
        mCollisionAvoidanceOffTime -= dT;
    }

    if (editor)
    {
        UpdateHeadingTrackerInstant();
        UpdateElevationTrackerInstant();
    }
    else
    {
        UpdateStanceOffsetTracker(dT);
        UpdateSubjectState(dT);
        UpdateCollisionAvoidance(dT);
        UpdateReferenceHeight(dT);
        UpdateInterpolatedHeading(dT);
        UpdateInterpolatedElevation(dT);
    }

    UpdateSubjectAccelerationScalar();
    UpdateSubjectDummy(dT);

    if (mCollisionInterpolationTime > 0.0f)
    {
        mCollisionInterpolationTime -= dT;
    }
    if (mCollisionInterpolationTime < 0.0f)
    {
        mCollisionInterpolationTime = 0.0f;
    }
    if (mLogicalCameraPositioner->IsColliding())
    {
        mCollisionInterpolationTime = mParameters->mCollisionInterpolationDuration;
    }

    DrawCameraPath();
    mBreadcrumbManager->SetPosition(mTrackerSubject->GetValue());

    if (kbShotChoiceDebug && !kbEnableMultithreadedCamera)
    {
        overlay.DrawSphere(mTrackerSubject->GetValue(), 0.1f, xcore::tRGBA::kGray, xcore::tRGBA::kTransparent, 1);
    }

    UpdateCameraPositioner(actor, dT, retryWhilstPositioning);

    if (kbShowIntendedPosition)
    {
        ShowPositionDebug(mRequestedElevation, mRequestedHeading, xcore::tRGBA::kGreen);
    }
    if (kbShowAvoidancePosition)
    {
        ShowPositionDebug(mAvoidanceElevation, mAvoidanceHeading, xcore::tRGBA::kOrange);
    }

    ShowTrackerDebug();
}

/**
  \brief Hands the rig's state to the logical camera positioner and updates it. When the
         positioner's heading and elevation jump (not continuous), the rig takes them over as
         its avoidance and requested angles and its trackers jump there.
  \param actor                   The subject (skater).
  \param dT                      The time step.
  \param retryWhilstPositioning  Whether the positioner retries while positioning (and then
                                 also does the heavyweight hard cut check).
*/
// 0x829A4DE8
void Rig::UpdateCameraPositioner(const Sk8::Actor *actor, const float dT, const bool retryWhilstPositioning)
{
    // The anchor is the subject matrix moved to the tracked subject position.
    rw::math::vpu::Matrix44Affine anchorMtx = mSubjectMatrix;
    anchorMtx.SetW(mTrackerSubject->GetValue());

    const float minimumDistance = mPhysOut->GetState()->GetIsWipingOut() ? mParameters->mPositionerMinDistanceDuringWipeout : mParameters->mPositionerMinDistance;
    const bool doHeavyweightHardCutCheck = kbHeavyweightHardCutForAllCameras ? true : retryWhilstPositioning;
    const bool collisionCheck = mCollisionHint != NO_COLLISION;

    mLogicalCameraPositioner->SetRetryWhilstPositioning(retryWhilstPositioning);
    mLogicalCameraPositioner->SetRequestedDistance(mArmLength);
    mLogicalCameraPositioner->SetRequestedElevation(mTrackerElevation->GetValue() SK8_MOD_offboard(+ Math::Angle(::Mods::OffBoard::CameraFreeCamElevation(this))));  // MOD(offboard) H32
    SK8_MOD_highcam({ const float hcDrop = ::Mods::HighCam::RigElevationOffset(this); if (hcDrop != 0.0f) mLogicalCameraPositioner->SetRequestedElevation(mLogicalCameraPositioner->GetElevation() + Math::Angle(hcDrop)); })  // MOD(highcam) HC9: Skate 3's drop predictor offset after the elevation tracker
    mLogicalCameraPositioner->SetAvoidanceHeading(mAvoidanceHeading);
    mLogicalCameraPositioner->SetAvoidanceElevation(mAvoidanceElevation);
    mLogicalCameraPositioner->SetRequestedHeading(mTrackerHeading->GetValue());
    mLogicalCameraPositioner->SetAnchorMatrix(anchorMtx);
    mLogicalCameraPositioner->SetMinimumDistance(minimumDistance);
    mLogicalCameraPositioner->SetCollisionCheck(collisionCheck);
    mLogicalCameraPositioner->SetDoHeavyweightHardCutCheck(doHeavyweightHardCutCheck);
    if (mInitialisationTime > 0.0f)
    {
        mLogicalCameraPositioner->Teleport();
    }

    SK8_MOD_highcam(::Mods::HighCam::BindPositioner(this, mLogicalCameraPositioner, anchorMtx);)  // MOD(highcam) HC10 / HC14: Skate 3's arm collision starts for this update; its anchor change
    mLogicalCameraPositioner->Update(actor, dT);

    if (!mLogicalCameraPositioner->IsHeadingElevationContinuous())
    {
        mAvoidanceAmount = 1.0f;
        mAvoidanceHeading = mLogicalCameraPositioner->GetHeading();
        mAvoidanceElevation = mLogicalCameraPositioner->GetElevation();
        mBreadcrumbManager->SetPositionAll(mLogicalCameraPositioner->GetCameraPosition());
        SetRequestedHeading(mAvoidanceHeading);
        SetRequestedElevation(mAvoidanceElevation);
        UpdateHeadingTrackerInstant();
        UpdateElevationTrackerInstant();
        mUpdateTrackersInstantly = true;
    }
}

/**
  \brief Moves the heading tracker towards the requested heading. Its smoothing is 1 - the
         heading speed for small heading changes and blends to at most 0.8 as the change grows
         to 45 degrees; the clamps come from the parameters (in degrees), doubled while avoiding.
  \param dT  The time step.
*/
// 0x8299B0F8
void Rig::UpdateInterpolatedHeading(float dT)
{
    const float kMaxSmoothing = 0.8f;
    const float kSmoothingBlendAngle = rw::math::fpu::PI / 4.0f;

    const Math::Angle delta = mRequestedHeading - mTrackerHeading->GetValue();
    const Math::Angle absDelta = delta >= Math::Angle(0.0f) ? delta : -delta;
    const float headingSmoothing = 1.0f - mHeadingSpeed;
    float smoothing = rw::math::fpu::Min(kMaxSmoothing, headingSmoothing);
    if (absDelta < Math::Angle(kSmoothingBlendAngle))
    {
        smoothing = (smoothing - headingSmoothing) * (absDelta.Radians() * (1.0f / kSmoothingBlendAngle)) + headingSmoothing;
    }

    if (mInitialisationTime > 0.0f)
    {
        UpdateHeadingTrackerInstant();
    }

    const float speedClamp = kbHeadingSpeedClamp ? rw::math::fpu::DegToRad(mParameters->mHeadingSpeedClamp) : rw::math::fpu::MAX_FLOAT;
    float accelerationClampMin = kbHeadingAccClamp ? rw::math::fpu::DegToRad(mParameters->mHeadingAccelerationClampMin) : rw::math::fpu::MAX_FLOAT;
    float accelerationClampMax = kbHeadingAccClamp ? rw::math::fpu::DegToRad(mParameters->mHeadingAccelerationClampMax) : rw::math::fpu::MAX_FLOAT;
    if (mAvoidanceAmount > 0.0f)
    {
        accelerationClampMin *= 2.0f;
        accelerationClampMax *= 2.0f;
    }
    if (!kbHeadingSmoothing)
    {
        smoothing = 0.0f;
    }

    mTrackerHeading->SetSpeedClamp(speedClamp);
    mTrackerHeading->SetAccelerationClampMin(accelerationClampMin);
    mTrackerHeading->SetAccelerationClampMax(accelerationClampMax);
    mTrackerHeading->SetUmbraValue(rw::math::fpu::DegToRad(mParameters->mHeadingDeltaUmbra));
    mTrackerHeading->SetPenumbraValue(rw::math::fpu::DegToRad(mParameters->mHeadingDeltaPenumbra));
    mTrackerHeading->SetSmoothingConstant(smoothing);
    mTrackerHeading->Update(dT, mRequestedHeading);
}

/**
  \brief Moves the elevation tracker towards the elevation, with smoothing 1 - the elevation
         speed and the parameters' clamps (in degrees).
  \param dT  The time step.
*/
// 0x8299B3E8
void Rig::UpdateInterpolatedElevation(float dT)
{
    float smoothing = 0.0f;

    if (mInitialisationTime > 0.0f)
    {
        UpdateElevationTrackerInstant();
    }

    const float speedClamp = kbElevationSpeedClamp ? rw::math::fpu::DegToRad(mParameters->mElevationSpeedClamp) : rw::math::fpu::MAX_FLOAT;
    const float accelerationClampMin = kbElevationAccClamp ? rw::math::fpu::DegToRad(mParameters->mElevationAccelerationClampMin) : rw::math::fpu::MAX_FLOAT;
    const float accelerationClampMax = kbElevationAccClamp ? rw::math::fpu::DegToRad(mParameters->mElevationAccelerationClampMax) : rw::math::fpu::MAX_FLOAT;
    if (kbElevationSmoothing)
    {
        smoothing = 1.0f - mElevationSpeed;
    }

    mTrackerElevation->SetSpeedClamp(speedClamp);
    mTrackerElevation->SetAccelerationClampMin(accelerationClampMin);
    mTrackerElevation->SetAccelerationClampMax(accelerationClampMax);
    mTrackerElevation->SetUmbraValue(rw::math::fpu::DegToRad(mParameters->mElevationDeltaUmbra));
    mTrackerElevation->SetPenumbraValue(rw::math::fpu::DegToRad(mParameters->mElevationDeltaPenumbra));
    mTrackerElevation->SetSmoothingConstant(smoothing);
    mTrackerElevation->Update(dT, mElevation);
}

/**
  \brief Moves the reference height (the height the camera frames the subject at) towards the
         subject: blended to a requested height while SetBlendReferenceHeight's blend runs, the
         subject's height on the ground, in a grind, when following it in the air or when it
         drops below the reference; otherwise the reference holds (a jump does not lift the
         camera).
  \param dT  The time step.
*/
// 0x82990610
void Rig::UpdateReferenceHeight(const float dT)
{
    const float kGrindRate = 0.05f;
    const float kRiseRate = 0.3f;
    const float kFallRate = 0.3f;

    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
    float targetHeight = mReferenceHeight;
    if (mFollowSubjectInAir)
    {
        mBlendToHeightDuration = 0.0f;
    }

    bool blending = false;
    if (!mFollowSubjectInAir && GetIsBlendingToHeight())
    {
        blending = true;
        targetHeight = (mBlendToHeight - mBlendFromHeight) * (mBlendToHeightElapsed / mBlendToHeightDuration) + mBlendFromHeight;
    }
    else if (mSubjectState == SS_ONGROUND || mSubjectState == SS_GRINDING)
    {
        mReferenceHeightAtLaunch = targetHeight;
        targetHeight = mSubjectMatrix.GetW().GetY();
    }
    else if (mFollowSubjectInAir || rw::math::vpu::VecFloat(mReferenceHeight) > mSubjectMatrix.GetW().GetY())
    {
        targetHeight = mSubjectMatrix.GetW().GetY();
    }

    if (mReferenceHeight == rw::math::fpu::MAX_FLOAT)
    {
        mReferenceHeight = targetHeight;
    }
    else if (blending)
    {
        mReferenceHeight = targetHeight;
    }
    else
    {
        // (The rising and falling rates are the same.)
        const float rate = mSubjectState == SS_GRINDING ? kGrindRate : (targetHeight > mReferenceHeight ? kRiseRate : kFallRate);
        mReferenceHeight = (targetHeight - mReferenceHeight) * rate + mReferenceHeight;
    }
    SK8_MOD_highcam(::Mods::HighCam::ReferenceHeight(this, targetHeight, blending, mReferenceHeight);)  // MOD(highcam) HC16: retail Skate 3's reference height follows at once

    if (kbShowDebugInfo)
    {
        const rw::math::vpu::Vector3 targetReferencePos(mSubjectMatrix.GetW().GetX(), targetHeight, mSubjectMatrix.GetW().GetZ());
        if (!kbEnableMultithreadedCamera)
        {
            overlay.DrawLine3D(targetReferencePos, targetReferencePos + mSubjectMatrix.GetZ() * rw::math::vpu::VecFloat(2.0f), 1, xcore::tRGBA::kGreen, 1);
        }
    }

    mBlendToHeightElapsed += dT;
}

/**
  \brief Updates the subject dummy: the subject tracker follows the subject's position at the
         reference height (or the rig teleports when it is more than sqrt(10) away) with a
         smoothing from the push and pump lags, and the dummy's rotation is the inverse of the
         tracked heading and elevation.
  \param dT  The time step.
*/
// 0x8299B5A0
void Rig::UpdateSubjectDummy(const float dT)
{
    const float kTeleportDistanceSquared = 10.0f;

    // A strong horizontal deceleration (acceleration against the subject's facing) restarts
    // the subject tracker's smoothing timer.
    const rw::math::vpu::Vector3 accelerationXZ(mSubjectAcceleration.GetX(), 0.0f, mSubjectAcceleration.GetZ());
    const rw::math::vpu::Vector3 facingXZ(mSubjectMatrix.GetZ().GetX(), 0.0f, mSubjectMatrix.GetZ().GetZ());
    if (rw::math::vpu::VecFloat(0.0f) > rw::math::vpu::Dot(accelerationXZ, facingXZ))
    {
        if (rw::math::vpu::Magnitude(accelerationXZ) > rw::math::vpu::VecFloat(mParameters->mTrackerSubjectAccelerationForMaxSmoothing))
        {
            mSubjectTrackerSmoothingTimer = mParameters->mTrackerSubjectSmoothingDuration;
        }
    }
    mSubjectTrackerSmoothingTimer -= dT;
    if (mSubjectTrackerSmoothingTimer < 0.0f)
    {
        mSubjectTrackerSmoothingTimer = 0.0f;
    }

    const float pushSmoothing = CalculatePushSmoothing(dT);
    const float pumpSmoothing = CalculatePumpSmoothing(dT);

    // The lag smoothing fades out as the camera gets closer than kPushMaxDist to the subject
    // (none at kPushMinDist).
    const float distance = rw::math::vpu::Magnitude(mLogicalCameraPositioner->GetCameraPosition() - mSubjectMatrix.GetW());
    const float distanceFactor = rw::math::fpu::Clamp((kPushMaxDist - distance) / (kPushMaxDist - kPushMinDist), 0.0f, 1.0f);
    float smoothing = rw::math::fpu::Max(pushSmoothing, pumpSmoothing) * distanceFactor;

    // Less smoothing the more the subject moves against the humanized facing.
    if (!rw::math::vpu::IsZero(mSubjectVelocity, rw::math::vpu::VecFloat(rw::math::fpu::EPSILON)))
    {
        const float alignment = rw::math::vpu::Dot(rw::math::vpu::Normalize(mSubjectVelocity), mHumanizedMtx.GetZ());
        smoothing = (1.0f - rw::math::fpu::Clamp(-alignment, 0.0f, 1.0f)) * smoothing;
    }

    if (mPhysOut->GetState()->GetIsWipingOut())
    {
        smoothing = 0.0f;
    }

    mTrackerSubject->SetSpeedClamp(mParameters->mTrackerSubjectMaxSpeed);
    mTrackerSubject->SetAccelerationClampConstant(mParameters->mTrackerSubjectMaxAcceleration);
    mTrackerSubject->SetSmoothingConstant(smoothing);

    const rw::math::vpu::Vector3 target(mSubjectMatrix.GetW().GetX(), mReferenceHeight, mSubjectMatrix.GetW().GetZ());
    if (rw::math::vpu::MagnitudeSquared(target - mTrackerSubject->GetValue()) > rw::math::vpu::VecFloat(kTeleportDistanceSquared))
    {
        Teleport();
    }
    else
    {
        mTrackerSubject->Update(dT, target);
    }

    mSubjectDummyMtx = mSubjectMatrix;
    const rw::math::vpu::Vector3 childEuler(-mTrackerElevation->GetValue(), -mTrackerHeading->GetValue(), 0.0f);
    const rw::math::vpu::Matrix33 dummyRot = rw::math::vpu::Matrix33FromEulerXYZ(childEuler);
    mSubjectDummyMtx.SetX(dummyRot.GetX());
    mSubjectDummyMtx.SetY(dummyRot.GetY());
    mSubjectDummyMtx.SetZ(dummyRot.GetZ());
    mSubjectDummyMtx.SetW(mTrackerSubject->GetValue());
}

/**
  \brief The camera lag smoothing after a push: a push that starts at pushable speed restarts the
         push lag, and the lag curve (over the fraction of the lag passed) scales the maximum
         push smoothing.
  \param dT  The time step.
  \return    The push smoothing.
*/
// 0x82969940
float Rig::CalculatePushSmoothing(const float dT)
{
    mPushTime -= dT;
    if (mPhysOut->GetState()->GetIsPhysicallyPushing())
    {
        if (mPhysOut->GetSkateboardMotion()->GetIsAtPushableSpeed())
        {
            mCurrentPushIsValid = true;
        }
    }
    else
    {
        mCurrentPushIsValid = false;
    }

    if (mCurrentPushIsValid)
    {
        mPushTime = mParameters->mPushLagDuration;
    }
    if (mPushTime <= 0.0f)
    {
        mPushTime = 0.0f;
    }

    const float lag = mParameters->mPushLagCurve.Evaluate(1.0f - mPushTime / mParameters->mPushLagDuration);
    return rw::math::fpu::Clamp(lag, 0.0f, 1.0f) * mParameters->mPushLagMaxSmoothing;
}

/**
  \brief The camera lag smoothing after a pump: pumping harder than the minimum acceleration
         restarts the pump lag, and the lag curve (over the fraction of the lag passed) scales
         the maximum pump smoothing.
  \param dT  The time step.
  \return    The pump smoothing.
*/
// 0x82969A80
float Rig::CalculatePumpSmoothing(const float dT)
{
    mPumpTime -= dT;
    if (mPhysOut->GetGround()->GetPumpingAcceleration() > mParameters->mPumpingMinAcceleration)
    {
        mPumpTime = mParameters->mPumpLagDuration;
    }

    const float lag = mParameters->mPumpLagCurve.Evaluate(1.0f - mPumpTime / mParameters->mPumpLagDuration);
    return rw::math::fpu::Clamp(lag, 0.0f, 1.0f) * mParameters->mPumpLagMaxSmoothing;
}

/**
  \brief The elevation angle of a point height above and distance away.
  \param height    Height difference.
  \param distance  Horizontal distance.
  \return          atan2(height, distance).
*/
// 0x82969B58
float Rig::CalculateElevation(const float height, const float distance)
{
    return rw::math::vpu::ATan2(rw::math::vpu::VecFloat(height), rw::math::vpu::VecFloat(distance));
}

/**
  \brief Draws the positioner's camera position and, next to it, the tracked and requested
         headings in degrees.
*/
// 0x82990940
void Rig::DebugDrawIntendedCameraPosition()
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
    const rw::math::vpu::Vector3 endPoint = mLogicalCameraPositioner->GetCameraPosition();

    if (!kbEnableMultithreadedCamera)
    {
        overlay.DrawSphere(endPoint, 0.1f, xcore::tRGBA(0.2f, 0.2f, 0.2f, 1.0f), xcore::tRGBA::kTransparent, 1);
    }
    if (!kbEnableMultithreadedCamera)
    {
        overlay.DrawText3D(endPoint, 100.0f, xcore::tRGBA::kWhite, "%0.1f->%0.1f", mTrackerHeading->GetValue().Degrees(), GetRequestedHeading(false).Degrees());
    }
}

/**
  \brief The camera position the positioner has chosen.
  \return The camera position.
*/
// 0x82979050
rw::math::vpu::Vector3 Rig::GetDesiredCameraPosition()
{
    return mLogicalCameraPositioner->GetCameraPosition();
}

/**
  \brief The camera position at an elevation, heading and arm length from the subject (no shake).
  \param elevation     The arm's elevation.
  \param worldHeading  The arm's heading in the world.
  \param armLength     The arm's length.
  \return              The camera position.
*/
// 0x82990B80
rw::math::vpu::Vector3 Rig::GetDesiredCameraPosition(Math::Angle elevation, Math::Angle worldHeading, float armLength)
{
    return LogicalCameraPositioner::CalculateCameraPosition(GetSubjectMatrix(), rw::math::vpu::GetVector3_Zero(), elevation, worldHeading, armLength);
}

/**
  \brief How far inside its umbra a value is: 1 below the umbra, falling linearly to 0 at the
         penumbra, 0 beyond.
  \param value     The value.
  \param umbra     Where the fall-off starts.
  \param penumbra  Where it ends.
  \return          The weight, 0 to 1.
*/
// 0x82979070
float Rig::EvaluateUmbra(Math::Angle value, Math::Angle umbra, Math::Angle penumbra)
{
    if (value < umbra)
    {
        return 1.0f;
    }
    if (value < penumbra)
    {
        return 1.0f - (value - umbra) / (penumbra - umbra);
    }
    return 0.0f;
}

/**
  \brief Limits a smoothing to 0.9, except that a smoothing of 1 or more (frozen) stays 1.
  \param smoothing  The smoothing.
  \return           The limited smoothing.
*/
// 0x82969BE0
float Rig::LimitSmoothing(const float smoothing)
{
    const float kMaxSmoothing = 0.9f;

    if (smoothing < 1.0f)
    {
        return rw::math::fpu::Min(kMaxSmoothing, smoothing);
    }
    return 1.0f;
}

/**
  \brief Updates the framing: the pitch and yaw trackers follow the Euler angles of the target
         orientation (the yaw smoothing eases off as the yaw falls outside the pan umbra), and
         the humanized matrix is built from them (or straight from the target when instant),
         rolled about its z axis.
  \param dT       The time step.
  \param instant  True to use the target orientation without the trackers' lag.
*/
// 0x8299BB78
void Rig::DoFramingUpdate(const float dT, bool instant)
{
    const rw::math::vpu::Matrix33 mtxTarget = rw::math::vpu::Matrix33FromQuaternion(mTargetQuat);
    rw::math::vpu::Vector3 eulerTarget = Math::EulerXYZFromNormalizedVector(mtxTarget.GetZ(), 0.0f);
    eulerTarget.SetX(-eulerTarget.GetX());

    // Yaw smoothing: full inside the pan umbra, eased to the pan curve towards the penumbra.
    const Math::Angle yawDelta = Math::Angle(eulerTarget.GetY()) - mTrackerYaw->GetValue();
    const float absYawDelta = yawDelta >= Math::Angle(0.0f) ? yawDelta : -yawDelta;
    const float umbraWeight = EvaluateUmbra(absYawDelta, rw::math::fpu::DegToRad(mParameters->mPanUmbra), rw::math::fpu::DegToRad(mParameters->mPanPenumbra));
    const float panCurve = mParameters->mPanSmoothingCurve.Evaluate(umbraWeight);
    float panSmoothing = mPanSmoothing;
    const float panMinSmoothing = ConvertSmoothingValue(mParameters->mPanMinSmoothing);
    if (panSmoothing >= panMinSmoothing)
    {
        panSmoothing = (mPanSmoothing - panMinSmoothing) * panCurve + panMinSmoothing;
    }
    panSmoothing = LimitSmoothing(panSmoothing);
    mTiltSmoothing = LimitSmoothing(mTiltSmoothing);

    if (mUpdateTrackersInstantly || mInitialisationTime > 0.0f)
    {
        mTrackerPitch->SetInitialSubjectValues(Math::Angle(eulerTarget.GetX()));
        mTrackerPitch->SetInitialTrackerValues(Math::Angle(eulerTarget.GetX()), 0.0f, 0.0f);
        mTrackerYaw->SetInitialSubjectValues(Math::Angle(eulerTarget.GetY()));
        mTrackerYaw->SetInitialTrackerValues(Math::Angle(eulerTarget.GetY()), 0.0f, 0.0f);
        mUpdateTrackersInstantly = false;
    }

    // Pitch (tilt).
    mTrackerPitch->SetSpeedClamp(kbPitchSpeedClamp ? rw::math::fpu::DegToRad(mParameters->mTiltSpeedClamp) : rw::math::fpu::MAX_FLOAT);
    mTrackerPitch->SetAccelerationClampMin(kbPitchAccClamp ? rw::math::fpu::DegToRad(mParameters->mTiltAccelerationClampMin) : rw::math::fpu::MAX_FLOAT);
    mTrackerPitch->SetAccelerationClampMax(kbPitchAccClamp ? rw::math::fpu::DegToRad(mParameters->mTiltAccelerationClampMax) : rw::math::fpu::MAX_FLOAT);
    if (mTiltSmoothing >= 1.0f)
    {
        // Frozen.
        mTrackerPitch->SetSmoothingConstant(1.0f);
    }
    else
    {
        mTrackerPitch->SetSmoothingMin(kbPitchSmoothing ? rw::math::fpu::Min(mParameters->mTiltSmoothingMin, mTiltSmoothing) : 0.0f);
        mTrackerPitch->SetSmoothingMax(kbPitchSmoothing ? mTiltSmoothing : 0.0f);
    }
    mTrackerPitch->SetUmbraValue(rw::math::fpu::DegToRad(mParameters->mTiltDeltaUmbra));
    mTrackerPitch->SetPenumbraValue(rw::math::fpu::DegToRad(mParameters->mTiltDeltaPenumbra));
    mTrackerPitch->Update(dT, Math::Angle(eulerTarget.GetX()));

    // Yaw (pan).
    mTrackerYaw->SetSpeedClamp(kbYawSpeedClamp ? rw::math::fpu::DegToRad(mParameters->mPanSpeedClamp) : rw::math::fpu::MAX_FLOAT);
    mTrackerYaw->SetAccelerationClampMin(kbYawAccClamp ? rw::math::fpu::DegToRad(mParameters->mPanAccelerationClampMin) : rw::math::fpu::MAX_FLOAT);
    mTrackerYaw->SetAccelerationClampMax(kbYawAccClamp ? rw::math::fpu::DegToRad(mParameters->mPanAccelerationClampMax) : rw::math::fpu::MAX_FLOAT);
    if (panSmoothing >= 1.0f)
    {
        // Frozen.
        mTrackerYaw->SetSmoothingConstant(1.0f);
    }
    else
    {
        mTrackerYaw->SetSmoothingMin(kbYawSmoothing ? rw::math::fpu::Min(mParameters->mPanSmoothingMin, panSmoothing) : 0.0f);
        mTrackerYaw->SetSmoothingMax(kbYawSmoothing ? panSmoothing : 0.0f);
    }
    mTrackerYaw->SetUmbraValue(rw::math::fpu::DegToRad(mParameters->mPanDeltaUmbra));
    mTrackerYaw->SetPenumbraValue(rw::math::fpu::DegToRad(mParameters->mPanDeltaPenumbra));
    mTrackerYaw->Update(dT, Math::Angle(eulerTarget.GetY()));

    rw::math::vpu::Vector3 euler;
    if (instant)
    {
        euler = rw::math::vpu::Vector3(eulerTarget.GetX(), eulerTarget.GetY(), rw::math::vpu::VecFloat(0.0f));
    }
    else
    {
        euler = rw::math::vpu::Vector3(mTrackerPitch->GetValue(), mTrackerYaw->GetValue(), 0.0f);
    }
    mHumanizedMtx = rw::math::vpu::Matrix33FromEulerXYZ(euler);
    mHumanizedMtx = Math::RotateAroundArbitraryAxis(mHumanizedMtx, mHumanizedMtx.GetZ(), rw::math::vpu::VecFloat(mRoll * mFramingMirroringMultiplier));
}

/**
  \brief The camera transform: the humanized orientation at the positioner's camera position.
  \param ignorePhysicalRig  Unused.
  \return                   The transform.
*/
// 0x82979178
rw::math::vpu::Matrix44Affine Rig::GetCameraGlobalTransform(bool ignorePhysicalRig)
{
    rw::math::vpu::Matrix44Affine transform;
    transform.SetX(mHumanizedMtx.GetX());
    transform.SetY(mHumanizedMtx.GetY());
    transform.SetZ(mHumanizedMtx.GetZ());
    transform.SetW(GetDesiredCameraPosition());
    return transform;
}

/**
  \brief The subject's horizontal speed, negative when it moves against the board's facing (or
         with it while riding fakie).
  \return The signed speed.
*/
// 0x829791D0
float Rig::GetSubjectSpeed()
{
    rw::math::vpu::Vector3 velocity = mSubjectVelocity;
    velocity.SetY(0.0f);
    const float speed = rw::math::vpu::Magnitude(velocity);
    const bool backwards = rw::math::vpu::VecFloat(0.0f) > rw::math::vpu::Dot(velocity, SK8_MOD_offboard(::Mods::OffBoard::OffBoardCameraSubject(mPhysOut) ? ::Mods::OffBoard::OffBoardCameraSubject(mPhysOut)->GetZ() :) mPhysOut->GetSkateboardReckoning()->GetEffectiveTransform().GetZ());  // MOD(offboard) H44: the skater's facing off board
    if (backwards != mFakie)
    {
        return -speed;
    }
    return speed;
}

/**
  \brief Collision avoidance: picks the avoidance heading and elevation for the avoidance type,
         runs the path evaluators on the desired camera path and on a tucked-in path (every
         tenth update, interleaved, unless kbInterleaveAvoidance), and raises the avoidance
         amount when the positioner asks for avoidance or the tucked-in path collides later
         than the desired one; otherwise it eases out while the subject moves.
  \param dT  The time step.
*/
// 0x829AB7B0: the assert reports line 1029.
void Rig::UpdateCollisionAvoidance(const float dT)
{
    const unsigned int kInterleavePeriod = 10;
    const float kTuckInRadius = 0.02f;
    const float kAvoidanceRiseRate = 0.5f;

    if (mAvoidanceType == eAvoidanceType_None)
    {
        return;
    }
    if (mAvoidanceOverride || mCollisionAvoidanceOffTime > 0.0f)
    {
        mAvoidanceAmount = 0.0f;
        return;
    }

    const bool inAir = mSubjectState == SS_INAIR;
    const float avoidanceLookahead = mParameters->mAvoidanceLookahead;
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

    switch (mAvoidanceType)
    {
    case eAvoidanceType_SubjectPath:
    {
        // Avoid along the subject's recent path: look back at the previous breadcrumb.
        rw::math::vpu::Vector3 pathDir = mBreadcrumbManager->GetPosition(1) - mTrackerSubject->GetValue();
        const rw::math::vpu::VecFloat pathLength = rw::math::vpu::Magnitude(pathDir);
        if (!(pathLength > rw::math::vpu::VecFloat(0.0001f)))
        {
            return;
        }
        pathDir = pathDir / pathLength;
        const rw::math::vpu::Vector3 euler = Math::EulerXYZFromNormalizedVector(pathDir, 0.0f);
        mAvoidanceHeading = Math::Angle(-euler.GetY());
        mAvoidanceElevation = Math::Angle(euler.GetX());
        break;
    }
    case eAvoidanceType_Inwards:
    {
        // Avoid along the ground's up vector.
        const rw::math::vpu::Vector3 euler = Math::EulerXYZFromNormalizedVector(mPhysOut->GetGround()->GetLastValidGroundUpVector(), 0.0f);
        mAvoidanceHeading = Math::Angle(-static_cast<float>(euler.GetY()));
        mAvoidanceElevation = Math::Angle(euler.GetX());
        break;
    }
    case eAvoidanceType_Upwards:
        // Avoid upwards: keep the heading, look down from 85 degrees.
        mAvoidanceHeading = mPreAvoidanceHeading;
        mAvoidanceElevation = Math::Angle(1.4835298f);
        using Math::IsNaN;
#line 1029
        XCORE_ASSERT(!IsNaN( mAvoidanceElevation.Radians() ));
        break;
    }

    if (Math::IsNaN(mAvoidanceElevation.Radians()))
    {
        return;
    }

    const rw::math::vpu::Vector3 cameraPos = mLogicalCameraPositioner->GetCameraPosition();
    const rw::math::vpu::Vector3 correctedCameraPos = GetDesiredCameraPosition(mAvoidanceElevation, mAvoidanceHeading, mArmLength);
    PathEvaluatorInput input;

    // The desired camera path, from the current camera position.
    if ((!inAir && mUpdateCounter % kInterleavePeriod == 0) || kbInterleaveAvoidance)
    {
        input.mPos = cameraPos;
        input.mVelocity = GetReferencePointVelocity();
        input.mIsInAir = inAir && !GetIsBlendingToHeight();
        input.mRadius = mLogicalCameraPositioner->GetCollisionSphereRadius();
        input.mDebug = kbShowAvoidanceDebug;
        input.mLookaheadTime = avoidanceLookahead;
        mPathEvaluatorDesired->SetInput(input);
        mPathEvaluatorDesired->Update(dT);
    }
    PathEvaluatorOutput output = mPathEvaluatorDesired->GetOutput();
    const float desiredCollisionTime = output.mCollisionTime;

    // The tucked-in path: from the avoidance position in the air, else from the subject at the
    // camera's height.
    if ((!inAir && mUpdateCounter % kInterleavePeriod == 5) || kbInterleaveAvoidance)
    {
        if (mSubjectState == SS_INAIR)
        {
            input.mPos = correctedCameraPos;
            if (kbShowAvoidanceDebug && !kbEnableMultithreadedCamera)
            {
                overlay.DrawSphere(input.mPos, 0.1f, xcore::tRGBA::kOrange, xcore::tRGBA::kTransparent, 1);
            }
        }
        else
        {
            input.mPos = rw::math::vpu::Vector3(mSubjectMatrix.GetW().GetX(), cameraPos.GetY(), mSubjectMatrix.GetW().GetZ());
        }
        input.mVelocity = GetReferencePointVelocity();
        input.mIsInAir = inAir && !GetIsBlendingToHeight();
        input.mRadius = kTuckInRadius;
        input.mDebug = kbShowAvoidanceDebug;
        input.mLookaheadTime = avoidanceLookahead;
        mPathEvaluatorTuckIn->SetInput(input);
        mPathEvaluatorTuckIn->Update(dT);
    }
    output = mPathEvaluatorTuckIn->GetOutput();

    if (mLogicalCameraPositioner->IsRequestingAvoidance())
    {
        mAvoidanceStrategy = AS_TUCK_IN;
        mAvoidanceAmount = kAvoidanceRiseRate * dT + mAvoidanceAmount;
    }
    else if (!inAir && kbEnableCollisionAvoidance
             && ((output.mWasInAir && output.mCollisionTime * 0.5f > desiredCollisionTime)
                 || (!output.mWasInAir && output.mCollisionTime > desiredCollisionTime)))
    {
        // The tucked-in path collides later: tuck in, the sooner the desired path collides the
        // more.
        mAvoidanceStrategy = AS_TUCK_IN;
        const float urgency = rw::math::fpu::Clamp(1.0f - desiredCollisionTime / avoidanceLookahead, 0.0f, 1.0f);
        mAvoidanceAmount = (1.0f - mParameters->mAvoidanceSmoothing) * (rw::math::fpu::Max(mAvoidanceAmount, urgency) - mAvoidanceAmount) + mAvoidanceAmount;
    }
    else
    {
        mAvoidanceStrategy = AS_NONE;
        if (GetSubjectSpeed() > kInsignificantSpeed && mInitialisationTime <= 0.0f && !mPhysOut->GetState()->GetIsWipingOut())
        {
            mUseAvoidanceElevation = false;
            mAvoidanceAmount -= dT / mParameters->mAvoidanceEaseOut;
            mAvoidanceAmount = rw::math::fpu::Max(mAvoidanceAmount, 0.0f);
        }
    }
    mAvoidanceAmount = rw::math::fpu::Clamp(mAvoidanceAmount, 0.0f, 1.0f);

    if (kbShowAvoidanceMeter)
    {
        const xcore::tRGBA colour = mLogicalCameraPositioner->IsColliding() ? xcore::tRGBA::kOrange : xcore::tRGBA::kWhite;
        if (!kbEnableMultithreadedCamera)
        {
            overlay.DrawText2D(800, 200, colour, true, "Camera Collision Avoidance");
        }
        if (!kbEnableCollisionAvoidance)
        {
            if (!kbEnableMultithreadedCamera)
            {
                overlay.DrawText2D(1120, 184, colour, true, "DISABLED");
            }
        }
        else
        {
            // The meter: an outline 80 pixels wide, filled by the avoidance amount.
            if (!kbEnableMultithreadedCamera)
            {
                overlay.DrawRectangle(rw::math::vpu::Vector2(1120.0f, 188.0f), rw::math::vpu::Vector2(1200.0f, 200.0f), colour, xcore::tRGBA::kTransparent, 1);
            }
            if (!kbEnableMultithreadedCamera)
            {
                overlay.DrawRectangle(rw::math::vpu::Vector2(1120.0f, 188.0f), rw::math::vpu::Vector2(mAvoidanceAmount * 80.0f + 1120.0f, 200.0f), colour, colour, 1);
            }
        }
    }
}

/**
  \brief Adds the camera position to the debug camera path (kbShowCameraPathActual; with its
         velocity at 60 frames a second) and remembers it.
*/
// 0x829792C0
void Rig::DrawCameraPath()
{
    const float kFramesPerSecond = 60.0f;

    const rw::math::vpu::Vector3 cameraPos = GetDesiredCameraPosition();
    if (kbShowCameraPathActual)
    {
        mPathTracerActual->Show(true);
        mPathTracerActual->TryAddingPathPoint(cameraPos, (cameraPos - mLastCameraPos) * rw::math::vpu::VecFloat(kFramesPerSecond));
    }
    else
    {
        mPathTracerActual->Show(false);
    }
    mLastCameraPos = cameraPos;
    mLastDesiredCameraPos = cameraPos;
}

/**
  \brief Updates the subject's acceleration along its direction of travel (+z when it stands
         still), averaged over the last two updates.
*/
// 0x829793F8
void Rig::UpdateSubjectAccelerationScalar()
{
    rw::math::vpu::Vector3 direction = rw::math::vpu::GetVector3_ZAxis();
    if (rw::math::vpu::Magnitude(mSubjectVelocity) > 0.0001f)
    {
        direction = rw::math::vpu::Normalize(mSubjectVelocity);
    }
    const float acceleration = rw::math::vpu::Dot(mSubjectAcceleration, direction);
    mSubjectAccelerationScalar = (mSubjectAccelerationScalarLast + acceleration) * 0.5f;
    mSubjectAccelerationScalarLast = acceleration;
}

/**
  \brief Starts blending the reference height from its current value to height above the height
         at launch, over duration (only once both are known).
  \param height    Height above the launch height.
  \param duration  Blend time.
*/
// 0x82969C18
void Rig::SetBlendReferenceHeight(const float height, const float duration)
{
    if (mReferenceHeightAtLaunch != rw::math::fpu::MAX_FLOAT && mReferenceHeight != rw::math::fpu::MAX_FLOAT)
    {
        mBlendToHeight = mReferenceHeightAtLaunch + height;
        mBlendFromHeight = mReferenceHeight;
        mBlendToHeightDuration = duration;
        mBlendToHeightElapsed = 0.0f;
    }
}

/**
  \brief Sets the requested elevation (corrected for the rig's height offset). With
         kbAvoidanceElevationEnabled, an airborne board, an avoidance request or an incline
         steeper than 30 degrees switch to the avoidance elevation, as does the positioner using
         its avoidance position; the elevation then moves towards it by the avoidance amount.
  \param elevation  The requested elevation.
*/
// 0x8299C4A0
void Rig::SetRequestedElevation(const float elevation)
{
    const float kSteepIncline = 0.5235988f;

    mElevation = Math::Angle(CorrectElevation(elevation, mArmLength));
    mRequestedElevation = mElevation;
    if (kbAvoidanceElevationEnabled
        && (mPhysOut->GetAir()->GetIsSkateboardAirborne()
            || mLogicalCameraPositioner->IsRequestingAvoidance()
            || rw::math::fpu::Abs(mIncline.Radians()) > kSteepIncline))
    {
        mUseAvoidanceElevation = true;
    }
    mUseAvoidanceElevation |= mLogicalCameraPositioner->IsUsingAvoidancePosition();
    if (mUseAvoidanceElevation)
    {
        mElevation.InterpolateTo(mAvoidanceElevation, mAvoidanceAmount);
    }
}

/**
  \brief The arm elevation that puts the camera at elevation from the rig's anchor, which sits
         the rig's height offset above the subject; 0.15 radians more while crouching on the
         ground.
  \param elevation  The elevation seen from the subject.
  \param armLength  The arm's length.
  \return           The corrected elevation.
*/
// 0x82990C40
float Rig::CorrectElevation(const float elevation, const float armLength) const
{
    SK8_MOD_highcam({ float hcArm, hcBias; if (::Mods::HighCam::ElevationCorrection(this, mLogicalCameraPositioner, armLength, hcArm, hcBias)) return CorrectElevation(elevation, hcArm) + hcBias; })  // MOD(highcam) HC15: the arm HC13 tracks, not the requested one; the live switch's bias
    const float kCrouchElevation = 0.15f;

    const rw::math::vpu::VecFloat horizontal = rw::math::vpu::Cos(rw::math::vpu::VecFloat(elevation)) * rw::math::vpu::VecFloat(armLength);
    const rw::math::vpu::VecFloat vertical = rw::math::vpu::Sin(rw::math::vpu::VecFloat(elevation)) * rw::math::vpu::VecFloat(armLength) - rw::math::vpu::VecFloat(GetYOffset());
    float correctedElevation = rw::math::vpu::ATan2(vertical, horizontal);
    if (mIsCrouching && !mPhysOut->GetAir()->GetIsSkateboardAirborne())
    {
        correctedElevation += kCrouchElevation;
    }
    return correctedElevation;
}

/**
  \brief Sets the requested arm length.
  \param armLength  The arm length.
*/
// 0x82969C68
void Rig::SetRequestedArmLength(const float armLength)
{
    mArmLength = armLength;
}

/**
  \brief Sets the requested camera height, relative to the rig's anchor.
  \param height  The height above the subject.
*/
// 0x82990E00
void Rig::SetRequestedHeight(const float height)
{
    mRequestedHeight = height;
    mRequestedHeight = height - GetYOffset();
}

/**
  \brief Sets the requested heading: the requested heading is the avoidance heading moved
         towards it by 1 - the avoidance amount.
  \param heading  The heading.
*/
// 0x82979548
void Rig::SetRequestedHeading(const float heading)
{
    mPreAvoidanceHeading = Math::Angle(heading);
    mRequestedHeading = mAvoidanceHeading;
    mRequestedHeading.InterpolateTo(mPreAvoidanceHeading, 1.0f - mAvoidanceAmount);
}

/**
  \brief The velocity of the point the camera follows: the subject's, with the reference height
         blend's rate as its vertical speed while the blend runs.
  \return The velocity.
*/
// 0x82969C78
rw::math::vpu::Vector3 Rig::GetReferencePointVelocity()
{
    rw::math::vpu::Vector3 velocity = mSubjectVelocity;
    if (GetIsBlendingToHeight())
    {
        velocity.SetY((mBlendToHeight - mBlendFromHeight) / mBlendToHeightDuration);
    }
    return velocity;
}

/**
  \brief Remembers the humanized orientation as the previous shot's when the shot changes.
*/
// 0x82969CF0
void Rig::ShotChangedCallback()
{
    mPreviousShotQuat = rw::math::vpu::QuaternionFromMatrix33(mHumanizedMtx, rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT));
}

/**
  \brief Scores a candidate shot (lower is better): the distance from the current camera to the
         shot's camera (at most 1000), 1000 more when the shot is on the other side of the
         compass line than the current heading, 10000 when the line from the camera to the shot
         is blocked, and up to 10000 more when the shot's camera would hit something within its
         subject's travel along the compass line.
  \param elevation     The shot's elevation (corrected for the rig's height offset in place).
  \param armLength     The shot's arm length.
  \param shotHeading   The shot's heading relative to compass north.
  \param compassNorth  Compass north.
  \param name          The shot's name (debug text).
  \return              The cost.
*/
// 0x82990E30: the print reports line 1382.
float Rig::EvaluateShotChoice(Math::Angle elevation, float armLength, Math::Angle shotHeading, Math::Angle compassNorth, const char *name)
{
    const float kTestArmLength = 10.0f;
    const float kTestRadius = 0.1f;
    const int kDebugLife = 60;

    const rw::math::vpu::VecFloat kCollisionCost(10000.0f);
    rw::math::vpu::VecFloat collisionDist = kCollisionCost;
    const rw::math::vpu::VecFloat divisionDist(1000.0f);

    elevation = Math::Angle(CorrectElevation(elevation, armLength));

    // The compass line through the subject, pointed the way the subject moves.
    const rw::math::vpu::Vector3 lineStart = GetDesiredCameraPosition(Math::Angle(0.0f), compassNorth, kTestArmLength);
    const rw::math::vpu::Vector3 lineEnd = GetDesiredCameraPosition(Math::Angle(0.0f), Math::Angle(rw::math::fpu::PI) + compassNorth, kTestArmLength);
    rw::math::vpu::Vector3 lineDir = rw::math::vpu::Normalize(lineEnd - lineStart);
    if (rw::math::vpu::VecFloat(0.0f) > rw::math::vpu::Dot(lineDir, mSubjectVelocity))
    {
        lineDir = lineDir * rw::math::vpu::VecFloat(-1.0f);
    }

    const Math::Angle currentHeading = mTrackerHeading->GetValue() - compassNorth;
    const rw::math::vpu::Vector3 start = GetDesiredCameraPosition(elevation, compassNorth + shotHeading, armLength);
    const rw::math::vpu::Vector3 end = start + lineDir * rw::math::vpu::Magnitude(mSubjectVelocity);

    float cost = rw::math::vpu::Min(divisionDist, rw::math::vpu::Magnitude(start - mLogicalCameraPositioner->GetCameraPosition()));
#line 1382
    XCORE_PRINT("Camera", "  currentHeading %0.1fdeg, shotHeading %0.1fdeg, compassNorth %0.1fdeg, dist %0.2fm", currentHeading.Degrees(), shotHeading.Degrees(), compassNorth.Degrees(), cost);

    // A shot on the other side of the compass line.
    if (rw::math::vpu::Sgn(rw::math::vpu::VecFloat(currentHeading)) != rw::math::vpu::Sgn(rw::math::vpu::VecFloat(shotHeading)))
    {
        cost += divisionDist;
    }

    Sk8::Physics::Island &island = TheSimulation::Get().GetPhysicsWorld().GetSimulationIsland();

    // The camera cannot move to the shot without going through something.
    if (island.LineCollisionTestOctree(GetCameraGlobalTransform(false).GetW(), start, kTestRadius, true, mOctreeLineQueryBuffer, mLineQuery) != NULL)
    {
        cost += collisionDist;
    }

    // The shot's camera hits something as it follows the subject: the closer, the worse.
    if (!rw::math::vpu::IsZero(start - end, rw::math::vpu::VecFloat(rw::math::fpu::SMALL_FLOAT)))
    {
        const rw::collision::VolumeLineSegIntersectResult *result = island.LineCollisionTestOctree(start, end, kTestRadius, true, mOctreeLineQueryBuffer, mLineQuery);
        if (result != NULL)
        {
            collisionDist = rw::math::vpu::Magnitude(result->position - start);
            collisionDist = kCollisionCost * rw::math::vpu::VecFloat(rw::math::fpu::Clamp((100.0f - static_cast<float>(collisionDist)) * 100.0f, 0.0f, 1.0f));
            cost += collisionDist;
        }
    }

    if (kbShotChoiceDebug)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        if (!kbEnableMultithreadedCamera)
        {
            overlay.DrawSphere(start, kTestRadius, xcore::tRGBA::kWhite, xcore::tRGBA::kTransparent, kDebugLife);
        }
        const xcore::tRGBA rgba = cost > 1000.0f ? xcore::tRGBA::kRed : xcore::tRGBA::kGreen;
        if (!kbEnableMultithreadedCamera)
        {
            overlay.DrawCapsule(mTrackerSubject->GetValue(), start, kTestRadius, xcore::tRGBA::kGray, xcore::tRGBA::kTransparent, kDebugLife);
        }
        if (!kbEnableMultithreadedCamera)
        {
            overlay.DrawCapsule(start, end, kTestRadius, xcore::tRGBA::kOrange, xcore::tRGBA::kTransparent, kDebugLife);
        }
        if (!kbEnableMultithreadedCamera)
        {
            overlay.DrawText3DPersistent(start, 1000.0f, rgba, kDebugLife, "%s: h = %0.2f e = %0.2f", name, shotHeading.Degrees(), elevation.Degrees());
        }
        if (!kbEnableMultithreadedCamera)
        {
            overlay.DrawLine3D(lineStart, lineEnd, 1, xcore::tRGBA::kGreen, kDebugLife);
        }
    }

    return cost;
}

/**
  \brief Sets the subject state from the physics: in the air, grinding or on the ground (other
         physics states keep the current one).
  \param dT  Unused.
*/
// 0x829795E0
void Rig::UpdateSubjectState(float dT)
{
    if (mPhysOut->GetAir()->GetIsSkateboardAirborne())
    {
        SetSubjectState(SS_INAIR);
    }
    else if (mPhysOut->GetGrinds()->GetIsGrinding())
    {
        SetSubjectState(SS_GRINDING);
    }
    else if (mPhysOut->GetState()->GetPhysicsStateCategory() == Sk8::Physics::PHYSICS_CATEGORY_GROUND)
    {
        SetSubjectState(SS_ONGROUND);
    }
}

/**
  \brief Changes the subject state, remembering the previous one and restarting its timer.
  \param state  The new state.
*/
// 0x82969D68
void Rig::SetSubjectState(const Rig::SubjectState state)
{
    if (state != mSubjectState)
    {
        mSubjectStatePrevious = mSubjectState;
        mSubjectState = state;
        mSubjectStateTimer = 0.0f;
    }
}

/**
  \brief Converts a tuning smoothing (0 to 1) to a tracker smoothing: 1 - (1 - smoothing)^2.
  \param smoothing  The tuning value.
  \return           The tracker smoothing.
*/
// 0x82969D98
float Rig::ConvertSmoothingValue(const float smoothing)
{
    const float catchup = 1.0f - smoothing;
    return 1.0f - catchup * catchup;
}

/**
  \brief Converts a smoothing from the old curve to the new one: 1 - sqrt(1 - smoothing).
  \param smoothing  The old smoothing.
  \return           The smoothing.
*/
// 0x82969DB8
float Rig::ConvertOldSmoothingValue(const float smoothing)
{
    float catchup = 1.0f - smoothing;
    if (catchup > 0.0f)
    {
        catchup = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(catchup));
    }
    return 1.0f - catchup;
}

/**
  \brief Passes the camera shake offset to the positioner.
  \param offset  The shake offset.
*/
// 0x82979688
void Rig::SetShakeOffset(const rw::math::vpu::Vector3 &offset)
{
    mLogicalCameraPositioner->SetShakeOffset(offset);
}

/**
  \brief Shows the arm at the requested heading and elevation (kbShowIntendedPosition).
*/
// 0x8299C5D8
void Rig::ShowIntendedPositionDebug()
{
    if (kbShowIntendedPosition)
    {
        ShowPositionDebug(mRequestedElevation, mRequestedHeading, xcore::tRGBA::kGreen);
    }
}

/**
  \brief Shows the arm at the avoidance heading and elevation (kbShowAvoidancePosition).
*/
// 0x8299C660
void Rig::ShowAvoidancePositionDebug()
{
    if (kbShowAvoidancePosition)
    {
        ShowPositionDebug(mAvoidanceElevation, mAvoidanceHeading, xcore::tRGBA::kOrange);
    }
}

/**
  \brief Draws the camera arm from the subject at an elevation and heading as a capsule as wide
         as the positioner's collision sphere.
  \param elevation  The arm's elevation.
  \param heading    The arm's heading.
  \param rgba       Colour.
*/
// 0x82991A68
void Rig::ShowPositionDebug(Math::Angle elevation, Math::Angle heading, xcore::tRGBA rgba)
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
    const rw::math::vpu::Vector3 start = mSubjectMatrix.GetW();
    const rw::math::vpu::Vector3 end = GetDesiredCameraPosition(elevation, heading, mArmLength);
    if (!kbEnableMultithreadedCamera)
    {
        overlay.DrawCapsule(start, end, mLogicalCameraPositioner->GetCollisionSphereRadius(), rgba, xcore::tRGBA::kTransparent, 1);
    }
}

/**
  \brief Puts the heading tracker on the requested heading, at rest.
*/
// 0x82979698
void Rig::UpdateHeadingTrackerInstant()
{
    mTrackerHeading->SetInitialSubjectValues(mRequestedHeading);
    mTrackerHeading->SetInitialTrackerValues(mRequestedHeading, 0.0f, 0.0f);
}

/**
  \brief Puts the elevation tracker on the elevation, at rest.
*/
// 0x829796D0
void Rig::UpdateElevationTrackerInstant()
{
    mTrackerElevation->SetInitialSubjectValues(mElevation);
    mTrackerElevation->SetInitialTrackerValues(mElevation, 0.0f, 0.0f);
}

/**
  \brief Puts the subject tracker on the subject's position, at rest.
*/
// 0x82979708
void Rig::UpdateSubjectTrackerInstant()
{
    mTrackerSubject->SetInitialSubjectValues(mSubjectMatrix.GetW());
    mTrackerSubject->SetInitialTrackerValues(mSubjectMatrix.GetW(), rw::math::vpu::GetVector3_Zero(), rw::math::vpu::GetVector3_Zero());
}

/**
  \brief The height of the rig's anchor above the subject: the rig offset plus the stance offset.
  \return The height offset.
*/
// 0x82979750
float Rig::GetYOffset() const
{
    return SK8_MOD_offboard(::Mods::OffBoard::OffBoardCameraAnchor(mPhysOut) ? 0.0f :) mParameters->mRigYOffset + mTrackerStanceOffset->GetValue();  // MOD(offboard) H33
}

/**
  \brief Moves the stance offset tracker towards the requested stance offset.
  \param dT  The time step.
*/
// 0x8299C6E8
void Rig::UpdateStanceOffsetTracker(const float dT)
{
    mTrackerStanceOffset->SetSpeedClamp(8.0f);
    mTrackerStanceOffset->SetAccelerationClampConstant(200.0f);
    mTrackerStanceOffset->SetSmoothingConstant(0.9f);
    mTrackerStanceOffset->Update(dT, mRequestedStanceOffset);
}

} // namespace Camera
} // namespace Sk8

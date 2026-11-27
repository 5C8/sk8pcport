// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game camera controller: picks shots for the skater (shot manager and camera graph), derives the subject
/// state the shots read from the physics output, and drives the camera rig, frame composer and shake effect.

#include "gamecameracontroller.h"

#include "anchorpoint.h"
#include "cameracompass.h"
#include "cameragraph.h"
#include "framecomposer.h"
#include "gamecameraparameters.h"
#include "LogicalCameraPositioner.h"
#include "shakeeffect.h"
#include "shotdatabase.h"
#include "shotdefinition.h"
#include "shotmanager.h"
#include "camera/basiccamera.h"
#include "camera/cameramanager.h"
#include "be/be.h"
#include "be/be_game.h"
#include "debug/debugoverlay.h"
#include "debug/widget/widgetrenderer.h"
#include "EASTL/internal/smart_ptr.h"
#include "entity/actor.h"
#include "interfaces/iskateranim.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld_ai/state/chasemanager.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_intents.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "physics/physicsworld.h"
#include "physics/phystypes.h"
#include "render/renderman.h"
#include "rw/collision/volumelinequery.h"
#include "rw/math/vpu.h"
#include "rw/math/vpu/detail/matrix33_operation_inline.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/euler.h"
#include "scaffold/core/math/interpolators.h"
#include "scaffold/core/math/math.h"
#include "scaffold/util/singletonholder.h"
#include "scaffold/util/UCOM.h"
#include "sim/sim.h"
#include "trigger/triggervolumegroup.h"
#include "trigger/triggervolumemanager.h"
#include "xcore/impl/print.h"

#include <stdarg.h>
#include <stdio.h>
#include <xboxmath.h>

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > TheXAllocator;

SK8_MOD_offboard(namespace Mods { namespace OffBoard { const rw::math::vpu::Matrix44Affine *OffBoardCameraSubject(const Sk8::Physics::PhysOut *physOut); } })  // MOD(offboard) H27
SK8_MOD_offboard(namespace Mods { namespace OffBoard { rw::math::vpu::Vector3 OffBoardCameraDeckDelta(const Sk8::Physics::PhysOut *physOut); } })  // MOD(offboard) H42
namespace Sk8 {
namespace Camera {

// Defined (static) in CameraManager.cpp, which the camera_lib unity build includes before this file: debug drawing
// is skipped while the camera updates in jobs.
extern cVarBoolRef kbEnableMultithreadedCamera;

/// The stack and result buffer sizes of the camera's collision line query.
enum
{
    kLineQueryStackMax = 128,
    kLineQueryResultBufferSize = 128,
};

/// Debug output positions of the variable debugging (StartVariableDebugging and the sections after it).
enum
{
    kDebugVariableLeft = 50,
    kDebugVariableTop = 480,
    kDebugVariableBottom = 696,
    kDebugVariableLineHeight = 16,
    kDebugVariableColumnWidth = 340,
    kDebugVariableValueOffset = 240,
};

const float GameCameraController::kMediumSize = 35.0f;
static cVarBoolRef kbShowCameraFrustum("Camera_Debug", "kbShowCameraFrustum", "Show camera frustum", false, NULL);
static cVarBoolRef kbUsePhysOutCamera("Camera_Debug", "kbUsePhysOutCamera", "Use PhysOut Camera", false, NULL);
static cVarBoolRef kbShowMirroring("Camera_Debug", "kbShowMirroring", "Show mirroring", false, NULL);
static cVarBoolRef kbNPCChaseTest("Camera_Debug", "kbNPCChaseTest", "NPC Chase Test", false, NULL);
static cVarBoolRef kbShowAnchorDebug("Camera_Debug", "kbShowAnchorDebug", "Show anchor debug", false, NULL);
static cVarBoolRef kbShowTransferAngleDebug("Camera_Debug", "kbShowTransferAngleDebug", "Show transfer angle debug", false, NULL);
static cVarBoolRef kbShowConditionValues("Camera_Debug", "kbShowConditionValues", "Show condition values", false, NULL);
static cVarBoolRef kbShowParameterValues("Camera_Debug", "kbShowParameterValues", "Show parameter values", false, NULL);
static cVarBoolRef kbShowDebugInfo("Camera_Debug", "kbShowDebugInfo", "Show debug info", false, NULL);
static cVarBoolRef kbShowCompassDebug("Camera_Debug", "kbShowCompassDebug", "Show compass debug", false, NULL);
static cVarBoolRef kbShowShotChanges("Camera_Debug", "kbShowShotChanges", "Show camera path", false, NULL);
static cVarBoolRef kbShowFrontsideAngle("Camera_Debug", "kbShowFrontsideAngle", "Show frontside angle", false, NULL);
static cVarBoolRef kbShowFourThreeLimits("Camera_Debug", "kbShowFourThreeLimits", "Show 4:3 limits", false, NULL);
static cVarBoolRef kbShowThirds("Camera_Debug", "kbShowThirds", "Show thirds", false, NULL);
static cVarBoolRef kbShowReferencePoint("Camera_Debug", "kbShowReferencePoint", "Show reference point", false, NULL);
static cVarBoolRef kbShowHorizonLine("Camera_Debug", "kbShowHorizonLine", "Show horizon line", false, NULL);
static cVarBoolRef kbShowBlendDebug("Camera_Debug", "kbShowBlendDebug", "Show blend debug", false, NULL);
static cVarBoolRef kbShowShotHeading("Camera_Debug", "kbShowShotHeading", "Show shot heading", false, NULL);
static cVarBoolRef kbShowTurning("Camera_Debug", "kbShowTurning", "Show turning values", false, NULL);
static cVarIntRef kCameraNotReadyDuration("Camera", "kCameraNotReadyDuration", "Camera not ready duration", 30, 0, 300, NULL);

/**
  \brief Creates the controller of a camera set: the camera graph and shot definitions of the set, the rig, frame
         composer, shake effect, compass, anchor points and interpolators, and a collision line query.
  \param parameters            The game camera parameters.
  \param actor                 The skater followed (may be set later, SetActor).
  \param grindDetectorEnabled  Unused.
  \param avoidanceType         The rig's collision avoidance type.
  \param cameraSetName         The camera set: script/camera/<set>_cameragraph.xml and camera\<set>_definitions.lua.
*/
// 0x829AB010
GameCameraController::GameCameraController(const GameCameraParameters *parameters, const Sk8::Actor *actor, bool grindDetectorEnabled, Rig::AvoidanceType avoidanceType, const char *cameraSetName)
: mHeadingMirroringTracker(kUpdateTime, 1.0f, 0.0f)
, mFramingMirroringTracker(kUpdateTime, 1.0f, 0.0f)
, mParameters(parameters)
, mActor(actor)
{
    char cameraGraphFilename[128];
    char defintionsFilename[128];
    sprintf(cameraGraphFilename, "script/camera/%s_cameragraph.xml", cameraSetName);
    sprintf(defintionsFilename, "camera\\%s_definitions.lua", cameraSetName);

    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Camera);
    const rw::ResourceDescriptor desc = rw::collision::VolumeLineQuery::GetResourceDescriptor(kLineQueryStackMax, kLineQueryResultBufferSize);
    mLineQueryResource = allocator.Allocate(desc, NULL);
    mLineQuery = rw::collision::VolumeLineQuery::Initialize(mLineQueryResource, kLineQueryStackMax, kLineQueryResultBufferSize);

    mTransitionResolver = new (kMemCategory_Camera, "CameraGraph", EA::Allocator::MEM_PERM) CameraGraph(actor, this, cameraGraphFilename);
    mShotManager = new (kMemCategory_Camera, "ShotManager", EA::Allocator::MEM_PERM) ShotManager(mParameters, this, defintionsFilename);
    mFrameComposer = new (kMemCategory_Camera, "FrameComposer", EA::Allocator::MEM_PERM) FrameComposer(mParameters, mActor);
    mShakeEffect = new (kMemCategory_Camera, "ShakeEffect", EA::Allocator::MEM_PERM) ShakeEffect(mParameters);
    mCameraCompass = new (kMemCategory_Camera, "CameraCompass", EA::Allocator::MEM_PERM) CameraCompass(mParameters);
    mCameraCompassOutput = new (kMemCategory_Camera, "CameraCompassOutput", EA::Allocator::MEM_PERM) CameraCompassOutput;
    mRig = new (kMemCategory_Camera, "Rig", EA::Allocator::MEM_PERM) Rig(mParameters, avoidanceType, mOctreeLineQueryBuffer, mLineQuery);

    mAnchorPoints[AP_SKATEBOARD] = new (kMemCategory_Camera, "SkateboardAnchorPoint", EA::Allocator::MEM_PERM) SkateboardAnchorPoint;
    mAnchorPoints[AP_HIPS] = new (kMemCategory_Camera, "HipsAnchorPoint", EA::Allocator::MEM_PERM) HipsAnchorPoint;
    mAnchorPoints[AP_AIR] = new (kMemCategory_Camera, "AirAnchorPoint", EA::Allocator::MEM_PERM) AirAnchorPoint;
    mAnchorPoints[AP_GRIND] = new (kMemCategory_Camera, "GrindAnchorPoint", EA::Allocator::MEM_PERM) GrindAnchorPoint;
    mAnchorPoints[AP_WORLD] = new (kMemCategory_Camera, "WorldAnchorPoint", EA::Allocator::MEM_PERM) WorldAnchorPoint;
    mInterpolators[0] = new (kMemCategory_Camera, "LinearInterpolator", EA::Allocator::MEM_PERM) Math::LinearInterpolator;
    mInterpolators[1] = new (kMemCategory_Camera, "SCurveInterpolator", EA::Allocator::MEM_PERM) Math::SCurveInterpolator;

    mShakeEffect->Load("camera/1.shk");

    Reset();
}

/**
  \brief Deletes what the constructor created and frees the line query's resource.
*/
// 0x829A8C78
GameCameraController::~GameCameraController()
{
    delete mTransitionResolver;
    delete mShotManager;
    delete mFrameComposer;
    delete mShakeEffect;
    delete mCameraCompass;
    delete mCameraCompassOutput;
    delete mRig;
    delete mInterpolators[0];
    delete mInterpolators[1];

    for (int i = 0; i < NUM_ANCHOR_POINTS; ++i)
    {
        delete mAnchorPoints[i];
    }

    TheXAllocator::Get().GetResourceAllocator(kMemCategory_Camera).Free(mLineQueryResource);
}

/**
  \brief Resets the subject state: anchored on the skateboard, no incline, trajectory or turning, a hard cut and a
         teleport pending, the camera not ready, and the aspect ratio of the display (16:9 or 4:3).
*/
// 0x82977E30
void GameCameraController::Reset()
{
    mAnchorPointTime = rw::math::fpu::MAX_FLOAT;
    mMaximumPredictorHeight = 0.0f;
    mTimeSinceInAir = rw::math::fpu::MAX_FLOAT;
    mHeadingFollowsModelTime = 5.0f;
    mTrajectoryLandingHeight = 0.0f;
    mTrajectoryHeightDistanceRatio = 0.0f;
    mPhysOut = NULL;
    mCurrentAnchorPointID = AP_SKATEBOARD;
    mPreviousAnchorPointID = AP_SKATEBOARD;
    mAnchorJustChanged = false;
    mSubjectOnGroundPrevious = false;
    mFrontside = false;
    mFrontsideAngle = Math::Angle(0.0f);
    mReentry = false;
    mReadPredictorHeight = false;
    mMirroredStance = false;
    mTeleportRequested = false;
    mInclineDownhillHeading = Math::Angle(0.0f);
    mInclineAngle = Math::Angle(0.0f);
    mInclineAngleAbs = Math::Angle(0.0f);
    mInclineAbsAtLaunch = Math::Angle(0.0f);
    mInclineAtLanding = Math::Angle(0.0f);
    mInclineAbsAtLanding = Math::Angle(0.0f);
    mInclineAlignmentAngle = Math::Angle(0.0f);
    mTransferAngle = 0.0f;
    mDistanceAtLaunch = 0.0f;
    mTurningTime = 0.0f;
    mTurningCentredTime = 0.0f;
    mTeleported = true;
    mCameraReady = false;
    mHardCut = true;
    mTrajValidPrevious = false;
#if !defined(EA_PLATFORM_XENON)
    // PC: 16:9 at every aspect. The projection keeps the 16:9 horizontal field of view below 16:9 (Vert+,
    // ViewCamera::ProjectionAspect); the console's wider 4:3 lens made up for its cropped 4:3 picture.
    mAspectRatio = 16.0f / 9.0f;
#else
    mAspectRatio = Sk8::Render::GfxMan->IsWidescreen() ? 16.0f / 9.0f : 4.0f / 3.0f;
#endif
    mUpdateCounter = 0;
    mDebugVariableX = 0;
    mDebugVariableY = 0;
    mGrindAnticipationTime = 0.0f;
    mPreviousHeading = 0.0f;
    mMotionBlurMultiplier = 1.0f;
    mOpacity = 1.0f;
    mAnchorPos = mAnchorPosPrevious = mAnchorVelocity = mAnchorVelocityPrevious = mLaunchPos = mWorldAnchorPos = mCameraVelocity = mSubjectVelocityPrevious = rw::math::vpu::GetVector3_Zero();
    mInclineNormal = mTrajectoryLandingNormal = rw::math::vpu::GetVector3_YAxis();
}

/**
  \brief Resolves the shot transitions (the camera graph).
  \param shotEditor  Passed to the resolver.
*/
// 0x82968A08
void GameCameraController::UpdateState(bool shotEditor)
{
    if (mTransitionResolver != NULL)
    {
        mTransitionResolver->Resolve(shotEditor);
    }
}

/**
  \brief Updates the jump data: landing and apex heights, launch position and incline, the landing normal and
         incline, re-entry and transfer angle, and the rig's height blending and landing shake.
  \param dT  Frame time.
*/
// 0x82998760
void GameCameraController::UpdateTrajectoryData(const float dT)
{
    const Sk8::Physics::PhysOut *physOut = mPhysOut;
    mTrajectoryLandingHeight = physOut->GetAir()->GetTrajCollPosition().GetY() - physOut->GetGround()->GetLastGroundPos().GetY();
    mMaximumPredictorHeight = physOut->GetAir()->GetTrajApex().GetY() - physOut->GetAir()->GetTrajStartPosition().GetY();
    mMaximumPredictorHeightTime = physOut->GetAir()->GetTotalTimeToApex();
    mLaunchPos = physOut->GetAir()->GetTrajStartPosition();
    if (mDistanceAtLaunch == 0.0f)
    {
        mTrajectoryHeightDistanceRatio = 0.0f;
    }
    else
    {
        mTrajectoryHeightDistanceRatio = mMaximumPredictorHeight / mDistanceAtLaunch;
    }

    mTrajectoryLandingNormal = mPhysOut->GetAir()->GetTrajCollNormal();
    rw::math::vpu::Vector3 launchUp = mPhysOut->GetGround()->GetLastValidGroundUpVector();
    mInclineAbsAtLaunch = Math::Angle(rw::math::vpu::ACos(rw::math::vpu::VecFloat(rw::math::fpu::Clamp<float>(launchUp.GetY(), -1.0f, 1.0f))));

    mReentry = false;
    if (!GetIsSubjectOnGround() && mPhysOut->GetAir()->GetIsTrajValid())
    {
        if (!mTrajValidPrevious)
        {
            // The camera's distance at take off; GetTrajectoryHeightDistanceRatio relates the jump height to it.
            mDistanceAtLaunch = rw::math::vpu::Magnitude(mRig->GetDesiredCameraPosition() - mPhysOut->GetSkateboardReckoning()->GetDeckPosition()SK8_MOD_offboard( - ::Mods::OffBoard::OffBoardCameraDeckDelta(mPhysOut)));  // MOD(offboard) H42
        }

        mTrajValidPrevious = true;
        rw::math::vpu::Vector3 landingUp = mTrajectoryLandingNormal;
        mInclineAbsAtLanding = Math::Angle(rw::math::vpu::ACos(rw::math::vpu::VecFloat(rw::math::fpu::Clamp<float>(landingUp.GetY(), -1.0f, 1.0f))));

        // Launched off a steep incline (over 70 degrees) onto one over 30 degrees: a re-entry (a vert ramp).
        if (mInclineAbsAtLaunch.Radians() > 1.2217305f && mInclineAbsAtLanding.Radians() > 0.5235988f)
        {
            mReentry = true;
        }

        UpdateTransferAngle();
    }
    else
    {
        mTrajValidPrevious = false;
    }

    const rw::math::vpu::Matrix33 skateboardFlatMtx = GetSkateboardFlatMtx();
    const rw::math::vpu::Matrix44Affine inverseMtx(skateboardFlatMtx.GetX(), skateboardFlatMtx.GetY(), skateboardFlatMtx.GetZ(), rw::math::vpu::GetVector3_Zero());
    const rw::math::vpu::Vector3 localNormal = rw::math::vpu::TransformPoint(mTrajectoryLandingNormal, rw::math::vpu::Inverse(inverseMtx));
    mInclineAtLanding = Math::Angle(-rw::math::vpu::ASin(localNormal.GetZ()));

    mRig->SetFollowSubjectInAir(mShotManager->GetInterpolatedShot()->GetToggleParameterValue(FollowSubjectInAir));

    const bool onGround = GetIsSubjectOnGround();
    if (!onGround)
    {
        if (!mRig->GetIsBlendingToHeight() && mPhysOut->GetAir()->GetIsTrajValid())
        {
            // Blend the rig's height to the predicted landing height, unless the camera or the anchor would hit
            // something on the way (then follow the subject).
            if (mTrajectoryLandingHeight > -3.0f)
            {
                const float collisionTime = mPhysOut->GetAir()->GetTrajCollisionTime();
                if (!mTeleported && mRig->GetSubjectStatePrevious() != Rig::SS_GRINDING && !CheckAirCameraCollision() && !CheckAirAnchorCollision())
                {
                    mRig->SetBlendReferenceHeight(mTrajectoryLandingHeight, collisionTime);
                }
                else
                {
                    mRig->SetFollowSubjectInAir(true);
                }
            }

            mReadPredictorHeight = true;
        }
    }

    if (onGround && !mSubjectOnGroundPrevious && !mRig->GetIsColliding())
    {
        // Just landed.
        mShakeEffect->Tremor(mTrajectoryLandingNormal, mSubjectVelocityPrevious);
        mTrajectoryLandingHeight = 0.0f;
    }

    mSubjectOnGroundPrevious = onGround;
    mSubjectVelocityPrevious = mRig->GetSubjectVelocity();

    if (kbShowConditionValues)
    {
        DrawConditionValues();
    }
}

/**
  \brief The transfer angle: the heading difference between the incline normals at launch (the last valid ground)
         and at landing (the trajectory's collision); PI when either surface is (nearly) flat.
*/
// 0x8298AEE8
void GameCameraController::UpdateTransferAngle()
{
    bool launchValid = false;
    bool landingValid = false;
    Math::Angle launchNormalHeading(0.0f);
    Math::Angle landingNormalHeading(0.0f);

    rw::math::vpu::Vector3 launchUp = mPhysOut->GetGround()->GetLastValidGroundUpVector();
    rw::math::vpu::Vector3 landingUp = mPhysOut->GetAir()->GetTrajCollNormal();

    if (launchUp.GetY() < 0.99f)
    {
        launchNormalHeading = Math::Angle(Math::EulerXYZFromNormalizedVector(launchUp, 0.0f).GetY());
        launchValid = true;
    }

    if (landingUp.GetY() < 0.99f)
    {
        landingNormalHeading = Math::Angle(Math::EulerXYZFromNormalizedVector(landingUp, 0.0f).GetY());
        landingValid = true;
    }

    if (launchValid && landingValid)
    {
        mTransferAngle = rw::math::fpu::Abs((landingNormalHeading - launchNormalHeading).Radians());
    }
    else
    {
        mTransferAngle = rw::math::fpu::PI;
    }

    if (kbShowTransferAngleDebug)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText2D(400, 260, xcore::tRGBA::kOrange, false, "launchNormalHeading: %0.2fdeg", launchNormalHeading.Degrees());
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText2D(400, 280, xcore::tRGBA::kOrange, false, "landingNormalHeading: %0.2fdeg", landingNormalHeading.Degrees());
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText2D(400, 300, xcore::tRGBA::kOrange, false, "mTransferAngle: %0.2fdeg", rw::math::fpu::RadToDeg(mTransferAngle));
    }
}

/**
  \brief How far through the jump the subject is: 0 at take off to 1 at landing (1 on the ground, 0 without a
         jump height).
*/
// 0x82978000
float GameCameraController::GetTrajectoryProgress()
{
    if (GetIsSubjectOnGround())
    {
        return 1.0f;
    }

    if (mMaximumPredictorHeight > 0.0f)
    {
        const Sk8::Physics::PhysOut_Air *air = mPhysOut->GetAir();
        const float progress = (air->GetTrajTotalTime() > 0.0f) ? (air->GetTrajTotalTime() - air->GetTrajCollisionTime()) / air->GetTrajTotalTime() : 1.0f;
        return rw::math::fpu::Clamp(progress, 0.0f, 1.0f);
    }

    return 0.0f;
}

/**
  \brief The jump progress warped around the apex: 0 to 1 up to twice the time to the apex, then 1 to 2 until the
         landing (on the ground: 0 if it was on the ground the last update, else 1).
*/
// 0x82978110
float GameCameraController::GetTrajectoryProgressWarped()
{
    if (GetIsSubjectOnGround())
    {
        return mSubjectOnGroundPrevious ? 0.0f : 1.0f;
    }

    if (mMaximumPredictorHeight > 0.0f)
    {
        const Sk8::Physics::PhysOut_Air *air = mPhysOut->GetAir();
        if ((air->GetIsTrajValid() ? air->GetTrajTotalTime() : 0.0f) >= mMaximumPredictorHeightTime)
        {
            const float twiceApexTime = mMaximumPredictorHeightTime * 2.0f;
            const float totalTime = air->GetIsTrajValid() ? air->GetTrajTotalTime() : 0.0f;
            if (air->GetTimeInKnownAir() <= twiceApexTime)
            {
                return air->GetTimeInKnownAir() / twiceApexTime;
            }
            return rw::math::fpu::Clamp((air->GetTimeInKnownAir() - twiceApexTime) / (totalTime - twiceApexTime) + 1.0f, 1.0f, 2.0f);
        }
    }

    return 0.0f;
}

/**
  \brief Updates the camera: the physics output of the actor, the subject heading, the camera graph (every other
         update, alternating between the controllers), the subject state the shots read, the rig and the frame.
  \param dT          Frame time.
  \param index       The controller's index (0 draws the current shot).
  \param shotEditor  The shot editor drives the camera: no subject state update, no shake.
*/
// 0x829AF350
void GameCameraController::Update(const float dT, int index, bool shotEditor)
{
    mHardCut = false;
    mCameraReady = false;

    if (mActor == NULL)
    {
        return;
    }

    ++mUpdateCounter;
    const Sk8::Physics::PhysOut *physOut = mActor->GetPhysOut();
    mRig->SetPhysOut(physOut);
    mPhysOut = physOut;
    mActor->WriteCamPlayerDataTo(mRig->GetCamPlayerDataForWrite());
    for (int i = 0; i < NUM_ANCHOR_POINTS; ++i)
    {
        mAnchorPoints[i]->SetPhysOut(physOut);
        mAnchorPoints[i]->SetCamPlayerData(mRig->GetCamPlayerData());
    }

    UpdateSubjectHeading(dT);

    if (mPhysOut->GetState()->GetHasJustTeleported())
    {
        mTeleportRequested = true;
    }

    // The controllers share the camera graph work: each resolves it on every other update.
    if (mTransitionResolver != NULL && ((index ^ mUpdateCounter) & 1) == 0)
    {
        mTransitionResolver->Update(dT);
    }

    StartVariableDebugging();

    if (mShotManager->GetCurrentShot() == NULL)
    {
        return;
    }

    if (!shotEditor)
    {
        UpdateTurningTime(dT);
        UpdateTurningCentredTime(dT);
        UpdateMirroredStance();
        UpdateMirroringMultiplier(dT);
        UpdateTrajectoryData(dT);
        UpdateInclineAngle();

        if (kbShowMirroring)
        {
            Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
            if (!kbEnableMultithreadedCamera)
                overlay.DrawText2D(400, 260, xcore::tRGBA::kOrange, false, "heading %0.2f", mRig->GetHeadingMirroringMultiplier());
            if (!kbEnableMultithreadedCamera)
                overlay.DrawText2D(400, 280, xcore::tRGBA::kOrange, false, "framing %0.2f", mRig->GetFramingMirroringMultiplier());
        }

        if (kbShowTurning)
        {
            Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
            if (!kbEnableMultithreadedCamera)
                overlay.DrawText2D(400, 280, xcore::tRGBA::kOrange, true, "GetAnimationTurn() %0.2f", GetAnimationTurn());
            if (!kbEnableMultithreadedCamera)
                overlay.DrawText2D(400, 300, xcore::tRGBA::kOrange, true, "GetAnimationInputLean() %0.2f", GetAnimationInputLean());
            if (!kbEnableMultithreadedCamera)
                overlay.DrawText2D(400, 320, xcore::tRGBA::kOrange, true, "GetAnimationTargetLean() %0.2f", GetAnimationTargetLean());
        }
    }

    // After a teleport (or a reset) the heading follows the model for a while: instant shot changes, no blur.
    mHeadingFollowsModelTime = rw::math::fpu::Max(mHeadingFollowsModelTime - dT, 0.0f);
    mHardCut = mHardCut || mHeadingFollowsModelTime > 0.0f;

    UpdateRig(dT, shotEditor, index == 0);

    mHardCut = mHardCut || mRig->GetIsHardCut();
    if (mTeleportRequested)
    {
        Teleport();
    }
    else if (GetIsSubjectOnGround())
    {
        mTeleported = false;
    }

    mShotManager->SetInstantShotChange(mHeadingFollowsModelTime > 0.0f);

    DrawScreenGuides();
    if (index == 0)
    {
        DrawCurrentShot(false);
    }

    if (mUpdateCounter > static_cast<unsigned int>(kCameraNotReadyDuration))
    {
        mCameraReady = true;
    }

    mFrame.SetHardCut(mHardCut);
    mFrame.SetNearPlane(mParameters->mNearClippingDistanceMin);

    if (kbShowCameraFrustum)
    {
        BasicCamera camera;
        camera.SetFOVY(mFrame.GetFOV());
        camera.SetNearPlane(mFrame.GetNearPlane());
        camera.SetMatrix(mFrame.GetMatrix());
        camera.DebugDraw();
    }
}

/**
  \brief Updates the rig from the shot: the landing shake for a grind, the shot time, the subject matrix, the
         requested heading, elevation, arm length, smoothing and framing of the shot, then the rig and the frame
         (with the shake), the camera velocity and angular velocity.
  \param dT                      Frame time.
  \param shotEditor              The shot editor drives the camera: its current shot, no shake.
  \param retryWhilstPositioning  Passed to the rig.
*/
// 0x829AE2C8
void GameCameraController::UpdateRig(const float dT, bool shotEditor, const bool retryWhilstPositioning)
{
    const float invDT = (dT == 0.0f) ? 1.0f : 1.0f / dT;

    // Starting a grind gives a one-shot shake (unless the camera is colliding).
    if (mRig->GetSubjectState() == Rig::SS_GRINDING && mRig->GetSubjectStatePrevious() != Rig::SS_GRINDING && !mRig->GetIsColliding())
    {
        mShakeEffect->Tremor(mParameters->mShakeGrindMagnitude);
    }

    if (mTransitionResolver != NULL)
    {
        mTransitionResolver->Resolve(shotEditor);
    }

    const bool updated = mShotManager->UpdateTime(this, dT, shotEditor);

    if (!shotEditor)
    {
        UpdateRigSubjectMatrix(dT);
    }

    mFrameComposer->SetAnchorPos(mRig->GetSubjectDummyMatrix().GetW());

    ShotInstance *shot;
    if (shotEditor)
    {
        shot = mShotManager->GetCurrentShot();
    }
    else
    {
        shot = const_cast<ShotInstance *>(mShotManager->GetInterpolatedShot());
    }

    if (kbShowParameterValues && !shotEditor)
    {
        shot->DrawParameterValues(this);
    }

    // The arm's heading and elevation from the shot's world arm orientation.
    const rw::math::vpu::Matrix33 armMtx = rw::math::vpu::Matrix33FromQuaternion(shot->GetQuaternionParameterValue(WorldArmOrientation));
    const rw::math::vpu::Vector3 armEuler = Math::EulerXYZFromNormalizedVector(armMtx.GetZ(), 0.0f);
    const float heading = armEuler.GetY();
    const float elevation = -armEuler.GetX();

    const bool fakie = mPhysOut->GetAnimation()->GetIsRidingFakie();
    UpdateAvoidanceType();
    mRig->SetAvoidanceOverride(shot->GetDiscreteParameterValue<CompassNorthID>(CompassNorth) == CN_LOCKED);
    mRig->SetVelocityCompassNorth(mCameraCompassOutput->mVelocityBasedHeading);
    mRig->SetIsInterpolating(updated);
    mRig->SetRequestedElevation(elevation);
    SK8_MOD_highcam(if (!shotEditor) ::Mods::HighCam::UpdateDropPredictor(this, dT);)  // MOD(highcam) HC8: Skate 3's drop predictor
    mRig->SetRequestedHeading(heading);
    mRig->SetRequestedArmLength(shot->GetFloatParameterValue(ArmLength));
    mRig->SetIncline(mInclineAngle);
    mRig->SetIsRidingFakie(fakie);

    if (mHeadingFollowsModelTime > 0.0f)
    {
        SetMotionBlurMultiplier(0.0f);
    }
    else
    {
        SetMotionBlurMultiplier(shot->GetFloatParameterValue(updated ? TransitionBlur : ShotBlur));
    }

    // A locked compass north is not mirrored.
    const bool lockedNorth = shot->GetDiscreteParameterValue<CompassNorthID>(CompassNorth) == CN_LOCKED;
    const float headingMirroring = lockedNorth ? 1.0f : mHeadingMirroringTracker.GetValue();
    const float framingMirroring = lockedNorth ? 1.0f : mFramingMirroringTracker.GetValue();
    mRig->SetHeadingMirroringMultiplier(headingMirroring);
    mRig->SetFramingMirroringMultiplier(framingMirroring);
    mRig->SetCollisionHint(shot->GetDiscreteParameterValue<CollisionHint>(Collision));
    mRig->SetHeadingSmoothing(shot->GetFloatParameterValue(DirectionSmoothing));
    mRig->SetElevationSmoothing(shot->GetFloatParameterValue(ElevationSmoothing));
    mRig->SetPanSmoothing(shot->GetFloatParameterValue(PanSmoothing));
    mRig->SetTiltSmoothing(shot->GetFloatParameterValue(TiltSmoothing));
    mRig->SetRoll(mFrameComposer->GetRoll());

    mRig->DoUpdate(mActor, dT, shotEditor, retryWhilstPositioning);

    mOpacity = shot->GetFloatParameterValue(Opacity);
    mCameraVerticalFOV = CameraManager::GetVerticalFOVFromLensSize(shot->GetFloatParameterValue(LensLength), kMediumSize, mAspectRatio);

    // The camera orientation: the framing of the previous and the current shot, blended over the transition.
    const ShotInstance *previousShot = mShotManager->GetPreviousShot();
    const ShotInstance *currentShot = mShotManager->GetCurrentShot();
    rw::math::vpu::Quaternion targetQuat;
    if (previousShot != NULL && currentShot != NULL)
    {
        float framingInterpolation = 1.0f;
        if (currentShot != NULL && mShotManager->GetTransitionDuration() > 0.0f)
        {
            framingInterpolation = mShotManager->GetInterpolationAmount();
        }

        // Never set: DoFraming does not read the previous rotation (the binary passes an unset stack slot).
        rw::math::vpu::Quaternion previousQuat;
        const rw::math::vpu::Vector3 cameraPos = mRig->GetDesiredCameraPosition();
        targetQuat = mFrameComposer->DoFraming(dT, previousQuat, *previousShot, *currentShot, framingInterpolation, mRig->GetSubjectMatrix().GetW(), cameraPos, mAspectRatio, mRig->GetFramingMirroringMultiplier());
    }
    else
    {
        targetQuat = rw::math::vpu::GetQuaternion_Identity();
    }

    mRig->SetCameraOrientationTarget(targetQuat);
    mRig->DoFramingUpdate(dT, shotEditor);

    Rig *rig = mRig;
    const rw::math::vpu::Matrix44Affine lastCameraMatrix = mFrame.GetMatrix();
    rw::math::vpu::Matrix44Affine cameraMatrix = rig->GetCameraGlobalTransform(false);
    mCameraVelocity = (cameraMatrix.GetW() - lastCameraMatrix.GetW()) * invDT;

    // The angular velocity: the euler angle change since the last update, each angle wrapped to [-PI, PI).
    const rw::math::vpu::Vector3 previousEuler = rw::math::vpu::EulerXYZFromMatrix33(rw::math::vpu::Matrix33(lastCameraMatrix.GetX(), lastCameraMatrix.GetY(), lastCameraMatrix.GetZ()));
    const rw::math::vpu::Vector3 currentEuler = rw::math::vpu::EulerXYZFromMatrix33(rw::math::vpu::Matrix33(cameraMatrix.GetX(), cameraMatrix.GetY(), cameraMatrix.GetZ()));
    mCameraAngularVelocity = currentEuler - previousEuler;
    mCameraAngularVelocity.SetX(Math::Angle(mCameraAngularVelocity.GetX()));
    mCameraAngularVelocity.SetY(Math::Angle(mCameraAngularVelocity.GetY()));
    mCameraAngularVelocity.SetZ(Math::Angle(mCameraAngularVelocity.GetZ()));
    mCameraAngularVelocity = mCameraAngularVelocity * invDT;

    const rw::math::vpu::Vector3 subjectVelocity = rig->GetSubjectVelocity();
    const float subjectSpeed = rw::math::vpu::Magnitude(rw::math::vpu::Vector3(subjectVelocity.GetX(), 0.0f, subjectVelocity.GetZ()));
    const bool shake = !rig->GetCamPlayerData()->mIsWipingOut && !rig->GetIsColliding();

    if (shotEditor)
    {
        mFrame.SetMatrix(cameraMatrix);
    }
    else
    {
        const float subjectDistance = rw::math::vpu::Magnitude(rig->GetSubjectMatrix().GetW() - cameraMatrix.GetW());
        mFrame.SetMatrix(mShakeEffect->Apply(dT, subjectSpeed, subjectDistance, cameraMatrix, shake));
        mRig->SetShakeOffset(mShakeEffect->GetTranslationOffset());
    }

    if (mHardCut || mPhysOut->GetState()->GetHasJustTeleported())
    {
        mFrame.SetMatrixPrevious(mFrame.GetMatrix());
    }
    else
    {
        mFrame.SetMatrixPrevious(lastCameraMatrix);
    }
}

/**
  \brief Teleports the camera with the subject: the heading follows the model for 0.3 s, the shot interpolation
         completes and the rig jumps; a hard cut.
*/
// 0x829A4640
void GameCameraController::Teleport()
{
    mHeadingFollowsModelTime = 0.3f;
    UpdateSubjectHeading(kUpdateTime);
    mShotManager->CompleteInterpolation();
    mRig->Teleport();
    mHardCut = true;
    mTeleported = true;
    mTeleportRequested = false;
}

/**
  \brief Picks the anchor point of the current shot (the skateboard, air or grind anchor for a skateboard shot, the
         hips for a player shot, the world anchor) and sets the rig's subject matrix, velocity and angular velocity
         from it.
  \param dT  Frame time.
*/
// 0x82998ED8
void GameCameraController::UpdateRigSubjectMatrix(const float dT)
{
    ShotInstance *shot = mShotManager->GetCurrentShot();
    if (shot == NULL)
    {
        return;
    }

    rw::math::vpu::Vector3 angularVelocity = rw::math::vpu::GetVector3_Zero();
    switch (shot->GetDiscreteParameterValue<AnchorID>(Anchor))
    {
        case AN_SKATEBOARD:
            if (mRig->GetSubjectState() == Rig::SS_GRINDING)
            {
                SetAnchorSource(AP_GRIND);
            }
            else if (mPhysOut->GetAir()->GetIsTrajValid())
            {
                SetAnchorSource(AP_AIR);
            }
            else
            {
                SetAnchorSource(AP_SKATEBOARD);
            }
            angularVelocity = mPhysOut->GetSkateboardMotion()->GetDeckAngularVelocity();
            break;

        case AN_PLAYER:
            SetAnchorSource(AP_HIPS);
            break;

        case AN_WORLD:
            SetAnchorSource(AP_WORLD);
            break;
        SK8_MOD_offboard(case 5: SetAnchorSource(AP_SKATEBOARD); break;)  // MOD(offboard) H30
    }

    UpdateAnchor(dT);
    mRig->SetSubjectVelocity(mAnchorVelocity);
    mRig->SetSubjectAngularVelocity(angularVelocity);

    rw::math::vpu::Matrix44Affine subjectMtx = SK8_MOD_offboard(::Mods::OffBoard::OffBoardCameraSubject(mPhysOut) ? *::Mods::OffBoard::OffBoardCameraSubject(mPhysOut) :) mPhysOut->GetSkateboardReckoning()->GetEffectiveTransform();  // MOD(offboard) H27
    subjectMtx.SetW(mAnchorPos);
    mRig->SetSubjectMatrix(subjectMtx);
}

/**
  \brief Feeds the camera compass with the subject state (incline normals, the subject transform, the trajectory
         and grind direction) and copies its headings to the compass output.
  \param dT  Frame time (0 after a teleport).
*/
// 0x829A1080
void GameCameraController::UpdateSubjectHeading(const float dT)
{
    CameraCompassInput input;
    const Sk8::Physics::PhysOut *physOut = mPhysOut;
    input.mInclineNormal = mInclineNormal;
    input.mLandingInclineNormal = mInclineNormal;
    input.mGrindDir = physOut->GetGrinds()->GetGrindPrimitiveDir();
    input.mIsGrinding = physOut->GetGrinds()->GetIsGrinding();

    if (physOut->GetAir()->GetIsTrajValid())
    {
        input.mLandingInclineNormal = physOut->GetAir()->GetTrajCollNormal();
        mTimeSinceInAir = 0.0f;
    }
    else
    {
        mTimeSinceInAir += dT;
    }

    input.mZeroVelocity = mHeadingFollowsModelTime > 0.0f;

    if (physOut->GetState()->GetIsWipingOut())
    {
        // Wiping out: the hips, looking where they point.
        const Sk8::Physics::PhysOut_Skeleton *skeleton = physOut->GetSkeleton();
        input.mSubjectTransform = Math::Matrix44AffineFromLookAtUpEyePos(skeleton->GetSkeletonHipsPos() + skeleton->GetSkeletonHipsLook(), rw::math::vpu::GetVector3_YAxis(), skeleton->GetSkeletonHipsPos());
    }
    else
    {
        input.mSubjectTransform = SK8_MOD_offboard(::Mods::OffBoard::OffBoardCameraSubject(physOut) ? *::Mods::OffBoard::OffBoardCameraSubject(physOut) :) physOut->GetSkateboardReckoning()->GetEffectiveTransform();  // MOD(offboard) H27
    }

    physOut = mPhysOut;
    input.mSubjectAngularVelocity = SK8_MOD_offboard(::Mods::OffBoard::OffBoardCameraBoardPoint(physOut) ? rw::math::vpu::GetVector3_Zero() :) physOut->GetSkateboardMotion()->GetDeckAngularVelocity();  // MOD(offboard) H43: no deck spin off board
    const bool trajValid = physOut->GetAir()->GetIsTrajValid();
    input.mSubjectIsOnGround = !trajValid;
    input.mOverrideVelocity = physOut->GetState()->GetPhysicsState() == Sk8::Physics::PHYSICS_STATE_GROUND_ANIMATION || mTimeSinceInAir < 0.3f;
    input.mIsWipingOut = physOut->GetState()->GetIsWipingOut();
    input.mVelocityChangeResponseSpeed = mParameters->mHeadingChangeResponseSpeed;
    input.mDrawDebug = kbShowCompassDebug;
    input.mIsWipeOutOver = physOut->GetSkeleton()->GetIsWipeoutOver();

    if (trajValid)
    {
        const Sk8::Physics::PhysOut_Air *air = physOut->GetAir();
        input.mTrajectoryFraction = rw::math::fpu::Clamp(air->GetTimeInKnownAir() / (air->GetTrajCollisionTime() + air->GetTimeInKnownAir()), 0.0f, 1.0f);
        input.mTrajectoryStart = air->GetTrajStartPosition();
        input.mTrajectoryEnd = air->GetTrajCollPosition();
    }
    else
    {
        input.mTrajectoryFraction = 0.0f;
        input.mTrajectoryStart = input.mTrajectoryEnd = rw::math::vpu::GetVector3_Zero();
    }

    if (physOut->GetGrinds()->GetIsGrinding())
    {
        input.mTrajectoryTargetHeading = physOut->GetGrinds()->GetGrindPrimitiveDir();
    }
    else if (trajValid)
    {
        input.mTrajectoryTargetHeading = physOut->GetAir()->GetTrajTargetHeading();
    }
    else
    {
        input.mTrajectoryTargetHeading = rw::math::vpu::Normalize(SK8_MOD_offboard(::Mods::OffBoard::OffBoardCameraBoardPoint(physOut) ? physOut->GetSystemReckoning()->GetCentreOfMassVelocity() :) physOut->GetSkateboardMotion()->GetDeckVelocity());  // MOD(offboard) H43: the skater's velocity off board
    }

    mCameraCompass->SetInput(input);
    mCameraCompass->Update(mPhysOut->GetState()->GetHasJustTeleported() ? 0.0f : dT);
    *mCameraCompassOutput = mCameraCompass->GetOutput();
    SK8_MOD_offboard(::Mods::OffBoard::UpdateCameraOffBoard(mRig, mPhysOut, mShotManager->GetCurrentShot() ? (int)mShotManager->GetCurrentShot()->GetDiscreteParameterValue<CompassNorthID>(CompassNorth) : -1, mShotManager->GetCurrentShot() ? mShotManager->GetCurrentShot()->GetName() : NULL, mFrame.GetMatrix().GetW(), mPhysOut->GetState()->GetHasJustTeleported() ? 0.0f : dT);)  // MOD(offboard) H31

    if (kbShowDebugInfo)
    {
        // The velocity (orange), trajectory (white) and incline (green) based headings as arrows from the subject.
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
        const rw::math::vpu::Vector3 start = mRig->GetSubjectMatrix().GetW();

        rw::math::vpu::Matrix33 mtx = rw::math::vpu::Matrix33FromEulerXYZ(rw::math::vpu::Vector3(0.0f, -mCameraCompassOutput->mVelocityBasedHeading, 0.0f));
        if (!kbEnableMultithreadedCamera)
            overlay.DrawArrow(start, start + mtx.GetZ() * 2.0f, xcore::tRGBA::kOrange, xcore::tRGBA::kTransparent, 1);

        if (mPhysOut->GetAir()->GetIsTrajValid())
        {
            overlay.DrawArrow(start, start + mPhysOut->GetAir()->GetTrajTargetHeading() * 2.0f, xcore::tRGBA::kWhite, xcore::tRGBA::kTransparent, 1);
        }

        mtx = rw::math::vpu::Matrix33FromEulerXYZ(rw::math::vpu::Vector3(0.0f, -mCameraCompassOutput->mInclineBasedHeading, 0.0f));
        if (!kbEnableMultithreadedCamera)
            overlay.DrawArrow(start, start + mtx.GetZ() * 2.0f, xcore::tRGBA::kGreen, xcore::tRGBA::kTransparent, 1);
    }
}

/**
  \brief Whether the subject is on the ground for the camera: grinding, or not jumping, not airborne and not more
         than 0.4 s from landing.
*/
// 0x82968A70
bool GameCameraController::GetIsSubjectOnGround()
{
    if (mRig->GetSubjectState() == Rig::SS_GRINDING)
    {
        return true;
    }

    const Sk8::Physics::PhysOut_Air *air = mPhysOut->GetAir();
    return !(air->GetIsStartingToJump() || air->GetIsSkateboardAirborne() || air->GetTrajCollisionTime() > 0.4f);
}

/**
  \brief Tracks the mirroring multipliers (-1 for a mirrored stance on a shot that mirrors for stance, else 1) on
         the ground; the world anchor resets them to 1.
  \param dT  Frame time.
*/
// 0x82999190
void GameCameraController::UpdateMirroringMultiplier(const float dT)
{
    if (mCurrentAnchorPointID == AP_WORLD)
    {
        mHeadingMirroringTracker.SetInitialSubjectValues(1.0f);
        mHeadingMirroringTracker.SetInitialTrackerValues(1.0f, 0.0f, 0.0f);
        mFramingMirroringTracker.SetInitialSubjectValues(1.0f);
        mFramingMirroringTracker.SetInitialTrackerValues(1.0f, 0.0f, 0.0f);
        return;
    }

    float target;
    if (mShotManager->GetCurrentShot()->GetToggleParameterValue(MirrorForStance) && mMirroredStance)
    {
        target = -1.0f;
    }
    else
    {
        target = 1.0f;
    }

    if (GetIsSubjectOnGround())
    {
        mHeadingMirroringTracker.SetSmoothingConstant(0.85f);
        mHeadingMirroringTracker.SetAccelerationClampConstant(500.0f);
        mHeadingMirroringTracker.SetSpeedClamp(100.0f);
        mHeadingMirroringTracker.Update(dT, target);
        mFramingMirroringTracker.SetSmoothingConstant(0.85f);
        mFramingMirroringTracker.SetAccelerationClampConstant(50.0f);
        mFramingMirroringTracker.SetSpeedClamp(15.0f);
        mFramingMirroringTracker.Update(dT, target);
    }
}

/**
  \brief Marks a shot change at the camera position (kbShowShotChanges): a small sphere and the shot's name, kept
         on screen for a while.
  \param shot  The new shot.
*/
// 0x8298B330
void GameCameraController::DebugDrawShotChange(const ShotInstance *shot)
{
    if (kbShowShotChanges)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
        const rw::math::vpu::Vector3 pos = mRig->GetDesiredCameraPosition();
        if (!kbEnableMultithreadedCamera)
            overlay.DrawSphere(pos, 0.01f, xcore::tRGBA::kTransparent, xcore::tRGBA::kOrange, 600);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText3DPersistent(pos, 100.0f, xcore::tRGBA::kOrange, 1200, shot->GetName());
    }
}

/**
  \brief The skateboard's frame on the horizontal plane: z along the board's facing (y removed), y up; the
         identity when the board points straight up or down.
*/
// 0x82968AE8
rw::math::vpu::Matrix33 GameCameraController::GetSkateboardFlatMtx()
{
    rw::math::vpu::Vector3 skateboardDir = (SK8_MOD_offboard(::Mods::OffBoard::OffBoardCameraSubject(mPhysOut) ? *::Mods::OffBoard::OffBoardCameraSubject(mPhysOut) :) mPhysOut->GetSkateboardReckoning()->GetEffectiveTransform()).GetZ();  // MOD(offboard) H27
    skateboardDir.SetY(0.0f);

    rw::math::vpu::Matrix33 mtx;
    if (!rw::math::vpu::IsZero(skateboardDir, rw::math::vpu::VecFloat(rw::math::fpu::EPSILON)))
    {
        const rw::math::vpu::Vector3 up = rw::math::vpu::GetVector3_YAxis();
        const rw::math::vpu::Vector3 forward = rw::math::vpu::Normalize(skateboardDir);
        mtx.SetY(up);
        mtx.SetZ(forward);
        mtx.SetX(rw::math::vpu::Cross(up, forward));
    }
    else
    {
        mtx.SetX(rw::math::vpu::GetVector3_XAxis());
        mtx.SetY(rw::math::vpu::GetVector3_YAxis());
        mtx.SetZ(rw::math::vpu::GetVector3_ZAxis());
    }
    return mtx;
}

/**
  \brief The frame of a ground surface: y along its normal, z the world's up projected onto the surface (pointing
         uphill), x across.
  \param groundNormal  The surface normal (unit, not vertical).
*/
// 0x82968C48
rw::math::vpu::Matrix33 GetGroundMatrix(rw::math::vpu::Vector3 groundNormal)
{
    const rw::math::vpu::Vector3 yAxis = groundNormal;
    rw::math::vpu::Matrix33 mtx;
    mtx.SetY(yAxis);
    mtx.SetZ(rw::math::vpu::Normalize(rw::math::vpu::GetVector3_YAxis() - yAxis * rw::math::vpu::Dot(rw::math::vpu::GetVector3_YAxis(), yAxis)));
    mtx.SetX(rw::math::vpu::Cross(mtx.GetY(), mtx.GetZ()));
    return mtx;
}

/**
  \brief The incline under the subject: its angle along the board, the downhill heading, and on the ground the
         frontside angle (the board's direction of travel on the surface against uphill) and whether the subject
         rides frontside.
*/
// 0x8298B4B8
void GameCameraController::UpdateInclineAngle()
{
    mInclineNormal = mPhysOut->GetGround()->GetGroundUpVector();
    if (mPhysOut->GetGround()->GetLastValidGroundUpVector().GetY() > 0.99999f)
    {
        // Flat ground.
        mInclineAngle = Math::Angle(0.0f);
        mInclineAngleAbs = Math::Angle(0.0f);
        mFrontsideAngle = Math::Angle(0.0f);
        mInclineAlignmentAngle = Math::Angle(0.0f);
        mFrontside = false;
        mInclineDownhillHeading = Math::Angle(0.0f);
    }
    else
    {
        const rw::math::vpu::Matrix33 skateboardFlatMtx = GetSkateboardFlatMtx();
        const rw::math::vpu::Matrix33 groundMtx = GetGroundMatrix(mPhysOut->GetGround()->GetLastValidGroundUpVector());
        const rw::math::vpu::Matrix44Affine inverseMtx(groundMtx.GetX(), groundMtx.GetY(), groundMtx.GetZ(), rw::math::vpu::GetVector3_Zero());

        // The direction of travel (up when not moving) in the ground's frame.
        rw::math::vpu::Vector3 skateboardDir = rw::math::vpu::GetVector3_YAxis();
        if (!rw::math::vpu::IsZero(mAnchorVelocity, rw::math::vpu::VecFloat(rw::math::fpu::EPSILON)))
        {
            skateboardDir = rw::math::vpu::Normalize(mAnchorVelocity);
        }
        const rw::math::vpu::Vector3 skateboardDirSurface = rw::math::vpu::TransformPoint(skateboardDir, rw::math::vpu::Inverse(inverseMtx));

        // The ground normal in the board's flat frame: its z gives the incline along the board.
        const rw::math::vpu::Matrix33 skateboardFlatMtxInverse = rw::math::vpu::Inverse(skateboardFlatMtx);
        const rw::math::vpu::Vector3 localGroundUp = rw::math::vpu::Transform(mPhysOut->GetGround()->GetLastValidGroundUpVector(), skateboardFlatMtxInverse);
        mInclineAngle = Math::Angle(-rw::math::vpu::ASin(localGroundUp.GetZ()));
        mInclineAngleAbs = rw::math::vpu::Abs(mInclineAngle);
        mInclineDownhillHeading = Math::Angle(Math::EulerXYZFromNormalizedVector(mPhysOut->GetGround()->GetGroundUpVector(), 0.0f).GetY());

        if (GetIsSubjectOnGround())
        {
            mFrontsideAngle = Math::Angle(rw::math::vpu::ATan2(skateboardDirSurface.GetX(), skateboardDirSurface.GetZ()));
            mInclineAlignmentAngle = Math::Angle(rw::math::fpu::Abs(mFrontsideAngle.Radians()));
            mFrontside = mFrontsideAngle.Radians() > 0.0f;
            if (mMirroredStance)
            {
                mFrontsideAngle *= -1.0f;
            }
        }
    }

    if (kbShowFrontsideAngle)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText2D(400, 80, xcore::tRGBA::kOrange, false, "mFrontsideAngle %0.1fdeg", mFrontsideAngle.Degrees());
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText2D(400, 100, xcore::tRGBA::kOrange, false, "mInclineAlignmentAngle %0.1fdeg", mInclineAlignmentAngle.Degrees());
    }
}

/**
  \brief Whether the skater's stance is mirrored: riding fakie on a mirrored skater, or regular on an unmirrored one
         the other way round.
*/
// 0x8298BBF8
void GameCameraController::UpdateMirroredStance()
{
    const bool fakie = mPhysOut->GetAnimation()->GetIsRidingFakie();
    const Sk8::Skater::ISkaterAnim *skaterAnim = UCOM::QueryInterface<Sk8::Skater::ISkaterAnim>(mActor);
    mMirroredStance = skaterAnim->GetIsMirrored() != fakie;
}

/**
  \brief Draws the screen guides: the 4:3 limits (black side bars), the thirds, the reference point and the horizon
         line, each behind its console variable.
*/
// 0x82999390
void GameCameraController::DrawScreenGuides()
{
    const ICamera *camera = TheSimulation::Get().GetCameraManager().GetCurrentCamera();
    const float width = static_cast<float>(camera->GetViewportWidth());
    const float height = static_cast<float>(camera->GetViewportHeight());
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);

    if (kbShowFourThreeLimits)
    {
        // A 4:3 picture is height * 4 / 3 wide: bars cover what lies outside it.
        if (!kbEnableMultithreadedCamera)
            overlay.DrawRectangle(rw::math::vpu::Vector2(0.0f, 0.0f), rw::math::vpu::Vector2(width * 0.5f - height * (2.0f / 3.0f), height), xcore::tRGBA::kBlack, xcore::tRGBA::kBlack, 1);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawRectangle(rw::math::vpu::Vector2(width * 0.5f + height * (2.0f / 3.0f), 0.0f), rw::math::vpu::Vector2(width, height), xcore::tRGBA::kBlack, xcore::tRGBA::kBlack, 1);
    }

    if (kbShowThirds)
    {
        if (!kbEnableMultithreadedCamera)
            overlay.DrawLine2D(rw::math::vpu::Vector2(width * 0.333f, 0.0f), rw::math::vpu::Vector2(width * 0.333f, height), 1, xcore::tRGBA::kBlack, 1);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawLine2D(rw::math::vpu::Vector2(width * 0.666f, 0.0f), rw::math::vpu::Vector2(width * 0.666f, height), 1, xcore::tRGBA::kBlack, 1);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawLine2D(rw::math::vpu::Vector2(width * 0.5f, 0.0f), rw::math::vpu::Vector2(width * 0.5f, height), 1, xcore::tRGBA::kBlack, 1);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawLine2D(rw::math::vpu::Vector2(0.0f, height * 0.333f), rw::math::vpu::Vector2(width, height * 0.333f), 1, xcore::tRGBA::kBlack, 1);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawLine2D(rw::math::vpu::Vector2(0.0f, height * 0.666f), rw::math::vpu::Vector2(width, height * 0.666f), 1, xcore::tRGBA::kBlack, 1);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawLine2D(rw::math::vpu::Vector2(0.0f, height * 0.5f), rw::math::vpu::Vector2(width, height * 0.5f), 1, xcore::tRGBA::kBlack, 1);
    }

    if (kbShowReferencePoint)
    {
        mFrameComposer->DrawReferencePoint(mRig->GetSubjectMatrix().GetW(), mShotManager->GetInterpolatedShot(), false);
    }

    if (kbShowHorizonLine)
    {
        DrawHorizonLine();
    }
}

/**
  \brief Draws the horizon line: from the deck along the board's horizontal facing.
*/
// 0x8298BCC0
void GameCameraController::DrawHorizonLine()
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
    const Sk8::Physics::PhysOut_SkateboardReckoning *skateboardReckoning = mPhysOut->GetSkateboardReckoning();
    rw::math::vpu::Vector3 skateboardDir = skateboardReckoning->GetEffectiveTransform().GetZ();
    const rw::math::vpu::Vector3 subjectPos = skateboardReckoning->GetDeckPosition();
    skateboardDir.SetY(0.0f);
    const rw::math::vpu::Vector3 end = subjectPos + skateboardDir * 195.0f;
    if (!kbEnableMultithreadedCamera)
        overlay.DrawLine3D(subjectPos, end, 1, xcore::tRGBA::kYellow, 1);
}

/**
  \brief Shows the camera set, the current shot and the transition progress.
  \param direct  Draw at once through the widget renderer (else on the debug overlay).
*/
// 0x8298BE58
void GameCameraController::DrawCurrentShot(bool direct)
{
    const ShotInstance *shot = mShotManager->GetCurrentShot();
    if (shot == NULL)
    {
        return;
    }

    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    if (direct)
    {
        Sk8::Debug::WidgetRenderer::DrawText2D(40, 60, xcore::tRGBA::kOrange, "%s: \"%s\" (%0.0f%%)", gameBackEnd->GetCameraSet(), shot->GetName(), mShotManager->GetInterpolationAmount() * 100.0f);
    }
    else
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText2D(40, 60, xcore::tRGBA::kOrange, false, "%s: \"%s\" (%0.0f%%)", gameBackEnd->GetCameraSet(), shot->GetName(), mShotManager->GetInterpolationAmount() * 100.0f);
    }
}

/**
  \brief The previous shot's arm length (1 without a previous shot).
*/
// 0x8298C030
float GameCameraController::GetPreviousArmLength()
{
    const ShotInstance *previousShot = mShotManager->GetPreviousShot();
    if (previousShot != NULL)
    {
        return previousShot->GetFloatParameterValue(ArmLength);
    }
    return 1.0f;
}

/**
  \brief The deck's height above the take-off height (the rig's reference height change since the launch counted),
         0 unless the skateboard is airborne.
*/
// 0x8298C060
float GameCameraController::GetHeightRelativeToTakeoff()
{
    const Sk8::Physics::PhysOut *physOut = mPhysOut;
    if (!physOut->GetAir()->GetIsSkateboardAirborne())
    {
        return 0.0f;
    }
    return static_cast<float>(physOut->GetSkateboardReckoning()->GetDeckPosition().GetY()) SK8_MOD_offboard(- static_cast<float>(::Mods::OffBoard::OffBoardCameraDeckDelta(physOut).GetY())) - ((mRig->GetReferenceHeight() - mRig->GetReferenceHeightAtLaunch()) + GetTrajectoryTakeoffHeight());  // MOD(offboard) H42
}

/**
  \brief The compass's incline based heading.
*/
// 0x82968D00
Math::Angle GameCameraController::GetCompassNorthInclineBased() const
{
    return mCameraCompassOutput->mInclineBasedHeading;
}

/**
  \brief The compass's velocity based heading.
*/
// 0x82968D18
Math::Angle GameCameraController::GetCompassNorthVelocityBased() const
{
    return mCameraCompassOutput->mVelocityBasedHeading;
}

/**
  \brief The compass's trajectory based heading.
*/
// 0x82968D30
Math::Angle GameCameraController::GetCompassNorthTrajectoryBased() const
{
    return mCameraCompassOutput->mTrajectoryBasedHeading;
}

/**
  \brief The camera frame (the physics output's camera frame with kbUsePhysOutCamera).
*/
// 0x82968D48
const CameraFrame &GameCameraController::GetFrame() const
{
    if (kbUsePhysOutCamera)
    {
        return mPhysOutFrame;
    }
    return mFrame;
}

/**
  \brief Starts a frame of variable debugging: clears the panel of the last frame (if anything was drawn) and puts
         the cursor at its top left.
*/
// 0x8298C0E8
void GameCameraController::StartVariableDebugging()
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
    if ((mDebugVariableX != kDebugVariableLeft || mDebugVariableY != kDebugVariableTop) && !kbEnableMultithreadedCamera)
    {
        overlay.DrawRectangle(rw::math::vpu::Vector2(0.0f, 460.0f), rw::math::vpu::Vector2(1280.0f, 720.0f), xcore::tRGBA::kTransparent, xcore::tRGBA(0.0f, 0.0f, 0.0f, 0.1f), 1);
    }

    mDebugVariableX = kDebugVariableLeft;
    mDebugVariableY = kDebugVariableTop;
}

/**
  \brief Moves the variable debugging cursor one line down, to the top of the next column below the panel.
*/
// 0x82968D70
void GameCameraController::IncDebugVariableCursor()
{
    mDebugVariableY += kDebugVariableLineHeight;
    if (mDebugVariableY > kDebugVariableBottom)
    {
        mDebugVariableY = kDebugVariableTop;
        mDebugVariableX += kDebugVariableColumnWidth;
    }
}

/**
  \brief Starts a section of debug variables: its name on a grey bar.
  \param name  The section name.
*/
// 0x8298C298
void GameCameraController::StartVariableDebuggingSection(const char *name)
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
    const xcore::tRGBA textColour = xcore::tRGBA::kWhite;
    const xcore::tRGBA barColour(0.5f, 0.5f, 0.5f, 1.0f);
    if (!kbEnableMultithreadedCamera)
        overlay.DrawRectangle(rw::math::vpu::Vector2(static_cast<float>(mDebugVariableX - 4), static_cast<float>(mDebugVariableY - 13)), rw::math::vpu::Vector2(static_cast<float>(mDebugVariableX + 328), static_cast<float>(mDebugVariableY + 2)), barColour, barColour, 1);
    if (!kbEnableMultithreadedCamera)
        overlay.DrawText2D(mDebugVariableX, mDebugVariableY, textColour, false, name);
    IncDebugVariableCursor();
}

/**
  \brief Shows one debug variable: its description, and its value formatted by fmt in the column next to it.
  \param description  The variable.
  \param fmt          printf format of the value, followed by its arguments.
*/
// 0x8298C4F0
void GameCameraController::AddDebugVariable(const char *description, const char *fmt, ...)
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
    char textString[256];
    va_list arguments;
    va_start(arguments, fmt);
    vsprintf(textString, fmt, arguments);
    const xcore::tRGBA textColour = xcore::tRGBA::kWhite;
    if (!kbEnableMultithreadedCamera)
        overlay.DrawText2D(mDebugVariableX, mDebugVariableY, textColour, false, description);
    if (!kbEnableMultithreadedCamera)
        overlay.DrawText2D(mDebugVariableX + kDebugVariableValueOffset, mDebugVariableY, textColour, false, textString);
    IncDebugVariableCursor();
}

/**
  \brief The shot changed: the rig remembers its current orientation to blend from.
*/
// 0x82978288
void GameCameraController::ShotChangedCallback()
{
    mRig->ShotChangedCallback();
}

/**
  \brief Updates the anchor points and moves the camera anchor from the previous anchor point's position to the
         current one's along an S curve over the transition time of the pair.
  \param dT  Frame time.
  \return    false (the binary never sets the result: the caller ignores it).
*/
// 0x8298C678
bool GameCameraController::UpdateAnchor(const float dT)
{
    bool teleported = false;
    const Sk8::Physics::PhysOut *physOut = mPhysOut;
    const bool hasJustTeleported = physOut->GetState()->GetHasJustTeleported();
    const bool wipingOut = mRig->GetCamPlayerData()->mIsWipingOut;
    const bool trajValid = physOut->GetAir()->GetIsTrajValid();

    // Crouching: the centre of mass more than a quarter metre below its standing height over the deck.
    float stanceOffset = physOut->GetAnimation()->GetCentreOfMassToDeck() - 0.9f;
    SK8_MOD_offboard(if (::Mods::OffBoard::OffBoardCameraAnchor(physOut)) stanceOffset = 0.0f;)  // MOD(offboard) H34: off board the deck is in the hand, no crouch
    if (stanceOffset > -0.25f)
    {
        stanceOffset = 0.0f;
        mRig->SetIsCrouching(false);
    }
    else
    {
        mRig->SetIsCrouching(true);
    }

    if (!wipingOut && !trajValid)
    {
        mRig->SetStanceOffset(stanceOffset);
    }

    for (int i = 0; i < NUM_ANCHOR_POINTS; ++i)
    {
        mAnchorPoints[i]->SetCameraCompassOutput(mCameraCompassOutput);
        mAnchorPoints[i]->SetWipingOut(wipingOut);
        mAnchorPoints[i]->SetStanceOffset(stanceOffset);
        mAnchorPoints[i]->Update(dT, hasJustTeleported);
    }

    const float transitionTime = GetAnchorTransitionTime(mPreviousAnchorPointID, mCurrentAnchorPointID);
    const AnchorPoint *anchorPoint = mAnchorPoints[mCurrentAnchorPointID];
    const rw::math::vpu::Vector3 pos = anchorPoint->GetPosition();
    const rw::math::vpu::Vector3 anchorVelocity = anchorPoint->GetVelocity();
    const rw::math::vpu::Vector3 lastAnchorPos = mAnchorPos;

    float interpolation;
    if (dT == 0.0f || hasJustTeleported || mHeadingFollowsModelTime > 0.0f)
    {
        // No transition: jump to the current anchor point.
        teleported = hasJustTeleported;
        mAnchorPointTime = rw::math::fpu::MAX_FLOAT;
        mAnchorPosPrevious = pos;
        interpolation = 1.0f;
    }
    else
    {
        const float progress = rw::math::fpu::Clamp(mAnchorPointTime / transitionTime, 0.0f, 1.0f);
        // An S curve: sin over [-PI / 2, PI / 2] mapped to 0..1 (two statements, as the binary's multiply-add).
        interpolation = rw::math::vpu::Sin(rw::math::vpu::VecFloat(progress * rw::math::fpu::PI - rw::math::fpu::HALF_PI));
        interpolation *= 0.5f;
        interpolation += 0.5f;
    }

    if (mRig->GetIsAnchorColliding())
    {
        mAnchorPointTime = transitionTime;
        interpolation = 1.0f;
    }

    if (!teleported && mCurrentAnchorPointID != AP_HIPS)
    {
        // The anchor transitioned from moves on with a velocity blended to the current anchor's (its vertical
        // velocity taken as is).
        rw::math::vpu::Vector3 velocity = mAnchorVelocityPrevious + (anchorVelocity - mAnchorVelocityPrevious) * interpolation;
        velocity.SetY(anchorVelocity.GetY());
        mAnchorPosPrevious = mAnchorPosPrevious + velocity * dT;
    }

    mAnchorPos = mAnchorPosPrevious + (pos - mAnchorPosPrevious) * interpolation;
    SK8_MOD_highcam(::Mods::HighCam::AdjustAnchor(this, static_cast<int>(mCurrentAnchorPointID), mPhysOut->GetSkeleton()->GetSkeletonRootMatrix().GetY(), pos, dT, teleported, mAnchorPos);)  // MOD(highcam) HC6: Skate 3's arm pivot and anchor change (no anchor blend, no velocity on the change)
    if (dT > 0.0f && !teleported)
    {
        mAnchorVelocity = (mAnchorPos - lastAnchorPos) * (1.0f / dT);
    }

    mAnchorPointTime = dT + mAnchorPointTime;

    if (kbShowAnchorDebug)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText2D(400, 400, xcore::tRGBA::kWhite, true, "interpolation %0.2f", interpolation);

        switch (mCurrentAnchorPointID)
        {
            case AP_SKATEBOARD:
                if (!kbEnableMultithreadedCamera)
                    overlay.DrawText2D(400, 440, xcore::tRGBA::kWhite, true, "AP_SKATEBOARD");
                break;
            case AP_HIPS:
                if (!kbEnableMultithreadedCamera)
                    overlay.DrawText2D(400, 440, xcore::tRGBA::kWhite, true, "AP_HIPS");
                break;
            case AP_AIR:
                if (!kbEnableMultithreadedCamera)
                    overlay.DrawText2D(400, 440, xcore::tRGBA::kWhite, true, "AP_AIR");
                break;
            case AP_GRIND:
                if (!kbEnableMultithreadedCamera)
                    overlay.DrawText2D(400, 440, xcore::tRGBA::kWhite, true, "AP_GRIND");
                break;
            case AP_WORLD:
                if (!kbEnableMultithreadedCamera)
                    overlay.DrawText2D(400, 440, xcore::tRGBA::kWhite, true, "AP_WORLD");
                break;
        }

        for (int i = 0; i < NUM_ANCHOR_POINTS; ++i)
        {
            const rw::math::vpu::Vector3 anchorPos = mAnchorPoints[i]->GetPosition();
            if (!kbEnableMultithreadedCamera)
                overlay.DrawSphere(anchorPos, 0.1f, xcore::tRGBA::kRed, xcore::tRGBA::kTransparent, 1);
            if (!kbEnableMultithreadedCamera)
                overlay.DrawText3D(anchorPos, 100.0f, xcore::tRGBA::kOrange, "%d", i);
            if (!kbEnableMultithreadedCamera)
                overlay.DrawText2D(400, 480 + i * 20, xcore::tRGBA::kOrange, true, "Anchor %d: %0.2f, %0.2f, %0.2f", i, static_cast<float>(anchorPos.GetX()), static_cast<float>(anchorPos.GetY()), static_cast<float>(anchorPos.GetZ()));
        }

        if (!kbEnableMultithreadedCamera)
            overlay.DrawSphere(mAnchorPos, 0.12f, xcore::tRGBA::kYellow, xcore::tRGBA::kTransparent, 1);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawLine3D(mAnchorPos, mAnchorPos + mPhysOut->GetSystemReckoning()->GetUpVector(), 1, xcore::tRGBA::kYellow, 1);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText2D(400, 460, xcore::tRGBA::kOrange, true, "Final: %0.2f, %0.2f, %0.2f", static_cast<float>(mAnchorPos.GetX()), static_cast<float>(mAnchorPos.GetY()), static_cast<float>(mAnchorPos.GetZ()));
    }

    return false;
}

/**
  \brief The position of an anchor point.
*/
// 0x82978300
rw::math::vpu::Vector3 GameCameraController::GetAnchorSourcePos(GameCameraController::AnchorPointID anchorSource)
{
    return mAnchorPoints[anchorSource]->GetPosition();
}

/**
  \brief The velocity of an anchor point.
*/
// 0x82978328
rw::math::vpu::Vector3 GameCameraController::GetAnchorSourceVelocity(GameCameraController::AnchorPointID anchorSource)
{
    return mAnchorPoints[anchorSource]->GetVelocity();
}

/**
  \brief Switches the camera to another anchor point: the transition starts from the current anchor position and
         velocity.
  \param anchorSource  The new anchor point.
*/
// 0x82968DA8
void GameCameraController::SetAnchorSource(const GameCameraController::AnchorPointID anchorSource)
{
    if (anchorSource != mCurrentAnchorPointID)
    {
        mPreviousAnchorPointID = mCurrentAnchorPointID;
        mCurrentAnchorPointID = anchorSource;
        mAnchorPointTime = 0.0f;
        mAnchorPosPrevious = mAnchorPos;
        mAnchorVelocityPrevious = mAnchorVelocity;
    }
}

/**
  \brief Scores a shot choice: the rig's score for the shot's elevation, arm length and heading (mirrored for a
         mirrored stance) against its compass north.
  \param shot  The shot considered.
  \return      The score.
*/
// 0x829A8E70
float GameCameraController::EvaluateShotChoice(ShotDefinition *shot)
{
    ShotInstance shotInstance(mShotManager->GetShotDatabase(), shot);
    shotInstance.Activate(mShotManager->GetShotDatabase(), mShotManager->GetCurrentShot());
    shotInstance.Update(this, 0.0f, false, kbShowBlendDebug);

    Math::Angle shotHeading = shotInstance.GetAngleParameterValue(Heading);
    if (mMirroredStance && shotInstance.GetToggleParameterValue(MirrorForStance))
    {
        shotHeading *= -1.0f;
    }

    return mRig->EvaluateShotChoice(Math::Angle(shotInstance.GetAngleParameterValue(Elevation)), shotInstance.GetFloatParameterValue(ArmLength), shotHeading, GetCompassNorth(shotInstance.GetDiscreteParameterValue<CompassNorthID>(CompassNorth)), shotInstance.GetName());
}

/**
  \brief How long the input has been centred (turning less than the centred dead zone).
  \param dT  Frame time.
*/
// 0x82978350
void GameCameraController::UpdateTurningCentredTime(const float dT)
{
    if (rw::math::fpu::Abs(GetAnimationInputLean()) < mParameters->mTurningCentredDeadzone)
    {
        mTurningCentredTime = dT + mTurningCentredTime;
    }
    else
    {
        mTurningCentredTime = 0.0f;
    }
}

/**
  \brief How long the skater has been turning (the input lean beyond the centred dead zone).
  \param dT  Frame time.
*/
// 0x82968E00
void GameCameraController::UpdateTurningTime(const float dT)
{
    if (rw::math::fpu::Abs(mPhysOut->GetAnimation()->GetAnimationInputLean()) > mParameters->mTurningCentredDeadzone)
    {
        mTurningTime = mTurningTime + dT;
    }
    else
    {
        mTurningTime = 0.0f;
    }
}

/**
  \brief Whether the skater grinds facing forwards.
*/
// 0x82968E50
bool GameCameraController::GetIsGrindForwards()
{
    return mPhysOut->GetGrinds()->GetIsGrindFacingForwards();
}

/**
  \brief The current grind's type.
*/
// 0x82968E68
Sk8::Physics::eGrindType GameCameraController::GetGrindType() const
{
    return mPhysOut->GetGrinds()->GetGrindChromosome().mGrindType;
}

/**
  \brief The animation's turn, negated for a mirrored stance.
*/
// 0x82968E80
float GameCameraController::GetAnimationTurn() const
{
    if (mMirroredStance)
    {
        return -mPhysOut->GetAnimation()->GetAnimationTurn();
    }
    return mPhysOut->GetAnimation()->GetAnimationTurn();
}

/**
  \brief The lean the skater turns towards: the animation's turn, or the input turn (or kick turn, the larger) when
         that turns the other way or further; signed for the stance.
*/
// 0x82968EB8
float GameCameraController::GetAnimationTargetLean() const
{
    const Sk8::Physics::PhysOut_Animation *animation = mPhysOut->GetAnimation();
    float inputTurnRaw = animation->GetInputTurn();
    float inputRaw = animation->GetAnimationTurn();
    if (rw::math::fpu::Abs(animation->GetInputKickturn()) > rw::math::fpu::Abs(inputTurnRaw))
    {
        inputTurnRaw = animation->GetInputKickturn();
    }

    if (rw::math::vpu::Sgn(rw::math::vpu::VecFloat(inputRaw)) != rw::math::vpu::Sgn(rw::math::vpu::VecFloat(inputTurnRaw)) || rw::math::fpu::Abs(inputRaw) < rw::math::fpu::Abs(inputTurnRaw))
    {
        inputRaw = inputTurnRaw;
    }

    if (mMirroredStance != mPhysOut->GetAnimation()->GetIsRidingFakie())
    {
        inputRaw = -inputRaw;
    }
    return inputRaw;
}

/**
  \brief Whether the skater is chased (the living world's chase camera, or kbNPCChaseTest).
*/
// 0x8298D000
bool GameCameraController::GetIsSkaterBeingChased()
{
    return kbNPCChaseTest || TheSimulation::Get().GetLivingWorldManager().GetChaseManager().UseChaseCamera();
}

/**
  \brief The angle of the upcoming grind: none is predicted (0).
*/
// 0x829783C8
Math::Angle GameCameraController::GetUpcomingGrindAngle() const
{
    return Math::Angle(0.0f);
}

/**
  \brief The lean the input asks for: the input turn (or kick turn, the larger), or the animation's turn when that
         turns the other way or further; signed for the stance.
*/
// 0x82969068
float GameCameraController::GetAnimationInputLean() const
{
    const Sk8::Physics::PhysOut_Animation *animation = mPhysOut->GetAnimation();
    const float inputTurn = animation->GetInputTurn();
    const float inputKickturn = animation->GetInputKickturn();
    const float actualTurn = animation->GetAnimationTurn();
    float inputRaw;
    if (rw::math::fpu::Abs(inputKickturn) > rw::math::fpu::Abs(inputTurn))
    {
        inputRaw = inputKickturn;
    }
    else
    {
        inputRaw = inputTurn;
    }

    if (rw::math::vpu::Sgn(rw::math::vpu::VecFloat(actualTurn)) != rw::math::vpu::Sgn(rw::math::vpu::VecFloat(inputRaw)) || rw::math::fpu::Abs(inputRaw) < rw::math::fpu::Abs(actualTurn))
    {
        inputRaw = actualTurn;
    }

    if (mMirroredStance != mPhysOut->GetAnimation()->GetIsRidingFakie())
    {
        inputRaw = -inputRaw;
    }
    return inputRaw;
}

/**
  \brief Sets the shot parameters derived from the subject: the world heading and the world arm orientation.
  \param shot  The shot.
*/
// 0x829A17D0
void GameCameraController::UpdatePrecalculatedShotParameters(ShotInstance *shot)
{
    UpdateWorldArmOrientationShotParameter(shot, UpdateWorldHeadingShotParameter(shot));
}

/**
  \brief Sets the shot's world heading: its heading (mirrored by the heading mirroring multiplier, blending through
         the mirrored heading as it goes from 1 to -1) from its compass north.
  \param shot  The shot.
  \return      The world heading.
*/
// 0x82999B28
float GameCameraController::UpdateWorldHeadingShotParameter(ShotInstance *shot)
{
    const Math::Angle compassNorthHeading = GetCompassNorth(shot->GetDiscreteParameterValue<CompassNorthID>(CompassNorth));
    const float mirroring = (1.0f - mRig->GetHeadingMirroringMultiplier()) * 0.5f;
    Math::Angle current = shot->GetAngleParameterValue(Heading);
    const Math::Angle target = -current;
    const Math::Angle worldHeading = current.InterpolateTo(target, mirroring) + compassNorthHeading;
    shot->SetAngleParameterValue(WorldHeading, worldHeading);

    if (kbShowShotHeading)
    {
        DebugDrawHeading(worldHeading, (*shot->GetName() != '\0') ? xcore::tRGBA::kOrange : xcore::tRGBA::kYellow, shot->GetName());
        DebugDrawHeading(mCameraCompassOutput->mVelocityBasedHeading, xcore::tRGBA::kWhite, "V");
        DebugDrawHeading(mCameraCompassOutput->mInclineBasedHeading, xcore::tRGBA::kGreen, "I");
    }

    return worldHeading;
}

/**
  \brief Draws a heading as a line out of the screen centre (0 up the screen), labelled with text and the heading
         in degrees.
  \param heading  The heading.
  \param rgba     Colour.
  \param text     Label.
*/
// 0x8298D100
void GameCameraController::DebugDrawHeading(Math::Angle heading, xcore::tRGBA rgba, const char *text)
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
    const rw::math::vpu::Vector2 origin(640.0f, 350.0f);
    const float angle = heading.Radians();
    const rw::math::vpu::Vector2 offset(rw::math::vpu::Sin(rw::math::vpu::VecFloat(angle)), -rw::math::vpu::Cos(rw::math::vpu::VecFloat(angle)));
    const rw::math::vpu::Vector2 end = origin + offset * 300.0f;
    if (!kbEnableMultithreadedCamera)
        overlay.DrawLine2D(origin, end, 2, rgba, 1);
    if (!kbEnableMultithreadedCamera)
        overlay.DrawText2D(static_cast<int>(static_cast<float>(end.GetX())), static_cast<int>(static_cast<float>(end.GetY())), rgba, true, text);
    if (!kbEnableMultithreadedCamera)
        overlay.DrawText2D(static_cast<int>(static_cast<float>(end.GetX())), static_cast<int>(static_cast<float>(end.GetY() + 20.0f)), rgba, true, "%0.0f", heading.Degrees());
}

/**
  \brief The heading a compass north ID takes as north: the velocity or incline based compass heading, else 0.
  \param compassNorthID  The compass north.
*/
// 0x829783E0
Math::Angle GameCameraController::GetCompassNorth(CompassNorthID compassNorthID) const
{
    switch (compassNorthID)
    {
        case CN_SUBJECT_VELOCITY:
            return GetCompassNorthVelocityBased();
        case CN_UPHILL:
            return GetCompassNorthInclineBased();
        SK8_MOD_offboard(case 6: return Math::Angle(::Mods::OffBoard::CameraLeashHeading(mRig));)  // MOD(offboard) H29
    }
    return Math::Angle(0.0f);
}

/**
  \brief Sets the shot's world arm orientation: its elevation at the world heading.
  \param shot          The shot.
  \param worldHeading  The shot's world heading.
*/
// 0x8298D458
void GameCameraController::UpdateWorldArmOrientationShotParameter(ShotInstance *shot, float worldHeading)
{
    const rw::math::vpu::Vector3 euler(shot->GetAngleParameterValue(Elevation), worldHeading, 0.0f);
    shot->SetQuaternionParameterValue(WorldArmOrientation, rw::math::vpu::QuaternionFromEulerXYZ(euler));
}

/**
  \brief The predicted jump's total time (0 without a valid trajectory).
*/
// 0x82969218
float GameCameraController::GetTrajectoryCollisionTime() const
{
    const Sk8::Physics::PhysOut_Air *air = mPhysOut->GetAir();
    return air->GetIsTrajValid() ? air->GetTrajTotalTime() : 0.0f;
}

/**
  \brief Shows the subject state the camera graph conditions read (kbShowConditionValues).
*/
// 0x8298D508
void GameCameraController::DrawConditionValues()
{
    StartVariableDebuggingSection("Conditions");
    AddDebugVariable("IsPlayerSkateboardOnGround", "%s", GetIsSubjectOnGround() ? "TRUE" : "FALSE");
    AddDebugVariable("IsWipingOut", "%s", mRig->GetCamPlayerData()->mIsWipingOut ? "TRUE" : "FALSE");
    AddDebugVariable("IsFrontside", "%s", mFrontside ? "TRUE" : "FALSE");
    AddDebugVariable("SkaterIsGrinding", "%s", GetIsGrinding() ? "TRUE" : "FALSE");
    AddDebugVariable("SkaterWasGrinding", "%s", GetWasGrinding() ? "TRUE" : "FALSE");
    AddDebugVariable("IsGrindForwards", "%s", GetIsGrindForwards() ? "TRUE" : "FALSE");
    AddDebugVariable("IsGrindType5050", "%s", (GetGrindType() == Sk8::Physics::GRIND_TYPE_5050) ? "TRUE" : "FALSE");
    AddDebugVariable("IsGrindTypeBoardslide", "%s", (GetGrindType() == Sk8::Physics::GRIND_TYPE_BOARDSLIDE) ? "TRUE" : "FALSE");
    AddDebugVariable("IsGrindType50", "%s", (GetGrindType() == Sk8::Physics::GRIND_TYPE_5_O) ? "TRUE" : "FALSE");
    // Both slides test the tip slide type (nose and tail are not told apart here).
    AddDebugVariable("IsNoseslide", "%s", (GetGrindType() == Sk8::Physics::GRIND_TYPE_TIPSLIDE) ? "TRUE" : "FALSE");
    AddDebugVariable("IsTailslide", "%s", (GetGrindType() == Sk8::Physics::GRIND_TYPE_TIPSLIDE) ? "TRUE" : "FALSE");
    AddDebugVariable("IsReentry", "%s", mReentry ? "TRUE" : "FALSE");
    AddDebugVariable("IsUpcomingGrindValid", "%s", GetUpcomingGrindValid() ? "TRUE" : "FALSE");
    AddDebugVariable("CameraSubjectSpeed", "%+0.2fm/s", mRig->GetSubjectSpeed());
    AddDebugVariable("CameraSubjectSpeedY", "%+0.2fm/s", static_cast<float>(mRig->GetSubjectVelocity().GetY()));
    AddDebugVariable("CameraSubjectAcceleration", "%+0.2fm/s/s", mRig->GetSubjectAccelerationScalar());
    AddDebugVariable("IsPreparingToJump", "%s", GetIsPreparingToJump() ? "TRUE" : "FALSE");
    AddDebugVariable("HeightRelativeToTakeoff", "%0.2fm", GetHeightRelativeToTakeoff());
    AddDebugVariable("PredictedAirTime", "%0.2fs", GetTrajectoryCollisionTime());
    AddDebugVariable("PredictedLandingHeight", "%0.2fm", GetTrajectoryLandingHeight());
    AddDebugVariable("PredictedMaxHeight", "%+0.2fm", GetTrajectoryHeight());
    AddDebugVariable("PredictedHeightDistanceRatio", "%0.2f", GetTrajectoryHeightDistanceRatio());
    AddDebugVariable("LaunchInclineAngle", "%0.1fdeg", GetInclineAngleAbsOnLaunch().Degrees());
    AddDebugVariable("TransferAngle", "%0.1fdeg", rw::math::fpu::RadToDeg(GetTransferAngle()));
    AddDebugVariable("LandingInclineAngle", "%0.1fdeg", GetInclineAngleAbsOnLanding().Degrees());
    AddDebugVariable("GetFrontsideAngle", "%0.1fdeg", GetFrontsideAngle());
    AddDebugVariable("InclineAlignmentAngle", "%0.1fdeg", GetInclineAlignmentAngle().Degrees());
    AddDebugVariable("InclineAngle", "%0.1fdeg", GetInclineAngle().Degrees());
    AddDebugVariable("InclineAngleAbs", "%0.1fdeg", GetInclineAngleAbs().Degrees());
    AddDebugVariable("TrajectoryProgressWarped", "%0.2f", GetTrajectoryProgressWarped());
    AddDebugVariable("UpcomingGrindAngle", "%0.1fdeg", GetUpcomingGrindAngle().Degrees());
    AddDebugVariable("TurningTime", "%0.2fs", GetTurningTime());
    AddDebugVariable("TurningCentredTime", "%0.2fs", GetTurningCentredTime());
    AddDebugVariable("PreviousHeading", "%0.2fdeg", rw::math::fpu::RadToDeg(GetPreviousHeading()));
}

/**
  \brief The anticipation time of an upcoming grind: none is predicted (MAX_FLOAT).
*/
// 0x82969250
float GameCameraController::GetGrindAnticipation() const
{
    return rw::math::fpu::MAX_FLOAT;
}

/**
  \brief Whether the rig's subject is grinding.
*/
// 0x82969260
bool GameCameraController::GetIsGrinding() const
{
    return mRig->GetSubjectState() == Rig::SS_GRINDING;
}

/**
  \brief Whether the rig's subject was grinding the last update.
*/
// 0x82969280
bool GameCameraController::GetWasGrinding() const
{
    return mRig->GetSubjectStatePrevious() == Rig::SS_GRINDING;
}

/**
  \brief Whether the skater is preparing to jump (anticipating).
*/
// 0x829692A0
bool GameCameraController::GetIsPreparingToJump() const
{
    return mPhysOut->GetIntents()->GetIsAnticipating();
}

/**
  \brief Whether the subject is in a camera trigger volume whose name starts with name.
  \param name  The volume name (prefix, case ignored).
*/
// 0x829A46C8: XCORE_PRINT reports line 1937.
#line 1912
bool GameCameraController::IsInVolume(const char *name)
{
    const cTriggerVolumeGroup &group = TheSimulation::Get().GetTriggerVolumeManager().GetStandardTriggerGroup(cTriggerVolumeManager::eTriggerVolumeStandardGroup_Camera);

    // A 40 cm box around the subject.
    const rw::math::vpu::Vector3 pos = mRig->GetSubjectMatrix().GetW();
    const rw::math::vpu::Vector3 halfSize(0.2f, 0.2f, 0.2f);
    const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox(pos - halfSize, pos + halfSize);
    cManagedOctTree<const pegasus::tTriggerInstance *,256>::tManagedOctTreeCollisionInfo info;
    group.GetCollisions(bbox, info);

    for (unsigned int i = 0; i < info.Data.size(); ++i)
    {
        const char *volumeName = reinterpret_cast<const char *>(info.Data[i]->m_Name.Pointer);
        if (xcore::strnicmp(volumeName, name, strlen(name)) == 0)
        {
#line 1937
            XCORE_PRINT("Camera", "Camera intersects with volume %s\n", volumeName);
            return true;
        }
    }

    return false;
}

/**
  \brief Follows another actor: the frame composer and the camera graph follow it too, a teleport is requested and
         the camera counts as not ready again if there was no actor.
  \param actor  The new subject.
*/
// 0x82978478
void GameCameraController::SetActor(const Sk8::Actor *actor)
{
    if (mActor == NULL)
    {
        mUpdateCounter = 0;
    }

    mActor = actor;
    mFrameComposer->SetActor(actor);
    mTransitionResolver->SetActor(actor);
    RequestTeleport();
}

/**
  \brief The shot changed: remembers the heading relative to uphill (mirrored for a mirrored stance) as the
         previous heading.
*/
// 0x829784F8
void GameCameraController::OnShotChanged()
{
    const Math::Angle uphill = Math::Angle(rw::math::fpu::PI) + mCameraCompassOutput->mInclineBasedHeading;
    Math::Angle heading = mRig->GetCurrentHeading() - uphill;
    if (mMirroredStance)
    {
        heading = -heading;
    }
    SetPreviousHeading(heading);
}

/**
  \brief Whether the camera, moved with the subject to the predicted landing, would hit something on the way there.
*/
// 0x8298DE10
bool GameCameraController::CheckAirCameraCollision()
{
    const Sk8::Physics::PhysOut *physOut = mPhysOut;
    const rw::math::vpu::Vector3 start = mRig->GetDesiredCameraPosition();
    const float radius = mRig->GetCollisionSphereRadius();
    // The camera's offset from the deck, carried to the predicted landing.
    rw::math::vpu::Vector3 end = start;
    end -= physOut->GetSkateboardReckoning()->GetDeckPosition()SK8_MOD_offboard( - ::Mods::OffBoard::OffBoardCameraDeckDelta(physOut));  // MOD(offboard) H42
    end += physOut->GetAir()->GetTrajCollPosition();
    const rw::collision::VolumeLineSegIntersectResult *result = TheSimulation::Get().GetPhysicsWorld().GetVisualIsland().LineCollisionTestOctree(start, end, radius, true, mOctreeLineQueryBuffer, mLineQuery);
    if (kbShowDebugInfo)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawCapsule(start, end, radius, xcore::tRGBA::kYellow, xcore::tRGBA::kTransparent, 1);
    }
    return result != NULL;
}

/**
  \brief Whether the anchor, moved with the subject to the predicted landing, would hit something on the way there
         (a sphere three times the camera's collision radius).
*/
// 0x8298E060
bool GameCameraController::CheckAirAnchorCollision()
{
    const Sk8::Physics::PhysOut *physOut = mPhysOut;
    const rw::math::vpu::Vector3 start = mRig->GetSubjectDummyMatrix().GetW();
    const float radius = mRig->GetCollisionSphereRadius() * 3.0f;
    // The camera's offset from the deck, carried to the predicted landing.
    rw::math::vpu::Vector3 end = start;
    end -= physOut->GetSkateboardReckoning()->GetDeckPosition()SK8_MOD_offboard( - ::Mods::OffBoard::OffBoardCameraDeckDelta(physOut));  // MOD(offboard) H42
    end += physOut->GetAir()->GetTrajCollPosition();
    const rw::collision::VolumeLineSegIntersectResult *result = TheSimulation::Get().GetPhysicsWorld().GetVisualIsland().LineCollisionTestOctree(start, end, radius, true, mOctreeLineQueryBuffer, mLineQuery);
    if (kbShowDebugInfo)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawCapsule(start, end, radius, xcore::tRGBA::kYellow, xcore::tRGBA::kTransparent, 1);
    }
    return result != NULL;
}

/**
  \brief Whether the skater is in a manual (and not kick turning).
*/
// 0x829692B8
bool GameCameraController::GetIsInManual() const
{
    const Sk8::Physics::PhysOut *physOut = mPhysOut;
    return physOut->GetState()->GetIsManual() && !physOut->GetIntents()->GetIsKickturning();
}

/**
  \brief The time the camera anchor takes to move from one anchor point to another (0: no transition).
  \param mPreviousAnchorPointID  The anchor point moved from.
  \param mCurrentAnchorPointID   The anchor point moved to.
*/
// 0x82969300
float GameCameraController::GetAnchorTransitionTime(GameCameraController::AnchorPointID mPreviousAnchorPointID, GameCameraController::AnchorPointID mCurrentAnchorPointID)
{
    // [from][to]: AP_SKATEBOARD, AP_HIPS, AP_AIR, AP_GRIND, AP_WORLD.
    const float kAnchorTransitionTimes[NUM_ANCHOR_POINTS][NUM_ANCHOR_POINTS] =
    {
        { 0.0f, 0.0f, 0.5f, 0.5f, 0.0f },
        { 0.1f, 0.0f, 0.5f, 0.5f, 0.0f },
        { 0.5f, 0.0f, 0.0f, 0.5f, 0.0f },
        { 0.5f, 0.0f, 0.5f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    };
    return kAnchorTransitionTimes[mPreviousAnchorPointID][mCurrentAnchorPointID];
}

/**
  \brief Picks the rig's collision avoidance on steep inclines ridden across (between 45 and 135 degrees off the
         fall line): inwards there, along the subject's path elsewhere; no avoidance stays off.
*/
// 0x829785F0
void GameCameraController::UpdateAvoidanceType()
{
    Rig *rig = mRig;
    if (rig->GetAvoidanceType() != Rig::eAvoidanceType_None)
    {
        const bool steep = mInclineAngleAbs.Radians() > rw::math::fpu::QUARTER_PI;
        const bool across = mInclineAlignmentAngle.Radians() > rw::math::fpu::QUARTER_PI && mInclineAlignmentAngle.Radians() < 2.3561945f;
        rig->SetAvoidanceType((steep && across) ? Rig::eAvoidanceType_Inwards : Rig::eAvoidanceType_SubjectPath);
    }
}

/**
  \brief Requests a teleport (done at the end of the next update).
*/
// 0x829693C0
void GameCameraController::RequestTeleport()
{
    mTeleportRequested = true;
}

} // namespace Camera
} // namespace Sk8

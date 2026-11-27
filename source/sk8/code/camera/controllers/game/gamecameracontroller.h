// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The game camera controller: follows the skater with shots, the camera rig and the frame composer.

#ifndef CAMERA_CONTROLLERS_GAME_GAMECAMERACONTROLLER_H
#define CAMERA_CONTROLLERS_GAME_GAMECAMERACONTROLLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rig.h"
#include "camera/cameraframe.h"
#include "physics/physdata.h"
#include "physics/physicsisland.h"
#include "xcore/impl/assert.h"
#include "camera/controllers/game/anchorpoint.h"
namespace Math {

class IInterpolator;

} // namespace Math

namespace Sk8 {

class Actor;
namespace Camera {

class AnchorPoint;
class CameraCompass;
class CameraCompassOutput;
class FrameComposer;
class ITransitionResolver;
class ShakeEffect;
class ShotInstance;
class ShotManager;

} // namespace Camera

namespace Physics {

struct PhysOut;

} // namespace Physics

namespace Camera {

/// The camera that follows a skater in game: tracks an anchor point on the skater (skateboard,
/// hips, air, grind or world), derives the subject state from the physics output (trajectory,
/// incline, transfer and frontside angles, turning and mirrored stance), picks shots through the
/// shot manager and drives the camera rig, frame composer, interpolators and shake effect.
class GameCameraController
{
public:
    /// The point on the subject the camera is anchored to.
    enum AnchorPointID
    {
        AP_SKATEBOARD = 0,
        AP_HIPS = 1,
        AP_AIR = 2,
        AP_GRIND = 3,
        AP_WORLD = 4,
        NUM_ANCHOR_POINTS = 5,
    };

    static const float kMediumSize;
private:
    CameraFrame mFrame;
    CameraFrame mPhysOutFrame;
    Sk8::Physics::OctreeLineQueryBuffer mOctreeLineQueryBuffer;
    rw::Resource mLineQueryResource;
    Sk8::AI::PerceptualTracker<float,float,float,float> mHeadingMirroringTracker;
    Sk8::AI::PerceptualTracker<float,float,float,float> mFramingMirroringTracker;
    rw::collision::VolumeLineQuery *mLineQuery;
    const GameCameraParameters *mParameters;
    const Sk8::Actor *mActor;
    CameraCompass *mCameraCompass;
    CameraCompassOutput *mCameraCompassOutput;
    ShotManager *mShotManager;
    FrameComposer *mFrameComposer;
    ITransitionResolver *mTransitionResolver;
    Rig *mRig;
    ShakeEffect *mShakeEffect;
    Math::IInterpolator *mInterpolators[2];
    const Sk8::Physics::PhysOut *mPhysOut;
    AnchorPoint *mAnchorPoints[5];
    rw::math::vpu::Vector3 mAnchorPos;
    rw::math::vpu::Vector3 mAnchorPosPrevious;
    rw::math::vpu::Vector3 mAnchorVelocity;
    rw::math::vpu::Vector3 mAnchorVelocityPrevious;
    rw::math::vpu::Vector3 mWorldAnchorPos;
    rw::math::vpu::Vector3 mCameraVelocity;
    rw::math::vpu::Vector3 mCameraAngularVelocity;
    rw::math::vpu::Vector3 mTrajectoryLandingNormal;
    rw::math::vpu::Vector3 mLaunchPos;
    rw::math::vpu::Vector3 mInclineNormal;
    rw::math::vpu::Vector3 mSubjectVelocityPrevious;
    GameCameraController::AnchorPointID mCurrentAnchorPointID;
    GameCameraController::AnchorPointID mPreviousAnchorPointID;
    Math::Angle mFrontsideAngle;
    Math::Angle mInclineDownhillHeading;
    Math::Angle mInclineAngle;
    Math::Angle mInclineAngleAbs;
    Math::Angle mInclineAbsAtLaunch;
    Math::Angle mInclineAtLanding;
    Math::Angle mInclineAbsAtLanding;
    Math::Angle mInclineAlignmentAngle;
    float mAnchorPointTime;
    float mCameraVerticalFOV;
    float mHeadingFollowsModelTime;
    float mMaximumPredictorHeight;
    float mMaximumPredictorHeightTime;
    float mTimeSinceInAir;
    float mTrajectoryLandingHeight;
    float mTrajectoryHeightDistanceRatio;
    float mTransferAngle;
    float mDistanceAtLaunch;
    float mTurningTime;
    float mTurningCentredTime;
    float mOpacity;
    float mAspectRatio;
    float mGrindAnticipationTime;
    float mPreviousHeading;
    float mMotionBlurMultiplier;
    unsigned int mUpdateCounter;
    bool mAnchorJustChanged : 1;
    bool mHardCut : 1;
    bool mSubjectOnGroundPrevious : 1;
    bool mFrontside : 1;
    bool mReentry : 1;
    bool mReadPredictorHeight : 1;
    bool mMirroredStance : 1;
    bool mTrajValidPrevious : 1;
    bool mTeleported : 1;
    bool mCameraReady : 1;
    bool mTeleportRequested : 1;
    int mDebugVariableX;
    int mDebugVariableY;

public:
    GameCameraController(const GameCameraParameters *parameters, const Sk8::Actor *actor, bool grindDetectorEnabled, Rig::AvoidanceType avoidanceType, const char *cameraSetName);

    ~GameCameraController();

    void Update(const float dT, int index, bool shotEditor);

    void UpdateRig(const float dT, bool shotEditor, const bool retryWhilstPositioning);

    void UpdateTrajectoryData(const float dT);

    void UpdateState(bool shotEditor);

    void UpdatePrecalculatedShotParameters(ShotInstance *shot);

    // 0x829634B8
    ITransitionResolver *GetTransitionResolver()
    {
        return mTransitionResolver;
    }

    // 0x829634C8
    Rig *GetRig()
    {
        return mRig;
    }

    // 0x829634D8
    FrameComposer &GetFrameComposer()
    {
        return *mFrameComposer;
    }

    // 0x829634F8
    const ShotManager *GetShotManager() const
    {
        return mShotManager;
    }

    // 0x829634E8
    ShotManager *GetShotManager()
    {
        return mShotManager;
    }

    void Teleport();

    float EvaluateShotChoice(ShotDefinition *shot);

    bool GetIsSubjectOnGround();

    // 0x82963508
    bool GetIsFrontside()
    {
        return mFrontside;
    }

    // 0x82973670
    float GetFrontsideAngle()
    {
        return mFrontsideAngle.Radians();
    }

    Sk8::Physics::eGrindType GetGrindType() const;

    // 0x82963518
    bool GetIsReentry()
    {
        return mReentry;
    }

    bool GetIsGrinding() const;

    bool GetWasGrinding() const;

    bool GetIsGrindForwards();

    bool GetIsSkaterBeingChased();

    // 0x82963528
    float GetTrajectoryLandingHeight() const
    {
        return mTrajectoryLandingHeight;
    }

    // 0x82963538
    float GetTrajectoryHeight() const
    {
        return mMaximumPredictorHeight;
    }

    float GetTrajectoryProgress();

    float GetTrajectoryProgressWarped();

    float GetTrajectoryCollisionTime() const;

    // 0x82984780
    float GetTrajectoryTakeoffHeight() const
    {
        return mLaunchPos.GetY();
    }

    // 0x82967B18
    float GetTrajectoryHeightDistanceRatio() const
    {
        return mTrajectoryHeightDistanceRatio;
    }

    float GetAnimationTurn() const;

    float GetAnimationTargetLean() const;

    float GetAnimationInputLean() const;

    float GetHeightRelativeToTakeoff();

    float GetPreviousArmLength();

    // 0x82963548
    float GetTransferAngle() const
    {
        return mTransferAngle;
    }

    rw::math::vpu::Vector3 GetInclineNormal() const;

    Math::Angle GetInclineDownhillHeading() const;

    // 0x82973680
    Math::Angle GetInclineAngle() const
    {
        return mInclineAngle;
    }

    // 0x82973690
    Math::Angle GetInclineAngleAbs() const
    {
        return mInclineAngleAbs;
    }

    // 0x829736A0
    Math::Angle GetInclineAngleAbsOnLaunch() const
    {
        return mInclineAbsAtLaunch;
    }

    // 0x829736B0
    Math::Angle GetInclineAngleAbsOnLanding() const
    {
        return mInclineAbsAtLanding;
    }

    // 0x829736C0
    Math::Angle GetInclineAlignmentAngle() const
    {
        return mInclineAlignmentAngle;
    }

    // 0x82963558
    float GetTurningTime() const
    {
        return mTurningTime;
    }

    // 0x82963568
    float GetTurningCentredTime() const
    {
        return mTurningCentredTime;
    }

    // 0x82963578
    bool GetMirroredStance() const
    {
        return mMirroredStance;
    }

    // 0x82963588
    bool GetUpcomingGrindValid() const
    {
        return false;
    }

    Math::Angle GetUpcomingGrindAngle() const;

    float GetUpcomingGrindTime() const;

    float GetGrindAnticipation() const;

    bool GetIsPreparingToJump() const;

    bool GetIsInManual() const;

    Math::Angle GetCompassNorthInclineBased() const;

    Math::Angle GetCompassNorthVelocityBased() const;

    Math::Angle GetCompassNorthTrajectoryBased() const;

    const CameraFrame &GetFrame() const;

    void SetAspectRatio(const float);

    // 0x82963598: one line, as the assert reports line 109.
#line 109
    Math::IInterpolator *GetInterpolator(unsigned char index) { XCORE_ASSERT(index < xLENGTHOF(mInterpolators)); return mInterpolators[index]; }

    void ShotChangedCallback();

    // 0x82963618
    const Sk8::Actor *GetActor() const
    {
        return mActor;
    }

    void SetActor(const Sk8::Actor *actor);

    // 0x82963628
    Rig::SubjectState GetSubjectState() const
    {
        return mRig->GetSubjectState();
    }

    // 0x82963638
    Rig::SubjectState GetSubjectStatePrevious() const
    {
        return mRig->GetSubjectStatePrevious();
    }

    // 0x829736D0
    bool GetIsCameraPositionInvalid() const
    {
        return mRig->GetIsCameraPositionInvalid();
    }

    // 0x82963648
    bool GetIsCameraReady() const
    {
        return mCameraReady;
    }

    // 0x82963658
    void SetPreviousHeading(float heading)
    {
        mPreviousHeading = heading;
    }

    // 0x82963668
    float GetPreviousHeading() const
    {
        return mPreviousHeading;
    }

    // 0x82963678
    const Sk8::Physics::PhysOut *GetPhysOut() const
    {
        return mPhysOut;
    }

    void UpdateRigSubjectMatrix(const float dT);

    bool IsInVolume(const char *name);

    void OnShotChanged();

    // 0x82963688
    float GetOpacity() const
    {
        return mOpacity;
    }

    void DrawHorizonLine();

    void DrawCurrentShot(bool direct);

    void StartVariableDebuggingSection(const char *name);

    void IncDebugVariableCursor();

    void AddDebugVariable(const char *description, const char *fmt, ...);

    void DebugDrawShotChange(const ShotInstance *shot);

private:
    // ShotInstance::Update calls UpdateWorldHeadingShotParameter and UpdateWorldArmOrientationShotParameter.
    friend class ShotInstance;

    bool CheckAirCameraCollision();

    bool CheckAirAnchorCollision();

    void DrawConditionValues();

    void SetAnchorSource(const GameCameraController::AnchorPointID anchorSource);

    rw::math::vpu::Vector3 GetAnchorSourcePos(GameCameraController::AnchorPointID anchorSource);

    rw::math::vpu::Vector3 GetAnchorSourceVelocity(GameCameraController::AnchorPointID anchorSource);

    rw::math::vpu::Matrix33 GetSkateboardFlatMtx();

    void RequestTeleport();

    bool UpdateAnchor(const float dT);

    void UpdateMirroredStance();

    void UpdateMirroringMultiplier(const float dT);

    void UpdateSubjectHeading(const float dT);

    void UpdateInclineAngle();

    void UpdateTransferAngle();

    void UpdateTurningTime(const float dT);

    void UpdateTurningCentredTime(const float dT);

    float UpdateWorldHeadingShotParameter(ShotInstance *shot);

    void UpdateWorldArmOrientationShotParameter(ShotInstance *shot, float worldHeading);

    void UpdateAvoidanceType();

    void SetSubjectParameters(float);

    Math::Angle GetCompassNorth(CompassNorthID compassNorthID) const;

    float GetAnchorTransitionTime(GameCameraController::AnchorPointID mPreviousAnchorPointID, GameCameraController::AnchorPointID mCurrentAnchorPointID);

    void Reset();

    // 0x82963698
    void SetMotionBlurMultiplier(const float multiplier)
    {
        mMotionBlurMultiplier = multiplier;
    }

    void DrawScreenGuides();

    void DebugDrawHeading(Math::Angle heading, xcore::tRGBA rgba, const char *text);

    void StartVariableDebugging();
};

rw::math::vpu::Matrix33 GetGroundMatrix(rw::math::vpu::Vector3 groundNormal);

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_GAMECAMERACONTROLLER_H

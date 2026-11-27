// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_Grind_Common: the physics state code all grind states share.

#ifndef PHYSICS_STATES_GRIND_COMMON_H
#define PHYSICS_STATES_GRIND_COMMON_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysicsstate.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;
struct ProcessedPhysIn;
class Reckoning;
class Skateboard;
class Skeleton;
class GrindJumper;
class TrajectorySelector;
class Wipeout;

} // namespace Physics

class SyncLog;

namespace Physics {

/// Base of the grind physics states (50-50, 5-0, boardslide, ...): the grind direction, normal and skew of the
/// rail, the shared contact, jump, crouch and exit handling, and the substate the grind is in.
class PhysState_Grind_Common : public PhysicsState
{
protected:
    TrajectorySelector *mTrajectorySelector;
    rw::math::vpu::Vector3 mGrindDir;
    rw::math::vpu::Vector3 mGrindNormal;
    rw::math::vpu::Vector3 mGrindSkew;
    bool mLeavingGrind;
    eGrindSubstate mGrindSubstate;
private:
    rw::math::vpu::Matrix44Affine mPrecontactTargetOrientation;
    bool mAlreadyJumped;
    bool mJumpedThisFrame;
    int mFramesInGrind;
    int mInvExitFrames;
    float mCrouch;
    GrindJumper *mGrindJumper;
    rw::math::vpu::Vector3 mJumpVel;

public:
    // 0x82D0BD00
    PhysState_Grind_Common(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector, GrindJumper *grindJumper)
        : PhysicsState(input, reckoning, skateboard, skeleton, wipeout, trajectorySelector)
        , mTrajectorySelector(trajectorySelector)
        , mGrindJumper(grindJumper)
    {
    }

    // 0x82D0BD50
    virtual ~PhysState_Grind_Common()
    {
    }

    virtual void Update();

    virtual void Enter();

    virtual void Exit();

    virtual ePhysicsState GetType() const = 0;

private:
    virtual const char *GetTypeString(eGrindSubstate) const = 0;

public:
    virtual const char *GetTypeString() const;

    virtual void FillPhysOut(PhysOut *physOut_outArg) const;

    virtual void GetSyncLog(Sk8::SyncLog &log) const;

    virtual void UpdatePostPhysics();

    static float GetCommonVerticalJump();

protected:
    void ApplyAlignmentForce(float strength, float deckDirDist, float deckDownDist);

    void ApplyExitNudge(float strength, float speedThresh, bool supportWeight, bool useDeckSide);

    void ApplyTranslationControl(float strength);

    void ApplyFriction(float thinRail, float fatRail, float ledge);

    void ApplyTruckControlCompensationForce();

    void ReorientSkateboard(const rw::math::vpu::Matrix44Affine &target, float fractionToTarget, float noise);

    void ManageWheelSpin();

    void ClearWheelSpin();

    void AssistExitLean();

    void ApplyCopingAssistance();

    void ApplyPinForce();

    rw::math::vpu::Matrix44Affine CalcOrientationControlResult(const rw::math::vpu::Matrix44Affine &fromOrientation, float headingInput, float headingAdjustRate, float pitchInput, float pitchAdjustRate) const;

private:
    bool ShouldExit() const;

    virtual bool UserTriggeredExit() const;

    virtual float GetGeometrySideJumpScalar() const = 0;

    virtual float GetVerticalJump() const;

    virtual void Update_Contact() = 0;

    virtual void Update_InvoluntaryExit() = 0;

    rw::math::vpu::Vector3 ApplyJump();

    void UpdateCrouch();

    void UpdateGrindReckoning();

    void UpdateSubstate();

    void ManageSubstate();

    void CheckForFailureToInvExit();

    rw::math::vpu::Matrix44Affine ApplyNoise(const rw::math::vpu::Matrix44Affine &transform, float amount);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_STATES_GRIND_COMMON_H

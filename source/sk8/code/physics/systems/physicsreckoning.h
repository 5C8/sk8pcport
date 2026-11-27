// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Physics reckoning: the skater's filtered orientation (up vector, heading, ground normal, body spin
/// and flips) and the transforms built from it.

#ifndef PHYSICS_SYSTEMS_PHYSICSRECKONING_H
#define PHYSICS_SYSTEMS_PHYSICSRECKONING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "generated/attribsys/classes/physics_reckoning.h"
#include "physics/physicspidfilter.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;
struct ProcessedPhysIn;

} // namespace Physics

struct PointGraphData8;
class SyncLog;

namespace Physics {

/// Tracks the skater's orientation for the physics: filters the ground normal and up vector,
/// integrates body spin and flips in the air, tilts the body from the animation's point graphs
/// and keeps the resulting transforms (ground, full, without flip, inverse).
class Reckoning
{
    Attrib::Gen::physics_reckoning mAttribs;
    const ProcessedPhysIn *mProcessedPhysIn;
    rw::math::vpu::Matrix44Affine mGroundTransform;
    rw::math::vpu::Matrix44Affine mTransform;
    rw::math::vpu::Matrix44Affine mTransformNoFlip;
    rw::math::vpu::Matrix44Affine mInverseTransform;
    rw::math::vpu::Matrix44Affine mFlipTransform;
    rw::math::vpu::Matrix44Affine mBodySpinTransform;
    rw::math::vpu::Vector3 mDynamicUpVector;
    rw::math::vpu::Vector3 mUpVector;
    rw::math::vpu::Vector3 mUpVectorTarget;
    rw::math::vpu::Vector3 mUpVectorSpeed;
    rw::math::vpu::Vector3 mHeading;
    rw::math::vpu::Vector3 mGroundNormal;
    rw::math::vpu::Vector3 mFlipAxis;
    rw::math::vpu::Vector3 mAnimTilt;
    rw::math::vpu::Vector3 mAnimTiltSpeed;
    PIDFilter<rw::math::vpu::Vector3> mGroundNormalFilter;
    PIDFilter<rw::math::vpu::Vector3> mUpVectorFilterGroundSlow;
    PIDFilter<rw::math::vpu::Vector3> mUpVectorFilterGroundFast;
    float mBodySpinAngle;
    float mBodySpinSpeed;
    float mDynamicLean;
    float mGroundBlendValue;
    float mBodyFlipAngle;
    float mBodyFlipSpeed;
    float mTargetBodyFlipSpeed;
    bool mIsFlipping;
    bool mIsFrontFlipping;

public:
    Reckoning(const ProcessedPhysIn *processedPhysIn);

    void UpdateGroundStates(const rw::math::vpu::Vector3 &groundNormal, const rw::math::vpu::Vector3 &dynamicUp, const rw::math::vpu::Vector3 &heading);

    void UpdateGroundStatesFixedHeading(const rw::math::vpu::Vector3 &groundNormal, const rw::math::vpu::Vector3 &dynamicUp);

    void UpdateAirStates(const rw::math::vpu::Vector3 &groundNormal, float normalBlend, float targetBodySpinSpeed, float targetBodyFlipSpeed);

    void UpdateGrindStates(const rw::math::vpu::Vector3 &grindNormal, const rw::math::vpu::Vector3 &heading, float smoothing);

    // 0x82D71900
    rw::math::vpu::Vector3 GetGroundNormal() const { return mGroundNormal; }
    // 0x82D71918
    rw::math::vpu::Vector3 GetUpVector() const { return mUpVector; }
    rw::math::vpu::Vector3 GetUpVectorTarget() const;
    // 0x82DBF1A8
    rw::math::vpu::Vector3 GetHeading() const { return mHeading; }
    // 0x82D71930
    rw::math::vpu::Matrix44Affine GetGroundTransform() const { return mGroundTransform; }
    // 0x82D8F8B0
    rw::math::vpu::Matrix44Affine GetTransform() const { return mTransform; }
    // 0x82DBF1C0
    rw::math::vpu::Matrix44Affine GetTransformNoFlip() const { return mTransformNoFlip; }
    // 0x82D8F8F8
    rw::math::vpu::Matrix44Affine GetInverseTransform() const { return mInverseTransform; }
    // 0x82DBDFB8
    float GetBodySpinSpeed() const { return mBodySpinSpeed; }
    // 0x82DCF9D8
    float GetDynamicLean() const { return mDynamicLean; }
    // 0x82DD1A08
    rw::math::vpu::Vector3 GetAnimTilt() const { return mAnimTilt; }
    // 0x82DCF9E8
    bool GetIsFlipping() const { return mIsFlipping; }
    // 0x82DCF9F8
    bool GetIsFrontFlipping() const { return mIsFrontFlipping; }

    void Reset();

    void ResetBodySpin();

    void StartFlipping(bool forward);

    void ResetFlipping();

    bool DoesRequestBodyFlipWipeout();

    void FillPhysOut(PhysOut *physOut_outArg) const;

    void GetSyncLog(Sk8::SyncLog &log) const;

private:
    void UpdateBodySpin(float targetBodySpinSpeed);

    void UpdateBodyFlip(float targetBodyFlipSpeed);

    void CalculateTransform();

    void UpdateGroundNormal(const rw::math::vpu::Vector3 &groundNormal);

    void CalculateDynamicLean();

    void MaintainFilters();

    void CalculateAirTilt();

    void CalculateGroundTilt();

    void CalculateTilt(const Sk8::PointGraphData8 &pointGraphRot, const Sk8::PointGraphData8 &pointGraphSlope);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SYSTEMS_PHYSICSRECKONING_H

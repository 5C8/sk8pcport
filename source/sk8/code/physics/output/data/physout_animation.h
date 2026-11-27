// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOut_Animation: physics output the skater animation reads (tilt, lean, turn, sketchiness, stance).

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_ANIMATION_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_ANIMATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/physdata.h"
#include "physics/output/data/physout_collision.h"

namespace Sk8 {
namespace Physics {

/// Physics output for the skater animation (128 bytes): board tilt and last tilt, animation turn and lean (target,
/// input, quickness, direction), holding, input turn and kickturn, centre of mass to deck, pumping strength, the
/// sketchyness analysis (value, side speed, cosine, animation scalar and result), the perceived grind type, deck
/// ground acceleration, time since the last input, and stance, push, input and stairs flags. Get/Set accessors for
/// every member; Reset restores zeroes, GRIND_TYPE_NONE and cleared flags.
struct PhysOut_Animation
{
private:
    rw::math::vpu::Vector3 mAnimTilt;
    rw::math::vpu::Vector3 mLastAnimTilt;
    float mAnimationTurn;
    float mAnimationTargetLean;
    float mAnimationInputLean;
    float mAnimationLeanQuickness;
    float mAnimationLeanDirection;
    float mAnimationHolding;
    float mInputTurn;
    float mInputKickturn;
    float mCentreOfMassToDeck;
    float mPumpingStrength;
    float mSketchyness;
    float mSketchynessSideSpeed;
    float mSketchynessCosine;
    float mSketchynessAnimScalar;
    eSketchyAnimResult mSketchynessAnimResult;
    eGrindType mPerceivedGrindType;
    rw::math::vpu::Vector3 mDeckGroundAcceleration;
    float mTimeSinceLastInput;
    bool mIsPerceivedGrindOnFront;
    bool mShouldAnimPerceiveGrinding;
    bool mIsRidingFakie;
    bool mIsRidingSwitch;
    bool mIsRegularStance;
    bool mIsGenerallyPushing;
    bool mPushMongo;
    bool mPushRegular;
    bool mIsNoInput;
    bool mShouldDisallowTricksDueToStairs;
    bool mJustAnalyzedSketchyness;

public:
    const rw::math::vpu::Vector3 &GetAnimTilt() const;

    const rw::math::vpu::Vector3 &GetLastAnimTilt() const;

    const float &GetAnimationTurn() const;

    const float &GetAnimationTargetLean() const;

    const float &GetAnimationInputLean() const;

    const float &GetAnimationLeanQuickness() const;

    const float &GetAnimationLeanDirection() const;

    const float &GetAnimationHolding() const;

    const float &GetInputTurn() const;

    const float &GetInputKickturn() const;

    const float &GetCentreOfMassToDeck() const;

    const float &GetPumpingStrength() const;

    const float &GetSketchyness() const;

    const float &GetSketchynessSideSpeed() const;

    const float &GetSketchynessCosine() const;

    const float &GetSketchynessAnimScalar() const;

    const eSketchyAnimResult &GetSketchynessAnimResult() const;

    const eGrindType &GetPerceivedGrindType() const;

    const rw::math::vpu::Vector3 &GetDeckGroundAcceleration() const;

    const float &GetTimeSinceLastInput() const;

    const bool GetIsPerceivedGrindOnFront() const;

    const bool GetShouldAnimPerceiveGrinding() const;

    const bool GetIsRidingFakie() const;

    const bool GetIsRidingSwitch() const;

    const bool GetIsRegularStance() const;

    const bool GetIsGenerallyPushing() const;

    const bool GetPushMongo() const;

    const bool GetPushRegular() const;

    const bool GetIsNoInput() const;

    const bool GetShouldDisallowTricksDueToStairs() const;

    const bool GetJustAnalyzedSketchyness() const;

    void SetAnimTilt(const rw::math::vpu::Vector3 &val);

    void SetLastAnimTilt(const rw::math::vpu::Vector3 &val);

    void SetAnimationTurn(const float &val);

    void SetAnimationTargetLean(const float &val);

    void SetAnimationInputLean(const float &val);

    void SetAnimationLeanQuickness(const float &val);

    void SetAnimationLeanDirection(const float &val);

    void SetAnimationHolding(const float &val);

    void SetInputTurn(const float &val);

    void SetInputKickturn(const float &val);

    void SetCentreOfMassToDeck(const float &val);

    void SetPumpingStrength(const float &val);

    void SetSketchyness(const float &val);

    void SetSketchynessSideSpeed(const float &val);

    void SetSketchynessCosine(const float &val);

    void SetSketchynessAnimScalar(const float &val);

    void SetSketchynessAnimResult(const eSketchyAnimResult &val);

    void SetPerceivedGrindType(const eGrindType &val);

    void SetDeckGroundAcceleration(const rw::math::vpu::Vector3 &val);

    void SetTimeSinceLastInput(const float &val);

    void SetIsPerceivedGrindOnFront(const bool &val);

    void SetShouldAnimPerceiveGrinding(const bool &val);

    void SetIsRidingFakie(const bool &val);

    void SetIsRidingSwitch(const bool &val);

    void SetIsRegularStance(const bool &val);

    void SetIsGenerallyPushing(const bool &val);

    void SetPushMongo(const bool &val);

    void SetPushRegular(const bool &val);

    void SetIsNoInput(const bool &val);

    void SetShouldDisallowTricksDueToStairs(const bool &val);

    void SetJustAnalyzedSketchyness(const bool &val);

    PhysOut_Animation();

    void Reset();

private:
    void SetResetValues();
};

} // namespace Physics
} // namespace Sk8

// Member lists of the macro template physics/output/data/implementation.h
// (it writes the accessors, constructor, Reset and SetResetValues from them).
#define PHYSOUT_CLASS PhysOut_Animation
#define PHYSOUT_VALUES(X) \
    X(rw::math::vpu::Vector3, AnimTilt, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, LastAnimTilt, rw::math::vpu::GetVector3_Zero()) \
    X(float, AnimationTurn, 0.0f) \
    X(float, AnimationTargetLean, 0.0f) \
    X(float, AnimationInputLean, 0.0f) \
    X(float, AnimationLeanQuickness, 0.0f) \
    X(float, AnimationLeanDirection, 0.0f) \
    X(float, AnimationHolding, 0.0f) \
    X(float, InputTurn, 0.0f) \
    X(float, InputKickturn, 0.0f) \
    X(float, CentreOfMassToDeck, 0.0f) \
    X(float, PumpingStrength, 0.0f) \
    X(float, Sketchyness, 0.0f) \
    X(float, SketchynessSideSpeed, 0.0f) \
    X(float, SketchynessCosine, 0.0f) \
    X(float, SketchynessAnimScalar, 0.0f) \
    X(eSketchyAnimResult, SketchynessAnimResult, SKETCHY_ANIM_STRAIGHT) \
    X(eGrindType, PerceivedGrindType, GRIND_TYPE_NONE) \
    X(rw::math::vpu::Vector3, DeckGroundAcceleration, rw::math::vpu::GetVector3_Zero()) \
    X(float, TimeSinceLastInput, 0.0f)
#define PHYSOUT_BOOLS(X) \
    X(bool, IsPerceivedGrindOnFront, false) \
    X(bool, ShouldAnimPerceiveGrinding, false) \
    X(bool, IsRidingFakie, false) \
    X(bool, IsRidingSwitch, false) \
    X(bool, IsRegularStance, false) \
    X(bool, IsGenerallyPushing, false) \
    X(bool, PushMongo, false) \
    X(bool, PushRegular, false) \
    X(bool, IsNoInput, false) \
    X(bool, ShouldDisallowTricksDueToStairs, false) \
    X(bool, JustAnalyzedSketchyness, false)
#define PHYSOUT_STRUCTS(X)
#define PHYSOUT_ARRAYS(X)
#include "physics/output/data/implementation.h"

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_ANIMATION_H

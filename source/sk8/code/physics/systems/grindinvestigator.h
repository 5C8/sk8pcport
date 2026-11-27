// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::GrindInvestigator: looks for a grind the skater can start.

#ifndef PHYSICS_SYSTEMS_GRINDINVESTIGATOR_H
#define PHYSICS_SYSTEMS_GRINDINVESTIGATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/collision/grindcollision.h"
#include "physics/privatephysdata.h"
#include "physics/physdata.h"

namespace Sk8 {
namespace Physics {

class GrindCollision;
struct ProcessedPhysIn;
class Skateboard;

/// Looks for a grind the skater can start and describes it in a GrindInvestigation. Update(grindForbidden) runs
/// CheckForLocalGrind, which tests the grind collision results of the front and rear truck and of the deck for a boardslide
/// (CheckForBoardSlide), a 50-50 (CheckFor5050), a tipslide (CheckForTipslide) and a 5-0 (CheckFor5_O), with the entry angle
/// tests (EntryAngleTest, IsEntryAngleAcuteEnough), the distance to the deck (IsWithinDistToDeck) and the weight forwards
/// rule; it counts the frames on the ground, off the ground and to avoid grinds, remembers the last velocity and draws the
/// nearby grind primitives (DebugDraw). TweakForGeometry adjusts an investigation for the grind geometry (balance lean
/// angle and high side direction).
class GrindInvestigator
{
    ProcessedPhysIn *mProcessedPhysIn;
    Skateboard *mSkateboard;
    GrindCollision *mCollision;
    int mAvoidGrindFrames;
    int mAvoid5_OFrames;
    int mGroundFrames;
    int mGroundToBoardslideTimer;
    int mNonGroundFrames;
    bool mHangPrimitiveExisted;
    rw::math::vpu::Vector3 mLastVelocity;

public:
    GrindInvestigator(ProcessedPhysIn *processedPhysIn, Skateboard *skateboard, GrindCollision *grindCollision);

    GrindInvestigation Update(const bool grindForbidden);

    void TweakForGeometry(GrindInvestigation *grindInvestigation_outArg, float balanceLeanAngleDeg, const rw::math::vpu::Vector3 &balanceLeanHighSideDir);

private:
    GrindInvestigation CheckForLocalGrind(const bool grindForbidden);

    GrindInvestigation CheckForBoardSlide(const GrindCollTestResult &boardslideCollision) const;

    GrindInvestigation CheckFor5050(const GrindCollTestResultPair &truckCollisions) const;

    GrindInvestigation CheckForTipslide(const GrindCollTestResultPair &tipCollisions) const;

    GrindInvestigation CheckFor5_O(const GrindCollTestResultPair &truckCollisions);

    rw::math::vpu::Vector3 CalcGrindDir(const GrindPrimitive &primitive) const;

    bool IsWithinDistToDeck(const rw::math::vpu::Vector3 &primitiveLocation, float distance) const;

    bool EntryAngleTest(const rw::math::vpu::Vector3 &primitiveTangent, float angleDeg) const;

    bool IsTipslideABackslash(const GrindInvestigation *grindInvestigation) const;

    bool Is5_OOrientationOK(const rw::math::vpu::Vector3 &primitiveTangent) const;

    bool DoesWeightForwardsRuleApply() const;

    void DebugDraw() const;

    bool IsEntryAngleAcuteEnough(ePhysicsState testingForState, eGrindEntryType *grindEntryType_outArg, const rw::math::vpu::Vector3 &primitiveTangent, bool dropInGrindType) const;
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SYSTEMS_GRINDINVESTIGATOR_H

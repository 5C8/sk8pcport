// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GrindJumper: jumping off grinds (grind exits and jump energy).

#ifndef PHYSICS_SYSTEMS_GRINDEXITS_H
#define PHYSICS_SYSTEMS_GRINDEXITS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/physdata.h"
#include "generated/attribsys/classes/physics_ai.h"
namespace Sk8 {
namespace Physics {

struct PhysOut;
struct ProcessedPhysIn;
class Skateboard;

/// Jumps out of grinds: picks the exit side and launch velocity of the board from the grind geometry and
/// the jump energy left, and keeps the trajectory selector from jumping straight back onto the grind.
class GrindJumper
{
    ProcessedPhysIn *mProcessedPhysIn;
    Skateboard *mSkateboard;
    bool mJustJumpedFromGrind;
    int mFramesToAvoidJumpingToGrinds;
    eGrindGeometryType mGrindGeometryType;
    eGrindType mLastGrindType;
    float mJumpEnergyFraction;
    rw::math::vpu::Vector3 mHighSideDir;
    rw::math::vpu::Vector3 mGrindNormal;
    rw::math::vpu::Vector3 mGrindDir;
    rw::math::vpu::Vector3 mMostVerticalNormal;
    rw::math::vpu::Vector3 mPrimitiveLocation;

public:
    GrindJumper(ProcessedPhysIn *processedPhysIn, Skateboard *skateboard);

    ~GrindJumper()
    {
    }

    void Update(GrindInvestigation *grindInvestigation_outArg);

    void FillPhysOut(PhysOut *physOut_outArg) const;

    rw::math::vpu::Vector3 LaunchSkateboard(float geometrySideJumpScalar, float verticalJump);

private:
    void Update_GrindExits(const GrindInvestigation *grindInvestigation);

    void Update_JumpEnergy(GrindInvestigation *grindInvestigation_outArg);

    void UpdateTrajectoryInput(bool reset);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SYSTEMS_GRINDEXITS_H

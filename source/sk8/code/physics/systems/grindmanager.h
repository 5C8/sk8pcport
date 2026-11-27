// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::GrindManager: runs the grind systems of a physical player (collision, materials, balance, exits).

#ifndef PHYSICS_SYSTEMS_GRINDMANAGER_H
#define PHYSICS_SYSTEMS_GRINDMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/physdata.h"

namespace Sk8 {
namespace Physics {

class GrindBalance;
class GrindCollision;
class GrindControls;
class GrindEngagement;
class GrindInvestigator;
class GrindJumper;
class GrindMaterialsManager;
struct PhysOut;
class PhysicalPlayerStateChanger;
struct ProcessedPhysIn;
class Skateboard;
class TrajectorySelector;
class Wipeout;

/// Owns and updates the grind systems of a physical player: grind collision, materials, investigation, balance,
/// engagement, controls and the grind jumper (exits), plus grind permission, time in grind, gravity relief and
/// state-flicker monitoring; fills the grind part of the physics output.
class GrindManager
{
    ProcessedPhysIn *mProcessedPhysIn;
    Skateboard *mSkateboard;
    GrindCollision *mCollision;
    GrindMaterialsManager *mMaterialsManager;
    GrindInvestigator *mInvestigator;
    GrindBalance *mBalance;
    GrindEngagement *mEngagement;
    GrindControls *mControls;
    PhysicalPlayerStateChanger *mStateChanger;
    GrindJumper *mGrindJumper;
    GrindInvestigation mInvestigation;
    ePhysicsState mFlickerState;
    float mTimeInGrind;
    float mGravityReliefTimer;
    bool mGrindForbidden;
    bool mTooMuchStateFlickering;
    int mStateFlickerScore;
    int mFlickerAvoidGrindFrames;

public:
    GrindManager(ProcessedPhysIn *processedPhysIn, Skateboard *skateboard, Wipeout *wipeout, PhysicalPlayerStateChanger *stateChanger, TrajectorySelector *trajectorySelector);

    ~GrindManager();

    void Update();

    void FillPhysOut(PhysOut *physOut_outArg) const;

    // 0x82D0C348
    GrindJumper *GetGrindJumper()
    {
        return mGrindJumper;
    }

    // 0x82D498E0
    GrindCollision *GetGrindCollision()
    {
        return mCollision;
    }

private:
    void UpdateGrindPermission();

    void UpdateTimeInGrind();

    void UpdateFrictionVsTime();

    void ManageCopingAssistance();

    void MonitorStateFlickering();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SYSTEMS_GRINDMANAGER_H

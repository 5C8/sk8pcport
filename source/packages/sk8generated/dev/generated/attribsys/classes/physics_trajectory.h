// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_trajectory: generated accessors for the "physics_trajectory" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_TRAJECTORY_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_TRAJECTORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"

namespace Attrib {
namespace Gen {

/// Physics tuning of the skater's air trajectory search for a landing: the number of trajectories
/// and their search cones (X and Z angles, second pass, Z against speed), maximum time and start
/// and end errors, the speed factor range, grind detection, locking and landing (radius, angles,
/// ledge, centre and tip locks, maximum speeds onto and into grinds and ledges, offset, penalty
/// against distance), ground sampling, the landing scores (direction, force, transition, unrideable
/// and don't-align surfaces, grind, middle bonus, wallride height), landing centre of mass and
/// force scalars and time bonus, wallride landing (angle, boost, minimum height, test distance),
/// natural air off verts and debug displays; held by Sk8::GlobalAttributeCollection
/// (physics_trajectory_default); all its attributes are layout attributes.
class physics_trajectory : private Attrib::Instance
{
    typedef float TypeOf_ConeAngleX;
    typedef float TypeOf_ConeAngleXSecondPass;
    typedef float TypeOf_ConeAngleZ;
    typedef float TypeOf_ConeAngleZSecondPass;
    typedef Sk8::PointGraphData8 TypeOf_ConeAngleZVsSpeed;
    typedef float TypeOf_GrindAdjustMaxAngle;
    typedef float TypeOf_GrindDetectionRadius;
    typedef float TypeOf_GrindLandingMaxAngle;
    typedef float TypeOf_GrindLandingVelScalar;
    typedef float TypeOf_GrindLockLedgeLowSideScalar;
    typedef float TypeOf_GrindLockLedgeLowSideScalar2;
    typedef float TypeOf_GrindLockLedgeScalar;
    typedef float TypeOf_GrindLockLedgeScalar2;
    typedef float TypeOf_GrindLockToCentreDist;
    typedef float TypeOf_GrindLockToTipDist;
    typedef float TypeOf_GrindMaxSpeedDownOntoGrind;
    typedef float TypeOf_GrindMaxSpeedSqrIntoGrind;
    typedef float TypeOf_GrindMaxSpeedSqrIntoLedge;
    typedef float TypeOf_GrindOffset;
    typedef Sk8::PointNegGraphData8 TypeOf_GrindPenaltyVsDistToGrind;
    typedef float TypeOf_GrindTipScalar;
    typedef float TypeOf_GroundSampleHeight;
    typedef float TypeOf_GroundSampleRadius;
    typedef Sk8::PointNegGraphData8 TypeOf_LandingComScalarVsSlope;
    typedef Sk8::PointGraphData8 TypeOf_LandingForceScalarVsDPVelNorm;
    typedef Sk8::PointNegGraphData8 TypeOf_LandingTimeBonus;
    typedef float TypeOf_MaxTrajectoryAdjust;
    typedef float TypeOf_MinNormalDeltaForSecondPass;
    typedef float TypeOf_MinTimeAfterApexForTransition;
    typedef float TypeOf_MinTimeForTrajectoryToBeValid;
    typedef float TypeOf_NaturalAirOffVertsScalar;
    typedef int TypeOf_NumTrajectories;
    typedef float TypeOf_ScoreGrind;
    typedef float TypeOf_ScoreLandingDirection;
    typedef float TypeOf_ScoreLandingForce;
    typedef float TypeOf_ScoreMiddleBonus;
    typedef float TypeOf_ScoreSurface_DontAlign;
    typedef float TypeOf_ScoreSurface_Unrideable;
    typedef float TypeOf_ScoreTransition;
    typedef float TypeOf_ScoreWallrideHeight;
    typedef bool TypeOf_ShowGrindAdjust;
    typedef bool TypeOf_ShowTrajectories;
    typedef float TypeOf_SpeedFactorMax;
    typedef float TypeOf_SpeedFactorMin;
    typedef float TypeOf_TrajectoryMaxErrorEnd;
    typedef float TypeOf_TrajectoryMaxErrorStart;
    typedef float TypeOf_TrajectoryMaxTime;
    typedef float TypeOf_WallRideAngleToAllowLanding;
    typedef Sk8::PointNegGraphData4 TypeOf_WallRideBoost;
    typedef float TypeOf_WallRideMinHeightFromGround;
    typedef float TypeOf_WallRideTestDist;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointNegGraphData8 GrindPenaltyVsDistToGrind;
        Sk8::PointNegGraphData8 LandingComScalarVsSlope;
        Sk8::PointNegGraphData8 LandingTimeBonus;
        Sk8::PointGraphData8 ConeAngleZVsSpeed;
        Sk8::PointGraphData8 LandingForceScalarVsDPVelNorm;
        Sk8::PointNegGraphData4 WallRideBoost;
        float GrindMaxSpeedSqrIntoLedge;
        float ScoreSurface_DontAlign;
        float WallRideMinHeightFromGround;
        float ScoreLandingForce;
        float GrindTipScalar;
        float GroundSampleRadius;
        float GrindAdjustMaxAngle;
        float ScoreTransition;
        float GroundSampleHeight;
        float ScoreSurface_Unrideable;
        float MinTimeForTrajectoryToBeValid;
        float GrindLockLedgeLowSideScalar;
        float GrindLockToCentreDist;
        float GrindDetectionRadius;
        float GrindLandingMaxAngle;
        float TrajectoryMaxErrorStart;
        float WallRideAngleToAllowLanding;
        float GrindOffset;
        float GrindMaxSpeedDownOntoGrind;
        float WallRideTestDist;
        float GrindMaxSpeedSqrIntoGrind;
        float MinNormalDeltaForSecondPass;
        float TrajectoryMaxTime;
        float GrindLockLedgeLowSideScalar2;
        float ScoreGrind;
        float ScoreLandingDirection;
        float MaxTrajectoryAdjust;
        float ConeAngleZ;
        float ConeAngleX;
        float NaturalAirOffVertsScalar;
        float ScoreWallrideHeight;
        int NumTrajectories;
        float GrindLandingVelScalar;
        float ConeAngleXSecondPass;
        float GrindLockLedgeScalar2;
        float SpeedFactorMax;
        float SpeedFactorMin;
        bool ShowTrajectories;
        float GrindLockLedgeScalar;
        bool ShowGrindAdjust;
        float GrindLockToTipDist;
        float TrajectoryMaxErrorEnd;
        float ConeAngleZSecondPass;
        float ScoreMiddleBonus;
        float MinTimeAfterApexForTransition;
    };

    // 0x830A2308
    static unsigned __int64 ClassKey()
    {
        return 0x429A8F4385DD539Dull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AB140
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_trajectory");
    }

    static void operator delete(void *, void *);

    // 0x830AB1B8
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_trajectory");
    }

    // 0x830AB238
    physics_trajectory(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_trajectory(const Attrib::RefSpec &, unsigned int);

    physics_trajectory(const Attrib::Instance &);

    physics_trajectory(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2300
    ~physics_trajectory()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    void Change(unsigned __int64);

    void Change(const Attrib::RefSpec &);

    void Change(const Attrib::Collection *);

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const physics_trajectory &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_trajectory &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_trajectory &) const;

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::GetParent;
    using Attrib::Instance::SetParent;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::IsDynamic;
    using Attrib::Instance::GetDynamicCollection;
    using Attrib::Instance::GetConstCollection;
    using Attrib::Instance::GetParentCollection;
    using Attrib::Instance::Get;
    using Attrib::Instance::Lookup;
    using Attrib::Instance::Contains;
    using Attrib::Instance::Iterator;
    using Attrib::Instance::LocalAttribCount;
    using Attrib::Instance::Add;
    using Attrib::Instance::Remove;
    using Attrib::Instance::Unmodify;
    using Attrib::Instance::Reserve;
    using Attrib::Instance::Flatten;
    using Attrib::Instance::Clone;
    using Attrib::Instance::Merge;
    using Attrib::Instance::GetMsgPort;
    using Attrib::Instance::SetMsgPort;

    // 0x82D8FAD0
    const float &ConeAngleX() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ConeAngleX;
    }

    bool ConeAngleX(float &) const;

    bool ConeAngleX(Attrib::TAttrib<float> &) const;

    bool Set_ConeAngleX(const float &);

    // 0x82DD1A20
    const float &ConeAngleXSecondPass() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ConeAngleXSecondPass;
    }

    bool ConeAngleXSecondPass(float &) const;

    bool ConeAngleXSecondPass(Attrib::TAttrib<float> &) const;

    bool Set_ConeAngleXSecondPass(const float &);

    // 0x82D8FAE0
    const float &ConeAngleZ() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ConeAngleZ;
    }

    bool ConeAngleZ(float &) const;

    bool ConeAngleZ(Attrib::TAttrib<float> &) const;

    bool Set_ConeAngleZ(const float &);

    // 0x82DD1A30
    const float &ConeAngleZSecondPass() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ConeAngleZSecondPass;
    }

    bool ConeAngleZSecondPass(float &) const;

    bool ConeAngleZSecondPass(Attrib::TAttrib<float> &) const;

    bool Set_ConeAngleZSecondPass(const float &);

    // 0x82DD1A40
    const Sk8::PointGraphData8 &ConeAngleZVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ConeAngleZVsSpeed;
    }

    bool ConeAngleZVsSpeed(Sk8::PointGraphData8 &) const;

    bool ConeAngleZVsSpeed(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_ConeAngleZVsSpeed(const Sk8::PointGraphData8 &);

    // 0x82DD1A50
    const float &GrindAdjustMaxAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindAdjustMaxAngle;
    }

    bool GrindAdjustMaxAngle(float &) const;

    bool GrindAdjustMaxAngle(Attrib::TAttrib<float> &) const;

    bool Set_GrindAdjustMaxAngle(const float &);

    // 0x82DD1A60
    const float &GrindDetectionRadius() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindDetectionRadius;
    }

    bool GrindDetectionRadius(float &) const;

    bool GrindDetectionRadius(Attrib::TAttrib<float> &) const;

    bool Set_GrindDetectionRadius(const float &);

    // 0x82DD1A70
    const float &GrindLandingMaxAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindLandingMaxAngle;
    }

    bool GrindLandingMaxAngle(float &) const;

    bool GrindLandingMaxAngle(Attrib::TAttrib<float> &) const;

    bool Set_GrindLandingMaxAngle(const float &);

    // 0x82DD1A80
    const float &GrindLandingVelScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindLandingVelScalar;
    }

    bool GrindLandingVelScalar(float &) const;

    bool GrindLandingVelScalar(Attrib::TAttrib<float> &) const;

    bool Set_GrindLandingVelScalar(const float &);

    // 0x82DD1A90
    const float &GrindLockLedgeLowSideScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindLockLedgeLowSideScalar;
    }

    bool GrindLockLedgeLowSideScalar(float &) const;

    bool GrindLockLedgeLowSideScalar(Attrib::TAttrib<float> &) const;

    bool Set_GrindLockLedgeLowSideScalar(const float &);

    // 0x82DD1AA0
    const float &GrindLockLedgeLowSideScalar2() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindLockLedgeLowSideScalar2;
    }

    bool GrindLockLedgeLowSideScalar2(float &) const;

    bool GrindLockLedgeLowSideScalar2(Attrib::TAttrib<float> &) const;

    bool Set_GrindLockLedgeLowSideScalar2(const float &);

    // 0x82DD1AB0
    const float &GrindLockLedgeScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindLockLedgeScalar;
    }

    bool GrindLockLedgeScalar(float &) const;

    bool GrindLockLedgeScalar(Attrib::TAttrib<float> &) const;

    bool Set_GrindLockLedgeScalar(const float &);

    // 0x82DD1AC0
    const float &GrindLockLedgeScalar2() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindLockLedgeScalar2;
    }

    bool GrindLockLedgeScalar2(float &) const;

    bool GrindLockLedgeScalar2(Attrib::TAttrib<float> &) const;

    bool Set_GrindLockLedgeScalar2(const float &);

    // 0x82DD1AD0
    const float &GrindLockToCentreDist() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindLockToCentreDist;
    }

    bool GrindLockToCentreDist(float &) const;

    bool GrindLockToCentreDist(Attrib::TAttrib<float> &) const;

    bool Set_GrindLockToCentreDist(const float &);

    // 0x82DD1AE0
    const float &GrindLockToTipDist() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindLockToTipDist;
    }

    bool GrindLockToTipDist(float &) const;

    bool GrindLockToTipDist(Attrib::TAttrib<float> &) const;

    bool Set_GrindLockToTipDist(const float &);

    // 0x82DD1AF0
    const float &GrindMaxSpeedDownOntoGrind() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindMaxSpeedDownOntoGrind;
    }

    bool GrindMaxSpeedDownOntoGrind(float &) const;

    bool GrindMaxSpeedDownOntoGrind(Attrib::TAttrib<float> &) const;

    bool Set_GrindMaxSpeedDownOntoGrind(const float &);

    // 0x82DD1B00
    const float &GrindMaxSpeedSqrIntoGrind() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindMaxSpeedSqrIntoGrind;
    }

    bool GrindMaxSpeedSqrIntoGrind(float &) const;

    bool GrindMaxSpeedSqrIntoGrind(Attrib::TAttrib<float> &) const;

    bool Set_GrindMaxSpeedSqrIntoGrind(const float &);

    // 0x82DD1B10
    const float &GrindMaxSpeedSqrIntoLedge() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindMaxSpeedSqrIntoLedge;
    }

    bool GrindMaxSpeedSqrIntoLedge(float &) const;

    bool GrindMaxSpeedSqrIntoLedge(Attrib::TAttrib<float> &) const;

    bool Set_GrindMaxSpeedSqrIntoLedge(const float &);

    // 0x82DD1B20
    const float &GrindOffset() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindOffset;
    }

    bool GrindOffset(float &) const;

    bool GrindOffset(Attrib::TAttrib<float> &) const;

    bool Set_GrindOffset(const float &);

    // 0x82DD1B30
    const Sk8::PointNegGraphData8 &GrindPenaltyVsDistToGrind() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindPenaltyVsDistToGrind;
    }

    bool GrindPenaltyVsDistToGrind(Sk8::PointNegGraphData8 &) const;

    bool GrindPenaltyVsDistToGrind(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_GrindPenaltyVsDistToGrind(const Sk8::PointNegGraphData8 &);

    // 0x82DD1B40
    const float &GrindTipScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindTipScalar;
    }

    bool GrindTipScalar(float &) const;

    bool GrindTipScalar(Attrib::TAttrib<float> &) const;

    bool Set_GrindTipScalar(const float &);

    const float &GroundSampleHeight() const;

    bool GroundSampleHeight(float &) const;

    bool GroundSampleHeight(Attrib::TAttrib<float> &) const;

    bool Set_GroundSampleHeight(const float &);

    // 0x82DD1B50
    const float &GroundSampleRadius() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GroundSampleRadius;
    }

    bool GroundSampleRadius(float &) const;

    bool GroundSampleRadius(Attrib::TAttrib<float> &) const;

    bool Set_GroundSampleRadius(const float &);

    // 0x82DD1B60
    const Sk8::PointNegGraphData8 &LandingComScalarVsSlope() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingComScalarVsSlope;
    }

    bool LandingComScalarVsSlope(Sk8::PointNegGraphData8 &) const;

    bool LandingComScalarVsSlope(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_LandingComScalarVsSlope(const Sk8::PointNegGraphData8 &);

    // 0x82DD1B70
    const Sk8::PointGraphData8 &LandingForceScalarVsDPVelNorm() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingForceScalarVsDPVelNorm;
    }

    bool LandingForceScalarVsDPVelNorm(Sk8::PointGraphData8 &) const;

    bool LandingForceScalarVsDPVelNorm(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_LandingForceScalarVsDPVelNorm(const Sk8::PointGraphData8 &);

    // 0x82DD1B80
    const Sk8::PointNegGraphData8 &LandingTimeBonus() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingTimeBonus;
    }

    bool LandingTimeBonus(Sk8::PointNegGraphData8 &) const;

    bool LandingTimeBonus(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_LandingTimeBonus(const Sk8::PointNegGraphData8 &);

    // 0x82DD1B90
    const float &MaxTrajectoryAdjust() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxTrajectoryAdjust;
    }

    bool MaxTrajectoryAdjust(float &) const;

    bool MaxTrajectoryAdjust(Attrib::TAttrib<float> &) const;

    bool Set_MaxTrajectoryAdjust(const float &);

    // 0x82DD1BA0
    const float &MinNormalDeltaForSecondPass() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinNormalDeltaForSecondPass;
    }

    bool MinNormalDeltaForSecondPass(float &) const;

    bool MinNormalDeltaForSecondPass(Attrib::TAttrib<float> &) const;

    bool Set_MinNormalDeltaForSecondPass(const float &);

    // 0x82DD1BB0
    const float &MinTimeAfterApexForTransition() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinTimeAfterApexForTransition;
    }

    bool MinTimeAfterApexForTransition(float &) const;

    bool MinTimeAfterApexForTransition(Attrib::TAttrib<float> &) const;

    bool Set_MinTimeAfterApexForTransition(const float &);

    // 0x82DD1BC0
    const float &MinTimeForTrajectoryToBeValid() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinTimeForTrajectoryToBeValid;
    }

    bool MinTimeForTrajectoryToBeValid(float &) const;

    bool MinTimeForTrajectoryToBeValid(Attrib::TAttrib<float> &) const;

    bool Set_MinTimeForTrajectoryToBeValid(const float &);

    // 0x82DD1BD0
    const float &NaturalAirOffVertsScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->NaturalAirOffVertsScalar;
    }

    bool NaturalAirOffVertsScalar(float &) const;

    bool NaturalAirOffVertsScalar(Attrib::TAttrib<float> &) const;

    bool Set_NaturalAirOffVertsScalar(const float &);

    // 0x82D8FAF0
    const int &NumTrajectories() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->NumTrajectories;
    }

    bool NumTrajectories(int &) const;

    bool NumTrajectories(Attrib::TAttrib<int> &) const;

    bool Set_NumTrajectories(const int &);

    // 0x82DD1BE0
    const float &ScoreGrind() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ScoreGrind;
    }

    bool ScoreGrind(float &) const;

    bool ScoreGrind(Attrib::TAttrib<float> &) const;

    bool Set_ScoreGrind(const float &);

    // 0x82DD1BF0
    const float &ScoreLandingDirection() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ScoreLandingDirection;
    }

    bool ScoreLandingDirection(float &) const;

    bool ScoreLandingDirection(Attrib::TAttrib<float> &) const;

    bool Set_ScoreLandingDirection(const float &);

    // 0x82DD1C00
    const float &ScoreLandingForce() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ScoreLandingForce;
    }

    bool ScoreLandingForce(float &) const;

    bool ScoreLandingForce(Attrib::TAttrib<float> &) const;

    bool Set_ScoreLandingForce(const float &);

    // 0x82DD1C10
    const float &ScoreMiddleBonus() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ScoreMiddleBonus;
    }

    bool ScoreMiddleBonus(float &) const;

    bool ScoreMiddleBonus(Attrib::TAttrib<float> &) const;

    bool Set_ScoreMiddleBonus(const float &);

    // 0x82DD1C20
    const float &ScoreSurface_DontAlign() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ScoreSurface_DontAlign;
    }

    bool ScoreSurface_DontAlign(float &) const;

    bool ScoreSurface_DontAlign(Attrib::TAttrib<float> &) const;

    bool Set_ScoreSurface_DontAlign(const float &);

    // 0x82DD1C30
    const float &ScoreSurface_Unrideable() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ScoreSurface_Unrideable;
    }

    bool ScoreSurface_Unrideable(float &) const;

    bool ScoreSurface_Unrideable(Attrib::TAttrib<float> &) const;

    bool Set_ScoreSurface_Unrideable(const float &);

    // 0x82DD1C40
    const float &ScoreTransition() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ScoreTransition;
    }

    bool ScoreTransition(float &) const;

    bool ScoreTransition(Attrib::TAttrib<float> &) const;

    bool Set_ScoreTransition(const float &);

    // 0x82DD1C50
    const float &ScoreWallrideHeight() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ScoreWallrideHeight;
    }

    bool ScoreWallrideHeight(float &) const;

    bool ScoreWallrideHeight(Attrib::TAttrib<float> &) const;

    bool Set_ScoreWallrideHeight(const float &);

    // 0x82DD1C60
    const bool &ShowGrindAdjust() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ShowGrindAdjust;
    }

    bool ShowGrindAdjust(bool &) const;

    bool ShowGrindAdjust(Attrib::TAttrib<bool> &) const;

    bool Set_ShowGrindAdjust(const bool &);

    // 0x82D72060
    const bool &ShowTrajectories() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ShowTrajectories;
    }

    bool ShowTrajectories(bool &) const;

    bool ShowTrajectories(Attrib::TAttrib<bool> &) const;

    bool Set_ShowTrajectories(const bool &);

    // 0x82DD1C70
    const float &SpeedFactorMax() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SpeedFactorMax;
    }

    bool SpeedFactorMax(float &) const;

    bool SpeedFactorMax(Attrib::TAttrib<float> &) const;

    bool Set_SpeedFactorMax(const float &);

    // 0x82DD1C80
    const float &SpeedFactorMin() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SpeedFactorMin;
    }

    bool SpeedFactorMin(float &) const;

    bool SpeedFactorMin(Attrib::TAttrib<float> &) const;

    bool Set_SpeedFactorMin(const float &);

    // 0x82DD1C90
    const float &TrajectoryMaxErrorEnd() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TrajectoryMaxErrorEnd;
    }

    bool TrajectoryMaxErrorEnd(float &) const;

    bool TrajectoryMaxErrorEnd(Attrib::TAttrib<float> &) const;

    bool Set_TrajectoryMaxErrorEnd(const float &);

    // 0x82DD1CA0
    const float &TrajectoryMaxErrorStart() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TrajectoryMaxErrorStart;
    }

    bool TrajectoryMaxErrorStart(float &) const;

    bool TrajectoryMaxErrorStart(Attrib::TAttrib<float> &) const;

    bool Set_TrajectoryMaxErrorStart(const float &);

    // 0x82DD1CB0
    const float &TrajectoryMaxTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TrajectoryMaxTime;
    }

    bool TrajectoryMaxTime(float &) const;

    bool TrajectoryMaxTime(Attrib::TAttrib<float> &) const;

    bool Set_TrajectoryMaxTime(const float &);

    // 0x82DD1CC0
    const float &WallRideAngleToAllowLanding() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WallRideAngleToAllowLanding;
    }

    bool WallRideAngleToAllowLanding(float &) const;

    bool WallRideAngleToAllowLanding(Attrib::TAttrib<float> &) const;

    bool Set_WallRideAngleToAllowLanding(const float &);

    // 0x82DD1CD0
    const Sk8::PointNegGraphData4 &WallRideBoost() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WallRideBoost;
    }

    bool WallRideBoost(Sk8::PointNegGraphData4 &) const;

    bool WallRideBoost(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_WallRideBoost(const Sk8::PointNegGraphData4 &);

    // 0x82DD1CE0
    const float &WallRideMinHeightFromGround() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WallRideMinHeightFromGround;
    }

    bool WallRideMinHeightFromGround(float &) const;

    bool WallRideMinHeightFromGround(Attrib::TAttrib<float> &) const;

    bool Set_WallRideMinHeightFromGround(const float &);

    // 0x82D72070
    const float &WallRideTestDist() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WallRideTestDist;
    }

    bool WallRideTestDist(float &) const;

    bool WallRideTestDist(Attrib::TAttrib<float> &) const;

    bool Set_WallRideTestDist(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_trajectory &ConvertFromInstance(const Attrib::Instance &);

    static physics_trajectory &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_TRAJECTORY_H

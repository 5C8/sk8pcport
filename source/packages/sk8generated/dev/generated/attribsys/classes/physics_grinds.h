// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_grinds: generated accessors for the "physics_grinds" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_GRINDS_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_GRINDS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"
#include "generated/attribsys/classes/physics_friction.h"
namespace Attrib {
namespace Gen {

/// Physics tuning of grinds and slides: alignment distance and force, angular damping, base and
/// balance foot forces, boardslide crooked threshold, exit tip, involuntary exit force and level
/// torque, the entry threshold scalar against slope, exit assist, contraction and lean angle,
/// friction (coefficient, over time, metal railing friction of deck and truck), grab and pin
/// against slope, gravity relief, the grind look-ahead, jump velocity against energy, leading tip
/// force, normal torque and torque strength, side speed loss, test depth, deck centre to truck and
/// truck to wheel distances, vert engagement and entry help, trick exit frames, nearby grindable
/// and stompy landing radii, and wipeout frame count and slow speed; held by
/// Sk8::GlobalAttributeCollection (physics_grinds_default); all its attributes are layout
/// attributes.
class physics_grinds : private Attrib::Instance
{
    typedef float TypeOf_AlignDist;
    typedef float TypeOf_AlignForce;
    typedef float TypeOf_AngularDamping;
    typedef float TypeOf_AvoidStompyLandingRadius;
    typedef float TypeOf_BalanceFootForce;
    typedef float TypeOf_BaseFootForce;
    typedef float TypeOf_BoardslideCrookedThreshold;
    typedef float TypeOf_BoardslideExitTip;
    typedef float TypeOf_BoardslideInvoluntaryExitForce;
    typedef float TypeOf_BoardslideLevelTorque;
    typedef float TypeOf_DeckCenterToTruck;
    typedef Sk8::PointNegGraphData4 TypeOf_DVEntryThreshScalarVsSinSlope;
    typedef Sk8::PointNegGraphData4 TypeOf_ExitAssistVsLeanAngle;
    typedef Sk8::PointNegGraphData4 TypeOf_ExitContractionVsDistance;
    typedef Sk8::PointNegGraphData8 TypeOf_ExitLeanAngleVsTime;
    typedef float TypeOf_FrictionCoefficient;
    typedef Sk8::PointNegGraphData4 TypeOf_FrictionVsTime;
    typedef Sk8::PointGraphData4 TypeOf_GrabVsSlope;
    typedef Sk8::PointNegGraphData4 TypeOf_GravityReliefTimeVsLinearSpeed;
    typedef float TypeOf_GrindLookAheadScalar;
    typedef Sk8::PointNegGraphData4 TypeOf_JumpVelVsEnergy;
    typedef float TypeOf_LeadingTipForce;
    typedef int TypeOf_MaxFramesForTrickExit;
    typedef float TypeOf_MetalRailingFriction_Deck;
    typedef float TypeOf_MetalRailingFriction_Truck;
    typedef float TypeOf_NearbyGrindableRadius;
    typedef float TypeOf_NormalTorque;
    typedef Sk8::PointGraphData4 TypeOf_PinVsSlope;
    typedef float TypeOf_SideSpeedLoss;
    typedef float TypeOf_TestDepth;
    typedef float TypeOf_TestDepthEpsilon;
    typedef Sk8::PointNegGraphData4 TypeOf_TimeOfGravityReliefVsVerticalSpeed;
    typedef float TypeOf_TorqueStrength;
    typedef float TypeOf_TruckToWheel;
    typedef Sk8::PointNegGraphData4 TypeOf_VertEngagementHelpVsVelY;
    typedef Sk8::PointNegGraphData4 TypeOf_VertEntryHelpVsVelY;
    typedef int TypeOf_WipeoutMaxFrameCount;
    typedef float TypeOf_WipeoutSlowSpeed;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointNegGraphData8 ExitLeanAngleVsTime;
        Sk8::PointNegGraphData4 TimeOfGravityReliefVsVerticalSpeed;
        Sk8::PointNegGraphData4 DVEntryThreshScalarVsSinSlope;
        Sk8::PointNegGraphData4 VertEngagementHelpVsVelY;
        Sk8::PointNegGraphData4 ExitContractionVsDistance;
        Sk8::PointNegGraphData4 VertEntryHelpVsVelY;
        Sk8::PointNegGraphData4 JumpVelVsEnergy;
        Sk8::PointNegGraphData4 FrictionVsTime;
        Sk8::PointNegGraphData4 GravityReliefTimeVsLinearSpeed;
        Sk8::PointNegGraphData4 ExitAssistVsLeanAngle;
        Sk8::PointGraphData4 PinVsSlope;
        Sk8::PointGraphData4 GrabVsSlope;
        float AlignForce;
        float LeadingTipForce;
        float NormalTorque;
        float BoardslideLevelTorque;
        float DeckCenterToTruck;
        float GrindLookAheadScalar;
        float AvoidStompyLandingRadius;
        float BalanceFootForce;
        float TestDepth;
        float BoardslideCrookedThreshold;
        float NearbyGrindableRadius;
        int WipeoutMaxFrameCount;
        float AlignDist;
        float SideSpeedLoss;
        float AngularDamping;
        float TorqueStrength;
        float TruckToWheel;
        float WipeoutSlowSpeed;
        float BaseFootForce;
        int MaxFramesForTrickExit;
        float BoardslideExitTip;
        float TestDepthEpsilon;
        float MetalRailingFriction_Deck;
        float BoardslideInvoluntaryExitForce;
        float MetalRailingFriction_Truck;
        float FrictionCoefficient;
    };

    // 0x830A2150
    static unsigned __int64 ClassKey()
    {
        return 0x4F844D6308A38B54ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830A9DC8
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_grinds");
    }

    static void operator delete(void *, void *);

    // 0x830A9E40
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_grinds");
    }

    // 0x830A9EC0
    physics_grinds(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_grinds(const Attrib::RefSpec &, unsigned int);

    physics_grinds(const Attrib::Instance &);

    physics_grinds(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2148
    ~physics_grinds()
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

    const physics_grinds &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_grinds &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_grinds &) const;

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

    const float &AlignDist() const;

    bool AlignDist(float &) const;

    bool AlignDist(Attrib::TAttrib<float> &) const;

    bool Set_AlignDist(const float &);

    const float &AlignForce() const;

    bool AlignForce(float &) const;

    bool AlignForce(Attrib::TAttrib<float> &) const;

    bool Set_AlignForce(const float &);

    const float &AngularDamping() const;

    bool AngularDamping(float &) const;

    bool AngularDamping(Attrib::TAttrib<float> &) const;

    bool Set_AngularDamping(const float &);

    const float &AvoidStompyLandingRadius() const;

    bool AvoidStompyLandingRadius(float &) const;

    bool AvoidStompyLandingRadius(Attrib::TAttrib<float> &) const;

    bool Set_AvoidStompyLandingRadius(const float &);

    const float &BalanceFootForce() const;

    bool BalanceFootForce(float &) const;

    bool BalanceFootForce(Attrib::TAttrib<float> &) const;

    bool Set_BalanceFootForce(const float &);

    const float &BaseFootForce() const;

    bool BaseFootForce(float &) const;

    bool BaseFootForce(Attrib::TAttrib<float> &) const;

    bool Set_BaseFootForce(const float &);

    const float &BoardslideCrookedThreshold() const;

    bool BoardslideCrookedThreshold(float &) const;

    bool BoardslideCrookedThreshold(Attrib::TAttrib<float> &) const;

    bool Set_BoardslideCrookedThreshold(const float &);

    const float &BoardslideExitTip() const;

    bool BoardslideExitTip(float &) const;

    bool BoardslideExitTip(Attrib::TAttrib<float> &) const;

    bool Set_BoardslideExitTip(const float &);

    const float &BoardslideInvoluntaryExitForce() const;

    bool BoardslideInvoluntaryExitForce(float &) const;

    bool BoardslideInvoluntaryExitForce(Attrib::TAttrib<float> &) const;

    bool Set_BoardslideInvoluntaryExitForce(const float &);

    const float &BoardslideLevelTorque() const;

    bool BoardslideLevelTorque(float &) const;

    bool BoardslideLevelTorque(Attrib::TAttrib<float> &) const;

    bool Set_BoardslideLevelTorque(const float &);

    // 0x82D4A218
    const float &DeckCenterToTruck() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckCenterToTruck;
    }

    bool DeckCenterToTruck(float &) const;

    bool DeckCenterToTruck(Attrib::TAttrib<float> &) const;

    bool Set_DeckCenterToTruck(const float &);

    // 0x82DD0D58
    const Sk8::PointNegGraphData4 &DVEntryThreshScalarVsSinSlope() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DVEntryThreshScalarVsSinSlope;
    }

    bool DVEntryThreshScalarVsSinSlope(Sk8::PointNegGraphData4 &) const;

    bool DVEntryThreshScalarVsSinSlope(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_DVEntryThreshScalarVsSinSlope(const Sk8::PointNegGraphData4 &);

    // 0x82DBEC30
    const Sk8::PointNegGraphData4 &ExitAssistVsLeanAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ExitAssistVsLeanAngle;
    }

    bool ExitAssistVsLeanAngle(Sk8::PointNegGraphData4 &) const;

    bool ExitAssistVsLeanAngle(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_ExitAssistVsLeanAngle(const Sk8::PointNegGraphData4 &);

    const Sk8::PointNegGraphData4 &ExitContractionVsDistance() const;

    bool ExitContractionVsDistance(Sk8::PointNegGraphData4 &) const;

    bool ExitContractionVsDistance(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_ExitContractionVsDistance(const Sk8::PointNegGraphData4 &);

    // 0x82DD0D68
    const Sk8::PointNegGraphData8 &ExitLeanAngleVsTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ExitLeanAngleVsTime;
    }

    bool ExitLeanAngleVsTime(Sk8::PointNegGraphData8 &) const;

    bool ExitLeanAngleVsTime(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_ExitLeanAngleVsTime(const Sk8::PointNegGraphData8 &);

    const float &FrictionCoefficient() const;

    bool FrictionCoefficient(float &) const;

    bool FrictionCoefficient(Attrib::TAttrib<float> &) const;

    bool Set_FrictionCoefficient(const float &);

    // 0x82DD0D78
    const Sk8::PointNegGraphData4 &FrictionVsTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FrictionVsTime;
    }

    bool FrictionVsTime(Sk8::PointNegGraphData4 &) const;

    bool FrictionVsTime(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_FrictionVsTime(const Sk8::PointNegGraphData4 &);

    // 0x82DBEC40
    const Sk8::PointGraphData4 &GrabVsSlope() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrabVsSlope;
    }

    bool GrabVsSlope(Sk8::PointGraphData4 &) const;

    bool GrabVsSlope(Attrib::TAttrib<Sk8::PointGraphData4> &) const;

    bool Set_GrabVsSlope(const Sk8::PointGraphData4 &);

    // 0x82DD0D88
    const Sk8::PointNegGraphData4 &GravityReliefTimeVsLinearSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GravityReliefTimeVsLinearSpeed;
    }

    bool GravityReliefTimeVsLinearSpeed(Sk8::PointNegGraphData4 &) const;

    bool GravityReliefTimeVsLinearSpeed(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_GravityReliefTimeVsLinearSpeed(const Sk8::PointNegGraphData4 &);

    // 0x82DBEC50
    const float &GrindLookAheadScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindLookAheadScalar;
    }

    bool GrindLookAheadScalar(float &) const;

    bool GrindLookAheadScalar(Attrib::TAttrib<float> &) const;

    bool Set_GrindLookAheadScalar(const float &);

    const Sk8::PointNegGraphData4 &JumpVelVsEnergy() const;

    bool JumpVelVsEnergy(Sk8::PointNegGraphData4 &) const;

    bool JumpVelVsEnergy(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_JumpVelVsEnergy(const Sk8::PointNegGraphData4 &);

    const float &LeadingTipForce() const;

    bool LeadingTipForce(float &) const;

    bool LeadingTipForce(Attrib::TAttrib<float> &) const;

    bool Set_LeadingTipForce(const float &);

    const int &MaxFramesForTrickExit() const;

    bool MaxFramesForTrickExit(int &) const;

    bool MaxFramesForTrickExit(Attrib::TAttrib<int> &) const;

    bool Set_MaxFramesForTrickExit(const int &);

    const float &MetalRailingFriction_Deck() const;

    bool MetalRailingFriction_Deck(float &) const;

    bool MetalRailingFriction_Deck(Attrib::TAttrib<float> &) const;

    bool Set_MetalRailingFriction_Deck(const float &);

    const float &MetalRailingFriction_Truck() const;

    bool MetalRailingFriction_Truck(float &) const;

    bool MetalRailingFriction_Truck(Attrib::TAttrib<float> &) const;

    bool Set_MetalRailingFriction_Truck(const float &);

    const float &NearbyGrindableRadius() const;

    bool NearbyGrindableRadius(float &) const;

    bool NearbyGrindableRadius(Attrib::TAttrib<float> &) const;

    bool Set_NearbyGrindableRadius(const float &);

    const float &NormalTorque() const;

    bool NormalTorque(float &) const;

    bool NormalTorque(Attrib::TAttrib<float> &) const;

    bool Set_NormalTorque(const float &);

    const Sk8::PointGraphData4 &PinVsSlope() const;

    bool PinVsSlope(Sk8::PointGraphData4 &) const;

    bool PinVsSlope(Attrib::TAttrib<Sk8::PointGraphData4> &) const;

    bool Set_PinVsSlope(const Sk8::PointGraphData4 &);

    const float &SideSpeedLoss() const;

    bool SideSpeedLoss(float &) const;

    bool SideSpeedLoss(Attrib::TAttrib<float> &) const;

    bool Set_SideSpeedLoss(const float &);

    // 0x82D4A228
    const float &TestDepth() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TestDepth;
    }

    bool TestDepth(float &) const;

    bool TestDepth(Attrib::TAttrib<float> &) const;

    bool Set_TestDepth(const float &);

    // 0x82D4A238
    const float &TestDepthEpsilon() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TestDepthEpsilon;
    }

    bool TestDepthEpsilon(float &) const;

    bool TestDepthEpsilon(Attrib::TAttrib<float> &) const;

    bool Set_TestDepthEpsilon(const float &);

    // 0x82DD0D98
    const Sk8::PointNegGraphData4 &TimeOfGravityReliefVsVerticalSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TimeOfGravityReliefVsVerticalSpeed;
    }

    bool TimeOfGravityReliefVsVerticalSpeed(Sk8::PointNegGraphData4 &) const;

    bool TimeOfGravityReliefVsVerticalSpeed(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_TimeOfGravityReliefVsVerticalSpeed(const Sk8::PointNegGraphData4 &);

    const float &TorqueStrength() const;

    bool TorqueStrength(float &) const;

    bool TorqueStrength(Attrib::TAttrib<float> &) const;

    bool Set_TorqueStrength(const float &);

    // 0x82D4A248
    const float &TruckToWheel() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TruckToWheel;
    }

    bool TruckToWheel(float &) const;

    bool TruckToWheel(Attrib::TAttrib<float> &) const;

    bool Set_TruckToWheel(const float &);

    // 0x82DD0DA8
    const Sk8::PointNegGraphData4 &VertEngagementHelpVsVelY() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->VertEngagementHelpVsVelY;
    }

    bool VertEngagementHelpVsVelY(Sk8::PointNegGraphData4 &) const;

    bool VertEngagementHelpVsVelY(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_VertEngagementHelpVsVelY(const Sk8::PointNegGraphData4 &);

    const Sk8::PointNegGraphData4 &VertEntryHelpVsVelY() const;

    bool VertEntryHelpVsVelY(Sk8::PointNegGraphData4 &) const;

    bool VertEntryHelpVsVelY(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_VertEntryHelpVsVelY(const Sk8::PointNegGraphData4 &);

    const int &WipeoutMaxFrameCount() const;

    bool WipeoutMaxFrameCount(int &) const;

    bool WipeoutMaxFrameCount(Attrib::TAttrib<int> &) const;

    bool Set_WipeoutMaxFrameCount(const int &);

    const float &WipeoutSlowSpeed() const;

    bool WipeoutSlowSpeed(float &) const;

    bool WipeoutSlowSpeed(Attrib::TAttrib<float> &) const;

    bool Set_WipeoutSlowSpeed(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_grinds &ConvertFromInstance(const Attrib::Instance &);

    static physics_grinds &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_GRINDS_H

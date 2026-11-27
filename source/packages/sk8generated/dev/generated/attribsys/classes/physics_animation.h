// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_animation: generated accessors for the "physics_animation" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_ANIMATION_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_ANIMATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "physics/physdata.h"
#include "util/pointgraph.h"

namespace Attrib {
namespace Gen {

/// Skater physics-animation tuning: the turn animation (damping, direction and lean filters,
/// maximum lean, physics weight, speed graph), holding and pumping blends and accelerations, IK
/// angles and release, landing adjustment (coffin bounce, grind, ground and manual spring
/// constants, desired centre of mass), sketchy landing thresholds, quickness, and joint softness
/// and strength; Sk8::Physics::Skeleton::UpdateLandingAdjust calls its accessors.
class physics_animation : private Attrib::Instance
{
    typedef Sk8::PointGraphData4 TypeOf_AnimationTurnDamping;
    typedef Sk8::Physics::PhysicsControllerData TypeOf_AnimationTurnDirFilter;
    typedef Sk8::Physics::PhysicsControllerData TypeOf_AnimationTurnDirFilterSlow;
    typedef float TypeOf_AnimationTurnDirMax;
    typedef float TypeOf_AnimationTurnGraphX;
    typedef Sk8::Physics::PhysicsControllerData TypeOf_AnimationTurnLeanFilter;
    typedef Sk8::Physics::PhysicsControllerData TypeOf_AnimationTurnLeanFilterSlow;
    typedef float TypeOf_AnimationTurnMaxLean;
    typedef float TypeOf_AnimationTurnPhysicsWeight;
    typedef Sk8::PointGraphData8 TypeOf_AnimationTurnSpeedGraph;
    typedef float TypeOf_AnimationTurnWobbleScalar;
    typedef float TypeOf_DriveStrengthChildFactor;
    typedef float TypeOf_HipsLandingVelScalar;
    typedef float TypeOf_HoldingBlendDown;
    typedef float TypeOf_HoldingBlendUp;
    typedef float TypeOf_HoldingIntegralBlend;
    typedef float TypeOf_HoldingMaxAcceleration;
    typedef float TypeOf_HoldingMinVal;
    typedef float TypeOf_HookSoftDsp;
    typedef float TypeOf_HookSoftStr;
    typedef float TypeOf_IKMaxAngle;
    typedef float TypeOf_IKMinAngle;
    typedef float TypeOf_InputQuicknessBlendVal;
    typedef float TypeOf_InputQuicknessMax;
    typedef float TypeOf_LandingAdjustCoffinBounceBaseHeight;
    typedef float TypeOf_LandingAdjustCoffinBounceFramesToBlendAway;
    typedef Sk8::PointNegGraphData4 TypeOf_LandingAdjustCoffinBounceHeight;
    typedef float TypeOf_LandingAdjustCoffinBounceMaxVel;
    typedef float TypeOf_LandingAdjustCoffinBounceTime;
    typedef float TypeOf_LandingAdjustDesiredCom;
    typedef Sk8::PointNegGraphData4 TypeOf_LandingAdjustGrindBlend;
    typedef float TypeOf_LandingAdjustGrindBlendTowardsAnimTargetSpeed;
    typedef float TypeOf_LandingAdjustGrindK1;
    typedef float TypeOf_LandingAdjustGrindK2;
    typedef float TypeOf_LandingAdjustGrindStartUsingAnimTargetAfterTime;
    typedef float TypeOf_LandingAdjustGroundK1;
    typedef float TypeOf_LandingAdjustGroundK2;
    typedef float TypeOf_LandingAdjustGroundMinCompressionTime;
    typedef Sk8::PointNegGraphData4 TypeOf_LandingAdjustManualBlend;
    typedef float TypeOf_LandingAdjustManualK1;
    typedef float TypeOf_LandingAdjustManualK2;
    typedef float TypeOf_LandingAdjustMaxVel;
    typedef float TypeOf_LandingAdjustMinYPos;
    typedef Sk8::PointGraphData4 TypeOf_LandingSketchySideAngle;
    typedef Sk8::PointGraphData4 TypeOf_LandingSketchySideSpeed;
    typedef Sk8::PointGraphData4 TypeOf_LandingSketchyTwistSpin;
    typedef float TypeOf_MaxDeckZAxisYForAnimatedDeck;
    typedef float TypeOf_MaxWheelDistForContact;
    typedef float TypeOf_MinAngularStrength;
    typedef float TypeOf_MinRootAngularStrength;
    typedef float TypeOf_PartialRagdollLinearScalar;
    typedef float TypeOf_PostIKMinYAxisVal;
    typedef float TypeOf_PumpingMaxAcceleration;
    typedef float TypeOf_PumpingMaxDelta;
    typedef float TypeOf_QuicknessMaxDelta;
    typedef Sk8::PointGraphData8 TypeOf_QuicknessMaxDeltaVsLeanDelta;
    typedef float TypeOf_QuicknessMaxLeanDelta;
    typedef Sk8::PointGraphData8 TypeOf_QuicknessVsQuickness;
    typedef Sk8::PointGraphData8 TypeOf_ReleaseIKGraph;
    typedef float TypeOf_ReleaseIKTime;
    typedef float TypeOf_SkateboardHookStrength;
    typedef float TypeOf_SoftDsp;
    typedef float TypeOf_SoftDspIK;
    typedef float TypeOf_SoftStr;
    typedef float TypeOf_SoftStrIK;
    typedef Sk8::PointNegGraphData4 TypeOf_SpeedWobbleTurnBlend;
    typedef bool TypeOf_UseCorrectionForce;
    typedef bool TypeOf_UseJoints;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointGraphData8 AnimationTurnSpeedGraph;
        Sk8::PointGraphData8 QuicknessVsQuickness;
        Sk8::PointGraphData8 ReleaseIKGraph;
        Sk8::PointGraphData8 QuicknessMaxDeltaVsLeanDelta;
        Sk8::PointNegGraphData4 LandingAdjustManualBlend;
        Sk8::PointNegGraphData4 SpeedWobbleTurnBlend;
        Sk8::PointGraphData4 LandingSketchySideAngle;
        Sk8::PointGraphData4 LandingSketchySideSpeed;
        Sk8::PointGraphData4 LandingSketchyTwistSpin;
        Sk8::PointGraphData4 AnimationTurnDamping;
        Sk8::Physics::PhysicsControllerData AnimationTurnDirFilterSlow;
        Sk8::Physics::PhysicsControllerData AnimationTurnLeanFilterSlow;
        Sk8::Physics::PhysicsControllerData AnimationTurnDirFilter;
        Sk8::Physics::PhysicsControllerData AnimationTurnLeanFilter;
        float LandingAdjustGrindK2;
        float LandingAdjustGrindK1;
        float PartialRagdollLinearScalar;
        float HookSoftDsp;
        float SoftStr;
        float LandingAdjustManualK2;
        float MaxDeckZAxisYForAnimatedDeck;
        float LandingAdjustManualK1;
        float QuicknessMaxDelta;
        float LandingAdjustCoffinBounceBaseHeight;
        float DriveStrengthChildFactor;
        float AnimationTurnMaxLean;
        float LandingAdjustGrindStartUsingAnimTargetAfterTime;
        float MaxWheelDistForContact;
        float QuicknessMaxLeanDelta;
        bool UseCorrectionForce;
        float SoftDsp;
        float LandingAdjustMaxVel;
        float HoldingBlendDown;
        float LandingAdjustGrindBlendTowardsAnimTargetSpeed;
        float MinRootAngularStrength;
        float PumpingMaxAcceleration;
        float SoftStrIK;
        float PumpingMaxDelta;
        float LandingAdjustCoffinBounceFramesToBlendAway;
        float HoldingMinVal;
        float HoldingBlendUp;
        float LandingAdjustGroundMinCompressionTime;
        float MinAngularStrength;
        float LandingAdjustGroundK1;
        float AnimationTurnPhysicsWeight;
        float LandingAdjustGroundK2;
        float HookSoftStr;
        float InputQuicknessMax;
        float InputQuicknessBlendVal;
        float SkateboardHookStrength;
        float LandingAdjustMinYPos;
        float HoldingIntegralBlend;
        float IKMaxAngle;
        float LandingAdjustDesiredCom;
        float AnimationTurnDirMax;
        float HipsLandingVelScalar;
        float SoftDspIK;
        float ReleaseIKTime;
        float LandingAdjustCoffinBounceTime;
        float AnimationTurnWobbleScalar;
        float HoldingMaxAcceleration;
        float LandingAdjustCoffinBounceMaxVel;
        float IKMinAngle;
        bool UseJoints;
        float PostIKMinYAxisVal;
        float AnimationTurnGraphX;
    };

    // 0x82D8B830
    static unsigned __int64 ClassKey()
    {
        return 0x74BC9C93AFFE6AACull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AADB8
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_animation");
    }

    static void operator delete(void *, void *);

    // 0x830AAE30
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_animation");
    }

    // 0x82D8DC68
    physics_animation(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_animation(const Attrib::RefSpec &, unsigned int);

    physics_animation(const Attrib::Instance &);

    physics_animation(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82D8B828
    ~physics_animation()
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

    const physics_animation &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_animation &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_animation &) const;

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

    const Sk8::PointGraphData4 &AnimationTurnDamping() const;

    bool AnimationTurnDamping(Sk8::PointGraphData4 &) const;

    bool AnimationTurnDamping(Attrib::TAttrib<Sk8::PointGraphData4> &) const;

    bool Set_AnimationTurnDamping(const Sk8::PointGraphData4 &);

    // 0x82D58980
    const Sk8::Physics::PhysicsControllerData &AnimationTurnDirFilter() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AnimationTurnDirFilter;
    }

    bool AnimationTurnDirFilter(Sk8::Physics::PhysicsControllerData &) const;

    bool AnimationTurnDirFilter(Attrib::TAttrib<Sk8::Physics::PhysicsControllerData> &) const;

    bool Set_AnimationTurnDirFilter(const Sk8::Physics::PhysicsControllerData &);

    // 0x82D58990
    const Sk8::Physics::PhysicsControllerData &AnimationTurnDirFilterSlow() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AnimationTurnDirFilterSlow;
    }

    bool AnimationTurnDirFilterSlow(Sk8::Physics::PhysicsControllerData &) const;

    bool AnimationTurnDirFilterSlow(Attrib::TAttrib<Sk8::Physics::PhysicsControllerData> &) const;

    bool Set_AnimationTurnDirFilterSlow(const Sk8::Physics::PhysicsControllerData &);

    // 0x82D589A0
    const float &AnimationTurnDirMax() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AnimationTurnDirMax;
    }

    bool AnimationTurnDirMax(float &) const;

    bool AnimationTurnDirMax(Attrib::TAttrib<float> &) const;

    bool Set_AnimationTurnDirMax(const float &);

    // 0x82D589B0
    const float &AnimationTurnGraphX() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AnimationTurnGraphX;
    }

    bool AnimationTurnGraphX(float &) const;

    bool AnimationTurnGraphX(Attrib::TAttrib<float> &) const;

    bool Set_AnimationTurnGraphX(const float &);

    // 0x82D589C0
    const Sk8::Physics::PhysicsControllerData &AnimationTurnLeanFilter() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AnimationTurnLeanFilter;
    }

    bool AnimationTurnLeanFilter(Sk8::Physics::PhysicsControllerData &) const;

    bool AnimationTurnLeanFilter(Attrib::TAttrib<Sk8::Physics::PhysicsControllerData> &) const;

    bool Set_AnimationTurnLeanFilter(const Sk8::Physics::PhysicsControllerData &);

    // 0x82D589D0
    const Sk8::Physics::PhysicsControllerData &AnimationTurnLeanFilterSlow() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AnimationTurnLeanFilterSlow;
    }

    bool AnimationTurnLeanFilterSlow(Sk8::Physics::PhysicsControllerData &) const;

    bool AnimationTurnLeanFilterSlow(Attrib::TAttrib<Sk8::Physics::PhysicsControllerData> &) const;

    bool Set_AnimationTurnLeanFilterSlow(const Sk8::Physics::PhysicsControllerData &);

    // 0x82D589E0
    const float &AnimationTurnMaxLean() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AnimationTurnMaxLean;
    }

    bool AnimationTurnMaxLean(float &) const;

    bool AnimationTurnMaxLean(Attrib::TAttrib<float> &) const;

    bool Set_AnimationTurnMaxLean(const float &);

    // 0x82D589F0
    const float &AnimationTurnPhysicsWeight() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AnimationTurnPhysicsWeight;
    }

    bool AnimationTurnPhysicsWeight(float &) const;

    bool AnimationTurnPhysicsWeight(Attrib::TAttrib<float> &) const;

    bool Set_AnimationTurnPhysicsWeight(const float &);

    // 0x82D58A00
    const Sk8::PointGraphData8 &AnimationTurnSpeedGraph() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AnimationTurnSpeedGraph;
    }

    bool AnimationTurnSpeedGraph(Sk8::PointGraphData8 &) const;

    bool AnimationTurnSpeedGraph(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_AnimationTurnSpeedGraph(const Sk8::PointGraphData8 &);

    // 0x82D58A10
    const float &AnimationTurnWobbleScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AnimationTurnWobbleScalar;
    }

    bool AnimationTurnWobbleScalar(float &) const;

    bool AnimationTurnWobbleScalar(Attrib::TAttrib<float> &) const;

    bool Set_AnimationTurnWobbleScalar(const float &);

    const float &DriveStrengthChildFactor() const;

    bool DriveStrengthChildFactor(float &) const;

    bool DriveStrengthChildFactor(Attrib::TAttrib<float> &) const;

    bool Set_DriveStrengthChildFactor(const float &);

    const float &HipsLandingVelScalar() const;

    bool HipsLandingVelScalar(float &) const;

    bool HipsLandingVelScalar(Attrib::TAttrib<float> &) const;

    bool Set_HipsLandingVelScalar(const float &);

    // 0x82D58A20
    const float &HoldingBlendDown() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->HoldingBlendDown;
    }

    bool HoldingBlendDown(float &) const;

    bool HoldingBlendDown(Attrib::TAttrib<float> &) const;

    bool Set_HoldingBlendDown(const float &);

    // 0x82D58A30
    const float &HoldingBlendUp() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->HoldingBlendUp;
    }

    bool HoldingBlendUp(float &) const;

    bool HoldingBlendUp(Attrib::TAttrib<float> &) const;

    bool Set_HoldingBlendUp(const float &);

    // 0x82D58A40
    const float &HoldingIntegralBlend() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->HoldingIntegralBlend;
    }

    bool HoldingIntegralBlend(float &) const;

    bool HoldingIntegralBlend(Attrib::TAttrib<float> &) const;

    bool Set_HoldingIntegralBlend(const float &);

    // 0x82D58A50
    const float &HoldingMaxAcceleration() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->HoldingMaxAcceleration;
    }

    bool HoldingMaxAcceleration(float &) const;

    bool HoldingMaxAcceleration(Attrib::TAttrib<float> &) const;

    bool Set_HoldingMaxAcceleration(const float &);

    // 0x82D58A60
    const float &HoldingMinVal() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->HoldingMinVal;
    }

    bool HoldingMinVal(float &) const;

    bool HoldingMinVal(Attrib::TAttrib<float> &) const;

    bool Set_HoldingMinVal(const float &);

    // 0x82D8DD08
    const float &HookSoftDsp() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->HookSoftDsp;
    }

    bool HookSoftDsp(float &) const;

    bool HookSoftDsp(Attrib::TAttrib<float> &) const;

    bool Set_HookSoftDsp(const float &);

    // 0x82D8DD18
    const float &HookSoftStr() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->HookSoftStr;
    }

    bool HookSoftStr(float &) const;

    bool HookSoftStr(Attrib::TAttrib<float> &) const;

    bool Set_HookSoftStr(const float &);

    // 0x82D8DD28
    const float &IKMaxAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->IKMaxAngle;
    }

    bool IKMaxAngle(float &) const;

    bool IKMaxAngle(Attrib::TAttrib<float> &) const;

    bool Set_IKMaxAngle(const float &);

    // 0x82D8DD38
    const float &IKMinAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->IKMinAngle;
    }

    bool IKMinAngle(float &) const;

    bool IKMinAngle(Attrib::TAttrib<float> &) const;

    bool Set_IKMinAngle(const float &);

    // 0x82D58A70
    const float &InputQuicknessBlendVal() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->InputQuicknessBlendVal;
    }

    bool InputQuicknessBlendVal(float &) const;

    bool InputQuicknessBlendVal(Attrib::TAttrib<float> &) const;

    bool Set_InputQuicknessBlendVal(const float &);

    // 0x82D58A80
    const float &InputQuicknessMax() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->InputQuicknessMax;
    }

    bool InputQuicknessMax(float &) const;

    bool InputQuicknessMax(Attrib::TAttrib<float> &) const;

    bool Set_InputQuicknessMax(const float &);

    // 0x82D8DD48
    const float &LandingAdjustCoffinBounceBaseHeight() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingAdjustCoffinBounceBaseHeight;
    }

    bool LandingAdjustCoffinBounceBaseHeight(float &) const;

    bool LandingAdjustCoffinBounceBaseHeight(Attrib::TAttrib<float> &) const;

    bool Set_LandingAdjustCoffinBounceBaseHeight(const float &);

    // 0x82D8DD58
    const float &LandingAdjustCoffinBounceFramesToBlendAway() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingAdjustCoffinBounceFramesToBlendAway;
    }

    bool LandingAdjustCoffinBounceFramesToBlendAway(float &) const;

    bool LandingAdjustCoffinBounceFramesToBlendAway(Attrib::TAttrib<float> &) const;

    bool Set_LandingAdjustCoffinBounceFramesToBlendAway(const float &);

    // 0x82D8B850
    const Sk8::PointNegGraphData4 &LandingAdjustCoffinBounceHeight() const
    {
        const TypeOf_LandingAdjustCoffinBounceHeight *value = static_cast<const TypeOf_LandingAdjustCoffinBounceHeight *>(GetAttributePointer(0x25E6E31BC2841E1Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_LandingAdjustCoffinBounceHeight *>(Attrib::DefaultDataArea(sizeof(TypeOf_LandingAdjustCoffinBounceHeight)));
    }

    bool LandingAdjustCoffinBounceHeight(Sk8::PointNegGraphData4 &) const;

    bool LandingAdjustCoffinBounceHeight(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_LandingAdjustCoffinBounceHeight(const Sk8::PointNegGraphData4 &);

    // 0x82D8DD68
    const float &LandingAdjustCoffinBounceMaxVel() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingAdjustCoffinBounceMaxVel;
    }

    bool LandingAdjustCoffinBounceMaxVel(float &) const;

    bool LandingAdjustCoffinBounceMaxVel(Attrib::TAttrib<float> &) const;

    bool Set_LandingAdjustCoffinBounceMaxVel(const float &);

    // 0x82D8DD78
    const float &LandingAdjustCoffinBounceTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingAdjustCoffinBounceTime;
    }

    bool LandingAdjustCoffinBounceTime(float &) const;

    bool LandingAdjustCoffinBounceTime(Attrib::TAttrib<float> &) const;

    bool Set_LandingAdjustCoffinBounceTime(const float &);

    // 0x82D8DD88
    const float &LandingAdjustDesiredCom() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingAdjustDesiredCom;
    }

    bool LandingAdjustDesiredCom(float &) const;

    bool LandingAdjustDesiredCom(Attrib::TAttrib<float> &) const;

    bool Set_LandingAdjustDesiredCom(const float &);

    // 0x82D8B8B0
    const Sk8::PointNegGraphData4 &LandingAdjustGrindBlend() const
    {
        const TypeOf_LandingAdjustGrindBlend *value = static_cast<const TypeOf_LandingAdjustGrindBlend *>(GetAttributePointer(0x804CE67EA03946FAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_LandingAdjustGrindBlend *>(Attrib::DefaultDataArea(sizeof(TypeOf_LandingAdjustGrindBlend)));
    }

    bool LandingAdjustGrindBlend(Sk8::PointNegGraphData4 &) const;

    bool LandingAdjustGrindBlend(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_LandingAdjustGrindBlend(const Sk8::PointNegGraphData4 &);

    // 0x82D8DD98
    const float &LandingAdjustGrindBlendTowardsAnimTargetSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingAdjustGrindBlendTowardsAnimTargetSpeed;
    }

    bool LandingAdjustGrindBlendTowardsAnimTargetSpeed(float &) const;

    bool LandingAdjustGrindBlendTowardsAnimTargetSpeed(Attrib::TAttrib<float> &) const;

    bool Set_LandingAdjustGrindBlendTowardsAnimTargetSpeed(const float &);

    // 0x82D8DDA8
    const float &LandingAdjustGrindK1() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingAdjustGrindK1;
    }

    bool LandingAdjustGrindK1(float &) const;

    bool LandingAdjustGrindK1(Attrib::TAttrib<float> &) const;

    bool Set_LandingAdjustGrindK1(const float &);

    // 0x82D8DDB8
    const float &LandingAdjustGrindK2() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingAdjustGrindK2;
    }

    bool LandingAdjustGrindK2(float &) const;

    bool LandingAdjustGrindK2(Attrib::TAttrib<float> &) const;

    bool Set_LandingAdjustGrindK2(const float &);

    // 0x82D8DDC8
    const float &LandingAdjustGrindStartUsingAnimTargetAfterTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingAdjustGrindStartUsingAnimTargetAfterTime;
    }

    bool LandingAdjustGrindStartUsingAnimTargetAfterTime(float &) const;

    bool LandingAdjustGrindStartUsingAnimTargetAfterTime(Attrib::TAttrib<float> &) const;

    bool Set_LandingAdjustGrindStartUsingAnimTargetAfterTime(const float &);

    // 0x82D8DDD8
    const float &LandingAdjustGroundK1() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingAdjustGroundK1;
    }

    bool LandingAdjustGroundK1(float &) const;

    bool LandingAdjustGroundK1(Attrib::TAttrib<float> &) const;

    bool Set_LandingAdjustGroundK1(const float &);

    // 0x82D8DDE8
    const float &LandingAdjustGroundK2() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingAdjustGroundK2;
    }

    bool LandingAdjustGroundK2(float &) const;

    bool LandingAdjustGroundK2(Attrib::TAttrib<float> &) const;

    bool Set_LandingAdjustGroundK2(const float &);

    // 0x82D8DDF8
    const float &LandingAdjustGroundMinCompressionTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingAdjustGroundMinCompressionTime;
    }

    bool LandingAdjustGroundMinCompressionTime(float &) const;

    bool LandingAdjustGroundMinCompressionTime(Attrib::TAttrib<float> &) const;

    bool Set_LandingAdjustGroundMinCompressionTime(const float &);

    // 0x82D8DE08
    const Sk8::PointNegGraphData4 &LandingAdjustManualBlend() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingAdjustManualBlend;
    }

    bool LandingAdjustManualBlend(Sk8::PointNegGraphData4 &) const;

    bool LandingAdjustManualBlend(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_LandingAdjustManualBlend(const Sk8::PointNegGraphData4 &);

    // 0x82D8DE18
    const float &LandingAdjustManualK1() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingAdjustManualK1;
    }

    bool LandingAdjustManualK1(float &) const;

    bool LandingAdjustManualK1(Attrib::TAttrib<float> &) const;

    bool Set_LandingAdjustManualK1(const float &);

    // 0x82D8DE28
    const float &LandingAdjustManualK2() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingAdjustManualK2;
    }

    bool LandingAdjustManualK2(float &) const;

    bool LandingAdjustManualK2(Attrib::TAttrib<float> &) const;

    bool Set_LandingAdjustManualK2(const float &);

    // 0x82D8DE38
    const float &LandingAdjustMaxVel() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingAdjustMaxVel;
    }

    bool LandingAdjustMaxVel(float &) const;

    bool LandingAdjustMaxVel(Attrib::TAttrib<float> &) const;

    bool Set_LandingAdjustMaxVel(const float &);

    // 0x82D8DE48
    const float &LandingAdjustMinYPos() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingAdjustMinYPos;
    }

    bool LandingAdjustMinYPos(float &) const;

    bool LandingAdjustMinYPos(Attrib::TAttrib<float> &) const;

    bool Set_LandingAdjustMinYPos(const float &);

    const Sk8::PointGraphData4 &LandingSketchySideAngle() const;

    bool LandingSketchySideAngle(Sk8::PointGraphData4 &) const;

    bool LandingSketchySideAngle(Attrib::TAttrib<Sk8::PointGraphData4> &) const;

    bool Set_LandingSketchySideAngle(const Sk8::PointGraphData4 &);

    // 0x82D58A90
    const Sk8::PointGraphData4 &LandingSketchySideSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingSketchySideSpeed;
    }

    bool LandingSketchySideSpeed(Sk8::PointGraphData4 &) const;

    bool LandingSketchySideSpeed(Attrib::TAttrib<Sk8::PointGraphData4> &) const;

    bool Set_LandingSketchySideSpeed(const Sk8::PointGraphData4 &);

    // 0x82D58AA0
    const Sk8::PointGraphData4 &LandingSketchyTwistSpin() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingSketchyTwistSpin;
    }

    bool LandingSketchyTwistSpin(Sk8::PointGraphData4 &) const;

    bool LandingSketchyTwistSpin(Attrib::TAttrib<Sk8::PointGraphData4> &) const;

    bool Set_LandingSketchyTwistSpin(const Sk8::PointGraphData4 &);

    // 0x82D8DE58
    const float &MaxDeckZAxisYForAnimatedDeck() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxDeckZAxisYForAnimatedDeck;
    }

    bool MaxDeckZAxisYForAnimatedDeck(float &) const;

    bool MaxDeckZAxisYForAnimatedDeck(Attrib::TAttrib<float> &) const;

    bool Set_MaxDeckZAxisYForAnimatedDeck(const float &);

    const float &MaxWheelDistForContact() const;

    bool MaxWheelDistForContact(float &) const;

    bool MaxWheelDistForContact(Attrib::TAttrib<float> &) const;

    bool Set_MaxWheelDistForContact(const float &);

    const float &MinAngularStrength() const;

    bool MinAngularStrength(float &) const;

    bool MinAngularStrength(Attrib::TAttrib<float> &) const;

    bool Set_MinAngularStrength(const float &);

    const float &MinRootAngularStrength() const;

    bool MinRootAngularStrength(float &) const;

    bool MinRootAngularStrength(Attrib::TAttrib<float> &) const;

    bool Set_MinRootAngularStrength(const float &);

    const float &PartialRagdollLinearScalar() const;

    bool PartialRagdollLinearScalar(float &) const;

    bool PartialRagdollLinearScalar(Attrib::TAttrib<float> &) const;

    bool Set_PartialRagdollLinearScalar(const float &);

    // 0x82D8DE68
    const float &PostIKMinYAxisVal() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PostIKMinYAxisVal;
    }

    bool PostIKMinYAxisVal(float &) const;

    bool PostIKMinYAxisVal(Attrib::TAttrib<float> &) const;

    bool Set_PostIKMinYAxisVal(const float &);

    const float &PumpingMaxAcceleration() const;

    bool PumpingMaxAcceleration(float &) const;

    bool PumpingMaxAcceleration(Attrib::TAttrib<float> &) const;

    bool Set_PumpingMaxAcceleration(const float &);

    const float &PumpingMaxDelta() const;

    bool PumpingMaxDelta(float &) const;

    bool PumpingMaxDelta(Attrib::TAttrib<float> &) const;

    bool Set_PumpingMaxDelta(const float &);

    // 0x82D58AB0
    const float &QuicknessMaxDelta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->QuicknessMaxDelta;
    }

    bool QuicknessMaxDelta(float &) const;

    bool QuicknessMaxDelta(Attrib::TAttrib<float> &) const;

    bool Set_QuicknessMaxDelta(const float &);

    // 0x82D58AC0
    const Sk8::PointGraphData8 &QuicknessMaxDeltaVsLeanDelta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->QuicknessMaxDeltaVsLeanDelta;
    }

    bool QuicknessMaxDeltaVsLeanDelta(Sk8::PointGraphData8 &) const;

    bool QuicknessMaxDeltaVsLeanDelta(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_QuicknessMaxDeltaVsLeanDelta(const Sk8::PointGraphData8 &);

    // 0x82D58AD0
    const float &QuicknessMaxLeanDelta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->QuicknessMaxLeanDelta;
    }

    bool QuicknessMaxLeanDelta(float &) const;

    bool QuicknessMaxLeanDelta(Attrib::TAttrib<float> &) const;

    bool Set_QuicknessMaxLeanDelta(const float &);

    // 0x82D58AE0
    const Sk8::PointGraphData8 &QuicknessVsQuickness() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->QuicknessVsQuickness;
    }

    bool QuicknessVsQuickness(Sk8::PointGraphData8 &) const;

    bool QuicknessVsQuickness(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_QuicknessVsQuickness(const Sk8::PointGraphData8 &);

    const Sk8::PointGraphData8 &ReleaseIKGraph() const;

    bool ReleaseIKGraph(Sk8::PointGraphData8 &) const;

    bool ReleaseIKGraph(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_ReleaseIKGraph(const Sk8::PointGraphData8 &);

    const float &ReleaseIKTime() const;

    bool ReleaseIKTime(float &) const;

    bool ReleaseIKTime(Attrib::TAttrib<float> &) const;

    bool Set_ReleaseIKTime(const float &);

    // 0x82D71210
    const float &SkateboardHookStrength() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SkateboardHookStrength;
    }

    bool SkateboardHookStrength(float &) const;

    bool SkateboardHookStrength(Attrib::TAttrib<float> &) const;

    bool Set_SkateboardHookStrength(const float &);

    const float &SoftDsp() const;

    bool SoftDsp(float &) const;

    bool SoftDsp(Attrib::TAttrib<float> &) const;

    bool Set_SoftDsp(const float &);

    const float &SoftDspIK() const;

    bool SoftDspIK(float &) const;

    bool SoftDspIK(Attrib::TAttrib<float> &) const;

    bool Set_SoftDspIK(const float &);

    const float &SoftStr() const;

    bool SoftStr(float &) const;

    bool SoftStr(Attrib::TAttrib<float> &) const;

    bool Set_SoftStr(const float &);

    const float &SoftStrIK() const;

    bool SoftStrIK(float &) const;

    bool SoftStrIK(Attrib::TAttrib<float> &) const;

    bool Set_SoftStrIK(const float &);

    // 0x82D58AF0
    const Sk8::PointNegGraphData4 &SpeedWobbleTurnBlend() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SpeedWobbleTurnBlend;
    }

    bool SpeedWobbleTurnBlend(Sk8::PointNegGraphData4 &) const;

    bool SpeedWobbleTurnBlend(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_SpeedWobbleTurnBlend(const Sk8::PointNegGraphData4 &);

    const bool &UseCorrectionForce() const;

    bool UseCorrectionForce(bool &) const;

    bool UseCorrectionForce(Attrib::TAttrib<bool> &) const;

    bool Set_UseCorrectionForce(const bool &);

    // 0x82D8DE78
    const bool &UseJoints() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->UseJoints;
    }

    bool UseJoints(bool &) const;

    bool UseJoints(Attrib::TAttrib<bool> &) const;

    bool Set_UseJoints(const bool &);

private:
    static unsigned int GetLayoutSize();

    static const physics_animation &ConvertFromInstance(const Attrib::Instance &);

    static physics_animation &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_ANIMATION_H

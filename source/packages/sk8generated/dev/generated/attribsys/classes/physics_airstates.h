// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_airstates: generated accessors for the "physics_airstates" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_AIRSTATES_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_AIRSTATES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"
#include "generated/attribsys/classes/physics_slide.h"
#include "generated/attribsys/classes/physics_wipeout.h"
#include "generated/attribsys/classes/physicsdeck.h"
namespace Attrib {
namespace Gen {

/// Tuning of the skater's air physics states: body flips and spins (spin input filter, maximum and
/// automatic spin speeds, minimum grab time and air time for a body flip), heading adjustment,
/// alignment to the ground, natural air distances and time, grind air assist, trajectory error
/// blending, the landing speed scale and physics-to-animation blending, with debug draws; read by
/// Sk8::Physics::PhysState_KnownAir, Sk8::Physics::PhysState_PhysicsAir and
/// Sk8::GlobalAttributeCollection.
class physics_airstates : private Attrib::Instance
{
    typedef float TypeOf_BodyFlipMinGrabTimeFraction;
    typedef Sk8::PointGraphData8 TypeOf_BodySpinInputFilter;
    typedef bool TypeOf_DisplayPhysToAnimDebug;
    typedef float TypeOf_DontAlignAngle;
    typedef float TypeOf_DontAlignAnglePhysicsAir;
    typedef bool TypeOf_DrawHeadingTarget;
    typedef float TypeOf_FramesForGrindAirAssist;
    typedef Sk8::PointNegGraphData8 TypeOf_LandingSpeedScalarVsGroundNormalY;
    typedef float TypeOf_MaxAutoBodySpinSpeed;
    typedef float TypeOf_MaxHeadingAdjustAngle;
    typedef float TypeOf_MaxSpinSpeed;
    typedef float TypeOf_MinAirTimeForBodyFlip;
    typedef float TypeOf_MinAutoBodySpeed;
    typedef float TypeOf_MinTargetHeadingVel;
    typedef float TypeOf_NaturalAirMaxDist;
    typedef float TypeOf_NaturalAirMinDist;
    typedef float TypeOf_NaturalAirTime;
    typedef Sk8::PointNegGraphData8 TypeOf_PhysToAnimFast;
    typedef Sk8::PointNegGraphData8 TypeOf_PhysToAnimSlow;
    typedef float TypeOf_SpeedToAlignToGround_PhysAir;
    typedef float TypeOf_TrajErrorBlendAwayTime;
    typedef bool TypeOf_UseComCorrectionOnPhysAirState;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointNegGraphData8 PhysToAnimSlow;
        Sk8::PointNegGraphData8 LandingSpeedScalarVsGroundNormalY;
        Sk8::PointNegGraphData8 PhysToAnimFast;
        Sk8::PointGraphData8 BodySpinInputFilter;
        bool DisplayPhysToAnimDebug;
        float NaturalAirMinDist;
        float TrajErrorBlendAwayTime;
        float MaxSpinSpeed;
        float NaturalAirTime;
        bool DrawHeadingTarget;
        float BodyFlipMinGrabTimeFraction;
        float SpeedToAlignToGround_PhysAir;
        float MinAirTimeForBodyFlip;
        float DontAlignAngle;
        float MaxAutoBodySpinSpeed;
        float DontAlignAnglePhysicsAir;
        float MinTargetHeadingVel;
        float NaturalAirMaxDist;
        float MinAutoBodySpeed;
        float FramesForGrindAirAssist;
        float MaxHeadingAdjustAngle;
        bool UseComCorrectionOnPhysAirState;
    };

    // 0x82DBDD28
    static unsigned __int64 ClassKey()
    {
        return 0x28ABB872CB8CB9EDull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830A9480
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_airstates");
    }

    static void operator delete(void *, void *);

    // 0x830A94F8
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_airstates");
    }

    // 0x82DBECB0
    physics_airstates(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_airstates(const Attrib::RefSpec &, unsigned int);

    physics_airstates(const Attrib::Instance &);

    physics_airstates(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82DBDD20
    ~physics_airstates()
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

    const physics_airstates &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_airstates &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_airstates &) const;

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

    // 0x82DBED50
    const float &BodyFlipMinGrabTimeFraction() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->BodyFlipMinGrabTimeFraction;
    }

    bool BodyFlipMinGrabTimeFraction(float &) const;

    bool BodyFlipMinGrabTimeFraction(Attrib::TAttrib<float> &) const;

    bool Set_BodyFlipMinGrabTimeFraction(const float &);

    // 0x82DBED60
    const Sk8::PointGraphData8 &BodySpinInputFilter() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->BodySpinInputFilter;
    }

    bool BodySpinInputFilter(Sk8::PointGraphData8 &) const;

    bool BodySpinInputFilter(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_BodySpinInputFilter(const Sk8::PointGraphData8 &);

    // 0x82D71320
    const bool &DisplayPhysToAnimDebug() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DisplayPhysToAnimDebug;
    }

    bool DisplayPhysToAnimDebug(bool &) const;

    bool DisplayPhysToAnimDebug(Attrib::TAttrib<bool> &) const;

    bool Set_DisplayPhysToAnimDebug(const bool &);

    const float &DontAlignAngle() const;

    bool DontAlignAngle(float &) const;

    bool DontAlignAngle(Attrib::TAttrib<float> &) const;

    bool Set_DontAlignAngle(const float &);

    // 0x82DBED70
    const float &DontAlignAnglePhysicsAir() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DontAlignAnglePhysicsAir;
    }

    bool DontAlignAnglePhysicsAir(float &) const;

    bool DontAlignAnglePhysicsAir(Attrib::TAttrib<float> &) const;

    bool Set_DontAlignAnglePhysicsAir(const float &);

    // 0x82DBED80
    const bool &DrawHeadingTarget() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DrawHeadingTarget;
    }

    bool DrawHeadingTarget(bool &) const;

    bool DrawHeadingTarget(Attrib::TAttrib<bool> &) const;

    bool Set_DrawHeadingTarget(const bool &);

    // 0x82DBED90
    const float &FramesForGrindAirAssist() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FramesForGrindAirAssist;
    }

    bool FramesForGrindAirAssist(float &) const;

    bool FramesForGrindAirAssist(Attrib::TAttrib<float> &) const;

    bool Set_FramesForGrindAirAssist(const float &);

    // 0x82DBEDA0
    const Sk8::PointNegGraphData8 &LandingSpeedScalarVsGroundNormalY() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingSpeedScalarVsGroundNormalY;
    }

    bool LandingSpeedScalarVsGroundNormalY(Sk8::PointNegGraphData8 &) const;

    bool LandingSpeedScalarVsGroundNormalY(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_LandingSpeedScalarVsGroundNormalY(const Sk8::PointNegGraphData8 &);

    // 0x82DBEDB0
    const float &MaxAutoBodySpinSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxAutoBodySpinSpeed;
    }

    bool MaxAutoBodySpinSpeed(float &) const;

    bool MaxAutoBodySpinSpeed(Attrib::TAttrib<float> &) const;

    bool Set_MaxAutoBodySpinSpeed(const float &);

    // 0x82DBEDC0
    const float &MaxHeadingAdjustAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxHeadingAdjustAngle;
    }

    bool MaxHeadingAdjustAngle(float &) const;

    bool MaxHeadingAdjustAngle(Attrib::TAttrib<float> &) const;

    bool Set_MaxHeadingAdjustAngle(const float &);

    // 0x82DBEDD0
    const float &MaxSpinSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxSpinSpeed;
    }

    bool MaxSpinSpeed(float &) const;

    bool MaxSpinSpeed(Attrib::TAttrib<float> &) const;

    bool Set_MaxSpinSpeed(const float &);

    // 0x82DBEDE0
    const float &MinAirTimeForBodyFlip() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinAirTimeForBodyFlip;
    }

    bool MinAirTimeForBodyFlip(float &) const;

    bool MinAirTimeForBodyFlip(Attrib::TAttrib<float> &) const;

    bool Set_MinAirTimeForBodyFlip(const float &);

    // 0x82DBEDF0
    const float &MinAutoBodySpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinAutoBodySpeed;
    }

    bool MinAutoBodySpeed(float &) const;

    bool MinAutoBodySpeed(Attrib::TAttrib<float> &) const;

    bool Set_MinAutoBodySpeed(const float &);

    // 0x82DBEE00
    const float &MinTargetHeadingVel() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinTargetHeadingVel;
    }

    bool MinTargetHeadingVel(float &) const;

    bool MinTargetHeadingVel(Attrib::TAttrib<float> &) const;

    bool Set_MinTargetHeadingVel(const float &);

    // 0x82DD0DB8
    const float &NaturalAirMaxDist() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->NaturalAirMaxDist;
    }

    bool NaturalAirMaxDist(float &) const;

    bool NaturalAirMaxDist(Attrib::TAttrib<float> &) const;

    bool Set_NaturalAirMaxDist(const float &);

    // 0x82DD0DC8
    const float &NaturalAirMinDist() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->NaturalAirMinDist;
    }

    bool NaturalAirMinDist(float &) const;

    bool NaturalAirMinDist(Attrib::TAttrib<float> &) const;

    bool Set_NaturalAirMinDist(const float &);

    // 0x82DD0DD8
    const float &NaturalAirTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->NaturalAirTime;
    }

    bool NaturalAirTime(float &) const;

    bool NaturalAirTime(Attrib::TAttrib<float> &) const;

    bool Set_NaturalAirTime(const float &);

    // 0x82D71330
    const Sk8::PointNegGraphData8 &PhysToAnimFast() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PhysToAnimFast;
    }

    bool PhysToAnimFast(Sk8::PointNegGraphData8 &) const;

    bool PhysToAnimFast(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_PhysToAnimFast(const Sk8::PointNegGraphData8 &);

    // 0x82D71340
    const Sk8::PointNegGraphData8 &PhysToAnimSlow() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PhysToAnimSlow;
    }

    bool PhysToAnimSlow(Sk8::PointNegGraphData8 &) const;

    bool PhysToAnimSlow(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_PhysToAnimSlow(const Sk8::PointNegGraphData8 &);

    // 0x82DBEE10
    const float &SpeedToAlignToGround_PhysAir() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SpeedToAlignToGround_PhysAir;
    }

    bool SpeedToAlignToGround_PhysAir(float &) const;

    bool SpeedToAlignToGround_PhysAir(Attrib::TAttrib<float> &) const;

    bool Set_SpeedToAlignToGround_PhysAir(const float &);

    // 0x82DBEE20
    const float &TrajErrorBlendAwayTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TrajErrorBlendAwayTime;
    }

    bool TrajErrorBlendAwayTime(float &) const;

    bool TrajErrorBlendAwayTime(Attrib::TAttrib<float> &) const;

    bool Set_TrajErrorBlendAwayTime(const float &);

    // 0x82DBEE30
    const bool &UseComCorrectionOnPhysAirState() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->UseComCorrectionOnPhysAirState;
    }

    bool UseComCorrectionOnPhysAirState(bool &) const;

    bool UseComCorrectionOnPhysAirState(Attrib::TAttrib<bool> &) const;

    bool Set_UseComCorrectionOnPhysAirState(const bool &);

private:
    static unsigned int GetLayoutSize();

    static const physics_airstates &ConvertFromInstance(const Attrib::Instance &);

    static physics_airstates &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_AIRSTATES_H

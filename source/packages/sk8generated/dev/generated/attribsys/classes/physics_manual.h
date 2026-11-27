// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_manual: generated accessors for the "physics_manual" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_MANUAL_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_MANUAL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"
#include "generated/attribsys/classes/physics_jump.h"
namespace Attrib {
namespace Gen {

/// Physics tuning of manuals and power slides: balance PID scalars (manual and power, P, I and D)
/// with the D limit, maximum tilt and angle difference, the correction speed range, spin blend
/// speed, corrective force, no-lift scalar and spin against speed, animation and procedural noise,
/// power slide and exit scalars, start torque, tilt scalar and torque without contact; held by
/// Sk8::GlobalAttributeCollection (physics_manual_default); all its attributes are layout
/// attributes.
class physics_manual : private Attrib::Instance
{
    typedef float TypeOf_AnimationNoiseScalar;
    typedef float TypeOf_D_Scalar_Limit;
    typedef float TypeOf_ManualScalar_D;
    typedef float TypeOf_ManualScalar_I;
    typedef float TypeOf_ManualScalar_P;
    typedef float TypeOf_ManualSpinBlendSpeed;
    typedef float TypeOf_MaxAngleDiff;
    typedef float TypeOf_MaxSpeedForCorrection;
    typedef float TypeOf_MaxTiltAngle;
    typedef float TypeOf_MinSpeedForCorrection;
    typedef Sk8::PointNegGraphData8 TypeOf_NoiseVsSpeed;
    typedef float TypeOf_PowerScalar_D;
    typedef float TypeOf_PowerScalar_I;
    typedef float TypeOf_PowerScalar_P;
    typedef float TypeOf_PowerslideExitScalar;
    typedef float TypeOf_PowerSlideScalar;
    typedef float TypeOf_ProceduralNoiseFreq;
    typedef float TypeOf_ProceduralNoiseScalar;
    typedef float TypeOf_SpinCorrectiveForce;
    typedef float TypeOf_SpinNoLiftScalar;
    typedef Sk8::PointNegGraphData8 TypeOf_SpinVsSpeed;
    typedef float TypeOf_StartTorqueScalar;
    typedef float TypeOf_Tilt_TiltScalar;
    typedef float TypeOf_TorqueBleedOffWithNoContact;
    typedef float TypeOf_TorqueScalarWithNoContact;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointNegGraphData8 SpinVsSpeed;
        Sk8::PointNegGraphData8 NoiseVsSpeed;
        float ProceduralNoiseFreq;
        float MinSpeedForCorrection;
        float TorqueBleedOffWithNoContact;
        float ManualScalar_I;
        float MaxSpeedForCorrection;
        float ManualSpinBlendSpeed;
        float MaxTiltAngle;
        float SpinNoLiftScalar;
        float PowerslideExitScalar;
        float D_Scalar_Limit;
        float Tilt_TiltScalar;
        float PowerScalar_I;
        float ProceduralNoiseScalar;
        float StartTorqueScalar;
        float PowerSlideScalar;
        float ManualScalar_D;
        float ManualScalar_P;
        float AnimationNoiseScalar;
        float PowerScalar_D;
        float TorqueScalarWithNoContact;
        float MaxAngleDiff;
        float SpinCorrectiveForce;
        float PowerScalar_P;
    };

    // 0x830A22B8
    static unsigned __int64 ClassKey()
    {
        return 0xA0D7351EFA176078ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AAC20
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_manual");
    }

    static void operator delete(void *, void *);

    // 0x830AAC98
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_manual");
    }

    // 0x830AAD18
    physics_manual(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_manual(const Attrib::RefSpec &, unsigned int);

    physics_manual(const Attrib::Instance &);

    physics_manual(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A22B0
    ~physics_manual()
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

    const physics_manual &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_manual &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_manual &) const;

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

    // 0x82D710A0
    const float &AnimationNoiseScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AnimationNoiseScalar;
    }

    bool AnimationNoiseScalar(float &) const;

    bool AnimationNoiseScalar(Attrib::TAttrib<float> &) const;

    bool Set_AnimationNoiseScalar(const float &);

    // 0x82D710B0
    const float &D_Scalar_Limit() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->D_Scalar_Limit;
    }

    bool D_Scalar_Limit(float &) const;

    bool D_Scalar_Limit(Attrib::TAttrib<float> &) const;

    bool Set_D_Scalar_Limit(const float &);

    // 0x82D710C0
    const float &ManualScalar_D() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ManualScalar_D;
    }

    bool ManualScalar_D(float &) const;

    bool ManualScalar_D(Attrib::TAttrib<float> &) const;

    bool Set_ManualScalar_D(const float &);

    // 0x82D710D0
    const float &ManualScalar_I() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ManualScalar_I;
    }

    bool ManualScalar_I(float &) const;

    bool ManualScalar_I(Attrib::TAttrib<float> &) const;

    bool Set_ManualScalar_I(const float &);

    // 0x82D710E0
    const float &ManualScalar_P() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ManualScalar_P;
    }

    bool ManualScalar_P(float &) const;

    bool ManualScalar_P(Attrib::TAttrib<float> &) const;

    bool Set_ManualScalar_P(const float &);

    // 0x82D710F0
    const float &ManualSpinBlendSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ManualSpinBlendSpeed;
    }

    bool ManualSpinBlendSpeed(float &) const;

    bool ManualSpinBlendSpeed(Attrib::TAttrib<float> &) const;

    bool Set_ManualSpinBlendSpeed(const float &);

    // 0x82D71100
    const float &MaxAngleDiff() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxAngleDiff;
    }

    bool MaxAngleDiff(float &) const;

    bool MaxAngleDiff(Attrib::TAttrib<float> &) const;

    bool Set_MaxAngleDiff(const float &);

    // 0x82D71110
    const float &MaxSpeedForCorrection() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxSpeedForCorrection;
    }

    bool MaxSpeedForCorrection(float &) const;

    bool MaxSpeedForCorrection(Attrib::TAttrib<float> &) const;

    bool Set_MaxSpeedForCorrection(const float &);

    // 0x82D71120
    const float &MaxTiltAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxTiltAngle;
    }

    bool MaxTiltAngle(float &) const;

    bool MaxTiltAngle(Attrib::TAttrib<float> &) const;

    bool Set_MaxTiltAngle(const float &);

    // 0x82D71130
    const float &MinSpeedForCorrection() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinSpeedForCorrection;
    }

    bool MinSpeedForCorrection(float &) const;

    bool MinSpeedForCorrection(Attrib::TAttrib<float> &) const;

    bool Set_MinSpeedForCorrection(const float &);

    // 0x82D71140
    const Sk8::PointNegGraphData8 &NoiseVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->NoiseVsSpeed;
    }

    bool NoiseVsSpeed(Sk8::PointNegGraphData8 &) const;

    bool NoiseVsSpeed(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_NoiseVsSpeed(const Sk8::PointNegGraphData8 &);

    // 0x82D71150
    const float &PowerScalar_D() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PowerScalar_D;
    }

    bool PowerScalar_D(float &) const;

    bool PowerScalar_D(Attrib::TAttrib<float> &) const;

    bool Set_PowerScalar_D(const float &);

    // 0x82D71160
    const float &PowerScalar_I() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PowerScalar_I;
    }

    bool PowerScalar_I(float &) const;

    bool PowerScalar_I(Attrib::TAttrib<float> &) const;

    bool Set_PowerScalar_I(const float &);

    // 0x82D71170
    const float &PowerScalar_P() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PowerScalar_P;
    }

    bool PowerScalar_P(float &) const;

    bool PowerScalar_P(Attrib::TAttrib<float> &) const;

    bool Set_PowerScalar_P(const float &);

    // 0x82DBEC80
    const float &PowerslideExitScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PowerslideExitScalar;
    }

    bool PowerslideExitScalar(float &) const;

    bool PowerslideExitScalar(Attrib::TAttrib<float> &) const;

    bool Set_PowerslideExitScalar(const float &);

    // 0x82DBEC90
    const float &PowerSlideScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PowerSlideScalar;
    }

    bool PowerSlideScalar(float &) const;

    bool PowerSlideScalar(Attrib::TAttrib<float> &) const;

    bool Set_PowerSlideScalar(const float &);

    // 0x82D71180
    const float &ProceduralNoiseFreq() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ProceduralNoiseFreq;
    }

    bool ProceduralNoiseFreq(float &) const;

    bool ProceduralNoiseFreq(Attrib::TAttrib<float> &) const;

    bool Set_ProceduralNoiseFreq(const float &);

    // 0x82D71190
    const float &ProceduralNoiseScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ProceduralNoiseScalar;
    }

    bool ProceduralNoiseScalar(float &) const;

    bool ProceduralNoiseScalar(Attrib::TAttrib<float> &) const;

    bool Set_ProceduralNoiseScalar(const float &);

    // 0x82D711A0
    const float &SpinCorrectiveForce() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SpinCorrectiveForce;
    }

    bool SpinCorrectiveForce(float &) const;

    bool SpinCorrectiveForce(Attrib::TAttrib<float> &) const;

    bool Set_SpinCorrectiveForce(const float &);

    // 0x82D711B0
    const float &SpinNoLiftScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SpinNoLiftScalar;
    }

    bool SpinNoLiftScalar(float &) const;

    bool SpinNoLiftScalar(Attrib::TAttrib<float> &) const;

    bool Set_SpinNoLiftScalar(const float &);

    // 0x82D711C0
    const Sk8::PointNegGraphData8 &SpinVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SpinVsSpeed;
    }

    bool SpinVsSpeed(Sk8::PointNegGraphData8 &) const;

    bool SpinVsSpeed(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_SpinVsSpeed(const Sk8::PointNegGraphData8 &);

    // 0x82D711D0
    const float &StartTorqueScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->StartTorqueScalar;
    }

    bool StartTorqueScalar(float &) const;

    bool StartTorqueScalar(Attrib::TAttrib<float> &) const;

    bool Set_StartTorqueScalar(const float &);

    // 0x82D711E0
    const float &Tilt_TiltScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Tilt_TiltScalar;
    }

    bool Tilt_TiltScalar(float &) const;

    bool Tilt_TiltScalar(Attrib::TAttrib<float> &) const;

    bool Set_Tilt_TiltScalar(const float &);

    // 0x82D711F0
    const float &TorqueBleedOffWithNoContact() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TorqueBleedOffWithNoContact;
    }

    bool TorqueBleedOffWithNoContact(float &) const;

    bool TorqueBleedOffWithNoContact(Attrib::TAttrib<float> &) const;

    bool Set_TorqueBleedOffWithNoContact(const float &);

    // 0x82D71200
    const float &TorqueScalarWithNoContact() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TorqueScalarWithNoContact;
    }

    bool TorqueScalarWithNoContact(float &) const;

    bool TorqueScalarWithNoContact(Attrib::TAttrib<float> &) const;

    bool Set_TorqueScalarWithNoContact(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_manual &ConvertFromInstance(const Attrib::Instance &);

    static physics_manual &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_MANUAL_H

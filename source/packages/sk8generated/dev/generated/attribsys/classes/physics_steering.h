// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_steering: generated accessors for the "physics_steering" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_STEERING_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_STEERING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"
#include "generated/attribsys/classes/physics_speed_conservation.h"
namespace Attrib {
namespace Gen {

/// Physics tuning of steering: steering against input and speed (with its maximum speed), general
/// and tight trucks scalars, tilt blending, damping, the hard turn increase and the push scalar
/// (increment, decrement, minimum); held by Sk8::GlobalAttributeCollection
/// (physics_steering_default); all its attributes are layout attributes.
class physics_steering : private Attrib::Instance
{
    typedef float TypeOf_Damping;
    typedef float TypeOf_GeneralScalar;
    typedef float TypeOf_HardTurnIncrease;
    typedef float TypeOf_PushScalarDecriment;
    typedef float TypeOf_PushScalarIncriment;
    typedef float TypeOf_PushScalarMin;
    typedef float TypeOf_SteeringScalar_TightTrucks;
    typedef float TypeOf_SteeringTiltBlending;
    typedef Sk8::PointGraphData8 TypeOf_SteeringVsInput;
    typedef Sk8::PointGraphData8 TypeOf_SteeringVsSpeed;
    typedef float TypeOf_SteeringVsSpeedMaxSpeed;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointGraphData8 SteeringVsSpeed;
        Sk8::PointGraphData8 SteeringVsInput;
        float PushScalarIncriment;
        float SteeringTiltBlending;
        float SteeringScalar_TightTrucks;
        float PushScalarMin;
        float GeneralScalar;
        float PushScalarDecriment;
        float SteeringVsSpeedMaxSpeed;
        float HardTurnIncrease;
        float Damping;
    };

    // 0x830A21F0
    static unsigned __int64 ClassKey()
    {
        return 0x3B76FD332F0D4D06ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AA428
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_steering");
    }

    static void operator delete(void *, void *);

    // 0x830AA4A0
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_steering");
    }

    // 0x830AA520
    physics_steering(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_steering(const Attrib::RefSpec &, unsigned int);

    physics_steering(const Attrib::Instance &);

    physics_steering(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A21E8
    ~physics_steering()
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

    const physics_steering &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_steering &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_steering &) const;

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

    // 0x82D70E70
    const float &Damping() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Damping;
    }

    bool Damping(float &) const;

    bool Damping(Attrib::TAttrib<float> &) const;

    bool Set_Damping(const float &);

    // 0x82D70E80
    const float &GeneralScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GeneralScalar;
    }

    bool GeneralScalar(float &) const;

    bool GeneralScalar(Attrib::TAttrib<float> &) const;

    bool Set_GeneralScalar(const float &);

    // 0x82D70E90
    const float &HardTurnIncrease() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->HardTurnIncrease;
    }

    bool HardTurnIncrease(float &) const;

    bool HardTurnIncrease(Attrib::TAttrib<float> &) const;

    bool Set_HardTurnIncrease(const float &);

    // 0x82D70EA0
    const float &PushScalarDecriment() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PushScalarDecriment;
    }

    bool PushScalarDecriment(float &) const;

    bool PushScalarDecriment(Attrib::TAttrib<float> &) const;

    bool Set_PushScalarDecriment(const float &);

    // 0x82D70EB0
    const float &PushScalarIncriment() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PushScalarIncriment;
    }

    bool PushScalarIncriment(float &) const;

    bool PushScalarIncriment(Attrib::TAttrib<float> &) const;

    bool Set_PushScalarIncriment(const float &);

    // 0x82D70EC0
    const float &PushScalarMin() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PushScalarMin;
    }

    bool PushScalarMin(float &) const;

    bool PushScalarMin(Attrib::TAttrib<float> &) const;

    bool Set_PushScalarMin(const float &);

    // 0x82D70ED0
    const float &SteeringScalar_TightTrucks() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SteeringScalar_TightTrucks;
    }

    bool SteeringScalar_TightTrucks(float &) const;

    bool SteeringScalar_TightTrucks(Attrib::TAttrib<float> &) const;

    bool Set_SteeringScalar_TightTrucks(const float &);

    // 0x82D70EE0
    const float &SteeringTiltBlending() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SteeringTiltBlending;
    }

    bool SteeringTiltBlending(float &) const;

    bool SteeringTiltBlending(Attrib::TAttrib<float> &) const;

    bool Set_SteeringTiltBlending(const float &);

    // 0x82D70EF0
    const Sk8::PointGraphData8 &SteeringVsInput() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SteeringVsInput;
    }

    bool SteeringVsInput(Sk8::PointGraphData8 &) const;

    bool SteeringVsInput(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_SteeringVsInput(const Sk8::PointGraphData8 &);

    // 0x82D70F00
    const Sk8::PointGraphData8 &SteeringVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SteeringVsSpeed;
    }

    bool SteeringVsSpeed(Sk8::PointGraphData8 &) const;

    bool SteeringVsSpeed(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_SteeringVsSpeed(const Sk8::PointGraphData8 &);

    // 0x82D70F10
    const float &SteeringVsSpeedMaxSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SteeringVsSpeedMaxSpeed;
    }

    bool SteeringVsSpeedMaxSpeed(float &) const;

    bool SteeringVsSpeedMaxSpeed(Attrib::TAttrib<float> &) const;

    bool Set_SteeringVsSpeedMaxSpeed(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_steering &ConvertFromInstance(const Attrib::Instance &);

    static physics_steering &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_STEERING_H

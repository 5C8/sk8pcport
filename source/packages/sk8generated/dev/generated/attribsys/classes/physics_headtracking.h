// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_headtracking: generated accessors for the "physics_headtracking" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_HEADTRACKING_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_HEADTRACKING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "physics/physdata.h"
#include "rw/math/vpu/vector3.h"
#include "input/inputstates.h"
#include "physics/output/data/physout_systemreckoning.h"
namespace Attrib {
namespace Gen {

/// Tuning of the skater's head tracking: the Euler angle limits and maximum Euler acceleration, the
/// head tracking filter and a debug look-at position; read by Sk8::Physics::HeadTracking
/// (constructor, Update).
class physics_headtracking : private Attrib::Instance
{
    typedef rw::math::vpu::Vector3 TypeOf_DebugForceLookatPos;
    typedef rw::math::vpu::Vector3 TypeOf_EulerMax;
    typedef rw::math::vpu::Vector3 TypeOf_EulerMin;
    typedef Sk8::Physics::PhysicsControllerData TypeOf_HeadTrackFilter;
    typedef float TypeOf_MaxEulerAcceleration;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        rw::math::vpu::Vector3 EulerMax;
        rw::math::vpu::Vector3 EulerMin;
        Sk8::Physics::PhysicsControllerData HeadTrackFilter;
        float MaxEulerAcceleration;

        _LayoutStruct();
    };

    // 0x82DD0888
    static unsigned __int64 ClassKey()
    {
        return 0x58DBC2815CA666FDull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82DD5A40
    physics_headtracking(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_headtracking(const Attrib::RefSpec &, unsigned int);

    physics_headtracking(const Attrib::Instance &);

    physics_headtracking(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82D8C488
    ~physics_headtracking()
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

    const physics_headtracking &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_headtracking &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_headtracking &) const;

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

    // 0x82DD08A8
    const rw::math::vpu::Vector3 &DebugForceLookatPos() const
    {
        const TypeOf_DebugForceLookatPos *value = static_cast<const TypeOf_DebugForceLookatPos *>(GetAttributePointer(0xDB6C599D0F2BECE1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DebugForceLookatPos *>(Attrib::DefaultDataArea(sizeof(TypeOf_DebugForceLookatPos)));
    }

    bool DebugForceLookatPos(rw::math::vpu::Vector3 &) const;

    bool DebugForceLookatPos(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_DebugForceLookatPos(const rw::math::vpu::Vector3 &);

    // 0x82DD5AE0
    const rw::math::vpu::Vector3 &EulerMax() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->EulerMax;
    }

    bool EulerMax(rw::math::vpu::Vector3 &) const;

    bool EulerMax(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_EulerMax(const rw::math::vpu::Vector3 &);

    // 0x82DD5AF0
    const rw::math::vpu::Vector3 &EulerMin() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->EulerMin;
    }

    bool EulerMin(rw::math::vpu::Vector3 &) const;

    bool EulerMin(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_EulerMin(const rw::math::vpu::Vector3 &);

    // 0x82DD5B00
    const Sk8::Physics::PhysicsControllerData &HeadTrackFilter() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->HeadTrackFilter;
    }

    bool HeadTrackFilter(Sk8::Physics::PhysicsControllerData &) const;

    bool HeadTrackFilter(Attrib::TAttrib<Sk8::Physics::PhysicsControllerData> &) const;

    bool Set_HeadTrackFilter(const Sk8::Physics::PhysicsControllerData &);

    // 0x82DD5B10
    const float &MaxEulerAcceleration() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxEulerAcceleration;
    }

    bool MaxEulerAcceleration(float &) const;

    bool MaxEulerAcceleration(Attrib::TAttrib<float> &) const;

    bool Set_MaxEulerAcceleration(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_headtracking &ConvertFromInstance(const Attrib::Instance &);

    static physics_headtracking &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_HEADTRACKING_H

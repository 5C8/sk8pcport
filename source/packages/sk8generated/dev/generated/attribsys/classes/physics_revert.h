// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_revert: generated accessors for the "physics_revert" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_REVERT_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_REVERT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"
#include "generated/attribsys/classes/physics_airstates_hash.h"
#include "physics/output/data/physout_physics.h"
namespace Attrib {
namespace Gen {

/// Tuning of the revert physics state: start delay, maximum time in the state, torque scalar, the
/// rotation-speed-versus-angle graph and the angle (versus the ground's Y) that ends the revert;
/// read by the Sk8::Physics::PhysState_RevertGround constructor.
class physics_revert : private Attrib::Instance
{
    typedef Sk8::PointNegGraphData4 TypeOf_AngleToEndRevertVGroundY;
    typedef float TypeOf_MaxTimeInState;
    typedef Sk8::PointNegGraphData8 TypeOf_RotSpeedVsAngle;
    typedef float TypeOf_StartDelay;
    typedef float TypeOf_TorqueScalar;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointNegGraphData8 RotSpeedVsAngle;
        Sk8::PointNegGraphData4 AngleToEndRevertVGroundY;
        float TorqueScalar;
        float MaxTimeInState;
        float StartDelay;
    };

    // 0x82DBE9A0
    static unsigned __int64 ClassKey()
    {
        return 0x018E8A2E5028AB3Full;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82DC2D58
    physics_revert(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_revert(const Attrib::RefSpec &, unsigned int);

    physics_revert(const Attrib::Instance &);

    physics_revert(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82DBE998
    ~physics_revert()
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

    const physics_revert &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_revert &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_revert &) const;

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

    // 0x82DC2DF8
    const Sk8::PointNegGraphData4 &AngleToEndRevertVGroundY() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AngleToEndRevertVGroundY;
    }

    bool AngleToEndRevertVGroundY(Sk8::PointNegGraphData4 &) const;

    bool AngleToEndRevertVGroundY(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_AngleToEndRevertVGroundY(const Sk8::PointNegGraphData4 &);

    // 0x82DC2E08
    const float &MaxTimeInState() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxTimeInState;
    }

    bool MaxTimeInState(float &) const;

    bool MaxTimeInState(Attrib::TAttrib<float> &) const;

    bool Set_MaxTimeInState(const float &);

    // 0x82DC2E18
    const Sk8::PointNegGraphData8 &RotSpeedVsAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->RotSpeedVsAngle;
    }

    bool RotSpeedVsAngle(Sk8::PointNegGraphData8 &) const;

    bool RotSpeedVsAngle(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_RotSpeedVsAngle(const Sk8::PointNegGraphData8 &);

    // 0x82DC2E28
    const float &StartDelay() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->StartDelay;
    }

    bool StartDelay(float &) const;

    bool StartDelay(Attrib::TAttrib<float> &) const;

    bool Set_StartDelay(const float &);

    // 0x82DC2E38
    const float &TorqueScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TorqueScalar;
    }

    bool TorqueScalar(float &) const;

    bool TorqueScalar(Attrib::TAttrib<float> &) const;

    bool Set_TorqueScalar(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_revert &ConvertFromInstance(const Attrib::Instance &);

    static physics_revert &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_REVERT_H

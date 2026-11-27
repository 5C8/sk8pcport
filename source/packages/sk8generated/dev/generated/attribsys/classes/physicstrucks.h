// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physicstrucks: generated accessors for the "physicstrucks" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICSTRUCKS_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICSTRUCKS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/classes/physics_steering.h"
namespace Attrib {
namespace Gen {

/// Skateboard truck physics tuning: truck mass, position, rotation axis, twist angle and limit,
/// friction and restitution, volume collisions, radius and half-height scalars, truck drives and
/// the debug joints switch.
class physicstrucks : private Attrib::Instance
{
    typedef bool TypeOf_DebugHaveJoints;
    typedef float TypeOf_HalfHeightScalar;
    typedef float TypeOf_RadiusScalar;
    typedef float TypeOf_TruckDynamicFriction;
    typedef bool TypeOf_TruckEnableVolumeCollisions;
    typedef float TypeOf_TruckMass;
    typedef float TypeOf_TruckRestitution;
    typedef float TypeOf_TruckRotationAxisAngle;
    typedef float TypeOf_TruckStaticFriction;
    typedef float TypeOf_TruckTwistAngle;
    typedef float TypeOf_TruckTwistLimit;
    typedef float TypeOf_TruckYPos;
    typedef float TypeOf_TruckZPos;
    typedef float TypeOf_TruckZPosBack;
    typedef float TypeOf_TruckZPosFront;
    typedef bool TypeOf_UseTruckDrives;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float TruckTwistLimit;
        float TruckMass;
        float TruckTwistAngle;
        float TruckZPos;
        bool DebugHaveJoints;
        float TruckZPosBack;
        float RadiusScalar;
        float TruckRotationAxisAngle;
        float TruckStaticFriction;
        float TruckDynamicFriction;
        float TruckZPosFront;
        bool TruckEnableVolumeCollisions;
        float TruckRestitution;
        float HalfHeightScalar;
        bool UseTruckDrives;
        float TruckYPos;
    };

    // 0x830A20D8
    static unsigned __int64 ClassKey()
    {
        return 0xAF781D7B614DAB50ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830A9900
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physicstrucks");
    }

    static void operator delete(void *, void *);

    // 0x830A9978
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physicstrucks");
    }

    // 0x830A99F8
    physicstrucks(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physicstrucks(const Attrib::RefSpec &, unsigned int);

    physicstrucks(const Attrib::Instance &);

    physicstrucks(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A20D0
    ~physicstrucks()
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

    const physicstrucks &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physicstrucks &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physicstrucks &) const;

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

    // 0x82D70C20
    const bool &DebugHaveJoints() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DebugHaveJoints;
    }

    bool DebugHaveJoints(bool &) const;

    bool DebugHaveJoints(Attrib::TAttrib<bool> &) const;

    bool Set_DebugHaveJoints(const bool &);

    // 0x82D70C30
    const float &HalfHeightScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->HalfHeightScalar;
    }

    bool HalfHeightScalar(float &) const;

    bool HalfHeightScalar(Attrib::TAttrib<float> &) const;

    bool Set_HalfHeightScalar(const float &);

    // 0x82D70C40
    const float &RadiusScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->RadiusScalar;
    }

    bool RadiusScalar(float &) const;

    bool RadiusScalar(Attrib::TAttrib<float> &) const;

    bool Set_RadiusScalar(const float &);

    // 0x82D70C50
    const float &TruckDynamicFriction() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TruckDynamicFriction;
    }

    bool TruckDynamicFriction(float &) const;

    bool TruckDynamicFriction(Attrib::TAttrib<float> &) const;

    bool Set_TruckDynamicFriction(const float &);

    // 0x82D70C60
    const bool &TruckEnableVolumeCollisions() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TruckEnableVolumeCollisions;
    }

    bool TruckEnableVolumeCollisions(bool &) const;

    bool TruckEnableVolumeCollisions(Attrib::TAttrib<bool> &) const;

    bool Set_TruckEnableVolumeCollisions(const bool &);

    // 0x82D70C70
    const float &TruckMass() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TruckMass;
    }

    bool TruckMass(float &) const;

    bool TruckMass(Attrib::TAttrib<float> &) const;

    bool Set_TruckMass(const float &);

    // 0x82D70C80
    const float &TruckRestitution() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TruckRestitution;
    }

    bool TruckRestitution(float &) const;

    bool TruckRestitution(Attrib::TAttrib<float> &) const;

    bool Set_TruckRestitution(const float &);

    // 0x82D70C90
    const float &TruckRotationAxisAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TruckRotationAxisAngle;
    }

    bool TruckRotationAxisAngle(float &) const;

    bool TruckRotationAxisAngle(Attrib::TAttrib<float> &) const;

    bool Set_TruckRotationAxisAngle(const float &);

    // 0x82D70CA0
    const float &TruckStaticFriction() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TruckStaticFriction;
    }

    bool TruckStaticFriction(float &) const;

    bool TruckStaticFriction(Attrib::TAttrib<float> &) const;

    bool Set_TruckStaticFriction(const float &);

    // 0x82D70CB0
    const float &TruckTwistAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TruckTwistAngle;
    }

    bool TruckTwistAngle(float &) const;

    bool TruckTwistAngle(Attrib::TAttrib<float> &) const;

    bool Set_TruckTwistAngle(const float &);

    // 0x82D70CC0
    const float &TruckTwistLimit() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TruckTwistLimit;
    }

    bool TruckTwistLimit(float &) const;

    bool TruckTwistLimit(Attrib::TAttrib<float> &) const;

    bool Set_TruckTwistLimit(const float &);

    // 0x82D70CD0
    const float &TruckYPos() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TruckYPos;
    }

    bool TruckYPos(float &) const;

    bool TruckYPos(Attrib::TAttrib<float> &) const;

    bool Set_TruckYPos(const float &);

    // 0x82D70CE0
    const float &TruckZPos() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TruckZPos;
    }

    bool TruckZPos(float &) const;

    bool TruckZPos(Attrib::TAttrib<float> &) const;

    bool Set_TruckZPos(const float &);

    // 0x82D70CF0
    const float &TruckZPosBack() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TruckZPosBack;
    }

    bool TruckZPosBack(float &) const;

    bool TruckZPosBack(Attrib::TAttrib<float> &) const;

    bool Set_TruckZPosBack(const float &);

    // 0x82D70D00
    const float &TruckZPosFront() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TruckZPosFront;
    }

    bool TruckZPosFront(float &) const;

    bool TruckZPosFront(Attrib::TAttrib<float> &) const;

    bool Set_TruckZPosFront(const float &);

    // 0x82D70D10
    const bool &UseTruckDrives() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->UseTruckDrives;
    }

    bool UseTruckDrives(bool &) const;

    bool UseTruckDrives(Attrib::TAttrib<bool> &) const;

    bool Set_UseTruckDrives(const bool &);

private:
    static unsigned int GetLayoutSize();

    static const physicstrucks &ConvertFromInstance(const Attrib::Instance &);

    static physicstrucks &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICSTRUCKS_H

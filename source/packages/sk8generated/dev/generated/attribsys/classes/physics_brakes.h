// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_brakes: generated accessors for the "physics_brakes" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_BRAKES_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_BRAKES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/classes/physics_airstates.h"
namespace Attrib {
namespace Gen {

/// Skateboard braking forces: the foot brake and tail brake forces, the slow speed and the manual
/// spin drag (with its normal and speed factors); held by Sk8::GlobalAttributeCollection
/// (physics_brakes_default).
class physics_brakes : private Attrib::Instance
{
    typedef float TypeOf_FootBrakeForce;
    typedef float TypeOf_ManualSpinDrag;
    typedef float TypeOf_ManualSpinDragNormal;
    typedef float TypeOf_ManualSpinDragSpeed;
    typedef float TypeOf_SlowSpeed;
    typedef float TypeOf_TailBrakeForce;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float ManualSpinDragNormal;
        float TailBrakeForce;
        float FootBrakeForce;
        float ManualSpinDrag;
        float ManualSpinDragSpeed;
        float SlowSpeed;
    };

    // 0x830A21A0
    static unsigned __int64 ClassKey()
    {
        return 0x191BCE2C9E145F51ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AA0F8
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_brakes");
    }

    static void operator delete(void *, void *);

    // 0x830AA170
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_brakes");
    }

    // 0x830AA1F0
    physics_brakes(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_brakes(const Attrib::RefSpec &, unsigned int);

    physics_brakes(const Attrib::Instance &);

    physics_brakes(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2198
    ~physics_brakes()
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

    const physics_brakes &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_brakes &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_brakes &) const;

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

    // 0x82D70DF0
    const float &FootBrakeForce() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FootBrakeForce;
    }

    bool FootBrakeForce(float &) const;

    bool FootBrakeForce(Attrib::TAttrib<float> &) const;

    bool Set_FootBrakeForce(const float &);

    // 0x82D70E00
    const float &ManualSpinDrag() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ManualSpinDrag;
    }

    bool ManualSpinDrag(float &) const;

    bool ManualSpinDrag(Attrib::TAttrib<float> &) const;

    bool Set_ManualSpinDrag(const float &);

    // 0x82D70E10
    const float &ManualSpinDragNormal() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ManualSpinDragNormal;
    }

    bool ManualSpinDragNormal(float &) const;

    bool ManualSpinDragNormal(Attrib::TAttrib<float> &) const;

    bool Set_ManualSpinDragNormal(const float &);

    // 0x82D70E20
    const float &ManualSpinDragSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ManualSpinDragSpeed;
    }

    bool ManualSpinDragSpeed(float &) const;

    bool ManualSpinDragSpeed(Attrib::TAttrib<float> &) const;

    bool Set_ManualSpinDragSpeed(const float &);

    // 0x82D70E30
    const float &SlowSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SlowSpeed;
    }

    bool SlowSpeed(float &) const;

    bool SlowSpeed(Attrib::TAttrib<float> &) const;

    bool Set_SlowSpeed(const float &);

    // 0x82D70E40
    const float &TailBrakeForce() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TailBrakeForce;
    }

    bool TailBrakeForce(float &) const;

    bool TailBrakeForce(Attrib::TAttrib<float> &) const;

    bool Set_TailBrakeForce(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_brakes &ConvertFromInstance(const Attrib::Instance &);

    static physics_brakes &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_BRAKES_H

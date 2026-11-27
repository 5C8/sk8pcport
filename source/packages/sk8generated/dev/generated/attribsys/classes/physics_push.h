// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_push: generated accessors for the "physics_push" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_PUSH_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_PUSH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/classes/physics_world.h"
namespace Attrib {
namespace Gen {

/// Limits of pushing the skater: the maximum pushable speed (and its camera delta), the maximum
/// velocity change of a human push and the maximum distance below the surface; held by
/// Sk8::GlobalAttributeCollection (physics_push_default).
class physics_push : private Attrib::Instance
{
    typedef float TypeOf_MaxDistBelowSurface;
    typedef float TypeOf_MaxHumanPushDV;
    typedef float TypeOf_MaxPushableSpeed;
    typedef float TypeOf_MaxPushableSpeed_CameraDelta;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float MaxDistBelowSurface;
        float MaxPushableSpeed;
        float MaxPushableSpeed_CameraDelta;
        float MaxHumanPushDV;
    };

    // 0x830A21C8
    static unsigned __int64 ClassKey()
    {
        return 0xD4D04D2FA87A9A31ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AA290
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_push");
    }

    static void operator delete(void *, void *);

    // 0x830AA308
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_push");
    }

    // 0x830AA388
    physics_push(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_push(const Attrib::RefSpec &, unsigned int);

    physics_push(const Attrib::Instance &);

    physics_push(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A21C0
    ~physics_push()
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

    const physics_push &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_push &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_push &) const;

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

    const float &MaxDistBelowSurface() const;

    bool MaxDistBelowSurface(float &) const;

    bool MaxDistBelowSurface(Attrib::TAttrib<float> &) const;

    bool Set_MaxDistBelowSurface(const float &);

    // 0x82D70E50
    const float &MaxHumanPushDV() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxHumanPushDV;
    }

    bool MaxHumanPushDV(float &) const;

    bool MaxHumanPushDV(Attrib::TAttrib<float> &) const;

    bool Set_MaxHumanPushDV(const float &);

    // 0x82D70E60
    const float &MaxPushableSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxPushableSpeed;
    }

    bool MaxPushableSpeed(float &) const;

    bool MaxPushableSpeed(Attrib::TAttrib<float> &) const;

    bool Set_MaxPushableSpeed(const float &);

    // 0x82DBEC60
    const float &MaxPushableSpeed_CameraDelta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxPushableSpeed_CameraDelta;
    }

    bool MaxPushableSpeed_CameraDelta(float &) const;

    bool MaxPushableSpeed_CameraDelta(Attrib::TAttrib<float> &) const;

    bool Set_MaxPushableSpeed_CameraDelta(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_push &ConvertFromInstance(const Attrib::Instance &);

    static physics_push &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_PUSH_H

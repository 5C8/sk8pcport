// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_camera: generated accessors for the "physics_camera" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_CAMERA_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_CAMERA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Where the physics camera looks: the look angle (degrees), distance and height; held by
/// Sk8::GlobalAttributeCollection (physics_camera_default).
class physics_camera : private Attrib::Instance
{
    typedef float TypeOf_LookAngleDegrees;
    typedef float TypeOf_LookDistance;
    typedef float TypeOf_LookHeight;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float LookDistance;
        float LookHeight;
        float LookAngleDegrees;
    };

    // 0x830A2538
    static unsigned __int64 ClassKey()
    {
        return 0x024B84B65275E189ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AD1D8
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_camera");
    }

    static void operator delete(void *, void *);

    // 0x830AD250
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_camera");
    }

    // 0x830AD2D0
    physics_camera(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_camera(const Attrib::RefSpec &, unsigned int);

    physics_camera(const Attrib::Instance &);

    physics_camera(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2530
    ~physics_camera()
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

    const physics_camera &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_camera &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_camera &) const;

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

    const float &LookAngleDegrees() const;

    bool LookAngleDegrees(float &) const;

    bool LookAngleDegrees(Attrib::TAttrib<float> &) const;

    bool Set_LookAngleDegrees(const float &);

    const float &LookDistance() const;

    bool LookDistance(float &) const;

    bool LookDistance(Attrib::TAttrib<float> &) const;

    bool Set_LookDistance(const float &);

    const float &LookHeight() const;

    bool LookHeight(float &) const;

    bool LookHeight(Attrib::TAttrib<float> &) const;

    bool Set_LookHeight(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_camera &ConvertFromInstance(const Attrib::Instance &);

    static physics_camera &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_CAMERA_H

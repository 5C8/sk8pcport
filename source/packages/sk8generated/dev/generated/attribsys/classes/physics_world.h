// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_world: generated accessors for the "physics_world" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_WORLD_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_WORLD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Physics world setting: the skateboard mass factor; held by Sk8::GlobalAttributeCollection
/// (physics_world_default).
class physics_world : private Attrib::Instance
{
    typedef float TypeOf_SkateboardMassFactor;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float SkateboardMassFactor;
    };

    // 0x830A2128
    static unsigned __int64 ClassKey()
    {
        return 0x485A76B68CA65D6Full;
    }

    static void *operator new(unsigned int, void *);

    // 0x830A9C30
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_world");
    }

    static void operator delete(void *, void *);

    // 0x830A9CA8
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_world");
    }

    // 0x830A9D28
    physics_world(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_world(const Attrib::RefSpec &, unsigned int);

    physics_world(const Attrib::Instance &);

    physics_world(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2120
    ~physics_world()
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

    const physics_world &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_world &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_world &) const;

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

    // 0x82D70DE0
    const float &SkateboardMassFactor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SkateboardMassFactor;
    }

    bool SkateboardMassFactor(float &) const;

    bool SkateboardMassFactor(Attrib::TAttrib<float> &) const;

    bool Set_SkateboardMassFactor(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_world &ConvertFromInstance(const Attrib::Instance &);

    static physics_world &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_WORLD_H

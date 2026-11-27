// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::livingworld_entity_animation_debuginfo: generated accessors for the "livingworld_entity_animation_debuginfo" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_ENTITY_ANIMATION_DEBUGINFO_H
#define GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_ENTITY_ANIMATION_DEBUGINFO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Debug switches of the pedestrian animation: the character scale and whether the animation text
/// and the LOD skeleton are drawn; held by Sk8::GlobalAttributeCollection, DebugShowAnimText read
/// by Sk8::Pedestrian::AnimDebugDraw.
class livingworld_entity_animation_debuginfo : private Attrib::Instance
{
    typedef float TypeOf_CharacterScale;
    typedef bool TypeOf_DebugShowAnimText;
    typedef bool TypeOf_ShowLODSkeleton;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float CharacterScale;
    };

    // 0x830A2620
    static unsigned __int64 ClassKey()
    {
        return 0x72B06C20A1387A2Full;
    }

    static void *operator new(unsigned int, void *);

    // 0x830ADD58
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::livingworld_entity_animation_debuginfo");
    }

    static void operator delete(void *, void *);

    // 0x830ADDD0
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::livingworld_entity_animation_debuginfo");
    }

    // 0x830ADE50
    livingworld_entity_animation_debuginfo(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    // 0x82B28F00
    livingworld_entity_animation_debuginfo(const Attrib::RefSpec &refSpec, unsigned int msgPort)
        : Attrib::Instance(refSpec, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    livingworld_entity_animation_debuginfo(const Attrib::Instance &);

    livingworld_entity_animation_debuginfo(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82B226C0
    ~livingworld_entity_animation_debuginfo()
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

    const livingworld_entity_animation_debuginfo &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const livingworld_entity_animation_debuginfo &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const livingworld_entity_animation_debuginfo &) const;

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

    const float &CharacterScale() const;

    bool CharacterScale(float &) const;

    bool CharacterScale(Attrib::TAttrib<float> &) const;

    bool Set_CharacterScale(const float &);

    // 0x82B226C8
    const bool &DebugShowAnimText() const
    {
        const TypeOf_DebugShowAnimText *value = static_cast<const TypeOf_DebugShowAnimText *>(GetAttributePointer(0xE143DBAC09281C39ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DebugShowAnimText *>(Attrib::DefaultDataArea(sizeof(TypeOf_DebugShowAnimText)));
    }

    bool DebugShowAnimText(bool &) const;

    bool DebugShowAnimText(Attrib::TAttrib<bool> &) const;

    bool Set_DebugShowAnimText(const bool &);

    const bool &ShowLODSkeleton() const;

    bool ShowLODSkeleton(bool &) const;

    bool ShowLODSkeleton(Attrib::TAttrib<bool> &) const;

    bool Set_ShowLODSkeleton(const bool &);

private:
    static unsigned int GetLayoutSize();

    static const livingworld_entity_animation_debuginfo &ConvertFromInstance(const Attrib::Instance &);

    static livingworld_entity_animation_debuginfo &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_ENTITY_ANIMATION_DEBUGINFO_H

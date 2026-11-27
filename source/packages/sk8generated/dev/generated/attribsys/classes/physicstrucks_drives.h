// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physicstrucks_drives: generated accessors for the "physicstrucks_drives" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICSTRUCKS_DRIVES_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICSTRUCKS_DRIVES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/classes/physicstrucks.h"
namespace Attrib {
namespace Gen {

/// The drives of the skateboard's trucks: hard drive strength, damping and displacement, soft drive
/// strength, spring coefficient and damping, and whether the soft drives are used; held by
/// Sk8::GlobalAttributeCollection (physicstrucks_drives_default), class key watched by
/// Sk8::Physics::World::AttribWatcherTask.
class physicstrucks_drives : private Attrib::Instance
{
    typedef float TypeOf_Angular_Hard_Damping;
    typedef float TypeOf_Angular_Hard_Displacement;
    typedef float TypeOf_Angular_Hard_Strength;
    typedef float TypeOf_Angular_Soft_Damping;
    typedef float TypeOf_Angular_Soft_Damping_Factor;
    typedef float TypeOf_Angular_Soft_Spring_Coefficient;
    typedef float TypeOf_Angular_Soft_Strength;
    typedef bool TypeOf_UseSoftDrives;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float Angular_Hard_Displacement;
        float Angular_Hard_Damping;
        float Angular_Soft_Spring_Coefficient;
        float Angular_Soft_Damping;
        float Angular_Soft_Strength;
        float Angular_Soft_Damping_Factor;
        bool UseSoftDrives;
        float Angular_Hard_Strength;
    };

    // 0x830A20B0
    static unsigned __int64 ClassKey()
    {
        return 0x6599909C97C57A89ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830A9578
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physicstrucks_drives");
    }

    static void operator delete(void *, void *);

    // 0x830A95F0
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physicstrucks_drives");
    }

    // 0x830A9670
    physicstrucks_drives(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physicstrucks_drives(const Attrib::RefSpec &, unsigned int);

    physicstrucks_drives(const Attrib::Instance &);

    physicstrucks_drives(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A20A8
    ~physicstrucks_drives()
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

    const physicstrucks_drives &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physicstrucks_drives &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physicstrucks_drives &) const;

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

    // 0x82D70A10
    const float &Angular_Hard_Damping() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Angular_Hard_Damping;
    }

    bool Angular_Hard_Damping(float &) const;

    bool Angular_Hard_Damping(Attrib::TAttrib<float> &) const;

    bool Set_Angular_Hard_Damping(const float &);

    // 0x82D70A20
    const float &Angular_Hard_Displacement() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Angular_Hard_Displacement;
    }

    bool Angular_Hard_Displacement(float &) const;

    bool Angular_Hard_Displacement(Attrib::TAttrib<float> &) const;

    bool Set_Angular_Hard_Displacement(const float &);

    // 0x82D70A30
    const float &Angular_Hard_Strength() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Angular_Hard_Strength;
    }

    bool Angular_Hard_Strength(float &) const;

    bool Angular_Hard_Strength(Attrib::TAttrib<float> &) const;

    bool Set_Angular_Hard_Strength(const float &);

    // 0x82D70A40
    const float &Angular_Soft_Damping() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Angular_Soft_Damping;
    }

    bool Angular_Soft_Damping(float &) const;

    bool Angular_Soft_Damping(Attrib::TAttrib<float> &) const;

    bool Set_Angular_Soft_Damping(const float &);

    // 0x82D70A50
    const float &Angular_Soft_Damping_Factor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Angular_Soft_Damping_Factor;
    }

    bool Angular_Soft_Damping_Factor(float &) const;

    bool Angular_Soft_Damping_Factor(Attrib::TAttrib<float> &) const;

    bool Set_Angular_Soft_Damping_Factor(const float &);

    // 0x82D70A60
    const float &Angular_Soft_Spring_Coefficient() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Angular_Soft_Spring_Coefficient;
    }

    bool Angular_Soft_Spring_Coefficient(float &) const;

    bool Angular_Soft_Spring_Coefficient(Attrib::TAttrib<float> &) const;

    bool Set_Angular_Soft_Spring_Coefficient(const float &);

    // 0x82D70A70
    const float &Angular_Soft_Strength() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Angular_Soft_Strength;
    }

    bool Angular_Soft_Strength(float &) const;

    bool Angular_Soft_Strength(Attrib::TAttrib<float> &) const;

    bool Set_Angular_Soft_Strength(const float &);

    const bool &UseSoftDrives() const;

    bool UseSoftDrives(bool &) const;

    bool UseSoftDrives(Attrib::TAttrib<bool> &) const;

    bool Set_UseSoftDrives(const bool &);

private:
    static unsigned int GetLayoutSize();

    static const physicstrucks_drives &ConvertFromInstance(const Attrib::Instance &);

    static physicstrucks_drives &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICSTRUCKS_DRIVES_H

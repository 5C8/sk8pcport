// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::animation_drives: generated accessors for the "animation_drives" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_ANIMATION_DRIVES_H
#define GENERATED_ATTRIBSYS_CLASSES_ANIMATION_DRIVES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "recipes/hat_types.h"
namespace Attrib {
namespace Gen {

/// Minimum linear and angular strengths and displacements of the skeleton's bone drives; read by
/// Sk8::Physics::BoneDrives::InitAttribs; all its attributes are layout attributes.
class animation_drives : private Attrib::Instance
{
    typedef float TypeOf_AngularDispMin;
    typedef float TypeOf_AngularStrMin;
    typedef float TypeOf_LinearDispMin;
    typedef float TypeOf_LinearStrMin;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float LinearStrMin;
        float AngularDispMin;
        float LinearDispMin;
        float AngularStrMin;
    };

    // 0x82D8C3D8
    static unsigned __int64 ClassKey()
    {
        return 0x3432360E2C7D1D8Cull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    animation_drives(unsigned __int64, unsigned int);

    animation_drives(const Attrib::RefSpec &, unsigned int);

    animation_drives(const Attrib::Instance &);

    // 0x82D8F600
    animation_drives(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    // 0x82D8C3C8
    ~animation_drives()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x82D8F660
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x82D8C3D0
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const animation_drives &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const animation_drives &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const animation_drives &) const;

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

    // 0x82D8F6C0
    const float &AngularDispMin() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AngularDispMin;
    }

    bool AngularDispMin(float &) const;

    bool AngularDispMin(Attrib::TAttrib<float> &) const;

    bool Set_AngularDispMin(const float &);

    // 0x82D8F6D0
    const float &AngularStrMin() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AngularStrMin;
    }

    bool AngularStrMin(float &) const;

    bool AngularStrMin(Attrib::TAttrib<float> &) const;

    bool Set_AngularStrMin(const float &);

    // 0x82D8F6E0
    const float &LinearDispMin() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LinearDispMin;
    }

    bool LinearDispMin(float &) const;

    bool LinearDispMin(Attrib::TAttrib<float> &) const;

    bool Set_LinearDispMin(const float &);

    // 0x82D8F6F0
    const float &LinearStrMin() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LinearStrMin;
    }

    bool LinearStrMin(float &) const;

    bool LinearStrMin(Attrib::TAttrib<float> &) const;

    bool Set_LinearStrMin(const float &);

private:
    static unsigned int GetLayoutSize();

    static const animation_drives &ConvertFromInstance(const Attrib::Instance &);

    static animation_drives &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_ANIMATION_DRIVES_H

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::anim_carving: generated accessors for the "anim_carving" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_ANIM_CARVING_H
#define GENERATED_ATTRIBSYS_CLASSES_ANIM_CARVING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"

namespace Attrib {
namespace Gen {

/// Animation tuning of carving: the lean blend-in and tuck-by-speed curves
/// (Sk8::PointNegGraphData8), the speed where tucking starts and the clamp of the current lean;
/// held by Sk8::GlobalAttributeCollection (anim_carving_default); all its attributes are layout
/// attributes.
class anim_carving : private Attrib::Instance
{
    typedef Sk8::PointNegGraphData8 TypeOf_blend_lean_in;
    typedef float TypeOf_clamp_curr_lean;
    typedef Sk8::PointNegGraphData8 TypeOf_speed_tuck;
    typedef float TypeOf_speed_tuck_start;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointNegGraphData8 speed_tuck;
        Sk8::PointNegGraphData8 blend_lean_in;
        float speed_tuck_start;
        float clamp_curr_lean;
    };

    // 0x830A25D8
    static unsigned __int64 ClassKey()
    {
        return 0x705BD1B12AEFB73Aull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830ADA28
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::anim_carving");
    }

    static void operator delete(void *, void *);

    // 0x830ADAA0
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::anim_carving");
    }

    // 0x830ADB20
    anim_carving(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    anim_carving(const Attrib::RefSpec &, unsigned int);

    anim_carving(const Attrib::Instance &);

    anim_carving(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A25D0
    ~anim_carving()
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

    const anim_carving &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const anim_carving &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const anim_carving &) const;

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

    // 0x83051698
    const Sk8::PointNegGraphData8 &blend_lean_in() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->blend_lean_in;
    }

    bool blend_lean_in(Sk8::PointNegGraphData8 &) const;

    bool blend_lean_in(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_blend_lean_in(const Sk8::PointNegGraphData8 &);

    // 0x830516A8
    const float &clamp_curr_lean() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->clamp_curr_lean;
    }

    bool clamp_curr_lean(float &) const;

    bool clamp_curr_lean(Attrib::TAttrib<float> &) const;

    bool Set_clamp_curr_lean(const float &);

    // 0x830516B8
    const Sk8::PointNegGraphData8 &speed_tuck() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->speed_tuck;
    }

    bool speed_tuck(Sk8::PointNegGraphData8 &) const;

    bool speed_tuck(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_speed_tuck(const Sk8::PointNegGraphData8 &);

    // 0x830516C8
    const float &speed_tuck_start() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->speed_tuck_start;
    }

    bool speed_tuck_start(float &) const;

    bool speed_tuck_start(Attrib::TAttrib<float> &) const;

    bool Set_speed_tuck_start(const float &);

private:
    static unsigned int GetLayoutSize();

    static const anim_carving &ConvertFromInstance(const Attrib::Instance &);

    static anim_carving &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_ANIM_CARVING_H

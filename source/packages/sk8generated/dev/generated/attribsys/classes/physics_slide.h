// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_slide: generated accessors for the "physics_slide" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SLIDE_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SLIDE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"
#include "generated/attribsys/classes/physics_push.h"
namespace Attrib {
namespace Gen {

/// Tuning of slides and power slides: the angular force scalar, the power slide force's Y offset
/// and the slide input remap graph; held by Sk8::GlobalAttributeCollection (physics_slide_default).
class physics_slide : private Attrib::Instance
{
    typedef float TypeOf_AngularForceScalar;
    typedef float TypeOf_PowerSlideForceYOffset;
    typedef Sk8::PointNegGraphData8 TypeOf_slide_input_remap;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointNegGraphData8 slide_input_remap;
        float AngularForceScalar;
        float PowerSlideForceYOffset;
    };

    // 0x830A2330
    static unsigned __int64 ClassKey()
    {
        return 0xFD2771103F9AD3DBull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AB3D0
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_slide");
    }

    static void operator delete(void *, void *);

    // 0x830AB448
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_slide");
    }

    // 0x830AB4C8
    physics_slide(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_slide(const Attrib::RefSpec &, unsigned int);

    physics_slide(const Attrib::Instance &);

    physics_slide(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2328
    ~physics_slide()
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

    const physics_slide &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_slide &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_slide &) const;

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

    // 0x82DBECA0
    const float &AngularForceScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AngularForceScalar;
    }

    bool AngularForceScalar(float &) const;

    bool AngularForceScalar(Attrib::TAttrib<float> &) const;

    bool Set_AngularForceScalar(const float &);

    // 0x82D71310
    const float &PowerSlideForceYOffset() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PowerSlideForceYOffset;
    }

    bool PowerSlideForceYOffset(float &) const;

    bool PowerSlideForceYOffset(Attrib::TAttrib<float> &) const;

    bool Set_PowerSlideForceYOffset(const float &);

    const Sk8::PointNegGraphData8 &slide_input_remap() const;

    bool slide_input_remap(Sk8::PointNegGraphData8 &) const;

    bool slide_input_remap(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_slide_input_remap(const Sk8::PointNegGraphData8 &);

private:
    static unsigned int GetLayoutSize();

    static const physics_slide &ConvertFromInstance(const Attrib::Instance &);

    static physics_slide &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SLIDE_H

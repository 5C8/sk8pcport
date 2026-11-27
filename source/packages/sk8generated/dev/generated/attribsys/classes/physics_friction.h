// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_friction: generated accessors for the "physics_friction" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_FRICTION_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_FRICTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"
#include "generated/attribsys/classes/physics_brakes.h"
namespace Attrib {
namespace Gen {

/// Tuning of the board's rolling friction and sliding: friction-versus-speed graphs (manual, no
/// input), the no-input time and the slide graphs (versus normal, versus speed) with the maximum
/// normal speed of a slide; held by Sk8::GlobalAttributeCollection (physics_friction_default).
class physics_friction : private Attrib::Instance
{
    typedef Sk8::PointNegGraphData8 TypeOf_FrictionVsSpeed_Manual;
    typedef Sk8::PointNegGraphData8 TypeOf_FrictionVsSpeed_NoInput;
    typedef float TypeOf_NoInputTime;
    typedef float TypeOf_SlideNormalMaxSpeed;
    typedef Sk8::PointGraphData16 TypeOf_SlideVsNormal;
    typedef Sk8::PointGraphData8 TypeOf_SlideVsSpeed;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointGraphData16 SlideVsNormal;
        Sk8::PointNegGraphData8 FrictionVsSpeed_NoInput;
        Sk8::PointNegGraphData8 FrictionVsSpeed_Manual;
        Sk8::PointGraphData8 SlideVsSpeed;
        float SlideNormalMaxSpeed;
        float NoInputTime;
    };

    // 0x830A2218
    static unsigned __int64 ClassKey()
    {
        return 0x2574E307AE61A71Eull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AA5C0
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_friction");
    }

    static void operator delete(void *, void *);

    // 0x830AA638
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_friction");
    }

    // 0x830AA6B8
    physics_friction(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_friction(const Attrib::RefSpec &, unsigned int);

    physics_friction(const Attrib::Instance &);

    physics_friction(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2210
    ~physics_friction()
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

    const physics_friction &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_friction &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_friction &) const;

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

    // 0x82D70F20
    const Sk8::PointNegGraphData8 &FrictionVsSpeed_Manual() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FrictionVsSpeed_Manual;
    }

    bool FrictionVsSpeed_Manual(Sk8::PointNegGraphData8 &) const;

    bool FrictionVsSpeed_Manual(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_FrictionVsSpeed_Manual(const Sk8::PointNegGraphData8 &);

    // 0x82D70F30
    const Sk8::PointNegGraphData8 &FrictionVsSpeed_NoInput() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FrictionVsSpeed_NoInput;
    }

    bool FrictionVsSpeed_NoInput(Sk8::PointNegGraphData8 &) const;

    bool FrictionVsSpeed_NoInput(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_FrictionVsSpeed_NoInput(const Sk8::PointNegGraphData8 &);

    // 0x82D70F40
    const float &NoInputTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->NoInputTime;
    }

    bool NoInputTime(float &) const;

    bool NoInputTime(Attrib::TAttrib<float> &) const;

    bool Set_NoInputTime(const float &);

    const float &SlideNormalMaxSpeed() const;

    bool SlideNormalMaxSpeed(float &) const;

    bool SlideNormalMaxSpeed(Attrib::TAttrib<float> &) const;

    bool Set_SlideNormalMaxSpeed(const float &);

    // 0x82D70F50
    const Sk8::PointGraphData16 &SlideVsNormal() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SlideVsNormal;
    }

    bool SlideVsNormal(Sk8::PointGraphData16 &) const;

    bool SlideVsNormal(Attrib::TAttrib<Sk8::PointGraphData16> &) const;

    bool Set_SlideVsNormal(const Sk8::PointGraphData16 &);

    // 0x82D70F60
    const Sk8::PointGraphData8 &SlideVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SlideVsSpeed;
    }

    bool SlideVsSpeed(Sk8::PointGraphData8 &) const;

    bool SlideVsSpeed(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_SlideVsSpeed(const Sk8::PointGraphData8 &);

private:
    static unsigned int GetLayoutSize();

    static const physics_friction &ConvertFromInstance(const Attrib::Instance &);

    static physics_friction &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_FRICTION_H

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_ai: generated accessors for the "physics_ai" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_AI_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_AI_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Physics tuning of AI skaters: how strongly and how far per step their ground position, velocity
/// and heading blend towards the AI target (blend factors and maximum deltas) and the air error
/// blend; held by Sk8::GlobalAttributeCollection (physics_ai_default, physics_ai_unstreamed); all
/// its attributes are layout attributes.
class physics_ai : private Attrib::Instance
{
    typedef float TypeOf_AirErrorBlendVal;
    typedef float TypeOf_GroundHeadingBlend;
    typedef float TypeOf_GroundHeadingMaxDelta;
    typedef float TypeOf_GroundPosBlend;
    typedef float TypeOf_GroundPosMaxDelta;
    typedef float TypeOf_GroundVelocityBlend;
    typedef float TypeOf_GroundVelocityMaxDelta;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float GroundVelocityBlend;
        float GroundPosMaxDelta;
        float GroundPosBlend;
        float GroundHeadingBlend;
        float AirErrorBlendVal;
        float GroundHeadingMaxDelta;
        float GroundVelocityMaxDelta;
    };

    // 0x830A2588
    static unsigned __int64 ClassKey()
    {
        return 0x527C93F55CFC663Dull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AD600
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_ai");
    }

    static void operator delete(void *, void *);

    // 0x830AD678
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_ai");
    }

    // 0x830AD6F8
    physics_ai(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_ai(const Attrib::RefSpec &, unsigned int);

    physics_ai(const Attrib::Instance &);

    physics_ai(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2580
    ~physics_ai()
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

    const physics_ai &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_ai &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_ai &) const;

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

    const float &AirErrorBlendVal() const;

    bool AirErrorBlendVal(float &) const;

    bool AirErrorBlendVal(Attrib::TAttrib<float> &) const;

    bool Set_AirErrorBlendVal(const float &);

    // 0x82D72248
    const float &GroundHeadingBlend() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GroundHeadingBlend;
    }

    bool GroundHeadingBlend(float &) const;

    bool GroundHeadingBlend(Attrib::TAttrib<float> &) const;

    bool Set_GroundHeadingBlend(const float &);

    // 0x82D72258
    const float &GroundHeadingMaxDelta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GroundHeadingMaxDelta;
    }

    bool GroundHeadingMaxDelta(float &) const;

    bool GroundHeadingMaxDelta(Attrib::TAttrib<float> &) const;

    bool Set_GroundHeadingMaxDelta(const float &);

    // 0x82D72268
    const float &GroundPosBlend() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GroundPosBlend;
    }

    bool GroundPosBlend(float &) const;

    bool GroundPosBlend(Attrib::TAttrib<float> &) const;

    bool Set_GroundPosBlend(const float &);

    // 0x82D72278
    const float &GroundPosMaxDelta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GroundPosMaxDelta;
    }

    bool GroundPosMaxDelta(float &) const;

    bool GroundPosMaxDelta(Attrib::TAttrib<float> &) const;

    bool Set_GroundPosMaxDelta(const float &);

    // 0x82D72288
    const float &GroundVelocityBlend() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GroundVelocityBlend;
    }

    bool GroundVelocityBlend(float &) const;

    bool GroundVelocityBlend(Attrib::TAttrib<float> &) const;

    bool Set_GroundVelocityBlend(const float &);

    // 0x82D72298
    const float &GroundVelocityMaxDelta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GroundVelocityMaxDelta;
    }

    bool GroundVelocityMaxDelta(float &) const;

    bool GroundVelocityMaxDelta(Attrib::TAttrib<float> &) const;

    bool Set_GroundVelocityMaxDelta(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_ai &ConvertFromInstance(const Attrib::Instance &);

    static physics_ai &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_AI_H

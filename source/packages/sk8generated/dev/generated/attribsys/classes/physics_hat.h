// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_hat: generated accessors for the "physics_hat" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_HAT_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_HAT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "rw/math/vpu/vector3.h"
#include "physics/output/data/physout_state.h"
namespace Attrib {
namespace Gen {

/// The skater's hat as a physics body: its radius, thickness and position and orientation offsets;
/// read by the Sk8::Physics::SkeletonBody constructor; its class key is watched by
/// Sk8::Physics::World::AttribWatcherTask (constructor, OnAttributeChangedNotify, destructor).
class physics_hat : private Attrib::Instance
{
    typedef rw::math::vpu::Vector3 TypeOf_OrientationOffset;
    typedef rw::math::vpu::Vector3 TypeOf_PosOffset;
    typedef float TypeOf_Radius;
    typedef float TypeOf_Thickness;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        rw::math::vpu::Vector3 PosOffset;
        rw::math::vpu::Vector3 OrientationOffset;
        float Thickness;
        float Radius;

        _LayoutStruct();
    };

    // 0x82D8C268
    static unsigned __int64 ClassKey()
    {
        return 0x03DF76A47692EFFFull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82D8F028
    physics_hat(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_hat(const Attrib::RefSpec &, unsigned int);

    physics_hat(const Attrib::Instance &);

    physics_hat(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82D8C260
    ~physics_hat()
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

    const physics_hat &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_hat &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_hat &) const;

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

    // 0x82D8F0C8
    const rw::math::vpu::Vector3 &OrientationOffset() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->OrientationOffset;
    }

    bool OrientationOffset(rw::math::vpu::Vector3 &) const;

    bool OrientationOffset(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_OrientationOffset(const rw::math::vpu::Vector3 &);

    // 0x82D8F0D8
    const rw::math::vpu::Vector3 &PosOffset() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PosOffset;
    }

    bool PosOffset(rw::math::vpu::Vector3 &) const;

    bool PosOffset(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_PosOffset(const rw::math::vpu::Vector3 &);

    // 0x82D8F0E8
    const float &Radius() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Radius;
    }

    bool Radius(float &) const;

    bool Radius(Attrib::TAttrib<float> &) const;

    bool Set_Radius(const float &);

    // 0x82D8F0F8
    const float &Thickness() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Thickness;
    }

    bool Thickness(float &) const;

    bool Thickness(Attrib::TAttrib<float> &) const;

    bool Set_Thickness(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_hat &ConvertFromInstance(const Attrib::Instance &);

    static physics_hat &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_HAT_H

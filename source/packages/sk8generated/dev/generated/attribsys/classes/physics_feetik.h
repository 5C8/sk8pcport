// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_feetiK: generated accessors for the "physics_feetiK" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_FEETIK_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_FEETIK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "rw/math/vpu/vector3.h"
#include "generated/attribsys/classes/physics_animation_hash.h"
namespace Attrib {
namespace Gen {

/// Foot IK on the deck: the toe distances (tip, side, sole, top) and the bounding box of the IK
/// bones on the deck; held by Sk8::GlobalAttributeCollection (physics_feetiK_postphysicsik). The
/// class name ends in a capital K (as in the binary); the file name is lower case.
class physics_feetiK : private Attrib::Instance
{
    typedef float TypeOf_distToeSide;
    typedef float TypeOf_distToeSole;
    typedef float TypeOf_distToeTip;
    typedef float TypeOf_distToeTop;
    typedef rw::math::vpu::Vector3 TypeOf_IKBoneOnDeckBBox;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        rw::math::vpu::Vector3 IKBoneOnDeckBBox;
        float distToeTop;
        float distToeSole;
        float distToeTip;
        float distToeSide;

        _LayoutStruct();
    };

    // 0x830A2268
    static unsigned __int64 ClassKey()
    {
        return 0x7637312A658719D3ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AA8F0
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_feetiK");
    }

    static void operator delete(void *, void *);

    // 0x830AA968
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_feetiK");
    }

    // 0x830AA9E8
    physics_feetiK(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_feetiK(const Attrib::RefSpec &, unsigned int);

    physics_feetiK(const Attrib::Instance &);

    physics_feetiK(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2260
    ~physics_feetiK()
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

    const physics_feetiK &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_feetiK &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_feetiK &) const;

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

    const float &distToeSide() const;

    bool distToeSide(float &) const;

    bool distToeSide(Attrib::TAttrib<float> &) const;

    bool Set_distToeSide(const float &);

    const float &distToeSole() const;

    bool distToeSole(float &) const;

    bool distToeSole(Attrib::TAttrib<float> &) const;

    bool Set_distToeSole(const float &);

    const float &distToeTip() const;

    bool distToeTip(float &) const;

    bool distToeTip(Attrib::TAttrib<float> &) const;

    bool Set_distToeTip(const float &);

    const float &distToeTop() const;

    bool distToeTop(float &) const;

    bool distToeTop(Attrib::TAttrib<float> &) const;

    bool Set_distToeTop(const float &);

    // 0x82D8FB30
    const rw::math::vpu::Vector3 &IKBoneOnDeckBBox() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->IKBoneOnDeckBBox;
    }

    bool IKBoneOnDeckBBox(rw::math::vpu::Vector3 &) const;

    bool IKBoneOnDeckBBox(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_IKBoneOnDeckBBox(const rw::math::vpu::Vector3 &);

private:
    static unsigned int GetLayoutSize();

    static const physics_feetiK &ConvertFromInstance(const Attrib::Instance &);

    static physics_feetiK &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_FEETIK_H

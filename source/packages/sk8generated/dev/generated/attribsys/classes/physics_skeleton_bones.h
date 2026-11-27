// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_skeleton_bones: generated accessors for the "physics_skeleton_bones" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SKELETON_BONES_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SKELETON_BONES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "physics/skeleton/physicsskeletonbonedata.h"

namespace Attrib {
namespace Gen {

/// The ragdoll bones of the skater's physics skeleton: one Sk8::Physics::SkeletonBoneData per body
/// part (PART_HIPS, PART_NECK, the arms, legs, hands, feet and toes) and the capsule radius scalar;
/// read by the Sk8::Physics::SkeletonBody constructor, class key watched by
/// Sk8::Physics::World::AttribWatcherTask.
class physics_skeleton_bones : private Attrib::Instance
{
    typedef float TypeOf_CapsuleRadiusScalar;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_HIPS;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_LEFTARM;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_LEFTFOOT;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_LEFTFOREARM;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_LEFTHAND;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_LEFTLEG;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_LEFTSHOULDER;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_LEFTTOEBASE;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_LEFTUPLEG;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_NECK;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_NECK1;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_RIGHTARM;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_RIGHTFOOT;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_RIGHTFOREARM;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_RIGHTHAND;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_RIGHTLEG;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_RIGHTSHOULDER;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_RIGHTTOEBASE;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_RIGHTUPLEG;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_SKATEBOARD_ROOT;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_SPINE;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_SPINE1;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_SPINE2;
    typedef Sk8::Physics::SkeletonBoneData TypeOf_PART_SPINE3;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::Physics::SkeletonBoneData PART_SPINE2;
        Sk8::Physics::SkeletonBoneData PART_HIPS;
        Sk8::Physics::SkeletonBoneData PART_LEFTUPLEG;
        Sk8::Physics::SkeletonBoneData PART_RIGHTARM;
        Sk8::Physics::SkeletonBoneData PART_RIGHTUPLEG;
        Sk8::Physics::SkeletonBoneData PART_RIGHTLEG;
        Sk8::Physics::SkeletonBoneData PART_LEFTFOREARM;
        Sk8::Physics::SkeletonBoneData PART_LEFTHAND;
        Sk8::Physics::SkeletonBoneData PART_LEFTLEG;
        Sk8::Physics::SkeletonBoneData PART_RIGHTFOOT;
        Sk8::Physics::SkeletonBoneData PART_SPINE3;
        Sk8::Physics::SkeletonBoneData PART_RIGHTHAND;
        Sk8::Physics::SkeletonBoneData PART_RIGHTFOREARM;
        Sk8::Physics::SkeletonBoneData PART_LEFTFOOT;
        Sk8::Physics::SkeletonBoneData PART_SPINE;
        Sk8::Physics::SkeletonBoneData PART_LEFTTOEBASE;
        Sk8::Physics::SkeletonBoneData PART_SKATEBOARD_ROOT;
        Sk8::Physics::SkeletonBoneData PART_RIGHTSHOULDER;
        Sk8::Physics::SkeletonBoneData PART_LEFTARM;
        Sk8::Physics::SkeletonBoneData PART_LEFTSHOULDER;
        Sk8::Physics::SkeletonBoneData PART_NECK;
        Sk8::Physics::SkeletonBoneData PART_NECK1;
        Sk8::Physics::SkeletonBoneData PART_RIGHTTOEBASE;
        Sk8::Physics::SkeletonBoneData PART_SPINE1;
        float CapsuleRadiusScalar;

        _LayoutStruct();
    };

    // 0x82D8C1F0
    static unsigned __int64 ClassKey()
    {
        return 0xF60DFC082242B489ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82D8E988
    physics_skeleton_bones(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_skeleton_bones(const Attrib::RefSpec &, unsigned int);

    physics_skeleton_bones(const Attrib::Instance &);

    physics_skeleton_bones(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82D8C1E8
    ~physics_skeleton_bones()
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

    const physics_skeleton_bones &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_skeleton_bones &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_skeleton_bones &) const;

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

    // 0x82D8EA28
    const float &CapsuleRadiusScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CapsuleRadiusScalar;
    }

    bool CapsuleRadiusScalar(float &) const;

    bool CapsuleRadiusScalar(Attrib::TAttrib<float> &) const;

    bool Set_CapsuleRadiusScalar(const float &);

    // 0x82D8EA38
    const Sk8::Physics::SkeletonBoneData &PART_HIPS() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_HIPS;
    }

    bool PART_HIPS(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_HIPS(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_HIPS(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EA48
    const Sk8::Physics::SkeletonBoneData &PART_LEFTARM() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_LEFTARM;
    }

    bool PART_LEFTARM(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_LEFTARM(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_LEFTARM(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EA58
    const Sk8::Physics::SkeletonBoneData &PART_LEFTFOOT() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_LEFTFOOT;
    }

    bool PART_LEFTFOOT(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_LEFTFOOT(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_LEFTFOOT(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EA68
    const Sk8::Physics::SkeletonBoneData &PART_LEFTFOREARM() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_LEFTFOREARM;
    }

    bool PART_LEFTFOREARM(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_LEFTFOREARM(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_LEFTFOREARM(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EA78
    const Sk8::Physics::SkeletonBoneData &PART_LEFTHAND() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_LEFTHAND;
    }

    bool PART_LEFTHAND(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_LEFTHAND(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_LEFTHAND(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EA88
    const Sk8::Physics::SkeletonBoneData &PART_LEFTLEG() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_LEFTLEG;
    }

    bool PART_LEFTLEG(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_LEFTLEG(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_LEFTLEG(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EA98
    const Sk8::Physics::SkeletonBoneData &PART_LEFTSHOULDER() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_LEFTSHOULDER;
    }

    bool PART_LEFTSHOULDER(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_LEFTSHOULDER(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_LEFTSHOULDER(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EAA8
    const Sk8::Physics::SkeletonBoneData &PART_LEFTTOEBASE() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_LEFTTOEBASE;
    }

    bool PART_LEFTTOEBASE(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_LEFTTOEBASE(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_LEFTTOEBASE(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EAB8
    const Sk8::Physics::SkeletonBoneData &PART_LEFTUPLEG() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_LEFTUPLEG;
    }

    bool PART_LEFTUPLEG(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_LEFTUPLEG(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_LEFTUPLEG(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EAC8
    const Sk8::Physics::SkeletonBoneData &PART_NECK() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_NECK;
    }

    bool PART_NECK(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_NECK(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_NECK(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EAD8
    const Sk8::Physics::SkeletonBoneData &PART_NECK1() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_NECK1;
    }

    bool PART_NECK1(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_NECK1(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_NECK1(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EAE8
    const Sk8::Physics::SkeletonBoneData &PART_RIGHTARM() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_RIGHTARM;
    }

    bool PART_RIGHTARM(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_RIGHTARM(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_RIGHTARM(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EAF8
    const Sk8::Physics::SkeletonBoneData &PART_RIGHTFOOT() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_RIGHTFOOT;
    }

    bool PART_RIGHTFOOT(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_RIGHTFOOT(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_RIGHTFOOT(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EB08
    const Sk8::Physics::SkeletonBoneData &PART_RIGHTFOREARM() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_RIGHTFOREARM;
    }

    bool PART_RIGHTFOREARM(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_RIGHTFOREARM(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_RIGHTFOREARM(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EB18
    const Sk8::Physics::SkeletonBoneData &PART_RIGHTHAND() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_RIGHTHAND;
    }

    bool PART_RIGHTHAND(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_RIGHTHAND(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_RIGHTHAND(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EB28
    const Sk8::Physics::SkeletonBoneData &PART_RIGHTLEG() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_RIGHTLEG;
    }

    bool PART_RIGHTLEG(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_RIGHTLEG(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_RIGHTLEG(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EB38
    const Sk8::Physics::SkeletonBoneData &PART_RIGHTSHOULDER() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_RIGHTSHOULDER;
    }

    bool PART_RIGHTSHOULDER(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_RIGHTSHOULDER(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_RIGHTSHOULDER(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EB48
    const Sk8::Physics::SkeletonBoneData &PART_RIGHTTOEBASE() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_RIGHTTOEBASE;
    }

    bool PART_RIGHTTOEBASE(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_RIGHTTOEBASE(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_RIGHTTOEBASE(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EB58
    const Sk8::Physics::SkeletonBoneData &PART_RIGHTUPLEG() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_RIGHTUPLEG;
    }

    bool PART_RIGHTUPLEG(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_RIGHTUPLEG(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_RIGHTUPLEG(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EB68
    const Sk8::Physics::SkeletonBoneData &PART_SKATEBOARD_ROOT() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_SKATEBOARD_ROOT;
    }

    bool PART_SKATEBOARD_ROOT(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_SKATEBOARD_ROOT(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_SKATEBOARD_ROOT(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EB78
    const Sk8::Physics::SkeletonBoneData &PART_SPINE() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_SPINE;
    }

    bool PART_SPINE(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_SPINE(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_SPINE(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EB88
    const Sk8::Physics::SkeletonBoneData &PART_SPINE1() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_SPINE1;
    }

    bool PART_SPINE1(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_SPINE1(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_SPINE1(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EB98
    const Sk8::Physics::SkeletonBoneData &PART_SPINE2() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_SPINE2;
    }

    bool PART_SPINE2(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_SPINE2(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_SPINE2(const Sk8::Physics::SkeletonBoneData &);

    // 0x82D8EBA8
    const Sk8::Physics::SkeletonBoneData &PART_SPINE3() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_SPINE3;
    }

    bool PART_SPINE3(Sk8::Physics::SkeletonBoneData &) const;

    bool PART_SPINE3(Attrib::TAttrib<Sk8::Physics::SkeletonBoneData> &) const;

    bool Set_PART_SPINE3(const Sk8::Physics::SkeletonBoneData &);

private:
    static unsigned int GetLayoutSize();

    static const physics_skeleton_bones &ConvertFromInstance(const Attrib::Instance &);

    static physics_skeleton_bones &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SKELETON_BONES_H

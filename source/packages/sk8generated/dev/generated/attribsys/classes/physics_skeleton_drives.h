// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_skeleton_drives: generated accessors for the "physics_skeleton_drives" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SKELETON_DRIVES_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SKELETON_DRIVES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "physics/skeleton/physicsskeletonbonedata.h"

namespace Attrib {
namespace Gen {

/// The joint drives of the skater's physics skeleton: one Sk8::Physics::SkeletonDriveData per body
/// part (PART_HIPS, PART_NECK, the arms, legs, hands, feet and toes) and the collision drive
/// scalar; read by the Sk8::Physics::SkeletonBody constructor, class key watched by
/// Sk8::Physics::World::AttribWatcherTask.
class physics_skeleton_drives : private Attrib::Instance
{
    typedef float TypeOf_CollisionDriveScalar;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_HIPS;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_LEFTARM;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_LEFTFOOT;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_LEFTFOREARM;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_LEFTHAND;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_LEFTLEG;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_LEFTSHOULDER;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_LEFTTOEBASE;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_LEFTUPLEG;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_NECK;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_NECK1;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_RIGHTARM;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_RIGHTFOOT;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_RIGHTFOREARM;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_RIGHTHAND;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_RIGHTLEG;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_RIGHTSHOULDER;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_RIGHTTOEBASE;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_RIGHTUPLEG;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_SPINE;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_SPINE1;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_SPINE2;
    typedef Sk8::Physics::SkeletonDriveData TypeOf_PART_SPINE3;
    typedef float TypeOf_RagdollDriveScalar;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::Physics::SkeletonDriveData PART_SPINE2;
        Sk8::Physics::SkeletonDriveData PART_HIPS;
        Sk8::Physics::SkeletonDriveData PART_LEFTUPLEG;
        Sk8::Physics::SkeletonDriveData PART_RIGHTUPLEG;
        Sk8::Physics::SkeletonDriveData PART_RIGHTLEG;
        Sk8::Physics::SkeletonDriveData PART_RIGHTARM;
        Sk8::Physics::SkeletonDriveData PART_LEFTLEG;
        Sk8::Physics::SkeletonDriveData PART_RIGHTFOOT;
        Sk8::Physics::SkeletonDriveData PART_SPINE3;
        Sk8::Physics::SkeletonDriveData PART_LEFTFOREARM;
        Sk8::Physics::SkeletonDriveData PART_RIGHTHAND;
        Sk8::Physics::SkeletonDriveData PART_RIGHTFOREARM;
        Sk8::Physics::SkeletonDriveData PART_LEFTFOOT;
        Sk8::Physics::SkeletonDriveData PART_LEFTHAND;
        Sk8::Physics::SkeletonDriveData PART_SPINE;
        Sk8::Physics::SkeletonDriveData PART_LEFTTOEBASE;
        Sk8::Physics::SkeletonDriveData PART_RIGHTSHOULDER;
        Sk8::Physics::SkeletonDriveData PART_LEFTARM;
        Sk8::Physics::SkeletonDriveData PART_LEFTSHOULDER;
        Sk8::Physics::SkeletonDriveData PART_NECK;
        Sk8::Physics::SkeletonDriveData PART_NECK1;
        Sk8::Physics::SkeletonDriveData PART_RIGHTTOEBASE;
        Sk8::Physics::SkeletonDriveData PART_SPINE1;
        float CollisionDriveScalar;
        float RagdollDriveScalar;

        _LayoutStruct();
    };

    // 0x82D8C218
    static unsigned __int64 ClassKey()
    {
        return 0xFDF618600D396C3Bull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82D8EBB8
    physics_skeleton_drives(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_skeleton_drives(const Attrib::RefSpec &, unsigned int);

    physics_skeleton_drives(const Attrib::Instance &);

    physics_skeleton_drives(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82D8C210
    ~physics_skeleton_drives()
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

    const physics_skeleton_drives &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_skeleton_drives &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_skeleton_drives &) const;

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

    const float &CollisionDriveScalar() const;

    bool CollisionDriveScalar(float &) const;

    bool CollisionDriveScalar(Attrib::TAttrib<float> &) const;

    bool Set_CollisionDriveScalar(const float &);

    // 0x82D8EC58
    const Sk8::Physics::SkeletonDriveData &PART_HIPS() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_HIPS;
    }

    bool PART_HIPS(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_HIPS(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_HIPS(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8EC68
    const Sk8::Physics::SkeletonDriveData &PART_LEFTARM() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_LEFTARM;
    }

    bool PART_LEFTARM(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_LEFTARM(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_LEFTARM(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8EC78
    const Sk8::Physics::SkeletonDriveData &PART_LEFTFOOT() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_LEFTFOOT;
    }

    bool PART_LEFTFOOT(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_LEFTFOOT(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_LEFTFOOT(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8EC88
    const Sk8::Physics::SkeletonDriveData &PART_LEFTFOREARM() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_LEFTFOREARM;
    }

    bool PART_LEFTFOREARM(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_LEFTFOREARM(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_LEFTFOREARM(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8EC98
    const Sk8::Physics::SkeletonDriveData &PART_LEFTHAND() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_LEFTHAND;
    }

    bool PART_LEFTHAND(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_LEFTHAND(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_LEFTHAND(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8ECA8
    const Sk8::Physics::SkeletonDriveData &PART_LEFTLEG() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_LEFTLEG;
    }

    bool PART_LEFTLEG(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_LEFTLEG(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_LEFTLEG(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8ECB8
    const Sk8::Physics::SkeletonDriveData &PART_LEFTSHOULDER() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_LEFTSHOULDER;
    }

    bool PART_LEFTSHOULDER(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_LEFTSHOULDER(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_LEFTSHOULDER(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8ECC8
    const Sk8::Physics::SkeletonDriveData &PART_LEFTTOEBASE() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_LEFTTOEBASE;
    }

    bool PART_LEFTTOEBASE(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_LEFTTOEBASE(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_LEFTTOEBASE(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8ECD8
    const Sk8::Physics::SkeletonDriveData &PART_LEFTUPLEG() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_LEFTUPLEG;
    }

    bool PART_LEFTUPLEG(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_LEFTUPLEG(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_LEFTUPLEG(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8ECE8
    const Sk8::Physics::SkeletonDriveData &PART_NECK() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_NECK;
    }

    bool PART_NECK(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_NECK(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_NECK(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8ECF8
    const Sk8::Physics::SkeletonDriveData &PART_NECK1() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_NECK1;
    }

    bool PART_NECK1(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_NECK1(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_NECK1(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8ED08
    const Sk8::Physics::SkeletonDriveData &PART_RIGHTARM() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_RIGHTARM;
    }

    bool PART_RIGHTARM(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_RIGHTARM(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_RIGHTARM(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8ED18
    const Sk8::Physics::SkeletonDriveData &PART_RIGHTFOOT() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_RIGHTFOOT;
    }

    bool PART_RIGHTFOOT(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_RIGHTFOOT(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_RIGHTFOOT(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8ED28
    const Sk8::Physics::SkeletonDriveData &PART_RIGHTFOREARM() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_RIGHTFOREARM;
    }

    bool PART_RIGHTFOREARM(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_RIGHTFOREARM(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_RIGHTFOREARM(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8ED38
    const Sk8::Physics::SkeletonDriveData &PART_RIGHTHAND() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_RIGHTHAND;
    }

    bool PART_RIGHTHAND(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_RIGHTHAND(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_RIGHTHAND(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8ED48
    const Sk8::Physics::SkeletonDriveData &PART_RIGHTLEG() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_RIGHTLEG;
    }

    bool PART_RIGHTLEG(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_RIGHTLEG(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_RIGHTLEG(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8ED58
    const Sk8::Physics::SkeletonDriveData &PART_RIGHTSHOULDER() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_RIGHTSHOULDER;
    }

    bool PART_RIGHTSHOULDER(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_RIGHTSHOULDER(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_RIGHTSHOULDER(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8ED68
    const Sk8::Physics::SkeletonDriveData &PART_RIGHTTOEBASE() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_RIGHTTOEBASE;
    }

    bool PART_RIGHTTOEBASE(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_RIGHTTOEBASE(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_RIGHTTOEBASE(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8ED78
    const Sk8::Physics::SkeletonDriveData &PART_RIGHTUPLEG() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_RIGHTUPLEG;
    }

    bool PART_RIGHTUPLEG(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_RIGHTUPLEG(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_RIGHTUPLEG(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8ED88
    const Sk8::Physics::SkeletonDriveData &PART_SPINE() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_SPINE;
    }

    bool PART_SPINE(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_SPINE(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_SPINE(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8ED98
    const Sk8::Physics::SkeletonDriveData &PART_SPINE1() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_SPINE1;
    }

    bool PART_SPINE1(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_SPINE1(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_SPINE1(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8EDA8
    const Sk8::Physics::SkeletonDriveData &PART_SPINE2() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_SPINE2;
    }

    bool PART_SPINE2(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_SPINE2(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_SPINE2(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8EDB8
    const Sk8::Physics::SkeletonDriveData &PART_SPINE3() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PART_SPINE3;
    }

    bool PART_SPINE3(Sk8::Physics::SkeletonDriveData &) const;

    bool PART_SPINE3(Attrib::TAttrib<Sk8::Physics::SkeletonDriveData> &) const;

    bool Set_PART_SPINE3(const Sk8::Physics::SkeletonDriveData &);

    // 0x82D8EDC8
    const float &RagdollDriveScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->RagdollDriveScalar;
    }

    bool RagdollDriveScalar(float &) const;

    bool RagdollDriveScalar(Attrib::TAttrib<float> &) const;

    bool Set_RagdollDriveScalar(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_skeleton_drives &ConvertFromInstance(const Attrib::Instance &);

    static physics_skeleton_drives &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SKELETON_DRIVES_H

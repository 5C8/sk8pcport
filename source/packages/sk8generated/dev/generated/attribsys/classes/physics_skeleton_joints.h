// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_skeleton_joints: generated accessors for the "physics_skeleton_joints" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SKELETON_JOINTS_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SKELETON_JOINTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "physics/skeleton/physicsskeletonbonedata.h"

namespace Attrib {
namespace Gen {

/// The joints of the skater's physics skeleton: one Sk8::Physics::SkeletonJointData per joint
/// (JOINT_HIPS_SPINE, JOINT_HIPS_LEFT_LEG, ...) and whether swing and twist limits are enforced;
/// read by the Sk8::Physics::SkeletonBody constructor, class key watched by
/// Sk8::Physics::World::AttribWatcherTask.
class physics_skeleton_joints : private Attrib::Instance
{
    typedef bool TypeOf_EnforceSwingFree;
    typedef bool TypeOf_EnforceTwistFree;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_HIPS_LEFT_LEG;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_HIPS_RIGHT_LEG;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_HIPS_SPINE;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_LEFT_ARM_FOREARM;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_LEFT_FOOT_TOE_BASE;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_LEFT_FOREARM_HAND;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_LEFT_LEG_FOOT;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_LEFT_SHOULDER_ARM;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_LEFT_UPLEG_LEG;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_NECK_NECK1;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_RIGHT_ARM_FOREARM;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_RIGHT_FOOT_TOE_BASE;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_RIGHT_FOREARM_HAND;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_RIGHT_LEG_FOOT;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_RIGHT_SHOULDER_ARM;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_RIGHT_UPLEG_LEG;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_SPINE_SPINE1;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_SPINE1_SPINE2;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_SPINE2_SPINE3;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_SPINE3_LEFT_SHOULDER;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_SPINE3_NECK;
    typedef Sk8::Physics::SkeletonJointData TypeOf_JOINT_SPINE3_RIGHT_SHOULDER;
    typedef float TypeOf_SwingRagdollScalar;
    typedef float TypeOf_TwistRagdollScalar;
    typedef bool TypeOf_UseJoints;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::Physics::SkeletonJointData JOINT_SPINE3_LEFT_SHOULDER;
        Sk8::Physics::SkeletonJointData JOINT_RIGHT_FOOT_TOE_BASE;
        Sk8::Physics::SkeletonJointData JOINT_SPINE1_SPINE2;
        Sk8::Physics::SkeletonJointData JOINT_LEFT_SHOULDER_ARM;
        Sk8::Physics::SkeletonJointData JOINT_RIGHT_ARM_FOREARM;
        Sk8::Physics::SkeletonJointData JOINT_SPINE2_SPINE3;
        Sk8::Physics::SkeletonJointData JOINT_NECK_NECK1;
        Sk8::Physics::SkeletonJointData JOINT_LEFT_FOREARM_HAND;
        Sk8::Physics::SkeletonJointData JOINT_HIPS_RIGHT_LEG;
        Sk8::Physics::SkeletonJointData JOINT_RIGHT_LEG_FOOT;
        Sk8::Physics::SkeletonJointData JOINT_LEFT_UPLEG_LEG;
        Sk8::Physics::SkeletonJointData JOINT_RIGHT_FOREARM_HAND;
        Sk8::Physics::SkeletonJointData JOINT_HIPS_LEFT_LEG;
        Sk8::Physics::SkeletonJointData JOINT_LEFT_ARM_FOREARM;
        Sk8::Physics::SkeletonJointData JOINT_HIPS_SPINE;
        Sk8::Physics::SkeletonJointData JOINT_RIGHT_SHOULDER_ARM;
        Sk8::Physics::SkeletonJointData JOINT_SPINE3_NECK;
        Sk8::Physics::SkeletonJointData JOINT_LEFT_LEG_FOOT;
        Sk8::Physics::SkeletonJointData JOINT_SPINE3_RIGHT_SHOULDER;
        Sk8::Physics::SkeletonJointData JOINT_RIGHT_UPLEG_LEG;
        Sk8::Physics::SkeletonJointData JOINT_SPINE_SPINE1;
        Sk8::Physics::SkeletonJointData JOINT_LEFT_FOOT_TOE_BASE;
        float TwistRagdollScalar;
        bool EnforceTwistFree;
        bool UseJoints;
        bool EnforceSwingFree;
        float SwingRagdollScalar;

        _LayoutStruct();
    };

    // 0x82D8C240
    static unsigned __int64 ClassKey()
    {
        return 0x9CEB4DCE6A213C4Eull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82D8EDD8
    physics_skeleton_joints(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_skeleton_joints(const Attrib::RefSpec &, unsigned int);

    physics_skeleton_joints(const Attrib::Instance &);

    physics_skeleton_joints(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82D8C238
    ~physics_skeleton_joints()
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

    const physics_skeleton_joints &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_skeleton_joints &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_skeleton_joints &) const;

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

    // 0x82D8EE78
    const bool &EnforceSwingFree() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->EnforceSwingFree;
    }

    bool EnforceSwingFree(bool &) const;

    bool EnforceSwingFree(Attrib::TAttrib<bool> &) const;

    bool Set_EnforceSwingFree(const bool &);

    // 0x82D8EE88
    const bool &EnforceTwistFree() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->EnforceTwistFree;
    }

    bool EnforceTwistFree(bool &) const;

    bool EnforceTwistFree(Attrib::TAttrib<bool> &) const;

    bool Set_EnforceTwistFree(const bool &);

    // 0x82D8EE98
    const Sk8::Physics::SkeletonJointData &JOINT_HIPS_LEFT_LEG() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_HIPS_LEFT_LEG;
    }

    bool JOINT_HIPS_LEFT_LEG(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_HIPS_LEFT_LEG(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_HIPS_LEFT_LEG(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EEA8
    const Sk8::Physics::SkeletonJointData &JOINT_HIPS_RIGHT_LEG() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_HIPS_RIGHT_LEG;
    }

    bool JOINT_HIPS_RIGHT_LEG(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_HIPS_RIGHT_LEG(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_HIPS_RIGHT_LEG(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EEB8
    const Sk8::Physics::SkeletonJointData &JOINT_HIPS_SPINE() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_HIPS_SPINE;
    }

    bool JOINT_HIPS_SPINE(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_HIPS_SPINE(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_HIPS_SPINE(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EEC8
    const Sk8::Physics::SkeletonJointData &JOINT_LEFT_ARM_FOREARM() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_LEFT_ARM_FOREARM;
    }

    bool JOINT_LEFT_ARM_FOREARM(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_LEFT_ARM_FOREARM(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_LEFT_ARM_FOREARM(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EED8
    const Sk8::Physics::SkeletonJointData &JOINT_LEFT_FOOT_TOE_BASE() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_LEFT_FOOT_TOE_BASE;
    }

    bool JOINT_LEFT_FOOT_TOE_BASE(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_LEFT_FOOT_TOE_BASE(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_LEFT_FOOT_TOE_BASE(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EEE8
    const Sk8::Physics::SkeletonJointData &JOINT_LEFT_FOREARM_HAND() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_LEFT_FOREARM_HAND;
    }

    bool JOINT_LEFT_FOREARM_HAND(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_LEFT_FOREARM_HAND(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_LEFT_FOREARM_HAND(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EEF8
    const Sk8::Physics::SkeletonJointData &JOINT_LEFT_LEG_FOOT() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_LEFT_LEG_FOOT;
    }

    bool JOINT_LEFT_LEG_FOOT(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_LEFT_LEG_FOOT(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_LEFT_LEG_FOOT(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EF08
    const Sk8::Physics::SkeletonJointData &JOINT_LEFT_SHOULDER_ARM() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_LEFT_SHOULDER_ARM;
    }

    bool JOINT_LEFT_SHOULDER_ARM(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_LEFT_SHOULDER_ARM(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_LEFT_SHOULDER_ARM(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EF18
    const Sk8::Physics::SkeletonJointData &JOINT_LEFT_UPLEG_LEG() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_LEFT_UPLEG_LEG;
    }

    bool JOINT_LEFT_UPLEG_LEG(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_LEFT_UPLEG_LEG(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_LEFT_UPLEG_LEG(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EF28
    const Sk8::Physics::SkeletonJointData &JOINT_NECK_NECK1() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_NECK_NECK1;
    }

    bool JOINT_NECK_NECK1(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_NECK_NECK1(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_NECK_NECK1(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EF38
    const Sk8::Physics::SkeletonJointData &JOINT_RIGHT_ARM_FOREARM() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_RIGHT_ARM_FOREARM;
    }

    bool JOINT_RIGHT_ARM_FOREARM(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_RIGHT_ARM_FOREARM(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_RIGHT_ARM_FOREARM(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EF48
    const Sk8::Physics::SkeletonJointData &JOINT_RIGHT_FOOT_TOE_BASE() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_RIGHT_FOOT_TOE_BASE;
    }

    bool JOINT_RIGHT_FOOT_TOE_BASE(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_RIGHT_FOOT_TOE_BASE(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_RIGHT_FOOT_TOE_BASE(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EF58
    const Sk8::Physics::SkeletonJointData &JOINT_RIGHT_FOREARM_HAND() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_RIGHT_FOREARM_HAND;
    }

    bool JOINT_RIGHT_FOREARM_HAND(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_RIGHT_FOREARM_HAND(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_RIGHT_FOREARM_HAND(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EF68
    const Sk8::Physics::SkeletonJointData &JOINT_RIGHT_LEG_FOOT() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_RIGHT_LEG_FOOT;
    }

    bool JOINT_RIGHT_LEG_FOOT(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_RIGHT_LEG_FOOT(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_RIGHT_LEG_FOOT(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EF78
    const Sk8::Physics::SkeletonJointData &JOINT_RIGHT_SHOULDER_ARM() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_RIGHT_SHOULDER_ARM;
    }

    bool JOINT_RIGHT_SHOULDER_ARM(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_RIGHT_SHOULDER_ARM(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_RIGHT_SHOULDER_ARM(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EF88
    const Sk8::Physics::SkeletonJointData &JOINT_RIGHT_UPLEG_LEG() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_RIGHT_UPLEG_LEG;
    }

    bool JOINT_RIGHT_UPLEG_LEG(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_RIGHT_UPLEG_LEG(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_RIGHT_UPLEG_LEG(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EF98
    const Sk8::Physics::SkeletonJointData &JOINT_SPINE_SPINE1() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_SPINE_SPINE1;
    }

    bool JOINT_SPINE_SPINE1(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_SPINE_SPINE1(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_SPINE_SPINE1(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EFA8
    const Sk8::Physics::SkeletonJointData &JOINT_SPINE1_SPINE2() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_SPINE1_SPINE2;
    }

    bool JOINT_SPINE1_SPINE2(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_SPINE1_SPINE2(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_SPINE1_SPINE2(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EFB8
    const Sk8::Physics::SkeletonJointData &JOINT_SPINE2_SPINE3() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_SPINE2_SPINE3;
    }

    bool JOINT_SPINE2_SPINE3(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_SPINE2_SPINE3(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_SPINE2_SPINE3(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EFC8
    const Sk8::Physics::SkeletonJointData &JOINT_SPINE3_LEFT_SHOULDER() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_SPINE3_LEFT_SHOULDER;
    }

    bool JOINT_SPINE3_LEFT_SHOULDER(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_SPINE3_LEFT_SHOULDER(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_SPINE3_LEFT_SHOULDER(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EFD8
    const Sk8::Physics::SkeletonJointData &JOINT_SPINE3_NECK() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_SPINE3_NECK;
    }

    bool JOINT_SPINE3_NECK(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_SPINE3_NECK(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_SPINE3_NECK(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EFE8
    const Sk8::Physics::SkeletonJointData &JOINT_SPINE3_RIGHT_SHOULDER() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JOINT_SPINE3_RIGHT_SHOULDER;
    }

    bool JOINT_SPINE3_RIGHT_SHOULDER(Sk8::Physics::SkeletonJointData &) const;

    bool JOINT_SPINE3_RIGHT_SHOULDER(Attrib::TAttrib<Sk8::Physics::SkeletonJointData> &) const;

    bool Set_JOINT_SPINE3_RIGHT_SHOULDER(const Sk8::Physics::SkeletonJointData &);

    // 0x82D8EFF8
    const float &SwingRagdollScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SwingRagdollScalar;
    }

    bool SwingRagdollScalar(float &) const;

    bool SwingRagdollScalar(Attrib::TAttrib<float> &) const;

    bool Set_SwingRagdollScalar(const float &);

    // 0x82D8F008
    const float &TwistRagdollScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TwistRagdollScalar;
    }

    bool TwistRagdollScalar(float &) const;

    bool TwistRagdollScalar(Attrib::TAttrib<float> &) const;

    bool Set_TwistRagdollScalar(const float &);

    // 0x82D8F018
    const bool &UseJoints() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->UseJoints;
    }

    bool UseJoints(bool &) const;

    bool UseJoints(Attrib::TAttrib<bool> &) const;

    bool Set_UseJoints(const bool &);

private:
    static unsigned int GetLayoutSize();

    static const physics_skeleton_joints &ConvertFromInstance(const Attrib::Instance &);

    static physics_skeleton_joints &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SKELETON_JOINTS_H

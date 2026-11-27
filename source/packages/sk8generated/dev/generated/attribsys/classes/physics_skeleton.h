// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_skeleton: generated accessors for the "physics_skeleton" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SKELETON_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SKELETON_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "rw/math/vpu/vector3.h"
#include "util/pointgraph.h"
#include "generated/attribsys/classes/animation_drives.h"
namespace Attrib {
namespace Gen {

/// Tuning of the skater's physics skeleton (the ragdoll): its mass, capsule lengths, joint
/// displacement limits, friction and restitution (normal, ragdoll, ragdoll head), collision
/// softness and effect time, feet IK heights, padding and blending, truck tilt and displacement,
/// the hand grab distance to the deck and the hip speed that forces a respawn, with joint and drive
/// debug displays; read by Sk8::Physics::Skeleton, Sk8::Physics::SkeletonBody and
/// Sk8::GlobalAttributeCollection.
class physics_skeleton : private Attrib::Instance
{
    typedef float TypeOf_CapsuleLengthScalar;
    typedef float TypeOf_CollisionEffectTime;
    typedef float TypeOf_CollSoftRootStrength;
    typedef rw::math::vpu::Vector3 TypeOf_DisplacementLimit;
    typedef bool TypeOf_EnableCollision;
    typedef bool TypeOf_FeetIKDisplayBlendValues;
    typedef float TypeOf_FeetIKMaxBlendDelta;
    typedef float TypeOf_FeetIKMaxHeight;
    typedef float TypeOf_FeetIKMinHeight;
    typedef rw::math::vpu::Vector3 TypeOf_FootOnDeckPadding;
    typedef float TypeOf_FrictionNormal;
    typedef float TypeOf_FrictionRagdoll;
    typedef float TypeOf_FrictionRagdollHead;
    typedef rw::math::vpu::Vector3 TypeOf_HandGrabDeckDist;
    typedef float TypeOf_IKOffHeight;
    typedef rw::math::vpu::Vector3 TypeOf_IKOffPadding;
    typedef Sk8::PointNegGraphData4 TypeOf_IKOffsetToCompression;
    typedef rw::math::vpu::Vector3 TypeOf_IKOnPadding;
    typedef float TypeOf_IKStartCompressionThresh;
    typedef float TypeOf_MassOfSkeleton;
    typedef float TypeOf_MaxVelOfHipsBeforeRespawn;
    typedef rw::math::vpu::Vector3 TypeOf_PostIKPadding;
    typedef float TypeOf_RestitutionNormal;
    typedef float TypeOf_RestitutionRagdoll;
    typedef float TypeOf_RestitutionRagdollHead;
    typedef bool TypeOf_ShowDriveInfo;
    typedef bool TypeOf_ShowJointInfo;
    typedef bool TypeOf_ShowJoints;
    typedef float TypeOf_SwingDisplacementLimit;
    typedef rw::math::vpu::Vector3 TypeOf_TestAnimOrientOffset;
    typedef rw::math::vpu::Vector3 TypeOf_TestAnimPosOffset;
    typedef bool TypeOf_TruckDisplacementEnable;
    typedef float TypeOf_TruckDisplacementMax;
    typedef float TypeOf_TruckTiltMaxAngle;
    typedef float TypeOf_TruckTiltScalar;
    typedef float TypeOf_TwistDisplacementLimit;
    typedef float TypeOf_WipeoutFeetOffset;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        rw::math::vpu::Vector3 FootOnDeckPadding;
        rw::math::vpu::Vector3 HandGrabDeckDist;
        rw::math::vpu::Vector3 TestAnimOrientOffset;
        rw::math::vpu::Vector3 TestAnimPosOffset;
        rw::math::vpu::Vector3 PostIKPadding;
        rw::math::vpu::Vector3 DisplacementLimit;
        rw::math::vpu::Vector3 IKOnPadding;
        rw::math::vpu::Vector3 IKOffPadding;
        Sk8::PointNegGraphData4 IKOffsetToCompression;
        float FrictionNormal;
        bool TruckDisplacementEnable;
        bool ShowDriveInfo;
        float TruckTiltScalar;
        float RestitutionNormal;
        bool ShowJoints;
        float MassOfSkeleton;
        float FrictionRagdollHead;
        float WipeoutFeetOffset;
        float CollSoftRootStrength;
        bool ShowJointInfo;
        float TruckDisplacementMax;
        float FrictionRagdoll;
        float SwingDisplacementLimit;
        float FeetIKMaxBlendDelta;
        float FeetIKMinHeight;
        float CollisionEffectTime;
        bool EnableCollision;
        float MaxVelOfHipsBeforeRespawn;
        float RestitutionRagdoll;
        float IKStartCompressionThresh;
        float CapsuleLengthScalar;
        float TruckTiltMaxAngle;
        bool FeetIKDisplayBlendValues;
        float TwistDisplacementLimit;
        float FeetIKMaxHeight;
        float RestitutionRagdollHead;
        float IKOffHeight;

        _LayoutStruct();
    };

    // 0x82D8C1C8
    static unsigned __int64 ClassKey()
    {
        return 0x9F862C2EAA016CE5ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AB2D8
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_skeleton");
    }

    static void operator delete(void *, void *);

    // 0x830AB350
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_skeleton");
    }

    // 0x82D8E6D8
    physics_skeleton(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_skeleton(const Attrib::RefSpec &, unsigned int);

    physics_skeleton(const Attrib::Instance &);

    physics_skeleton(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82D8C1C0
    ~physics_skeleton()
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

    const physics_skeleton &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_skeleton &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_skeleton &) const;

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

    // 0x82D8E778
    const float &CapsuleLengthScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CapsuleLengthScalar;
    }

    bool CapsuleLengthScalar(float &) const;

    bool CapsuleLengthScalar(Attrib::TAttrib<float> &) const;

    bool Set_CapsuleLengthScalar(const float &);

    // 0x82D8E788
    const float &CollisionEffectTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CollisionEffectTime;
    }

    bool CollisionEffectTime(float &) const;

    bool CollisionEffectTime(Attrib::TAttrib<float> &) const;

    bool Set_CollisionEffectTime(const float &);

    const float &CollSoftRootStrength() const;

    bool CollSoftRootStrength(float &) const;

    bool CollSoftRootStrength(Attrib::TAttrib<float> &) const;

    bool Set_CollSoftRootStrength(const float &);

    // 0x82D8E798
    const rw::math::vpu::Vector3 &DisplacementLimit() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DisplacementLimit;
    }

    bool DisplacementLimit(rw::math::vpu::Vector3 &) const;

    bool DisplacementLimit(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_DisplacementLimit(const rw::math::vpu::Vector3 &);

    // 0x82D8E7A8
    const bool &EnableCollision() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->EnableCollision;
    }

    bool EnableCollision(bool &) const;

    bool EnableCollision(Attrib::TAttrib<bool> &) const;

    bool Set_EnableCollision(const bool &);

    // 0x82D8E7B8
    const bool &FeetIKDisplayBlendValues() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FeetIKDisplayBlendValues;
    }

    bool FeetIKDisplayBlendValues(bool &) const;

    bool FeetIKDisplayBlendValues(Attrib::TAttrib<bool> &) const;

    bool Set_FeetIKDisplayBlendValues(const bool &);

    // 0x82D8E7C8
    const float &FeetIKMaxBlendDelta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FeetIKMaxBlendDelta;
    }

    bool FeetIKMaxBlendDelta(float &) const;

    bool FeetIKMaxBlendDelta(Attrib::TAttrib<float> &) const;

    bool Set_FeetIKMaxBlendDelta(const float &);

    const float &FeetIKMaxHeight() const;

    bool FeetIKMaxHeight(float &) const;

    bool FeetIKMaxHeight(Attrib::TAttrib<float> &) const;

    bool Set_FeetIKMaxHeight(const float &);

    const float &FeetIKMinHeight() const;

    bool FeetIKMinHeight(float &) const;

    bool FeetIKMinHeight(Attrib::TAttrib<float> &) const;

    bool Set_FeetIKMinHeight(const float &);

    // 0x82D8E7D8
    const rw::math::vpu::Vector3 &FootOnDeckPadding() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FootOnDeckPadding;
    }

    bool FootOnDeckPadding(rw::math::vpu::Vector3 &) const;

    bool FootOnDeckPadding(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_FootOnDeckPadding(const rw::math::vpu::Vector3 &);

    // 0x82D8E7E8
    const float &FrictionNormal() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FrictionNormal;
    }

    bool FrictionNormal(float &) const;

    bool FrictionNormal(Attrib::TAttrib<float> &) const;

    bool Set_FrictionNormal(const float &);

    // 0x82D8E7F8
    const float &FrictionRagdoll() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FrictionRagdoll;
    }

    bool FrictionRagdoll(float &) const;

    bool FrictionRagdoll(Attrib::TAttrib<float> &) const;

    bool Set_FrictionRagdoll(const float &);

    // 0x82D8E808
    const float &FrictionRagdollHead() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FrictionRagdollHead;
    }

    bool FrictionRagdollHead(float &) const;

    bool FrictionRagdollHead(Attrib::TAttrib<float> &) const;

    bool Set_FrictionRagdollHead(const float &);

    // 0x82D8E818
    const rw::math::vpu::Vector3 &HandGrabDeckDist() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->HandGrabDeckDist;
    }

    bool HandGrabDeckDist(rw::math::vpu::Vector3 &) const;

    bool HandGrabDeckDist(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_HandGrabDeckDist(const rw::math::vpu::Vector3 &);

    const float &IKOffHeight() const;

    bool IKOffHeight(float &) const;

    bool IKOffHeight(Attrib::TAttrib<float> &) const;

    bool Set_IKOffHeight(const float &);

    // 0x82D8E828
    const rw::math::vpu::Vector3 &IKOffPadding() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->IKOffPadding;
    }

    bool IKOffPadding(rw::math::vpu::Vector3 &) const;

    bool IKOffPadding(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_IKOffPadding(const rw::math::vpu::Vector3 &);

    // 0x82D8E838
    const Sk8::PointNegGraphData4 &IKOffsetToCompression() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->IKOffsetToCompression;
    }

    bool IKOffsetToCompression(Sk8::PointNegGraphData4 &) const;

    bool IKOffsetToCompression(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_IKOffsetToCompression(const Sk8::PointNegGraphData4 &);

    // 0x82D8E848
    const rw::math::vpu::Vector3 &IKOnPadding() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->IKOnPadding;
    }

    bool IKOnPadding(rw::math::vpu::Vector3 &) const;

    bool IKOnPadding(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_IKOnPadding(const rw::math::vpu::Vector3 &);

    // 0x82D8E858
    const float &IKStartCompressionThresh() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->IKStartCompressionThresh;
    }

    bool IKStartCompressionThresh(float &) const;

    bool IKStartCompressionThresh(Attrib::TAttrib<float> &) const;

    bool Set_IKStartCompressionThresh(const float &);

    // 0x82D8E868
    const float &MassOfSkeleton() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MassOfSkeleton;
    }

    bool MassOfSkeleton(float &) const;

    bool MassOfSkeleton(Attrib::TAttrib<float> &) const;

    bool Set_MassOfSkeleton(const float &);

    // 0x82D8E878
    const float &MaxVelOfHipsBeforeRespawn() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxVelOfHipsBeforeRespawn;
    }

    bool MaxVelOfHipsBeforeRespawn(float &) const;

    bool MaxVelOfHipsBeforeRespawn(Attrib::TAttrib<float> &) const;

    bool Set_MaxVelOfHipsBeforeRespawn(const float &);

    // 0x82D8E888
    const rw::math::vpu::Vector3 &PostIKPadding() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PostIKPadding;
    }

    bool PostIKPadding(rw::math::vpu::Vector3 &) const;

    bool PostIKPadding(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_PostIKPadding(const rw::math::vpu::Vector3 &);

    // 0x82D8E898
    const float &RestitutionNormal() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->RestitutionNormal;
    }

    bool RestitutionNormal(float &) const;

    bool RestitutionNormal(Attrib::TAttrib<float> &) const;

    bool Set_RestitutionNormal(const float &);

    // 0x82D8E8A8
    const float &RestitutionRagdoll() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->RestitutionRagdoll;
    }

    bool RestitutionRagdoll(float &) const;

    bool RestitutionRagdoll(Attrib::TAttrib<float> &) const;

    bool Set_RestitutionRagdoll(const float &);

    // 0x82D8E8B8
    const float &RestitutionRagdollHead() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->RestitutionRagdollHead;
    }

    bool RestitutionRagdollHead(float &) const;

    bool RestitutionRagdollHead(Attrib::TAttrib<float> &) const;

    bool Set_RestitutionRagdollHead(const float &);

    // 0x82D8E8C8
    const bool &ShowDriveInfo() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ShowDriveInfo;
    }

    bool ShowDriveInfo(bool &) const;

    bool ShowDriveInfo(Attrib::TAttrib<bool> &) const;

    bool Set_ShowDriveInfo(const bool &);

    // 0x82D8E8D8
    const bool &ShowJointInfo() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ShowJointInfo;
    }

    bool ShowJointInfo(bool &) const;

    bool ShowJointInfo(Attrib::TAttrib<bool> &) const;

    bool Set_ShowJointInfo(const bool &);

    // 0x82D8E8E8
    const bool &ShowJoints() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ShowJoints;
    }

    bool ShowJoints(bool &) const;

    bool ShowJoints(Attrib::TAttrib<bool> &) const;

    bool Set_ShowJoints(const bool &);

    // 0x82D8E8F8
    const float &SwingDisplacementLimit() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SwingDisplacementLimit;
    }

    bool SwingDisplacementLimit(float &) const;

    bool SwingDisplacementLimit(Attrib::TAttrib<float> &) const;

    bool Set_SwingDisplacementLimit(const float &);

    // 0x82D8E908
    const rw::math::vpu::Vector3 &TestAnimOrientOffset() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TestAnimOrientOffset;
    }

    bool TestAnimOrientOffset(rw::math::vpu::Vector3 &) const;

    bool TestAnimOrientOffset(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_TestAnimOrientOffset(const rw::math::vpu::Vector3 &);

    // 0x82D8E918
    const rw::math::vpu::Vector3 &TestAnimPosOffset() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TestAnimPosOffset;
    }

    bool TestAnimPosOffset(rw::math::vpu::Vector3 &) const;

    bool TestAnimPosOffset(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_TestAnimPosOffset(const rw::math::vpu::Vector3 &);

    // 0x82D8E928
    const bool &TruckDisplacementEnable() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TruckDisplacementEnable;
    }

    bool TruckDisplacementEnable(bool &) const;

    bool TruckDisplacementEnable(Attrib::TAttrib<bool> &) const;

    bool Set_TruckDisplacementEnable(const bool &);

    // 0x82D8E938
    const float &TruckDisplacementMax() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TruckDisplacementMax;
    }

    bool TruckDisplacementMax(float &) const;

    bool TruckDisplacementMax(Attrib::TAttrib<float> &) const;

    bool Set_TruckDisplacementMax(const float &);

    // 0x82D8E948
    const float &TruckTiltMaxAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TruckTiltMaxAngle;
    }

    bool TruckTiltMaxAngle(float &) const;

    bool TruckTiltMaxAngle(Attrib::TAttrib<float> &) const;

    bool Set_TruckTiltMaxAngle(const float &);

    // 0x82D8E958
    const float &TruckTiltScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TruckTiltScalar;
    }

    bool TruckTiltScalar(float &) const;

    bool TruckTiltScalar(Attrib::TAttrib<float> &) const;

    bool Set_TruckTiltScalar(const float &);

    // 0x82D8E968
    const float &TwistDisplacementLimit() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TwistDisplacementLimit;
    }

    bool TwistDisplacementLimit(float &) const;

    bool TwistDisplacementLimit(Attrib::TAttrib<float> &) const;

    bool Set_TwistDisplacementLimit(const float &);

    // 0x82D8E978
    const float &WipeoutFeetOffset() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WipeoutFeetOffset;
    }

    bool WipeoutFeetOffset(float &) const;

    bool WipeoutFeetOffset(Attrib::TAttrib<float> &) const;

    bool Set_WipeoutFeetOffset(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_skeleton &ConvertFromInstance(const Attrib::Instance &);

    static physics_skeleton &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SKELETON_H

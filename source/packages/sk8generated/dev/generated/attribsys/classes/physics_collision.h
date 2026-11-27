// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_collision: generated accessors for the "physics_collision" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_COLLISION_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_COLLISION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "rw/math/vpu/vector3.h"
#include "util/pointgraph.h"

namespace Attrib {
namespace Gen {

/// Tuning of the skater's body collisions: the collision force and torque scalars and fade-offs,
/// the torque-versus-angle graph, the face and groin collision spheres, the forces that bruise,
/// sprain or break a bone, ground plane limits and the bail score scaling; held by
/// Sk8::GlobalAttributeCollection (physics_collision_default).
class physics_collision : private Attrib::Instance
{
    typedef float TypeOf_AISkeletonScalar;
    typedef float TypeOf_CollisionForceFadeoff;
    typedef float TypeOf_CollisionForceScalar;
    typedef float TypeOf_CollisionTorqueFadeoff;
    typedef float TypeOf_CollisionTorqueMaxTime;
    typedef Sk8::PointNegGraphData8 TypeOf_CollisionTorqueVsAngle;
    typedef rw::math::vpu::Vector3 TypeOf_FaceLocalOffset;
    typedef float TypeOf_FaceRadius;
    typedef float TypeOf_ForceScalar;
    typedef float TypeOf_ForceToBreakBone;
    typedef float TypeOf_ForceToBruise;
    typedef float TypeOf_ForceToSprain;
    typedef float TypeOf_ForceYOffset;
    typedef rw::math::vpu::Vector3 TypeOf_GroinLocalOffset;
    typedef float TypeOf_GroinRadius;
    typedef float TypeOf_GroundPlaneMaxAngle;
    typedef float TypeOf_GroundPlaneMaxDist;
    typedef float TypeOf_MaxVelDelta;
    typedef float TypeOf_ScoreMax;
    typedef float TypeOf_ScoreScalarContact;
    typedef float TypeOf_ScoreScalarSlide;
    typedef float TypeOf_SkaterSkeletonScalar;
    typedef float TypeOf_TargetDisplacementVel;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        rw::math::vpu::Vector3 GroinLocalOffset;
        rw::math::vpu::Vector3 FaceLocalOffset;
        Sk8::PointNegGraphData8 CollisionTorqueVsAngle;
        float GroundPlaneMaxDist;
        float ScoreScalarContact;
        float ForceScalar;
        float TargetDisplacementVel;
        float ForceToBreakBone;
        float ScoreMax;
        float ScoreScalarSlide;
        float CollisionForceFadeoff;
        float CollisionForceScalar;
        float ForceToBruise;
        float MaxVelDelta;
        float CollisionTorqueFadeoff;
        float ForceYOffset;
        float AISkeletonScalar;
        float SkaterSkeletonScalar;
        float GroundPlaneMaxAngle;
        float ForceToSprain;
        float FaceRadius;
        float CollisionTorqueMaxTime;
        float GroinRadius;

        _LayoutStruct();
    };

    // 0x830A2560
    static unsigned __int64 ClassKey()
    {
        return 0x7379C4467AA75DF9ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AD468
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_collision");
    }

    static void operator delete(void *, void *);

    // 0x830AD4E0
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_collision");
    }

    // 0x830AD560
    physics_collision(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_collision(const Attrib::RefSpec &, unsigned int);

    physics_collision(const Attrib::Instance &);

    physics_collision(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2558
    ~physics_collision()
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

    const physics_collision &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_collision &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_collision &) const;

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

    // 0x82D8F220
    const float &AISkeletonScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AISkeletonScalar;
    }

    bool AISkeletonScalar(float &) const;

    bool AISkeletonScalar(Attrib::TAttrib<float> &) const;

    bool Set_AISkeletonScalar(const float &);

    const float &CollisionForceFadeoff() const;

    bool CollisionForceFadeoff(float &) const;

    bool CollisionForceFadeoff(Attrib::TAttrib<float> &) const;

    bool Set_CollisionForceFadeoff(const float &);

    // 0x82D71D88
    const float &CollisionForceScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CollisionForceScalar;
    }

    bool CollisionForceScalar(float &) const;

    bool CollisionForceScalar(Attrib::TAttrib<float> &) const;

    bool Set_CollisionForceScalar(const float &);

    // 0x82DC0C28
    const float &CollisionTorqueFadeoff() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CollisionTorqueFadeoff;
    }

    bool CollisionTorqueFadeoff(float &) const;

    bool CollisionTorqueFadeoff(Attrib::TAttrib<float> &) const;

    bool Set_CollisionTorqueFadeoff(const float &);

    // 0x82DC0C38
    const float &CollisionTorqueMaxTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CollisionTorqueMaxTime;
    }

    bool CollisionTorqueMaxTime(float &) const;

    bool CollisionTorqueMaxTime(Attrib::TAttrib<float> &) const;

    bool Set_CollisionTorqueMaxTime(const float &);

    // 0x82D71D98
    const Sk8::PointNegGraphData8 &CollisionTorqueVsAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CollisionTorqueVsAngle;
    }

    bool CollisionTorqueVsAngle(Sk8::PointNegGraphData8 &) const;

    bool CollisionTorqueVsAngle(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_CollisionTorqueVsAngle(const Sk8::PointNegGraphData8 &);

    // 0x82D8F230
    const rw::math::vpu::Vector3 &FaceLocalOffset() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FaceLocalOffset;
    }

    bool FaceLocalOffset(rw::math::vpu::Vector3 &) const;

    bool FaceLocalOffset(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_FaceLocalOffset(const rw::math::vpu::Vector3 &);

    // 0x82D8F240
    const float &FaceRadius() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FaceRadius;
    }

    bool FaceRadius(float &) const;

    bool FaceRadius(Attrib::TAttrib<float> &) const;

    bool Set_FaceRadius(const float &);

    // 0x82D8F250
    const float &ForceScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ForceScalar;
    }

    bool ForceScalar(float &) const;

    bool ForceScalar(Attrib::TAttrib<float> &) const;

    bool Set_ForceScalar(const float &);

    // 0x82D8F260
    const float &ForceToBreakBone() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ForceToBreakBone;
    }

    bool ForceToBreakBone(float &) const;

    bool ForceToBreakBone(Attrib::TAttrib<float> &) const;

    bool Set_ForceToBreakBone(const float &);

    // 0x82D8F270
    const float &ForceToBruise() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ForceToBruise;
    }

    bool ForceToBruise(float &) const;

    bool ForceToBruise(Attrib::TAttrib<float> &) const;

    bool Set_ForceToBruise(const float &);

    // 0x82D8F280
    const float &ForceToSprain() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ForceToSprain;
    }

    bool ForceToSprain(float &) const;

    bool ForceToSprain(Attrib::TAttrib<float> &) const;

    bool Set_ForceToSprain(const float &);

    // 0x82D71DA8
    const float &ForceYOffset() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ForceYOffset;
    }

    bool ForceYOffset(float &) const;

    bool ForceYOffset(Attrib::TAttrib<float> &) const;

    bool Set_ForceYOffset(const float &);

    // 0x82D8F290
    const rw::math::vpu::Vector3 &GroinLocalOffset() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GroinLocalOffset;
    }

    bool GroinLocalOffset(rw::math::vpu::Vector3 &) const;

    bool GroinLocalOffset(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_GroinLocalOffset(const rw::math::vpu::Vector3 &);

    // 0x82D8F2A0
    const float &GroinRadius() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GroinRadius;
    }

    bool GroinRadius(float &) const;

    bool GroinRadius(Attrib::TAttrib<float> &) const;

    bool Set_GroinRadius(const float &);

    // 0x82D8F2B0
    const float &GroundPlaneMaxAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GroundPlaneMaxAngle;
    }

    bool GroundPlaneMaxAngle(float &) const;

    bool GroundPlaneMaxAngle(Attrib::TAttrib<float> &) const;

    bool Set_GroundPlaneMaxAngle(const float &);

    // 0x82D8F2C0
    const float &GroundPlaneMaxDist() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GroundPlaneMaxDist;
    }

    bool GroundPlaneMaxDist(float &) const;

    bool GroundPlaneMaxDist(Attrib::TAttrib<float> &) const;

    bool Set_GroundPlaneMaxDist(const float &);

    // 0x82D71DB8
    const float &MaxVelDelta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxVelDelta;
    }

    bool MaxVelDelta(float &) const;

    bool MaxVelDelta(Attrib::TAttrib<float> &) const;

    bool Set_MaxVelDelta(const float &);

    // 0x82D8F2D0
    const float &ScoreMax() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ScoreMax;
    }

    bool ScoreMax(float &) const;

    bool ScoreMax(Attrib::TAttrib<float> &) const;

    bool Set_ScoreMax(const float &);

    // 0x82D8F2E0
    const float &ScoreScalarContact() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ScoreScalarContact;
    }

    bool ScoreScalarContact(float &) const;

    bool ScoreScalarContact(Attrib::TAttrib<float> &) const;

    bool Set_ScoreScalarContact(const float &);

    // 0x82D8F2F0
    const float &ScoreScalarSlide() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ScoreScalarSlide;
    }

    bool ScoreScalarSlide(float &) const;

    bool ScoreScalarSlide(Attrib::TAttrib<float> &) const;

    bool Set_ScoreScalarSlide(const float &);

    // 0x82D8F300
    const float &SkaterSkeletonScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SkaterSkeletonScalar;
    }

    bool SkaterSkeletonScalar(float &) const;

    bool SkaterSkeletonScalar(Attrib::TAttrib<float> &) const;

    bool Set_SkaterSkeletonScalar(const float &);

    // 0x82D71DC8
    const float &TargetDisplacementVel() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TargetDisplacementVel;
    }

    bool TargetDisplacementVel(float &) const;

    bool TargetDisplacementVel(Attrib::TAttrib<float> &) const;

    bool Set_TargetDisplacementVel(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_collision &ConvertFromInstance(const Attrib::Instance &);

    static physics_collision &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_COLLISION_H

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics: generated accessors for the "physics" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "rw/math/vpu/vector3.h"
#include "render/debugobjects.h"
namespace Attrib {
namespace Gen {

/// Global tuning of the physics world: gravity, the skateboard start position, simulation padding,
/// solver iterations and update frequency, freezing energy, look-ahead limits, floor friction and
/// restitution, a mass factor and a debug draw switch; read by Sk8::Physics::World,
/// Sk8::Physics::Island, Sk8::Physics::SkeletonState, Sk8::GlobalAttributeCollection and
/// Sk8::Debug::TracerManager.
class physics : private Attrib::Instance
{
    typedef float TypeOf_FloorRestitution;
    typedef float TypeOf_FloorStaticFriction;
    typedef float TypeOf_FreezingEnergy;
    typedef float TypeOf_MassFactor;
    typedef float TypeOf_MaxAngDispPerLookAhead;
    typedef int TypeOf_MaxLookAheadIterations;
    typedef bool TypeOf_PhysicsDebugDraw;
    typedef unsigned int TypeOf_PhysicsUpdateFrequency;
    typedef int TypeOf_RWMaxIterations;
    typedef float TypeOf_SimulationPadding;
    typedef rw::math::vpu::Vector3 TypeOf_SkateboardStartPos;
    typedef float TypeOf_TriangleEdgeCullingTolerance;
    typedef rw::math::vpu::Vector3 TypeOf_WorldGravity;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        rw::math::vpu::Vector3 WorldGravity;
        rw::math::vpu::Vector3 SkateboardStartPos;
        float SimulationPadding;
        bool PhysicsDebugDraw;
        float TriangleEdgeCullingTolerance;
        float FreezingEnergy;
        unsigned int PhysicsUpdateFrequency;
        float MaxAngDispPerLookAhead;
        int RWMaxIterations;
        float FloorStaticFriction;
        float MassFactor;
        int MaxLookAheadIterations;
        float FloorRestitution;

        _LayoutStruct();
    };

    // 0x82A19788
    static unsigned __int64 ClassKey()
    {
        return 0x04293D0F2ADCFBB4ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830A9710
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics");
    }

    static void operator delete(void *, void *);

    // 0x830A9788
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics");
    }

    // 0x82A1F5E0
    physics(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics(const Attrib::RefSpec &, unsigned int);

    physics(const Attrib::Instance &);

    physics(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82A19780
    ~physics()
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

    const physics &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics &) const;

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

    const float &FloorRestitution() const;

    bool FloorRestitution(float &) const;

    bool FloorRestitution(Attrib::TAttrib<float> &) const;

    bool Set_FloorRestitution(const float &);

    const float &FloorStaticFriction() const;

    bool FloorStaticFriction(float &) const;

    bool FloorStaticFriction(Attrib::TAttrib<float> &) const;

    bool Set_FloorStaticFriction(const float &);

    // 0x82D10F90
    const float &FreezingEnergy() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FreezingEnergy;
    }

    bool FreezingEnergy(float &) const;

    bool FreezingEnergy(Attrib::TAttrib<float> &) const;

    bool Set_FreezingEnergy(const float &);

    const float &MassFactor() const;

    bool MassFactor(float &) const;

    bool MassFactor(Attrib::TAttrib<float> &) const;

    bool Set_MassFactor(const float &);

    const float &MaxAngDispPerLookAhead() const;

    bool MaxAngDispPerLookAhead(float &) const;

    bool MaxAngDispPerLookAhead(Attrib::TAttrib<float> &) const;

    bool Set_MaxAngDispPerLookAhead(const float &);

    // 0x82D10FA0
    const int &MaxLookAheadIterations() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxLookAheadIterations;
    }

    bool MaxLookAheadIterations(int &) const;

    bool MaxLookAheadIterations(Attrib::TAttrib<int> &) const;

    bool Set_MaxLookAheadIterations(const int &);

    const bool &PhysicsDebugDraw() const;

    bool PhysicsDebugDraw(bool &) const;

    bool PhysicsDebugDraw(Attrib::TAttrib<bool> &) const;

    bool Set_PhysicsDebugDraw(const bool &);

    // 0x82D10FB0
    const unsigned int &PhysicsUpdateFrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PhysicsUpdateFrequency;
    }

    bool PhysicsUpdateFrequency(unsigned int &) const;

    bool PhysicsUpdateFrequency(Attrib::TAttrib<unsigned int> &) const;

    bool Set_PhysicsUpdateFrequency(const unsigned int &);

    // 0x82D10FC0
    const int &RWMaxIterations() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->RWMaxIterations;
    }

    bool RWMaxIterations(int &) const;

    bool RWMaxIterations(Attrib::TAttrib<int> &) const;

    bool Set_RWMaxIterations(const int &);

    // 0x82D10FD0
    const float &SimulationPadding() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SimulationPadding;
    }

    bool SimulationPadding(float &) const;

    bool SimulationPadding(Attrib::TAttrib<float> &) const;

    bool Set_SimulationPadding(const float &);

    const rw::math::vpu::Vector3 &SkateboardStartPos() const;

    bool SkateboardStartPos(rw::math::vpu::Vector3 &) const;

    bool SkateboardStartPos(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_SkateboardStartPos(const rw::math::vpu::Vector3 &);

    // 0x82D10FE0
    const float &TriangleEdgeCullingTolerance() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TriangleEdgeCullingTolerance;
    }

    bool TriangleEdgeCullingTolerance(float &) const;

    bool TriangleEdgeCullingTolerance(Attrib::TAttrib<float> &) const;

    bool Set_TriangleEdgeCullingTolerance(const float &);

    // 0x82A1F680
    const rw::math::vpu::Vector3 &WorldGravity() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WorldGravity;
    }

    bool WorldGravity(rw::math::vpu::Vector3 &) const;

    bool WorldGravity(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_WorldGravity(const rw::math::vpu::Vector3 &);

private:
    static unsigned int GetLayoutSize();

    static const physics &ConvertFromInstance(const Attrib::Instance &);

    static physics &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_H

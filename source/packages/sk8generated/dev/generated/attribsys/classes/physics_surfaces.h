// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_surfaces: generated accessors for the "physics_surfaces" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SURFACES_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SURFACES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"
#include "sk8extern/challenge/score/scorereflecttypes.h"
#include "physics/phystuneincludes.h"
namespace Attrib {
namespace Gen {

/// Physics of one riding surface: wheel static and dynamic friction, the friction-versus-speed
/// graph and maximum speed change, braking and side friction scalars, the straighten-out force and
/// the power slide settings (force graphs, maximum force and speed, yaw strength and damping); read
/// by the Sk8::Physics::SurfacePhysics constructor.
class physics_surfaces : private Attrib::Instance
{
    typedef float TypeOf_BrakingScalar;
    typedef float TypeOf_Friction_MaxSpeedChange;
    typedef Sk8::PointNegGraphData8 TypeOf_FrictionVsSpeedNew;
    typedef Sk8::PointGraphData8 TypeOf_Powerslide_ForceVsSpeed;
    typedef float TypeOf_Powerslide_MaxForce;
    typedef float TypeOf_Powerslide_MaxSpeed;
    typedef Sk8::PointNegGraphData8 TypeOf_Powerslide_SpeedToForce;
    typedef float TypeOf_Powerslide_YawDamping;
    typedef float TypeOf_Powerslide_YawStrength;
    typedef float TypeOf_SideFriction_Scalar;
    typedef float TypeOf_StraightenOut_ForceTime;
    typedef float TypeOf_StraightenOut_Scalar;
    typedef float TypeOf_WheelDynamicFriction;
    typedef float TypeOf_WheelStaticFriction;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointNegGraphData8 Powerslide_SpeedToForce;
        Sk8::PointNegGraphData8 FrictionVsSpeedNew;
        Sk8::PointGraphData8 Powerslide_ForceVsSpeed;
        float WheelStaticFriction;
        float BrakingScalar;
        float SideFriction_Scalar;
        float Powerslide_YawStrength;
        float Powerslide_MaxSpeed;
        float WheelDynamicFriction;
        float Powerslide_YawDamping;
        float Friction_MaxSpeedChange;
        float StraightenOut_Scalar;
        float Powerslide_MaxForce;
        float StraightenOut_ForceTime;
    };

    // 0x82DCFBA8
    static unsigned __int64 ClassKey()
    {
        return 0xF59FE715B7AE3426ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82DD2880
    physics_surfaces(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_surfaces(const Attrib::RefSpec &, unsigned int);

    physics_surfaces(const Attrib::Instance &);

    physics_surfaces(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82DCFBA0
    ~physics_surfaces()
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

    const physics_surfaces &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_surfaces &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_surfaces &) const;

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

    // 0x82D71FF0
    const float &BrakingScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->BrakingScalar;
    }

    bool BrakingScalar(float &) const;

    bool BrakingScalar(Attrib::TAttrib<float> &) const;

    bool Set_BrakingScalar(const float &);

    // 0x82D72000
    const float &Friction_MaxSpeedChange() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Friction_MaxSpeedChange;
    }

    bool Friction_MaxSpeedChange(float &) const;

    bool Friction_MaxSpeedChange(Attrib::TAttrib<float> &) const;

    bool Set_Friction_MaxSpeedChange(const float &);

    // 0x82D72010
    const Sk8::PointNegGraphData8 &FrictionVsSpeedNew() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FrictionVsSpeedNew;
    }

    bool FrictionVsSpeedNew(Sk8::PointNegGraphData8 &) const;

    bool FrictionVsSpeedNew(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_FrictionVsSpeedNew(const Sk8::PointNegGraphData8 &);

    const Sk8::PointGraphData8 &Powerslide_ForceVsSpeed() const;

    bool Powerslide_ForceVsSpeed(Sk8::PointGraphData8 &) const;

    bool Powerslide_ForceVsSpeed(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_Powerslide_ForceVsSpeed(const Sk8::PointGraphData8 &);

    const float &Powerslide_MaxForce() const;

    bool Powerslide_MaxForce(float &) const;

    bool Powerslide_MaxForce(Attrib::TAttrib<float> &) const;

    bool Set_Powerslide_MaxForce(const float &);

    const float &Powerslide_MaxSpeed() const;

    bool Powerslide_MaxSpeed(float &) const;

    bool Powerslide_MaxSpeed(Attrib::TAttrib<float> &) const;

    bool Set_Powerslide_MaxSpeed(const float &);

    // 0x82D72020
    const Sk8::PointNegGraphData8 &Powerslide_SpeedToForce() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Powerslide_SpeedToForce;
    }

    bool Powerslide_SpeedToForce(Sk8::PointNegGraphData8 &) const;

    bool Powerslide_SpeedToForce(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_Powerslide_SpeedToForce(const Sk8::PointNegGraphData8 &);

    // 0x82DC0EF0
    const float &Powerslide_YawDamping() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Powerslide_YawDamping;
    }

    bool Powerslide_YawDamping(float &) const;

    bool Powerslide_YawDamping(Attrib::TAttrib<float> &) const;

    bool Set_Powerslide_YawDamping(const float &);

    // 0x82DC0F00
    const float &Powerslide_YawStrength() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Powerslide_YawStrength;
    }

    bool Powerslide_YawStrength(float &) const;

    bool Powerslide_YawStrength(Attrib::TAttrib<float> &) const;

    bool Set_Powerslide_YawStrength(const float &);

    // 0x82D72030
    const float &SideFriction_Scalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SideFriction_Scalar;
    }

    bool SideFriction_Scalar(float &) const;

    bool SideFriction_Scalar(Attrib::TAttrib<float> &) const;

    bool Set_SideFriction_Scalar(const float &);

    // 0x82D72040
    const float &StraightenOut_ForceTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->StraightenOut_ForceTime;
    }

    bool StraightenOut_ForceTime(float &) const;

    bool StraightenOut_ForceTime(Attrib::TAttrib<float> &) const;

    bool Set_StraightenOut_ForceTime(const float &);

    // 0x82D72050
    const float &StraightenOut_Scalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->StraightenOut_Scalar;
    }

    bool StraightenOut_Scalar(float &) const;

    bool StraightenOut_Scalar(Attrib::TAttrib<float> &) const;

    bool Set_StraightenOut_Scalar(const float &);

    // 0x82DD2920
    const float &WheelDynamicFriction() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WheelDynamicFriction;
    }

    bool WheelDynamicFriction(float &) const;

    bool WheelDynamicFriction(Attrib::TAttrib<float> &) const;

    bool Set_WheelDynamicFriction(const float &);

    // 0x82DD2930
    const float &WheelStaticFriction() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WheelStaticFriction;
    }

    bool WheelStaticFriction(float &) const;

    bool WheelStaticFriction(Attrib::TAttrib<float> &) const;

    bool Set_WheelStaticFriction(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_surfaces &ConvertFromInstance(const Attrib::Instance &);

    static physics_surfaces &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SURFACES_H

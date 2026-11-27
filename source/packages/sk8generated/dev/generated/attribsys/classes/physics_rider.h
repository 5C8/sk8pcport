// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_rider: generated accessors for the "physics_rider" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_RIDER_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_RIDER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Dimensions and physics of the rider's ragdoll body parts: lengths, widths, radii and masses of
/// the hips, thighs, shins and feet, joint swing, twist and knee ranges, and friction and
/// restitution. The PDB records the class, but no function or data symbol of the binary refers to
/// it: every member is only declared.
class physics_rider : private Attrib::Instance
{
    typedef float TypeOf_AnkleSwingRange;
    typedef float TypeOf_FootFrictionDynamic;
    typedef float TypeOf_FootFrictionStatic;
    typedef float TypeOf_FootHeight;
    typedef float TypeOf_FootLength;
    typedef float TypeOf_FootMass;
    typedef float TypeOf_FootRestitution;
    typedef float TypeOf_FootStartDist;
    typedef float TypeOf_FootWidth;
    typedef float TypeOf_HipsMass;
    typedef float TypeOf_HipsRadius;
    typedef float TypeOf_HipsSwingRange;
    typedef float TypeOf_HipsTwistRange;
    typedef float TypeOf_HipsWidth;
    typedef float TypeOf_KneeRange;
    typedef float TypeOf_RiderFriction;
    typedef float TypeOf_RiderRestitution;
    typedef float TypeOf_ShinLength;
    typedef float TypeOf_ShinMass;
    typedef float TypeOf_ShinRadius;
    typedef float TypeOf_ThighLength;
    typedef float TypeOf_ThighMass;
    typedef float TypeOf_ThighRadius;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float FootHeight;
        float HipsSwingRange;
        float ShinLength;
        float HipsMass;
        float HipsTwistRange;
        float FootFrictionStatic;
        float ThighLength;
        float FootStartDist;
        float RiderRestitution;
        float KneeRange;
        float HipsRadius;
        float ShinRadius;
        float ThighRadius;
        float ShinMass;
        float AnkleSwingRange;
        float FootWidth;
        float RiderFriction;
        float FootMass;
        float FootLength;
        float FootRestitution;
        float FootFrictionDynamic;
        float ThighMass;
        float HipsWidth;
    };

    static unsigned __int64 ClassKey();

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    physics_rider(unsigned __int64, unsigned int);

    physics_rider(const Attrib::RefSpec &, unsigned int);

    physics_rider(const Attrib::Instance &);

    physics_rider(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    ~physics_rider();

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

    const physics_rider &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_rider &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_rider &) const;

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

    const float &AnkleSwingRange() const;

    bool AnkleSwingRange(float &) const;

    bool AnkleSwingRange(Attrib::TAttrib<float> &) const;

    bool Set_AnkleSwingRange(const float &);

    const float &FootFrictionDynamic() const;

    bool FootFrictionDynamic(float &) const;

    bool FootFrictionDynamic(Attrib::TAttrib<float> &) const;

    bool Set_FootFrictionDynamic(const float &);

    const float &FootFrictionStatic() const;

    bool FootFrictionStatic(float &) const;

    bool FootFrictionStatic(Attrib::TAttrib<float> &) const;

    bool Set_FootFrictionStatic(const float &);

    const float &FootHeight() const;

    bool FootHeight(float &) const;

    bool FootHeight(Attrib::TAttrib<float> &) const;

    bool Set_FootHeight(const float &);

    const float &FootLength() const;

    bool FootLength(float &) const;

    bool FootLength(Attrib::TAttrib<float> &) const;

    bool Set_FootLength(const float &);

    const float &FootMass() const;

    bool FootMass(float &) const;

    bool FootMass(Attrib::TAttrib<float> &) const;

    bool Set_FootMass(const float &);

    const float &FootRestitution() const;

    bool FootRestitution(float &) const;

    bool FootRestitution(Attrib::TAttrib<float> &) const;

    bool Set_FootRestitution(const float &);

    const float &FootStartDist() const;

    bool FootStartDist(float &) const;

    bool FootStartDist(Attrib::TAttrib<float> &) const;

    bool Set_FootStartDist(const float &);

    const float &FootWidth() const;

    bool FootWidth(float &) const;

    bool FootWidth(Attrib::TAttrib<float> &) const;

    bool Set_FootWidth(const float &);

    const float &HipsMass() const;

    bool HipsMass(float &) const;

    bool HipsMass(Attrib::TAttrib<float> &) const;

    bool Set_HipsMass(const float &);

    const float &HipsRadius() const;

    bool HipsRadius(float &) const;

    bool HipsRadius(Attrib::TAttrib<float> &) const;

    bool Set_HipsRadius(const float &);

    const float &HipsSwingRange() const;

    bool HipsSwingRange(float &) const;

    bool HipsSwingRange(Attrib::TAttrib<float> &) const;

    bool Set_HipsSwingRange(const float &);

    const float &HipsTwistRange() const;

    bool HipsTwistRange(float &) const;

    bool HipsTwistRange(Attrib::TAttrib<float> &) const;

    bool Set_HipsTwistRange(const float &);

    const float &HipsWidth() const;

    bool HipsWidth(float &) const;

    bool HipsWidth(Attrib::TAttrib<float> &) const;

    bool Set_HipsWidth(const float &);

    const float &KneeRange() const;

    bool KneeRange(float &) const;

    bool KneeRange(Attrib::TAttrib<float> &) const;

    bool Set_KneeRange(const float &);

    const float &RiderFriction() const;

    bool RiderFriction(float &) const;

    bool RiderFriction(Attrib::TAttrib<float> &) const;

    bool Set_RiderFriction(const float &);

    const float &RiderRestitution() const;

    bool RiderRestitution(float &) const;

    bool RiderRestitution(Attrib::TAttrib<float> &) const;

    bool Set_RiderRestitution(const float &);

    const float &ShinLength() const;

    bool ShinLength(float &) const;

    bool ShinLength(Attrib::TAttrib<float> &) const;

    bool Set_ShinLength(const float &);

    const float &ShinMass() const;

    bool ShinMass(float &) const;

    bool ShinMass(Attrib::TAttrib<float> &) const;

    bool Set_ShinMass(const float &);

    const float &ShinRadius() const;

    bool ShinRadius(float &) const;

    bool ShinRadius(Attrib::TAttrib<float> &) const;

    bool Set_ShinRadius(const float &);

    const float &ThighLength() const;

    bool ThighLength(float &) const;

    bool ThighLength(Attrib::TAttrib<float> &) const;

    bool Set_ThighLength(const float &);

    const float &ThighMass() const;

    bool ThighMass(float &) const;

    bool ThighMass(Attrib::TAttrib<float> &) const;

    bool Set_ThighMass(const float &);

    const float &ThighRadius() const;

    bool ThighRadius(float &) const;

    bool ThighRadius(Attrib::TAttrib<float> &) const;

    bool Set_ThighRadius(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_rider &ConvertFromInstance(const Attrib::Instance &);

    static physics_rider &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_RIDER_H

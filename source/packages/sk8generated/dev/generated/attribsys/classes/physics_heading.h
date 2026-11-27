// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_heading: generated accessors for the "physics_heading" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_HEADING_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_HEADING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"
#include "generated/attribsys/classes/physics_airstates_hash.h"
namespace Attrib {
namespace Gen {

/// Physics tuning of the skater's heading on the ground: heading adjustment (factor, maximum speed,
/// against slope and speed), side friction, straightening out (maximum turn input, force) and turn
/// torque (scalar, against negative angular velocity, slope and speed); held by
/// Sk8::GlobalAttributeCollection (physics_heading_default); all its attributes are layout
/// attributes.
class physics_heading : private Attrib::Instance
{
    typedef float TypeOf_HeadingAdjustFactor;
    typedef float TypeOf_HeadingAdjustMaxSpeed;
    typedef Sk8::PointGraphData8 TypeOf_HeadingAdjustVsSlope;
    typedef Sk8::PointGraphData8 TypeOf_HeadingAdjustVsSpeed;
    typedef Sk8::PointGraphData16 TypeOf_SideFrictionFactor;
    typedef float TypeOf_StraightenMaxTurnInput;
    typedef Sk8::PointGraphData16 TypeOf_StraightenOutForce;
    typedef float TypeOf_TurnTorqueScalar;
    typedef Sk8::PointNegGraphData8 TypeOf_TurnTorqueVsNegAngVel;
    typedef Sk8::PointGraphData8 TypeOf_TurnTorqueVsSlope;
    typedef Sk8::PointGraphData8 TypeOf_TurnTorqueVsSpeed;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointGraphData16 StraightenOutForce;
        Sk8::PointGraphData16 SideFrictionFactor;
        Sk8::PointNegGraphData8 TurnTorqueVsNegAngVel;
        Sk8::PointGraphData8 HeadingAdjustVsSpeed;
        Sk8::PointGraphData8 HeadingAdjustVsSlope;
        Sk8::PointGraphData8 TurnTorqueVsSlope;
        Sk8::PointGraphData8 TurnTorqueVsSpeed;
        float TurnTorqueScalar;
        float StraightenMaxTurnInput;
        float HeadingAdjustFactor;
        float HeadingAdjustMaxSpeed;
    };

    // 0x830A2380
    static unsigned __int64 ClassKey()
    {
        return 0x3A2A8B50453622BBull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AB700
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_heading");
    }

    static void operator delete(void *, void *);

    // 0x830AB778
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_heading");
    }

    // 0x830AB7F8
    physics_heading(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_heading(const Attrib::RefSpec &, unsigned int);

    physics_heading(const Attrib::Instance &);

    physics_heading(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2378
    ~physics_heading()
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

    const physics_heading &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_heading &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_heading &) const;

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

    // 0x82D71D08
    const float &HeadingAdjustFactor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->HeadingAdjustFactor;
    }

    bool HeadingAdjustFactor(float &) const;

    bool HeadingAdjustFactor(Attrib::TAttrib<float> &) const;

    bool Set_HeadingAdjustFactor(const float &);

    // 0x82D0C7B0
    const float &HeadingAdjustMaxSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->HeadingAdjustMaxSpeed;
    }

    bool HeadingAdjustMaxSpeed(float &) const;

    bool HeadingAdjustMaxSpeed(Attrib::TAttrib<float> &) const;

    bool Set_HeadingAdjustMaxSpeed(const float &);

    // 0x82D71D18
    const Sk8::PointGraphData8 &HeadingAdjustVsSlope() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->HeadingAdjustVsSlope;
    }

    bool HeadingAdjustVsSlope(Sk8::PointGraphData8 &) const;

    bool HeadingAdjustVsSlope(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_HeadingAdjustVsSlope(const Sk8::PointGraphData8 &);

    // 0x82D71D28
    const Sk8::PointGraphData8 &HeadingAdjustVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->HeadingAdjustVsSpeed;
    }

    bool HeadingAdjustVsSpeed(Sk8::PointGraphData8 &) const;

    bool HeadingAdjustVsSpeed(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_HeadingAdjustVsSpeed(const Sk8::PointGraphData8 &);

    // 0x82D71D38
    const Sk8::PointGraphData16 &SideFrictionFactor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SideFrictionFactor;
    }

    bool SideFrictionFactor(Sk8::PointGraphData16 &) const;

    bool SideFrictionFactor(Attrib::TAttrib<Sk8::PointGraphData16> &) const;

    bool Set_SideFrictionFactor(const Sk8::PointGraphData16 &);

    // 0x82D71D48
    const float &StraightenMaxTurnInput() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->StraightenMaxTurnInput;
    }

    bool StraightenMaxTurnInput(float &) const;

    bool StraightenMaxTurnInput(Attrib::TAttrib<float> &) const;

    bool Set_StraightenMaxTurnInput(const float &);

    // 0x82D71D58
    const Sk8::PointGraphData16 &StraightenOutForce() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->StraightenOutForce;
    }

    bool StraightenOutForce(Sk8::PointGraphData16 &) const;

    bool StraightenOutForce(Attrib::TAttrib<Sk8::PointGraphData16> &) const;

    bool Set_StraightenOutForce(const Sk8::PointGraphData16 &);

    // 0x82D71D68
    const float &TurnTorqueScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TurnTorqueScalar;
    }

    bool TurnTorqueScalar(float &) const;

    bool TurnTorqueScalar(Attrib::TAttrib<float> &) const;

    bool Set_TurnTorqueScalar(const float &);

    // 0x82D71D78
    const Sk8::PointNegGraphData8 &TurnTorqueVsNegAngVel() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TurnTorqueVsNegAngVel;
    }

    bool TurnTorqueVsNegAngVel(Sk8::PointNegGraphData8 &) const;

    bool TurnTorqueVsNegAngVel(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_TurnTorqueVsNegAngVel(const Sk8::PointNegGraphData8 &);

    // 0x82D0C7C0
    const Sk8::PointGraphData8 &TurnTorqueVsSlope() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TurnTorqueVsSlope;
    }

    bool TurnTorqueVsSlope(Sk8::PointGraphData8 &) const;

    bool TurnTorqueVsSlope(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_TurnTorqueVsSlope(const Sk8::PointGraphData8 &);

    // 0x82D0C7D0
    const Sk8::PointGraphData8 &TurnTorqueVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TurnTorqueVsSpeed;
    }

    bool TurnTorqueVsSpeed(Sk8::PointGraphData8 &) const;

    bool TurnTorqueVsSpeed(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_TurnTorqueVsSpeed(const Sk8::PointGraphData8 &);

private:
    static unsigned int GetLayoutSize();

    static const physics_heading &ConvertFromInstance(const Attrib::Instance &);

    static physics_heading &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_HEADING_H

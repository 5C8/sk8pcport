// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_pumping: generated accessors for the "physics_pumping" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_PUMPING_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_PUMPING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"
#include "generated/attribsys/classes/physics_pumping_hash.h"
#include "physics/collision/customcollision.h"
namespace Attrib {
namespace Gen {

/// Physics tuning of pumping: enable, pump angle, effect factor (also with absorption), effect
/// damping and minimum factor, the maximum velocity for pumping, compression against deck and
/// ground angle, the average centre of mass height and minimum change before pumping, the minimum
/// crouch against ground angle, maximum acceleration and deceleration, angular speed and radius
/// damping, the maximum height change per frame and a debug display; held by
/// Sk8::GlobalAttributeCollection (physics_pumping_default); all its attributes are layout
/// attributes.
class physics_pumping : private Attrib::Instance
{
    typedef float TypeOf_AngularSpeedDamping;
    typedef float TypeOf_AverageHeightOfCentreOfMass;
    typedef float TypeOf_CompressionDeckScalar;
    typedef float TypeOf_CompressionGroundScalar;
    typedef Sk8::PointGraphData8 TypeOf_CompressionVsDeckAngle;
    typedef Sk8::PointGraphData8 TypeOf_CompressionVsGroundAngle;
    typedef bool TypeOf_EnablePumping;
    typedef float TypeOf_MaxAcceleration;
    typedef float TypeOf_MaxDeceleration;
    typedef float TypeOf_MaxDeltaHeightAllowedPerFrame;
    typedef float TypeOf_MinChangeInCOMBeforePumping;
    typedef Sk8::PointGraphData8 TypeOf_MinCrouchVsGroundAngle;
    typedef float TypeOf_PumpAngle;
    typedef float TypeOf_PumpEffectDamping;
    typedef float TypeOf_PumpEffectFactor;
    typedef float TypeOf_PumpEffectFactorAbsorption;
    typedef float TypeOf_PumpMaxVelocityForPumping;
    typedef float TypeOf_PumpMinFactor;
    typedef float TypeOf_RadiusDamping;
    typedef bool TypeOf_ShowDebug;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointGraphData8 MinCrouchVsGroundAngle;
        Sk8::PointGraphData8 CompressionVsGroundAngle;
        Sk8::PointGraphData8 CompressionVsDeckAngle;
        float AverageHeightOfCentreOfMass;
        float PumpMinFactor;
        float PumpEffectDamping;
        float MaxDeceleration;
        float CompressionGroundScalar;
        float PumpAngle;
        bool ShowDebug;
        float AngularSpeedDamping;
        float PumpEffectFactor;
        float CompressionDeckScalar;
        float MaxAcceleration;
        bool EnablePumping;
        float MinChangeInCOMBeforePumping;
        float PumpEffectFactorAbsorption;
        float PumpMaxVelocityForPumping;
        float RadiusDamping;
        float MaxDeltaHeightAllowedPerFrame;
    };

    // 0x830A2358
    static unsigned __int64 ClassKey()
    {
        return 0xAB3A006F3A2956E2ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AB568
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_pumping");
    }

    static void operator delete(void *, void *);

    // 0x830AB5E0
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_pumping");
    }

    // 0x830AB660
    physics_pumping(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_pumping(const Attrib::RefSpec &, unsigned int);

    physics_pumping(const Attrib::Instance &);

    physics_pumping(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2350
    ~physics_pumping()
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

    const physics_pumping &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_pumping &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_pumping &) const;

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

    // 0x82DD4DC8
    const float &AngularSpeedDamping() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AngularSpeedDamping;
    }

    bool AngularSpeedDamping(float &) const;

    bool AngularSpeedDamping(Attrib::TAttrib<float> &) const;

    bool Set_AngularSpeedDamping(const float &);

    // 0x82DD4DD8
    const float &AverageHeightOfCentreOfMass() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AverageHeightOfCentreOfMass;
    }

    bool AverageHeightOfCentreOfMass(float &) const;

    bool AverageHeightOfCentreOfMass(Attrib::TAttrib<float> &) const;

    bool Set_AverageHeightOfCentreOfMass(const float &);

    // 0x82DD4DE8
    const float &CompressionDeckScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CompressionDeckScalar;
    }

    bool CompressionDeckScalar(float &) const;

    bool CompressionDeckScalar(Attrib::TAttrib<float> &) const;

    bool Set_CompressionDeckScalar(const float &);

    // 0x82DD4DF8
    const float &CompressionGroundScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CompressionGroundScalar;
    }

    bool CompressionGroundScalar(float &) const;

    bool CompressionGroundScalar(Attrib::TAttrib<float> &) const;

    bool Set_CompressionGroundScalar(const float &);

    // 0x82DD4E08
    const Sk8::PointGraphData8 &CompressionVsDeckAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CompressionVsDeckAngle;
    }

    bool CompressionVsDeckAngle(Sk8::PointGraphData8 &) const;

    bool CompressionVsDeckAngle(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_CompressionVsDeckAngle(const Sk8::PointGraphData8 &);

    // 0x82DD4E18
    const Sk8::PointGraphData8 &CompressionVsGroundAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CompressionVsGroundAngle;
    }

    bool CompressionVsGroundAngle(Sk8::PointGraphData8 &) const;

    bool CompressionVsGroundAngle(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_CompressionVsGroundAngle(const Sk8::PointGraphData8 &);

    // 0x82D71CF8
    const bool &EnablePumping() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->EnablePumping;
    }

    bool EnablePumping(bool &) const;

    bool EnablePumping(Attrib::TAttrib<bool> &) const;

    bool Set_EnablePumping(const bool &);

    // 0x82DD4E28
    const float &MaxAcceleration() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxAcceleration;
    }

    bool MaxAcceleration(float &) const;

    bool MaxAcceleration(Attrib::TAttrib<float> &) const;

    bool Set_MaxAcceleration(const float &);

    // 0x82DD4E38
    const float &MaxDeceleration() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxDeceleration;
    }

    bool MaxDeceleration(float &) const;

    bool MaxDeceleration(Attrib::TAttrib<float> &) const;

    bool Set_MaxDeceleration(const float &);

    // 0x82DD4E48
    const float &MaxDeltaHeightAllowedPerFrame() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxDeltaHeightAllowedPerFrame;
    }

    bool MaxDeltaHeightAllowedPerFrame(float &) const;

    bool MaxDeltaHeightAllowedPerFrame(Attrib::TAttrib<float> &) const;

    bool Set_MaxDeltaHeightAllowedPerFrame(const float &);

    // 0x82DD4E58
    const float &MinChangeInCOMBeforePumping() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinChangeInCOMBeforePumping;
    }

    bool MinChangeInCOMBeforePumping(float &) const;

    bool MinChangeInCOMBeforePumping(Attrib::TAttrib<float> &) const;

    bool Set_MinChangeInCOMBeforePumping(const float &);

    // 0x82DD4E68
    const Sk8::PointGraphData8 &MinCrouchVsGroundAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinCrouchVsGroundAngle;
    }

    bool MinCrouchVsGroundAngle(Sk8::PointGraphData8 &) const;

    bool MinCrouchVsGroundAngle(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_MinCrouchVsGroundAngle(const Sk8::PointGraphData8 &);

    // 0x82DD4E78
    const float &PumpAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PumpAngle;
    }

    bool PumpAngle(float &) const;

    bool PumpAngle(Attrib::TAttrib<float> &) const;

    bool Set_PumpAngle(const float &);

    // 0x82DD4E88
    const float &PumpEffectDamping() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PumpEffectDamping;
    }

    bool PumpEffectDamping(float &) const;

    bool PumpEffectDamping(Attrib::TAttrib<float> &) const;

    bool Set_PumpEffectDamping(const float &);

    // 0x82DD4E98
    const float &PumpEffectFactor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PumpEffectFactor;
    }

    bool PumpEffectFactor(float &) const;

    bool PumpEffectFactor(Attrib::TAttrib<float> &) const;

    bool Set_PumpEffectFactor(const float &);

    // 0x82DD4EA8
    const float &PumpEffectFactorAbsorption() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PumpEffectFactorAbsorption;
    }

    bool PumpEffectFactorAbsorption(float &) const;

    bool PumpEffectFactorAbsorption(Attrib::TAttrib<float> &) const;

    bool Set_PumpEffectFactorAbsorption(const float &);

    // 0x82DD4EB8
    const float &PumpMaxVelocityForPumping() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PumpMaxVelocityForPumping;
    }

    bool PumpMaxVelocityForPumping(float &) const;

    bool PumpMaxVelocityForPumping(Attrib::TAttrib<float> &) const;

    bool Set_PumpMaxVelocityForPumping(const float &);

    // 0x82DD4EC8
    const float &PumpMinFactor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PumpMinFactor;
    }

    bool PumpMinFactor(float &) const;

    bool PumpMinFactor(Attrib::TAttrib<float> &) const;

    bool Set_PumpMinFactor(const float &);

    const float &RadiusDamping() const;

    bool RadiusDamping(float &) const;

    bool RadiusDamping(Attrib::TAttrib<float> &) const;

    bool Set_RadiusDamping(const float &);

    // 0x82DD4ED8
    const bool &ShowDebug() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ShowDebug;
    }

    bool ShowDebug(bool &) const;

    bool ShowDebug(Attrib::TAttrib<bool> &) const;

    bool Set_ShowDebug(const bool &);

private:
    static unsigned int GetLayoutSize();

    static const physics_pumping &ConvertFromInstance(const Attrib::Instance &);

    static physics_pumping &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_PUMPING_H

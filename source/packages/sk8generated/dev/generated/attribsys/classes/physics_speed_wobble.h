// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_speed_wobble: generated accessors for the "physics_speed_wobble" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SPEED_WOBBLE_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SPEED_WOBBLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"
#include "generated/attribsys/classes/physics_surfaces.h"
namespace Attrib {
namespace Gen {

/// Tuning of the speed wobble: the start speed and speed range, the amplitude and frequency graphs
/// (versus speed and versus time) and their maxima, the maximum time and the crouch and truck
/// tightness adjustments; read by the Sk8::Physics::SpeedWobble constructor.
class physics_speed_wobble : private Attrib::Instance
{
    typedef Sk8::PointGraphData8 TypeOf_AmplitudeVsSpeed;
    typedef Sk8::PointGraphData8 TypeOf_AmplitudeVsTime;
    typedef float TypeOf_CrouchMax;
    typedef float TypeOf_CrouchMin;
    typedef float TypeOf_CrouchStartSpeedMaxAdjust;
    typedef Sk8::PointGraphData8 TypeOf_FrequencyVsSpeed;
    typedef Sk8::PointGraphData8 TypeOf_FrequencyVsTime;
    typedef float TypeOf_MaxAmplitude;
    typedef float TypeOf_MaxFrequency;
    typedef float TypeOf_SpeedRange;
    typedef float TypeOf_SpeedStart;
    typedef float TypeOf_TimeMax;
    typedef float TypeOf_TruckTightnessSpeedMaxAdjust;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointGraphData8 AmplitudeVsSpeed;
        Sk8::PointGraphData8 FrequencyVsSpeed;
        Sk8::PointGraphData8 FrequencyVsTime;
        Sk8::PointGraphData8 AmplitudeVsTime;
        float SpeedRange;
        float TruckTightnessSpeedMaxAdjust;
        float CrouchMax;
        float SpeedStart;
        float MaxAmplitude;
        float MaxFrequency;
        float TimeMax;
        float CrouchStartSpeedMaxAdjust;
        float CrouchMin;
    };

    // 0x82D6EA40
    static unsigned __int64 ClassKey()
    {
        return 0x5BE46545DE485C98ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82D71978
    physics_speed_wobble(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_speed_wobble(const Attrib::RefSpec &, unsigned int);

    physics_speed_wobble(const Attrib::Instance &);

    physics_speed_wobble(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82D6EA38
    ~physics_speed_wobble()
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

    const physics_speed_wobble &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_speed_wobble &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_speed_wobble &) const;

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

    // 0x82D71A18
    const Sk8::PointGraphData8 &AmplitudeVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AmplitudeVsSpeed;
    }

    bool AmplitudeVsSpeed(Sk8::PointGraphData8 &) const;

    bool AmplitudeVsSpeed(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_AmplitudeVsSpeed(const Sk8::PointGraphData8 &);

    // 0x82D71A28
    const Sk8::PointGraphData8 &AmplitudeVsTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AmplitudeVsTime;
    }

    bool AmplitudeVsTime(Sk8::PointGraphData8 &) const;

    bool AmplitudeVsTime(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_AmplitudeVsTime(const Sk8::PointGraphData8 &);

    // 0x82D71A38
    const float &CrouchMax() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CrouchMax;
    }

    bool CrouchMax(float &) const;

    bool CrouchMax(Attrib::TAttrib<float> &) const;

    bool Set_CrouchMax(const float &);

    // 0x82D71A48
    const float &CrouchMin() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CrouchMin;
    }

    bool CrouchMin(float &) const;

    bool CrouchMin(Attrib::TAttrib<float> &) const;

    bool Set_CrouchMin(const float &);

    // 0x82D71A58
    const float &CrouchStartSpeedMaxAdjust() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CrouchStartSpeedMaxAdjust;
    }

    bool CrouchStartSpeedMaxAdjust(float &) const;

    bool CrouchStartSpeedMaxAdjust(Attrib::TAttrib<float> &) const;

    bool Set_CrouchStartSpeedMaxAdjust(const float &);

    // 0x82D71A68
    const Sk8::PointGraphData8 &FrequencyVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FrequencyVsSpeed;
    }

    bool FrequencyVsSpeed(Sk8::PointGraphData8 &) const;

    bool FrequencyVsSpeed(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_FrequencyVsSpeed(const Sk8::PointGraphData8 &);

    // 0x82D71A78
    const Sk8::PointGraphData8 &FrequencyVsTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FrequencyVsTime;
    }

    bool FrequencyVsTime(Sk8::PointGraphData8 &) const;

    bool FrequencyVsTime(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_FrequencyVsTime(const Sk8::PointGraphData8 &);

    // 0x82D71A88
    const float &MaxAmplitude() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxAmplitude;
    }

    bool MaxAmplitude(float &) const;

    bool MaxAmplitude(Attrib::TAttrib<float> &) const;

    bool Set_MaxAmplitude(const float &);

    // 0x82D71A98
    const float &MaxFrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxFrequency;
    }

    bool MaxFrequency(float &) const;

    bool MaxFrequency(Attrib::TAttrib<float> &) const;

    bool Set_MaxFrequency(const float &);

    // 0x82D71AA8
    const float &SpeedRange() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SpeedRange;
    }

    bool SpeedRange(float &) const;

    bool SpeedRange(Attrib::TAttrib<float> &) const;

    bool Set_SpeedRange(const float &);

    // 0x82D71AB8
    const float &SpeedStart() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SpeedStart;
    }

    bool SpeedStart(float &) const;

    bool SpeedStart(Attrib::TAttrib<float> &) const;

    bool Set_SpeedStart(const float &);

    // 0x82D71AC8
    const float &TimeMax() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TimeMax;
    }

    bool TimeMax(float &) const;

    bool TimeMax(Attrib::TAttrib<float> &) const;

    bool Set_TimeMax(const float &);

    // 0x82D71AD8
    const float &TruckTightnessSpeedMaxAdjust() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TruckTightnessSpeedMaxAdjust;
    }

    bool TruckTightnessSpeedMaxAdjust(float &) const;

    bool TruckTightnessSpeedMaxAdjust(Attrib::TAttrib<float> &) const;

    bool Set_TruckTightnessSpeedMaxAdjust(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_speed_wobble &ConvertFromInstance(const Attrib::Instance &);

    static physics_speed_wobble &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SPEED_WOBBLE_H

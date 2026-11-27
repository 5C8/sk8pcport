// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::livingworld_vehicle_characteristics: generated accessors for the "livingworld_vehicle_characteristics" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_VEHICLE_CHARACTERISTICS_H
#define GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_VEHICLE_CHARACTERISTICS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Driving characteristics of a living-world vehicle type: acceleration range and delta, skid start
/// deceleration, the speed limit margins, the minimum distance factors (entity, vehicle,
/// intersection, lane change, parking spot), vision scale factors, signal light blink time, alarm
/// sensitivity and timeout and its audio characteristics; read by Sk8::Vehicle (constructor,
/// UpdateAttributes, UpdateAcceleration, OnEntityCollision) and
/// Sk8::tVehicleStateOut::GetEngineKey.
class livingworld_vehicle_characteristics : private Attrib::Instance
{
    typedef float TypeOf_AccelerationDelta;
    typedef float TypeOf_AlarmSensitivity;
    typedef float TypeOf_AlarmTimeout;
    typedef Attrib::RefSpec TypeOf_Audio_Characteristics;
    typedef float TypeOf_MaxAcceleration;
    typedef float TypeOf_MinAcceleration;
    typedef float TypeOf_MinActionDecisionMileage;
    typedef float TypeOf_MinEntityDistanceFactor;
    typedef float TypeOf_MinIntersectionDistanceFactor;
    typedef float TypeOf_MinLaneChangeDistanceFactor;
    typedef float TypeOf_MinParkingSpotDistanceFactor;
    typedef float TypeOf_MinVehicleDistanceFactor;
    typedef float TypeOf_OverSpeedLimitPercentage;
    typedef float TypeOf_SignalLightBlinkTime;
    typedef float TypeOf_SkidStartDeceleration;
    typedef float TypeOf_UnderSpeedLimitPercentage;
    typedef float TypeOf_VisionExtensionMaxScaleFactor;
    typedef float TypeOf_VisionStandardScaleFactor;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float SignalLightBlinkTime;
        float VisionExtensionMaxScaleFactor;
        float MinActionDecisionMileage;
        float VisionStandardScaleFactor;
    };

    // 0x82B20F68
    static unsigned __int64 ClassKey()
    {
        return 0x62B1C1B37ED2E2CAull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82B27818
    livingworld_vehicle_characteristics(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    livingworld_vehicle_characteristics(const Attrib::RefSpec &, unsigned int);

    livingworld_vehicle_characteristics(const Attrib::Instance &);

    // 0x82B277B8
    livingworld_vehicle_characteristics(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    // 0x82B20F10
    ~livingworld_vehicle_characteristics()
    {
    }

    unsigned __int64 GetClass() const;

    // 0x82B20F20
    const Attrib::Instance &GetBase() const
    {
        return *this;
    }

    // 0x82B20F18
    Attrib::Instance &GetBase()
    {
        return *this;
    }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    void Change(unsigned __int64);

    void Change(const Attrib::RefSpec &);

    void Change(const Attrib::Collection *);

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    // 0x82B20F28
    const livingworld_vehicle_characteristics &operator=(const Attrib::Instance &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    // 0x82B278B8
    const livingworld_vehicle_characteristics &operator=(const livingworld_vehicle_characteristics &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const livingworld_vehicle_characteristics &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const livingworld_vehicle_characteristics &) const;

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

    // 0x82B20F88
    const float &AccelerationDelta() const
    {
        const TypeOf_AccelerationDelta *value = static_cast<const TypeOf_AccelerationDelta *>(GetAttributePointer(0x03F46E22E52C0002ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_AccelerationDelta *>(Attrib::DefaultDataArea(sizeof(TypeOf_AccelerationDelta)));
    }

    bool AccelerationDelta(float &) const;

    bool AccelerationDelta(Attrib::TAttrib<float> &) const;

    bool Set_AccelerationDelta(const float &);

    // 0x82B525F0
    const float &AlarmSensitivity() const
    {
        const TypeOf_AlarmSensitivity *value = static_cast<const TypeOf_AlarmSensitivity *>(GetAttributePointer(0x543475921FD9E04Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_AlarmSensitivity *>(Attrib::DefaultDataArea(sizeof(TypeOf_AlarmSensitivity)));
    }

    bool AlarmSensitivity(float &) const;

    bool AlarmSensitivity(Attrib::TAttrib<float> &) const;

    bool Set_AlarmSensitivity(const float &);

    // 0x82B7B240
    const float &AlarmTimeout() const
    {
        const TypeOf_AlarmTimeout *value = static_cast<const TypeOf_AlarmTimeout *>(GetAttributePointer(0xE199FC7CEA222809ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_AlarmTimeout *>(Attrib::DefaultDataArea(sizeof(TypeOf_AlarmTimeout)));
    }

    bool AlarmTimeout(float &) const;

    bool AlarmTimeout(Attrib::TAttrib<float> &) const;

    bool Set_AlarmTimeout(const float &);

    // 0x82B20FE8
    const Attrib::RefSpec &Audio_Characteristics() const
    {
        const TypeOf_Audio_Characteristics *value = static_cast<const TypeOf_Audio_Characteristics *>(GetAttributePointer(0xBA2DDD830C731EE4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Audio_Characteristics *>(Attrib::DefaultDataArea(sizeof(TypeOf_Audio_Characteristics)));
    }

    bool Audio_Characteristics(Attrib::RefSpec &) const;

    bool Audio_Characteristics(Attrib::TAttrib<Attrib::RefSpec> &) const;

    bool Set_Audio_Characteristics(const Attrib::RefSpec &);

    // 0x82B21048
    const float &MaxAcceleration() const
    {
        const TypeOf_MaxAcceleration *value = static_cast<const TypeOf_MaxAcceleration *>(GetAttributePointer(0xCA49D85FA629F7E7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxAcceleration *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxAcceleration)));
    }

    bool MaxAcceleration(float &) const;

    bool MaxAcceleration(Attrib::TAttrib<float> &) const;

    bool Set_MaxAcceleration(const float &);

    // 0x82B210A8
    const float &MinAcceleration() const
    {
        const TypeOf_MinAcceleration *value = static_cast<const TypeOf_MinAcceleration *>(GetAttributePointer(0x5EFF87155A4EABE1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinAcceleration *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinAcceleration)));
    }

    bool MinAcceleration(float &) const;

    bool MinAcceleration(Attrib::TAttrib<float> &) const;

    bool Set_MinAcceleration(const float &);

    // 0x82B278F8
    const float &MinActionDecisionMileage() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinActionDecisionMileage;
    }

    bool MinActionDecisionMileage(float &) const;

    bool MinActionDecisionMileage(Attrib::TAttrib<float> &) const;

    bool Set_MinActionDecisionMileage(const float &);

    // 0x82B21108
    const float &MinEntityDistanceFactor() const
    {
        const TypeOf_MinEntityDistanceFactor *value = static_cast<const TypeOf_MinEntityDistanceFactor *>(GetAttributePointer(0x30313EA6F282C874ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinEntityDistanceFactor *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinEntityDistanceFactor)));
    }

    bool MinEntityDistanceFactor(float &) const;

    bool MinEntityDistanceFactor(Attrib::TAttrib<float> &) const;

    bool Set_MinEntityDistanceFactor(const float &);

    // 0x82B21168
    const float &MinIntersectionDistanceFactor() const
    {
        const TypeOf_MinIntersectionDistanceFactor *value = static_cast<const TypeOf_MinIntersectionDistanceFactor *>(GetAttributePointer(0x2ACE3FEE16D6F7A2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinIntersectionDistanceFactor *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinIntersectionDistanceFactor)));
    }

    bool MinIntersectionDistanceFactor(float &) const;

    bool MinIntersectionDistanceFactor(Attrib::TAttrib<float> &) const;

    bool Set_MinIntersectionDistanceFactor(const float &);

    // 0x82B211C8
    const float &MinLaneChangeDistanceFactor() const
    {
        const TypeOf_MinLaneChangeDistanceFactor *value = static_cast<const TypeOf_MinLaneChangeDistanceFactor *>(GetAttributePointer(0x328B9F4685A14018ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinLaneChangeDistanceFactor *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinLaneChangeDistanceFactor)));
    }

    bool MinLaneChangeDistanceFactor(float &) const;

    bool MinLaneChangeDistanceFactor(Attrib::TAttrib<float> &) const;

    bool Set_MinLaneChangeDistanceFactor(const float &);

    // 0x82B21228
    const float &MinParkingSpotDistanceFactor() const
    {
        const TypeOf_MinParkingSpotDistanceFactor *value = static_cast<const TypeOf_MinParkingSpotDistanceFactor *>(GetAttributePointer(0x758229215579C6D1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinParkingSpotDistanceFactor *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinParkingSpotDistanceFactor)));
    }

    bool MinParkingSpotDistanceFactor(float &) const;

    bool MinParkingSpotDistanceFactor(Attrib::TAttrib<float> &) const;

    bool Set_MinParkingSpotDistanceFactor(const float &);

    // 0x82B21288
    const float &MinVehicleDistanceFactor() const
    {
        const TypeOf_MinVehicleDistanceFactor *value = static_cast<const TypeOf_MinVehicleDistanceFactor *>(GetAttributePointer(0x73A1989BB90C93BAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinVehicleDistanceFactor *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinVehicleDistanceFactor)));
    }

    bool MinVehicleDistanceFactor(float &) const;

    bool MinVehicleDistanceFactor(Attrib::TAttrib<float> &) const;

    bool Set_MinVehicleDistanceFactor(const float &);

    // 0x82B212E8
    const float &OverSpeedLimitPercentage() const
    {
        const TypeOf_OverSpeedLimitPercentage *value = static_cast<const TypeOf_OverSpeedLimitPercentage *>(GetAttributePointer(0xE0C564403296C5F8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_OverSpeedLimitPercentage *>(Attrib::DefaultDataArea(sizeof(TypeOf_OverSpeedLimitPercentage)));
    }

    bool OverSpeedLimitPercentage(float &) const;

    bool OverSpeedLimitPercentage(Attrib::TAttrib<float> &) const;

    bool Set_OverSpeedLimitPercentage(const float &);

    // 0x82B27908
    const float &SignalLightBlinkTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SignalLightBlinkTime;
    }

    bool SignalLightBlinkTime(float &) const;

    bool SignalLightBlinkTime(Attrib::TAttrib<float> &) const;

    bool Set_SignalLightBlinkTime(const float &);

    // 0x82B21348
    const float &SkidStartDeceleration() const
    {
        const TypeOf_SkidStartDeceleration *value = static_cast<const TypeOf_SkidStartDeceleration *>(GetAttributePointer(0xDD49E3C2B833A723ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SkidStartDeceleration *>(Attrib::DefaultDataArea(sizeof(TypeOf_SkidStartDeceleration)));
    }

    bool SkidStartDeceleration(float &) const;

    bool SkidStartDeceleration(Attrib::TAttrib<float> &) const;

    bool Set_SkidStartDeceleration(const float &);

    // 0x82B213A8
    const float &UnderSpeedLimitPercentage() const
    {
        const TypeOf_UnderSpeedLimitPercentage *value = static_cast<const TypeOf_UnderSpeedLimitPercentage *>(GetAttributePointer(0x3DF4F2D4CA631369ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_UnderSpeedLimitPercentage *>(Attrib::DefaultDataArea(sizeof(TypeOf_UnderSpeedLimitPercentage)));
    }

    bool UnderSpeedLimitPercentage(float &) const;

    bool UnderSpeedLimitPercentage(Attrib::TAttrib<float> &) const;

    bool Set_UnderSpeedLimitPercentage(const float &);

    // 0x82B27918
    const float &VisionExtensionMaxScaleFactor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->VisionExtensionMaxScaleFactor;
    }

    bool VisionExtensionMaxScaleFactor(float &) const;

    bool VisionExtensionMaxScaleFactor(Attrib::TAttrib<float> &) const;

    bool Set_VisionExtensionMaxScaleFactor(const float &);

    // 0x82B27928
    const float &VisionStandardScaleFactor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->VisionStandardScaleFactor;
    }

    bool VisionStandardScaleFactor(float &) const;

    bool VisionStandardScaleFactor(Attrib::TAttrib<float> &) const;

    bool Set_VisionStandardScaleFactor(const float &);

private:
    static unsigned int GetLayoutSize();

    static const livingworld_vehicle_characteristics &ConvertFromInstance(const Attrib::Instance &);

    static livingworld_vehicle_characteristics &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_VEHICLE_CHARACTERISTICS_H

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::livingworld_vehicle_drivers: generated accessors for the "livingworld_vehicle_drivers" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_VEHICLE_DRIVERS_H
#define GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_VEHICLE_DRIVERS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Behaviour of a living-world vehicle driver: how often it honks, changes lane, parks, runs red
/// lights, avoids NPCs, skaters and pile-ups and wanders below, at or over the speed limit, with
/// its waiting, impatience and parking times and avoiding speeds; read by Sk8::Vehicle
/// (constructor, UpdateAttributes, UpdateHornState, UpdateFrontEntityParams,
/// UpdateFrontVehicleParams, CheckEntitiesAgainstVision, WillRunRedLight).
class livingworld_vehicle_drivers : private Attrib::Instance
{
    typedef float TypeOf_HonkingFrequency;
    typedef float TypeOf_HornEntityWaitingTime;
    typedef float TypeOf_HornVehicleWaitingTime;
    typedef float TypeOf_ImpatienceActionTime;
    typedef float TypeOf_ImpatienceFrequency;
    typedef float TypeOf_LaneChangeFrequency;
    typedef float TypeOf_LaneDensityCheckingFrequency;
    typedef float TypeOf_MaxNPCAvoidingSpeed;
    typedef float TypeOf_MaxSkaterAvoidingSpeed;
    typedef float TypeOf_MinRedLightRunningSpeed;
    typedef float TypeOf_NPCAvoidingFrequency;
    typedef float TypeOf_ParkingFrequency;
    typedef float TypeOf_ParkingTimeout;
    typedef float TypeOf_PileupAvoidingFrequency;
    typedef float TypeOf_RedLightRunningFrequency;
    typedef float TypeOf_SkaterAvoidingFrequency;
    typedef float TypeOf_WaitingToleranceSpeed;
    typedef float TypeOf_WanderingAtLimitFrequency;
    typedef float TypeOf_WanderingBelowLimitFrequency;
    typedef float TypeOf_WanderingOverLimitFrequency;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float PileupAvoidingFrequency;
        float RedLightRunningFrequency;
        float HornVehicleWaitingTime;
        float ImpatienceActionTime;
        float LaneChangeFrequency;
        float HonkingFrequency;
        float ImpatienceFrequency;
        float SkaterAvoidingFrequency;
        float ParkingTimeout;
        float NPCAvoidingFrequency;
        float ParkingFrequency;
        float LaneDensityCheckingFrequency;
    };

    // 0x82B21460
    static unsigned __int64 ClassKey()
    {
        return 0x02AA3F538D6C188Aull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82B27998
    livingworld_vehicle_drivers(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    livingworld_vehicle_drivers(const Attrib::RefSpec &, unsigned int);

    livingworld_vehicle_drivers(const Attrib::Instance &);

    // 0x82B27938
    livingworld_vehicle_drivers(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    // 0x82B21408
    ~livingworld_vehicle_drivers()
    {
    }

    unsigned __int64 GetClass() const;

    // 0x82B21418
    const Attrib::Instance &GetBase() const
    {
        return *this;
    }

    // 0x82B21410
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

    // 0x82B21420
    const livingworld_vehicle_drivers &operator=(const Attrib::Instance &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    // 0x82B27A38
    const livingworld_vehicle_drivers &operator=(const livingworld_vehicle_drivers &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const livingworld_vehicle_drivers &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const livingworld_vehicle_drivers &) const;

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

    // 0x82B27A78
    const float &HonkingFrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->HonkingFrequency;
    }

    bool HonkingFrequency(float &) const;

    bool HonkingFrequency(Attrib::TAttrib<float> &) const;

    bool Set_HonkingFrequency(const float &);

    // 0x82B21480
    const float &HornEntityWaitingTime() const
    {
        const TypeOf_HornEntityWaitingTime *value = static_cast<const TypeOf_HornEntityWaitingTime *>(GetAttributePointer(0xFE83E2E0A19A9AFEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HornEntityWaitingTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_HornEntityWaitingTime)));
    }

    bool HornEntityWaitingTime(float &) const;

    bool HornEntityWaitingTime(Attrib::TAttrib<float> &) const;

    bool Set_HornEntityWaitingTime(const float &);

    // 0x82B27A88
    const float &HornVehicleWaitingTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->HornVehicleWaitingTime;
    }

    bool HornVehicleWaitingTime(float &) const;

    bool HornVehicleWaitingTime(Attrib::TAttrib<float> &) const;

    bool Set_HornVehicleWaitingTime(const float &);

    // 0x82B27A98
    const float &ImpatienceActionTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ImpatienceActionTime;
    }

    bool ImpatienceActionTime(float &) const;

    bool ImpatienceActionTime(Attrib::TAttrib<float> &) const;

    bool Set_ImpatienceActionTime(const float &);

    // 0x82B27AA8
    const float &ImpatienceFrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ImpatienceFrequency;
    }

    bool ImpatienceFrequency(float &) const;

    bool ImpatienceFrequency(Attrib::TAttrib<float> &) const;

    bool Set_ImpatienceFrequency(const float &);

    // 0x82B27AB8
    const float &LaneChangeFrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LaneChangeFrequency;
    }

    bool LaneChangeFrequency(float &) const;

    bool LaneChangeFrequency(Attrib::TAttrib<float> &) const;

    bool Set_LaneChangeFrequency(const float &);

    // 0x82B27AC8
    const float &LaneDensityCheckingFrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LaneDensityCheckingFrequency;
    }

    bool LaneDensityCheckingFrequency(float &) const;

    bool LaneDensityCheckingFrequency(Attrib::TAttrib<float> &) const;

    bool Set_LaneDensityCheckingFrequency(const float &);

    // 0x82B214E0
    const float &MaxNPCAvoidingSpeed() const
    {
        const TypeOf_MaxNPCAvoidingSpeed *value = static_cast<const TypeOf_MaxNPCAvoidingSpeed *>(GetAttributePointer(0xE939890E1F14DC0Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxNPCAvoidingSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxNPCAvoidingSpeed)));
    }

    bool MaxNPCAvoidingSpeed(float &) const;

    bool MaxNPCAvoidingSpeed(Attrib::TAttrib<float> &) const;

    bool Set_MaxNPCAvoidingSpeed(const float &);

    // 0x82B21540
    const float &MaxSkaterAvoidingSpeed() const
    {
        const TypeOf_MaxSkaterAvoidingSpeed *value = static_cast<const TypeOf_MaxSkaterAvoidingSpeed *>(GetAttributePointer(0x6367F3054CEFB534ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxSkaterAvoidingSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxSkaterAvoidingSpeed)));
    }

    bool MaxSkaterAvoidingSpeed(float &) const;

    bool MaxSkaterAvoidingSpeed(Attrib::TAttrib<float> &) const;

    bool Set_MaxSkaterAvoidingSpeed(const float &);

    // 0x82B215A0
    const float &MinRedLightRunningSpeed() const
    {
        const TypeOf_MinRedLightRunningSpeed *value = static_cast<const TypeOf_MinRedLightRunningSpeed *>(GetAttributePointer(0xF142ABBFBEDA71E2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinRedLightRunningSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinRedLightRunningSpeed)));
    }

    bool MinRedLightRunningSpeed(float &) const;

    bool MinRedLightRunningSpeed(Attrib::TAttrib<float> &) const;

    bool Set_MinRedLightRunningSpeed(const float &);

    // 0x82B27AD8
    const float &NPCAvoidingFrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->NPCAvoidingFrequency;
    }

    bool NPCAvoidingFrequency(float &) const;

    bool NPCAvoidingFrequency(Attrib::TAttrib<float> &) const;

    bool Set_NPCAvoidingFrequency(const float &);

    // 0x82B27AE8
    const float &ParkingFrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ParkingFrequency;
    }

    bool ParkingFrequency(float &) const;

    bool ParkingFrequency(Attrib::TAttrib<float> &) const;

    bool Set_ParkingFrequency(const float &);

    // 0x82B87088
    const float &ParkingTimeout() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ParkingTimeout;
    }

    bool ParkingTimeout(float &) const;

    bool ParkingTimeout(Attrib::TAttrib<float> &) const;

    bool Set_ParkingTimeout(const float &);

    // 0x82B27AF8
    const float &PileupAvoidingFrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PileupAvoidingFrequency;
    }

    bool PileupAvoidingFrequency(float &) const;

    bool PileupAvoidingFrequency(Attrib::TAttrib<float> &) const;

    bool Set_PileupAvoidingFrequency(const float &);

    // 0x82B27B08
    const float &RedLightRunningFrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->RedLightRunningFrequency;
    }

    bool RedLightRunningFrequency(float &) const;

    bool RedLightRunningFrequency(Attrib::TAttrib<float> &) const;

    bool Set_RedLightRunningFrequency(const float &);

    // 0x82B27B18
    const float &SkaterAvoidingFrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SkaterAvoidingFrequency;
    }

    bool SkaterAvoidingFrequency(float &) const;

    bool SkaterAvoidingFrequency(Attrib::TAttrib<float> &) const;

    bool Set_SkaterAvoidingFrequency(const float &);

    // 0x82B21600
    const float &WaitingToleranceSpeed() const
    {
        const TypeOf_WaitingToleranceSpeed *value = static_cast<const TypeOf_WaitingToleranceSpeed *>(GetAttributePointer(0x40540E1A0A5D447Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_WaitingToleranceSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_WaitingToleranceSpeed)));
    }

    bool WaitingToleranceSpeed(float &) const;

    bool WaitingToleranceSpeed(Attrib::TAttrib<float> &) const;

    bool Set_WaitingToleranceSpeed(const float &);

    // 0x82B21660
    const float &WanderingAtLimitFrequency() const
    {
        const TypeOf_WanderingAtLimitFrequency *value = static_cast<const TypeOf_WanderingAtLimitFrequency *>(GetAttributePointer(0x90FC5AB44797501Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_WanderingAtLimitFrequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_WanderingAtLimitFrequency)));
    }

    bool WanderingAtLimitFrequency(float &) const;

    bool WanderingAtLimitFrequency(Attrib::TAttrib<float> &) const;

    bool Set_WanderingAtLimitFrequency(const float &);

    // 0x82B216C0
    const float &WanderingBelowLimitFrequency() const
    {
        const TypeOf_WanderingBelowLimitFrequency *value = static_cast<const TypeOf_WanderingBelowLimitFrequency *>(GetAttributePointer(0x85C11600C2914F96ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_WanderingBelowLimitFrequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_WanderingBelowLimitFrequency)));
    }

    bool WanderingBelowLimitFrequency(float &) const;

    bool WanderingBelowLimitFrequency(Attrib::TAttrib<float> &) const;

    bool Set_WanderingBelowLimitFrequency(const float &);

    // 0x82B21720
    const float &WanderingOverLimitFrequency() const
    {
        const TypeOf_WanderingOverLimitFrequency *value = static_cast<const TypeOf_WanderingOverLimitFrequency *>(GetAttributePointer(0x3C32BAC5E516710Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_WanderingOverLimitFrequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_WanderingOverLimitFrequency)));
    }

    bool WanderingOverLimitFrequency(float &) const;

    bool WanderingOverLimitFrequency(Attrib::TAttrib<float> &) const;

    bool Set_WanderingOverLimitFrequency(const float &);

private:
    static unsigned int GetLayoutSize();

    static const livingworld_vehicle_drivers &ConvertFromInstance(const Attrib::Instance &);

    static livingworld_vehicle_drivers &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_VEHICLE_DRIVERS_H

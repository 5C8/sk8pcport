// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_traffic_engine: generated accessors for the "aud_traffic_engine" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_TRAFFIC_ENGINE_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_TRAFFIC_ENGINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Audio tuning of a traffic vehicle's engine (Sk8::Audio::SFXObj_TrafficEngine): AEMS bank, RPM
/// range, number of gears, speed change per gear, upshift and downshift RPM scalers, RPM drop per
/// second, engine/exhaust bias, gas off and gas speed scalers, whether gas scales filter, pitch and
/// volume, RPM modulation amplitude and period, the delta time scaler and the on volume; read by
/// SFXObj_TrafficEngine (UpdateParams, ProcessUpdate) and Sk8::Audio::SFXObj_TrafficHorn.
class aud_traffic_engine : private Attrib::Instance
{
    typedef short TypeOf_AEMS_Bank_ID;
    typedef float TypeOf_DeltaTimeScaler;
    typedef int TypeOf_EngExhBias;
    typedef float TypeOf_GasOffScaler;
    typedef float TypeOf_GasSpeedScaler;
    typedef float TypeOf_Max_RPM;
    typedef float TypeOf_Min_RPM;
    typedef float TypeOf_ModulationAmplitude;
    typedef float TypeOf_ModulationPeriod;
    typedef short TypeOf_NumGears;
    typedef float TypeOf_RpmDownshiftScaler;
    typedef float TypeOf_RpmDropsPerSecond;
    typedef float TypeOf_RpmUpshiftScaler;
    typedef float TypeOf_SpeedDeltaPerGear;
    typedef short TypeOf_UseGasFilterScaler;
    typedef short TypeOf_UseGasPitchScaler;
    typedef short TypeOf_UseGasVolScaler;
    typedef bool TypeOf_VolumeOn;

public:
    // 0x8291B6B8
    static unsigned __int64 ClassKey()
    {
        return 0x259095163B974174ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    aud_traffic_engine(unsigned __int64, unsigned int);

    aud_traffic_engine(const Attrib::RefSpec &, unsigned int);

    aud_traffic_engine(const Attrib::Instance &);

    // 0x8291B668
    aud_traffic_engine(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x8291B6A8
    ~aud_traffic_engine()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x829279A0
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x8291B6B0
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_traffic_engine &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_traffic_engine &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_traffic_engine &) const;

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

    // 0x8291B6D8
    const short &AEMS_Bank_ID() const
    {
        const TypeOf_AEMS_Bank_ID *value = static_cast<const TypeOf_AEMS_Bank_ID *>(GetAttributePointer(0xC436B6BC22BC023Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_AEMS_Bank_ID *>(Attrib::DefaultDataArea(sizeof(TypeOf_AEMS_Bank_ID)));
    }

    bool AEMS_Bank_ID(short &) const;

    bool AEMS_Bank_ID(Attrib::TAttrib<short> &) const;

    bool Set_AEMS_Bank_ID(const short &);

    // 0x8291B738
    const float &DeltaTimeScaler() const
    {
        const TypeOf_DeltaTimeScaler *value = static_cast<const TypeOf_DeltaTimeScaler *>(GetAttributePointer(0x24D1BAA309A8DABEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DeltaTimeScaler *>(Attrib::DefaultDataArea(sizeof(TypeOf_DeltaTimeScaler)));
    }

    bool DeltaTimeScaler(float &) const;

    bool DeltaTimeScaler(Attrib::TAttrib<float> &) const;

    bool Set_DeltaTimeScaler(const float &);

    // 0x8291B798
    const int &EngExhBias() const
    {
        const TypeOf_EngExhBias *value = static_cast<const TypeOf_EngExhBias *>(GetAttributePointer(0x763DB0A168A49E93ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_EngExhBias *>(Attrib::DefaultDataArea(sizeof(TypeOf_EngExhBias)));
    }

    bool EngExhBias(int &) const;

    bool EngExhBias(Attrib::TAttrib<int> &) const;

    bool Set_EngExhBias(const int &);

    // 0x8291B7F8
    const float &GasOffScaler() const
    {
        const TypeOf_GasOffScaler *value = static_cast<const TypeOf_GasOffScaler *>(GetAttributePointer(0xBACA53EF608D56E5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GasOffScaler *>(Attrib::DefaultDataArea(sizeof(TypeOf_GasOffScaler)));
    }

    bool GasOffScaler(float &) const;

    bool GasOffScaler(Attrib::TAttrib<float> &) const;

    bool Set_GasOffScaler(const float &);

    // 0x8291B858
    const float &GasSpeedScaler() const
    {
        const TypeOf_GasSpeedScaler *value = static_cast<const TypeOf_GasSpeedScaler *>(GetAttributePointer(0x379478BE6600553Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GasSpeedScaler *>(Attrib::DefaultDataArea(sizeof(TypeOf_GasSpeedScaler)));
    }

    bool GasSpeedScaler(float &) const;

    bool GasSpeedScaler(Attrib::TAttrib<float> &) const;

    bool Set_GasSpeedScaler(const float &);

    // 0x8291B8B8
    const float &Max_RPM() const
    {
        const TypeOf_Max_RPM *value = static_cast<const TypeOf_Max_RPM *>(GetAttributePointer(0xDD02885FAFA71D6Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Max_RPM *>(Attrib::DefaultDataArea(sizeof(TypeOf_Max_RPM)));
    }

    bool Max_RPM(float &) const;

    bool Max_RPM(Attrib::TAttrib<float> &) const;

    bool Set_Max_RPM(const float &);

    // 0x8291B918
    const float &Min_RPM() const
    {
        const TypeOf_Min_RPM *value = static_cast<const TypeOf_Min_RPM *>(GetAttributePointer(0x10C7F64B3253B21Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Min_RPM *>(Attrib::DefaultDataArea(sizeof(TypeOf_Min_RPM)));
    }

    bool Min_RPM(float &) const;

    bool Min_RPM(Attrib::TAttrib<float> &) const;

    bool Set_Min_RPM(const float &);

    // 0x8291B978
    const float &ModulationAmplitude() const
    {
        const TypeOf_ModulationAmplitude *value = static_cast<const TypeOf_ModulationAmplitude *>(GetAttributePointer(0x2C1586C6D46B89DFull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ModulationAmplitude *>(Attrib::DefaultDataArea(sizeof(TypeOf_ModulationAmplitude)));
    }

    bool ModulationAmplitude(float &) const;

    bool ModulationAmplitude(Attrib::TAttrib<float> &) const;

    bool Set_ModulationAmplitude(const float &);

    // 0x8291B9D8
    const float &ModulationPeriod() const
    {
        const TypeOf_ModulationPeriod *value = static_cast<const TypeOf_ModulationPeriod *>(GetAttributePointer(0xD048F5E809B070C0ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ModulationPeriod *>(Attrib::DefaultDataArea(sizeof(TypeOf_ModulationPeriod)));
    }

    bool ModulationPeriod(float &) const;

    bool ModulationPeriod(Attrib::TAttrib<float> &) const;

    bool Set_ModulationPeriod(const float &);

    // 0x8291BA38
    const short &NumGears() const
    {
        const TypeOf_NumGears *value = static_cast<const TypeOf_NumGears *>(GetAttributePointer(0x07CE76F8BE0066C1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_NumGears *>(Attrib::DefaultDataArea(sizeof(TypeOf_NumGears)));
    }

    bool NumGears(short &) const;

    bool NumGears(Attrib::TAttrib<short> &) const;

    bool Set_NumGears(const short &);

    // 0x8291BA98
    const float &RpmDownshiftScaler() const
    {
        const TypeOf_RpmDownshiftScaler *value = static_cast<const TypeOf_RpmDownshiftScaler *>(GetAttributePointer(0xE6B3BD54DF5AC0A5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_RpmDownshiftScaler *>(Attrib::DefaultDataArea(sizeof(TypeOf_RpmDownshiftScaler)));
    }

    bool RpmDownshiftScaler(float &) const;

    bool RpmDownshiftScaler(Attrib::TAttrib<float> &) const;

    bool Set_RpmDownshiftScaler(const float &);

    // 0x8291BAF8
    const float &RpmDropsPerSecond() const
    {
        const TypeOf_RpmDropsPerSecond *value = static_cast<const TypeOf_RpmDropsPerSecond *>(GetAttributePointer(0x7FD84F2C9C374F46ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_RpmDropsPerSecond *>(Attrib::DefaultDataArea(sizeof(TypeOf_RpmDropsPerSecond)));
    }

    bool RpmDropsPerSecond(float &) const;

    bool RpmDropsPerSecond(Attrib::TAttrib<float> &) const;

    bool Set_RpmDropsPerSecond(const float &);

    // 0x8291BB58
    const float &RpmUpshiftScaler() const
    {
        const TypeOf_RpmUpshiftScaler *value = static_cast<const TypeOf_RpmUpshiftScaler *>(GetAttributePointer(0x7EA0A89887B3746Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_RpmUpshiftScaler *>(Attrib::DefaultDataArea(sizeof(TypeOf_RpmUpshiftScaler)));
    }

    bool RpmUpshiftScaler(float &) const;

    bool RpmUpshiftScaler(Attrib::TAttrib<float> &) const;

    bool Set_RpmUpshiftScaler(const float &);

    // 0x8291BBB8
    const float &SpeedDeltaPerGear() const
    {
        const TypeOf_SpeedDeltaPerGear *value = static_cast<const TypeOf_SpeedDeltaPerGear *>(GetAttributePointer(0xE67C4A17326C555Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SpeedDeltaPerGear *>(Attrib::DefaultDataArea(sizeof(TypeOf_SpeedDeltaPerGear)));
    }

    bool SpeedDeltaPerGear(float &) const;

    bool SpeedDeltaPerGear(Attrib::TAttrib<float> &) const;

    bool Set_SpeedDeltaPerGear(const float &);

    // 0x8291BC18
    const short &UseGasFilterScaler() const
    {
        const TypeOf_UseGasFilterScaler *value = static_cast<const TypeOf_UseGasFilterScaler *>(GetAttributePointer(0x8C5EEDE436EEA065ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_UseGasFilterScaler *>(Attrib::DefaultDataArea(sizeof(TypeOf_UseGasFilterScaler)));
    }

    bool UseGasFilterScaler(short &) const;

    bool UseGasFilterScaler(Attrib::TAttrib<short> &) const;

    bool Set_UseGasFilterScaler(const short &);

    // 0x8291BC78
    const short &UseGasPitchScaler() const
    {
        const TypeOf_UseGasPitchScaler *value = static_cast<const TypeOf_UseGasPitchScaler *>(GetAttributePointer(0xE9B0F8D7BFD7D1D9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_UseGasPitchScaler *>(Attrib::DefaultDataArea(sizeof(TypeOf_UseGasPitchScaler)));
    }

    bool UseGasPitchScaler(short &) const;

    bool UseGasPitchScaler(Attrib::TAttrib<short> &) const;

    bool Set_UseGasPitchScaler(const short &);

    // 0x8291BCD8
    const short &UseGasVolScaler() const
    {
        const TypeOf_UseGasVolScaler *value = static_cast<const TypeOf_UseGasVolScaler *>(GetAttributePointer(0xD453D28D060241B5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_UseGasVolScaler *>(Attrib::DefaultDataArea(sizeof(TypeOf_UseGasVolScaler)));
    }

    bool UseGasVolScaler(short &) const;

    bool UseGasVolScaler(Attrib::TAttrib<short> &) const;

    bool Set_UseGasVolScaler(const short &);

    // 0x8291BD38
    const bool &VolumeOn() const
    {
        const TypeOf_VolumeOn *value = static_cast<const TypeOf_VolumeOn *>(GetAttributePointer(0xA93666FD7ECC3AE7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_VolumeOn *>(Attrib::DefaultDataArea(sizeof(TypeOf_VolumeOn)));
    }

    bool VolumeOn(bool &) const;

    bool VolumeOn(Attrib::TAttrib<bool> &) const;

    bool Set_VolumeOn(const bool &);

private:
    static unsigned int GetLayoutSize();

    static const aud_traffic_engine &ConvertFromInstance(const Attrib::Instance &);

    static aud_traffic_engine &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_TRAFFIC_ENGINE_H

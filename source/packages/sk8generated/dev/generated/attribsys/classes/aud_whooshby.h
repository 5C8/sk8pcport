// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_whooshby: generated accessors for the "aud_whooshby" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_WHOOSHBY_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_WHOOSHBY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Audio tuning of the whoosh-by sounds of passing cars and pedestrians: per kind the trigger
/// distance, delay and speed, plus the maximum speed, the sound index and number of random
/// variations; created by Sk8::Audio::SFXObj_PedestrianSFX and Sk8::Audio::SFXObj_TrafficWoosh,
/// read by their CheckForWhooshes.
class aud_whooshby : private Attrib::Instance
{
    typedef float TypeOf_Whoosh_Delay_Car;
    typedef float TypeOf_Whoosh_Delay_Pedestrian;
    typedef float TypeOf_Whoosh_Distance_Car;
    typedef float TypeOf_Whoosh_Distance_Pedestrian;
    typedef int TypeOf_Whoosh_Index;
    typedef float TypeOf_Whoosh_Max_Speed;
    typedef int TypeOf_Whoosh_Num_Randoms;
    typedef float TypeOf_Whoosh_Speed_Car;
    typedef float TypeOf_Whoosh_Speed_Pedestrian;

public:
    // 0x8291DD50
    static unsigned __int64 ClassKey()
    {
        return 0x4F32993D1936028Aull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    aud_whooshby(unsigned __int64, unsigned int);

    aud_whooshby(const Attrib::RefSpec &, unsigned int);

    aud_whooshby(const Attrib::Instance &);

    // 0x8291DD00
    aud_whooshby(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x8291DD40
    ~aud_whooshby()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x82927C60
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x8291DD48
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_whooshby &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_whooshby &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_whooshby &) const;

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

    // 0x8291DD70
    const float &Whoosh_Delay_Car(unsigned int index) const
    {
        const TypeOf_Whoosh_Delay_Car *value = static_cast<const TypeOf_Whoosh_Delay_Car *>(GetAttributePointer(0xCD61362221D8180Cull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Whoosh_Delay_Car *>(Attrib::DefaultDataArea(sizeof(TypeOf_Whoosh_Delay_Car)));
    }

    bool Whoosh_Delay_Car(float &, unsigned int) const;

    bool Whoosh_Delay_Car(Attrib::TAttrib<float> &) const;

    unsigned int Num_Whoosh_Delay_Car() const;

    bool Set_Whoosh_Delay_Car(const float &, unsigned int);

    // 0x8291DDD0
    const float &Whoosh_Delay_Pedestrian(unsigned int index) const
    {
        const TypeOf_Whoosh_Delay_Pedestrian *value = static_cast<const TypeOf_Whoosh_Delay_Pedestrian *>(GetAttributePointer(0x659C25555E73D2FDull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Whoosh_Delay_Pedestrian *>(Attrib::DefaultDataArea(sizeof(TypeOf_Whoosh_Delay_Pedestrian)));
    }

    bool Whoosh_Delay_Pedestrian(float &, unsigned int) const;

    bool Whoosh_Delay_Pedestrian(Attrib::TAttrib<float> &) const;

    unsigned int Num_Whoosh_Delay_Pedestrian() const;

    bool Set_Whoosh_Delay_Pedestrian(const float &, unsigned int);

    // 0x8291DE30
    const float &Whoosh_Distance_Car() const
    {
        const TypeOf_Whoosh_Distance_Car *value = static_cast<const TypeOf_Whoosh_Distance_Car *>(GetAttributePointer(0x40FEFF3B074D48FEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Whoosh_Distance_Car *>(Attrib::DefaultDataArea(sizeof(TypeOf_Whoosh_Distance_Car)));
    }

    bool Whoosh_Distance_Car(float &) const;

    bool Whoosh_Distance_Car(Attrib::TAttrib<float> &) const;

    bool Set_Whoosh_Distance_Car(const float &);

    // 0x8291DE90
    const float &Whoosh_Distance_Pedestrian() const
    {
        const TypeOf_Whoosh_Distance_Pedestrian *value = static_cast<const TypeOf_Whoosh_Distance_Pedestrian *>(GetAttributePointer(0xAE0B2BED0F87F1B1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Whoosh_Distance_Pedestrian *>(Attrib::DefaultDataArea(sizeof(TypeOf_Whoosh_Distance_Pedestrian)));
    }

    bool Whoosh_Distance_Pedestrian(float &) const;

    bool Whoosh_Distance_Pedestrian(Attrib::TAttrib<float> &) const;

    bool Set_Whoosh_Distance_Pedestrian(const float &);

    // 0x8291DEF0
    const int &Whoosh_Index(unsigned int index) const
    {
        const TypeOf_Whoosh_Index *value = static_cast<const TypeOf_Whoosh_Index *>(GetAttributePointer(0xE6655546D5710B7Cull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Whoosh_Index *>(Attrib::DefaultDataArea(sizeof(TypeOf_Whoosh_Index)));
    }

    bool Whoosh_Index(int &, unsigned int) const;

    bool Whoosh_Index(Attrib::TAttrib<int> &) const;

    unsigned int Num_Whoosh_Index() const;

    bool Set_Whoosh_Index(const int &, unsigned int);

    const float &Whoosh_Max_Speed(unsigned int) const;

    bool Whoosh_Max_Speed(float &, unsigned int) const;

    bool Whoosh_Max_Speed(Attrib::TAttrib<float> &) const;

    unsigned int Num_Whoosh_Max_Speed() const;

    bool Set_Whoosh_Max_Speed(const float &, unsigned int);

    // 0x8291DF50
    const int &Whoosh_Num_Randoms(unsigned int index) const
    {
        const TypeOf_Whoosh_Num_Randoms *value = static_cast<const TypeOf_Whoosh_Num_Randoms *>(GetAttributePointer(0x781FA2FA7D96BBD2ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Whoosh_Num_Randoms *>(Attrib::DefaultDataArea(sizeof(TypeOf_Whoosh_Num_Randoms)));
    }

    bool Whoosh_Num_Randoms(int &, unsigned int) const;

    bool Whoosh_Num_Randoms(Attrib::TAttrib<int> &) const;

    unsigned int Num_Whoosh_Num_Randoms() const;

    bool Set_Whoosh_Num_Randoms(const int &, unsigned int);

    // 0x8291DFB0
    const float &Whoosh_Speed_Car(unsigned int index) const
    {
        const TypeOf_Whoosh_Speed_Car *value = static_cast<const TypeOf_Whoosh_Speed_Car *>(GetAttributePointer(0xE6B5B27196E84482ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Whoosh_Speed_Car *>(Attrib::DefaultDataArea(sizeof(TypeOf_Whoosh_Speed_Car)));
    }

    bool Whoosh_Speed_Car(float &, unsigned int) const;

    bool Whoosh_Speed_Car(Attrib::TAttrib<float> &) const;

    unsigned int Num_Whoosh_Speed_Car() const;

    bool Set_Whoosh_Speed_Car(const float &, unsigned int);

    // 0x8291E010
    const float &Whoosh_Speed_Pedestrian(unsigned int index) const
    {
        const TypeOf_Whoosh_Speed_Pedestrian *value = static_cast<const TypeOf_Whoosh_Speed_Pedestrian *>(GetAttributePointer(0x08914AD2D34A3F3Dull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Whoosh_Speed_Pedestrian *>(Attrib::DefaultDataArea(sizeof(TypeOf_Whoosh_Speed_Pedestrian)));
    }

    bool Whoosh_Speed_Pedestrian(float &, unsigned int) const;

    bool Whoosh_Speed_Pedestrian(Attrib::TAttrib<float> &) const;

    unsigned int Num_Whoosh_Speed_Pedestrian() const;

    bool Set_Whoosh_Speed_Pedestrian(const float &, unsigned int);

private:
    static unsigned int GetLayoutSize();

    static const aud_whooshby &ConvertFromInstance(const Attrib::Instance &);

    static aud_whooshby &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_WHOOSHBY_H

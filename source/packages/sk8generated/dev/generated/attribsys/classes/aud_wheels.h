// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_wheels: generated accessors for the "aud_wheels" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_WHEELS_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_WHEELS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Audio tuning of the skateboard's wheels: the grain files for the wheels in the air and in a
/// manual, the maximum speed, and the notch and shelf filter settings with the wheels moving toward
/// or away from the listener; read by Sk8::Audio::SFXObj_Wheels (constructor, UpdateVoices).
class aud_wheels : private Attrib::Instance
{
    typedef const char *TypeOf_GrainFile_Wheels_In_Air;
    typedef const char *TypeOf_GrainFile_Wheels_In_Manual;
    typedef float TypeOf_MaxSpeed;
    typedef int TypeOf_Notch_Frequency_Wheels_Away;
    typedef int TypeOf_Notch_Frequency_Wheels_Toward;
    typedef float TypeOf_Notch_Gain;
    typedef float TypeOf_Notch_Q;
    typedef int TypeOf_Shelf_Frequency;
    typedef float TypeOf_Shelf_Gain_Wheels_Away;
    typedef float TypeOf_Shelf_Gain_Wheels_Toward;

public:
    // 0x82919900
    static unsigned __int64 ClassKey()
    {
        return 0x6F8E34796CBBE4BBull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    aud_wheels(unsigned __int64, unsigned int);

    aud_wheels(const Attrib::RefSpec &, unsigned int);

    aud_wheels(const Attrib::Instance &);

    // 0x829198B0
    aud_wheels(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x829198F0
    ~aud_wheels()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x829270C8
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x829198F8
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_wheels &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_wheels &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_wheels &) const;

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

    // 0x82919920
    const char *const &GrainFile_Wheels_In_Air() const
    {
        const TypeOf_GrainFile_Wheels_In_Air *value = static_cast<const TypeOf_GrainFile_Wheels_In_Air *>(GetAttributePointer(0x044FB3ECB9FCB35Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GrainFile_Wheels_In_Air *>(Attrib::DefaultDataArea(sizeof(TypeOf_GrainFile_Wheels_In_Air)));
    }

    bool GrainFile_Wheels_In_Air(const char *&) const;

    bool GrainFile_Wheels_In_Air(Attrib::TAttrib<char const *> &) const;

    bool Set_GrainFile_Wheels_In_Air(const char *const &);

    // 0x82919980
    const char *const &GrainFile_Wheels_In_Manual() const
    {
        const TypeOf_GrainFile_Wheels_In_Manual *value = static_cast<const TypeOf_GrainFile_Wheels_In_Manual *>(GetAttributePointer(0x243117D2CD2EDC70ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GrainFile_Wheels_In_Manual *>(Attrib::DefaultDataArea(sizeof(TypeOf_GrainFile_Wheels_In_Manual)));
    }

    bool GrainFile_Wheels_In_Manual(const char *&) const;

    bool GrainFile_Wheels_In_Manual(Attrib::TAttrib<char const *> &) const;

    bool Set_GrainFile_Wheels_In_Manual(const char *const &);

    // 0x829199E0
    const float &MaxSpeed() const
    {
        const TypeOf_MaxSpeed *value = static_cast<const TypeOf_MaxSpeed *>(GetAttributePointer(0x4890392C91829954ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxSpeed)));
    }

    bool MaxSpeed(float &) const;

    bool MaxSpeed(Attrib::TAttrib<float> &) const;

    bool Set_MaxSpeed(const float &);

    // 0x82919A40
    const int &Notch_Frequency_Wheels_Away() const
    {
        const TypeOf_Notch_Frequency_Wheels_Away *value = static_cast<const TypeOf_Notch_Frequency_Wheels_Away *>(GetAttributePointer(0xCB85086FA8B931A1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Notch_Frequency_Wheels_Away *>(Attrib::DefaultDataArea(sizeof(TypeOf_Notch_Frequency_Wheels_Away)));
    }

    bool Notch_Frequency_Wheels_Away(int &) const;

    bool Notch_Frequency_Wheels_Away(Attrib::TAttrib<int> &) const;

    bool Set_Notch_Frequency_Wheels_Away(const int &);

    // 0x82919AA0
    const int &Notch_Frequency_Wheels_Toward() const
    {
        const TypeOf_Notch_Frequency_Wheels_Toward *value = static_cast<const TypeOf_Notch_Frequency_Wheels_Toward *>(GetAttributePointer(0x5DDF8C07AC1D35C4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Notch_Frequency_Wheels_Toward *>(Attrib::DefaultDataArea(sizeof(TypeOf_Notch_Frequency_Wheels_Toward)));
    }

    bool Notch_Frequency_Wheels_Toward(int &) const;

    bool Notch_Frequency_Wheels_Toward(Attrib::TAttrib<int> &) const;

    bool Set_Notch_Frequency_Wheels_Toward(const int &);

    // 0x82919B00
    const float &Notch_Gain() const
    {
        const TypeOf_Notch_Gain *value = static_cast<const TypeOf_Notch_Gain *>(GetAttributePointer(0x3EC2F1716EF20A56ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Notch_Gain *>(Attrib::DefaultDataArea(sizeof(TypeOf_Notch_Gain)));
    }

    bool Notch_Gain(float &) const;

    bool Notch_Gain(Attrib::TAttrib<float> &) const;

    bool Set_Notch_Gain(const float &);

    // 0x82919B60
    const float &Notch_Q() const
    {
        const TypeOf_Notch_Q *value = static_cast<const TypeOf_Notch_Q *>(GetAttributePointer(0xCF8F01B573765924ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Notch_Q *>(Attrib::DefaultDataArea(sizeof(TypeOf_Notch_Q)));
    }

    bool Notch_Q(float &) const;

    bool Notch_Q(Attrib::TAttrib<float> &) const;

    bool Set_Notch_Q(const float &);

    // 0x82919BC0
    const int &Shelf_Frequency() const
    {
        const TypeOf_Shelf_Frequency *value = static_cast<const TypeOf_Shelf_Frequency *>(GetAttributePointer(0xE7759E1A690900F2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Shelf_Frequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_Shelf_Frequency)));
    }

    bool Shelf_Frequency(int &) const;

    bool Shelf_Frequency(Attrib::TAttrib<int> &) const;

    bool Set_Shelf_Frequency(const int &);

    // 0x82919C20
    const float &Shelf_Gain_Wheels_Away() const
    {
        const TypeOf_Shelf_Gain_Wheels_Away *value = static_cast<const TypeOf_Shelf_Gain_Wheels_Away *>(GetAttributePointer(0x28F57A87418A5CF3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Shelf_Gain_Wheels_Away *>(Attrib::DefaultDataArea(sizeof(TypeOf_Shelf_Gain_Wheels_Away)));
    }

    bool Shelf_Gain_Wheels_Away(float &) const;

    bool Shelf_Gain_Wheels_Away(Attrib::TAttrib<float> &) const;

    bool Set_Shelf_Gain_Wheels_Away(const float &);

    // 0x82919C80
    const float &Shelf_Gain_Wheels_Toward() const
    {
        const TypeOf_Shelf_Gain_Wheels_Toward *value = static_cast<const TypeOf_Shelf_Gain_Wheels_Toward *>(GetAttributePointer(0x23B41479F58EFF7Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Shelf_Gain_Wheels_Toward *>(Attrib::DefaultDataArea(sizeof(TypeOf_Shelf_Gain_Wheels_Toward)));
    }

    bool Shelf_Gain_Wheels_Toward(float &) const;

    bool Shelf_Gain_Wheels_Toward(Attrib::TAttrib<float> &) const;

    bool Set_Shelf_Gain_Wheels_Toward(const float &);

private:
    static unsigned int GetLayoutSize();

    static const aud_wheels &ConvertFromInstance(const Attrib::Instance &);

    static aud_wheels &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_WHEELS_H

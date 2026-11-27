// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_clothing: generated accessors for the "aud_clothing" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_CLOTHING_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_CLOTHING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/classes/aud_clothing_hash.h"
#include "generated/attribsys/classes/aud_contacts_hash.h"
#include "generated/attribsys/classes/aud_grunts_hash.h"
#include "generated/attribsys/classes/aud_pedestrian_hash.h"
#include "generated/attribsys/classes/aud_rails_hash.h"
#include "generated/attribsys/classes/aud_skateboard_hash.h"
#include "singletons/thepausemanager.h"
namespace Attrib {
namespace Gen {

/// Audio tuning of the skater's clothing sounds (Sk8::Audio::SFXObj_Clothing): clothes flapping in
/// the wind (enable, flap, main and wind volumes, the player speed range), and whether the falls,
/// push and trick foley play, with the maximum tumble speed for falls; created by SFXObj_Clothing
/// and Sk8::GlobalAttributeCollection (aud_clothing_default), also read by
/// Sk8::Audio::SFXObj_Tricks.
class aud_clothing : private Attrib::Instance
{
    typedef bool TypeOf_Flapping_Enabled;
    typedef float TypeOf_Flapping_Flap_Vol;
    typedef float TypeOf_Flapping_Main_Vol;
    typedef float TypeOf_Flapping_Wind_Vol;
    typedef bool TypeOf_Foley_Falls_Enabled;
    typedef bool TypeOf_Foley_Push_Enabled;
    typedef float TypeOf_Max_Player_Speed;
    typedef float TypeOf_Max_Tumble_Speed;
    typedef int TypeOf_Min_Player_Speed;
    typedef bool TypeOf_Tricks_Foley_Enabled;

public:
    // 0x829191C0
    static unsigned __int64 ClassKey()
    {
        return 0xA867FBE3454326FFull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830ABB28
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_clothing");
    }

    static void operator delete(void *, void *);

    // 0x830ABBA0
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_clothing");
    }

    // 0x830ABC20
    aud_clothing(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_clothing(const Attrib::RefSpec &, unsigned int);

    aud_clothing(const Attrib::Instance &);

    // 0x82919170
    aud_clothing(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x829191B0
    ~aud_clothing()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x829268F0
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x829191B8
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_clothing &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_clothing &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_clothing &) const;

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

    // 0x829191E0
    const bool &Flapping_Enabled() const
    {
        const TypeOf_Flapping_Enabled *value = static_cast<const TypeOf_Flapping_Enabled *>(GetAttributePointer(0x68F1B2576C4BF05Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Flapping_Enabled *>(Attrib::DefaultDataArea(sizeof(TypeOf_Flapping_Enabled)));
    }

    bool Flapping_Enabled(bool &) const;

    bool Flapping_Enabled(Attrib::TAttrib<bool> &) const;

    bool Set_Flapping_Enabled(const bool &);

    // 0x82919240
    const float &Flapping_Flap_Vol() const
    {
        const TypeOf_Flapping_Flap_Vol *value = static_cast<const TypeOf_Flapping_Flap_Vol *>(GetAttributePointer(0x88DFB4352B8B9A43ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Flapping_Flap_Vol *>(Attrib::DefaultDataArea(sizeof(TypeOf_Flapping_Flap_Vol)));
    }

    bool Flapping_Flap_Vol(float &) const;

    bool Flapping_Flap_Vol(Attrib::TAttrib<float> &) const;

    bool Set_Flapping_Flap_Vol(const float &);

    // 0x829192A0
    const float &Flapping_Main_Vol() const
    {
        const TypeOf_Flapping_Main_Vol *value = static_cast<const TypeOf_Flapping_Main_Vol *>(GetAttributePointer(0x4CE8A9AAB849E571ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Flapping_Main_Vol *>(Attrib::DefaultDataArea(sizeof(TypeOf_Flapping_Main_Vol)));
    }

    bool Flapping_Main_Vol(float &) const;

    bool Flapping_Main_Vol(Attrib::TAttrib<float> &) const;

    bool Set_Flapping_Main_Vol(const float &);

    // 0x82919300
    const float &Flapping_Wind_Vol() const
    {
        const TypeOf_Flapping_Wind_Vol *value = static_cast<const TypeOf_Flapping_Wind_Vol *>(GetAttributePointer(0xC57CAA5EE5FAD437ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Flapping_Wind_Vol *>(Attrib::DefaultDataArea(sizeof(TypeOf_Flapping_Wind_Vol)));
    }

    bool Flapping_Wind_Vol(float &) const;

    bool Flapping_Wind_Vol(Attrib::TAttrib<float> &) const;

    bool Set_Flapping_Wind_Vol(const float &);

    // 0x82919360
    const bool &Foley_Falls_Enabled() const
    {
        const TypeOf_Foley_Falls_Enabled *value = static_cast<const TypeOf_Foley_Falls_Enabled *>(GetAttributePointer(0xE1EA210F3CB3F8B8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foley_Falls_Enabled *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foley_Falls_Enabled)));
    }

    bool Foley_Falls_Enabled(bool &) const;

    bool Foley_Falls_Enabled(Attrib::TAttrib<bool> &) const;

    bool Set_Foley_Falls_Enabled(const bool &);

    // 0x829193C0
    const bool &Foley_Push_Enabled() const
    {
        const TypeOf_Foley_Push_Enabled *value = static_cast<const TypeOf_Foley_Push_Enabled *>(GetAttributePointer(0x91E69D3AC71F1D7Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foley_Push_Enabled *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foley_Push_Enabled)));
    }

    bool Foley_Push_Enabled(bool &) const;

    bool Foley_Push_Enabled(Attrib::TAttrib<bool> &) const;

    bool Set_Foley_Push_Enabled(const bool &);

    // 0x82919420
    const float &Max_Player_Speed() const
    {
        const TypeOf_Max_Player_Speed *value = static_cast<const TypeOf_Max_Player_Speed *>(GetAttributePointer(0x2C87053B353D0804ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Max_Player_Speed *>(Attrib::DefaultDataArea(sizeof(TypeOf_Max_Player_Speed)));
    }

    bool Max_Player_Speed(float &) const;

    bool Max_Player_Speed(Attrib::TAttrib<float> &) const;

    bool Set_Max_Player_Speed(const float &);

    // 0x82919480
    const float &Max_Tumble_Speed() const
    {
        const TypeOf_Max_Tumble_Speed *value = static_cast<const TypeOf_Max_Tumble_Speed *>(GetAttributePointer(0x0A9A9BD1150FE838ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Max_Tumble_Speed *>(Attrib::DefaultDataArea(sizeof(TypeOf_Max_Tumble_Speed)));
    }

    bool Max_Tumble_Speed(float &) const;

    bool Max_Tumble_Speed(Attrib::TAttrib<float> &) const;

    bool Set_Max_Tumble_Speed(const float &);

    // 0x829194E0
    const int &Min_Player_Speed() const
    {
        const TypeOf_Min_Player_Speed *value = static_cast<const TypeOf_Min_Player_Speed *>(GetAttributePointer(0xD86B0A9A844E9468ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Min_Player_Speed *>(Attrib::DefaultDataArea(sizeof(TypeOf_Min_Player_Speed)));
    }

    bool Min_Player_Speed(int &) const;

    bool Min_Player_Speed(Attrib::TAttrib<int> &) const;

    bool Set_Min_Player_Speed(const int &);

    // 0x82919540
    const bool &Tricks_Foley_Enabled() const
    {
        const TypeOf_Tricks_Foley_Enabled *value = static_cast<const TypeOf_Tricks_Foley_Enabled *>(GetAttributePointer(0xF55EAEC1E5C84069ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Tricks_Foley_Enabled *>(Attrib::DefaultDataArea(sizeof(TypeOf_Tricks_Foley_Enabled)));
    }

    bool Tricks_Foley_Enabled(bool &) const;

    bool Tricks_Foley_Enabled(Attrib::TAttrib<bool> &) const;

    bool Set_Tricks_Foley_Enabled(const bool &);

private:
    static unsigned int GetLayoutSize();

    static const aud_clothing &ConvertFromInstance(const Attrib::Instance &);

    static aud_clothing &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_CLOTHING_H

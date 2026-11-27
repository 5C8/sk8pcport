// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_treatments: generated accessors for the "aud_treatments" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_TREATMENTS_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_TREATMENTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/classes/aud_collisions_hash.h"
namespace Attrib {
namespace Gen {

/// Volumes of the audio treatments (Sk8::Audio::SFXObj_Treatments): bail, big reverb, new trick,
/// out of bounds, own the spot, personal best, pre-land whoosh, rumble and wind; created by
/// Sk8::GlobalAttributeCollection (aud_treatments_default), read by SFXObj_Treatments
/// (ProcessUpdate, UpdateParams).
class aud_treatments : private Attrib::Instance
{
    typedef int TypeOf_volume_bail;
    typedef int TypeOf_volume_bigvrb;
    typedef int TypeOf_volume_newtrick;
    typedef int TypeOf_volume_outofbound;
    typedef int TypeOf_volume_ownspot;
    typedef int TypeOf_volume_PB;
    typedef int TypeOf_volume_prelandwhoosh;
    typedef int TypeOf_volume_rumble;
    typedef int TypeOf_volume_wind;

public:
    // 0x830A2498
    static unsigned __int64 ClassKey()
    {
        return 0x3A06E31D324D213Aull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AC7C8
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_treatments");
    }

    static void operator delete(void *, void *);

    // 0x830AC840
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_treatments");
    }

    // 0x830AC8C0
    aud_treatments(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_treatments(const Attrib::RefSpec &, unsigned int);

    aud_treatments(const Attrib::Instance &);

    aud_treatments(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2490
    ~aud_treatments()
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

    const aud_treatments &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_treatments &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_treatments &) const;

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

    // 0x8291FEF0
    const int &volume_bail() const
    {
        const TypeOf_volume_bail *value = static_cast<const TypeOf_volume_bail *>(GetAttributePointer(0xFAA7C67117ABDCA4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_volume_bail *>(Attrib::DefaultDataArea(sizeof(TypeOf_volume_bail)));
    }

    bool volume_bail(int &) const;

    bool volume_bail(Attrib::TAttrib<int> &) const;

    bool Set_volume_bail(const int &);

    // 0x8291FF50
    const int &volume_bigvrb() const
    {
        const TypeOf_volume_bigvrb *value = static_cast<const TypeOf_volume_bigvrb *>(GetAttributePointer(0x198CDF44C971C07Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_volume_bigvrb *>(Attrib::DefaultDataArea(sizeof(TypeOf_volume_bigvrb)));
    }

    bool volume_bigvrb(int &) const;

    bool volume_bigvrb(Attrib::TAttrib<int> &) const;

    bool Set_volume_bigvrb(const int &);

    // 0x8291FFB0
    const int &volume_newtrick() const
    {
        const TypeOf_volume_newtrick *value = static_cast<const TypeOf_volume_newtrick *>(GetAttributePointer(0xE5DDA82612B2C8FCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_volume_newtrick *>(Attrib::DefaultDataArea(sizeof(TypeOf_volume_newtrick)));
    }

    bool volume_newtrick(int &) const;

    bool volume_newtrick(Attrib::TAttrib<int> &) const;

    bool Set_volume_newtrick(const int &);

    // 0x82920010
    const int &volume_outofbound() const
    {
        const TypeOf_volume_outofbound *value = static_cast<const TypeOf_volume_outofbound *>(GetAttributePointer(0xE4BC6FE030A553C4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_volume_outofbound *>(Attrib::DefaultDataArea(sizeof(TypeOf_volume_outofbound)));
    }

    bool volume_outofbound(int &) const;

    bool volume_outofbound(Attrib::TAttrib<int> &) const;

    bool Set_volume_outofbound(const int &);

    // 0x82920070
    const int &volume_ownspot() const
    {
        const TypeOf_volume_ownspot *value = static_cast<const TypeOf_volume_ownspot *>(GetAttributePointer(0x7F8D90336A953ADFull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_volume_ownspot *>(Attrib::DefaultDataArea(sizeof(TypeOf_volume_ownspot)));
    }

    bool volume_ownspot(int &) const;

    bool volume_ownspot(Attrib::TAttrib<int> &) const;

    bool Set_volume_ownspot(const int &);

    // 0x829200D0
    const int &volume_PB() const
    {
        const TypeOf_volume_PB *value = static_cast<const TypeOf_volume_PB *>(GetAttributePointer(0x4DE3E4A5793A7C34ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_volume_PB *>(Attrib::DefaultDataArea(sizeof(TypeOf_volume_PB)));
    }

    bool volume_PB(int &) const;

    bool volume_PB(Attrib::TAttrib<int> &) const;

    bool Set_volume_PB(const int &);

    // 0x82920130
    const int &volume_prelandwhoosh() const
    {
        const TypeOf_volume_prelandwhoosh *value = static_cast<const TypeOf_volume_prelandwhoosh *>(GetAttributePointer(0x32F9111CBF746F34ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_volume_prelandwhoosh *>(Attrib::DefaultDataArea(sizeof(TypeOf_volume_prelandwhoosh)));
    }

    bool volume_prelandwhoosh(int &) const;

    bool volume_prelandwhoosh(Attrib::TAttrib<int> &) const;

    bool Set_volume_prelandwhoosh(const int &);

    // 0x82920190
    const int &volume_rumble() const
    {
        const TypeOf_volume_rumble *value = static_cast<const TypeOf_volume_rumble *>(GetAttributePointer(0xA949BAF1C239C13Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_volume_rumble *>(Attrib::DefaultDataArea(sizeof(TypeOf_volume_rumble)));
    }

    bool volume_rumble(int &) const;

    bool volume_rumble(Attrib::TAttrib<int> &) const;

    bool Set_volume_rumble(const int &);

    // 0x829201F0
    const int &volume_wind() const
    {
        const TypeOf_volume_wind *value = static_cast<const TypeOf_volume_wind *>(GetAttributePointer(0x1F11951C2AF58CC7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_volume_wind *>(Attrib::DefaultDataArea(sizeof(TypeOf_volume_wind)));
    }

    bool volume_wind(int &) const;

    bool volume_wind(Attrib::TAttrib<int> &) const;

    bool Set_volume_wind(const int &);

private:
    static unsigned int GetLayoutSize();

    static const aud_treatments &ConvertFromInstance(const Attrib::Instance &);

    static aud_treatments &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_TREATMENTS_H

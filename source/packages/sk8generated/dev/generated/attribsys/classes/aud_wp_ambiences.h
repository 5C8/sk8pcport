// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_wp_ambiences: generated accessors for the "aud_wp_ambiences" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_WP_AMBIENCES_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_WP_AMBIENCES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// One world-painted ambience: its id, volume and fade-in and fade-out times; read by
/// Sk8::Audio::SFXObj_Ambience (ChangeAmbience, UpdateAmbience, UpdateParams).
class aud_wp_ambiences : private Attrib::Instance
{
    typedef float TypeOf_fade_in_time;
    typedef float TypeOf_fade_out_time;
    typedef int TypeOf_id;
    typedef float TypeOf_volume;

public:
    // 0x8291B198
    static unsigned __int64 ClassKey()
    {
        return 0x656AAE7BB40F6C7Full;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82927640
    aud_wp_ambiences(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_wp_ambiences(const Attrib::RefSpec &, unsigned int);

    aud_wp_ambiences(const Attrib::Instance &);

    aud_wp_ambiences(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x8291B190
    ~aud_wp_ambiences()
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

    const aud_wp_ambiences &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_wp_ambiences &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_wp_ambiences &) const;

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

    // 0x8291B1B8
    const float &fade_in_time() const
    {
        const TypeOf_fade_in_time *value = static_cast<const TypeOf_fade_in_time *>(GetAttributePointer(0x2E2ABEBF53F107ECull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fade_in_time *>(Attrib::DefaultDataArea(sizeof(TypeOf_fade_in_time)));
    }

    bool fade_in_time(float &) const;

    bool fade_in_time(Attrib::TAttrib<float> &) const;

    bool Set_fade_in_time(const float &);

    // 0x8291B218
    const float &fade_out_time() const
    {
        const TypeOf_fade_out_time *value = static_cast<const TypeOf_fade_out_time *>(GetAttributePointer(0x17C3EB9C543E1210ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fade_out_time *>(Attrib::DefaultDataArea(sizeof(TypeOf_fade_out_time)));
    }

    bool fade_out_time(float &) const;

    bool fade_out_time(Attrib::TAttrib<float> &) const;

    bool Set_fade_out_time(const float &);

    // 0x8291B278
    const int &id() const
    {
        const TypeOf_id *value = static_cast<const TypeOf_id *>(GetAttributePointer(0x4042D2F96C4E4B8Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_id *>(Attrib::DefaultDataArea(sizeof(TypeOf_id)));
    }

    bool id(int &) const;

    bool id(Attrib::TAttrib<int> &) const;

    bool Set_id(const int &);

    // 0x8291B2D8
    const float &volume() const
    {
        const TypeOf_volume *value = static_cast<const TypeOf_volume *>(GetAttributePointer(0x4D518FDEBF91B7FEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_volume)));
    }

    bool volume(float &) const;

    bool volume(Attrib::TAttrib<float> &) const;

    bool Set_volume(const float &);

private:
    static unsigned int GetLayoutSize();

    static const aud_wp_ambiences &ConvertFromInstance(const Attrib::Instance &);

    static aud_wp_ambiences &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_WP_AMBIENCES_H

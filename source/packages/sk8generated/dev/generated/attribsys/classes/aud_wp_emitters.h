// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_wp_emitters: generated accessors for the "aud_wp_emitters" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_WP_EMITTERS_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_WP_EMITTERS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// The random sound emitters of a world-painted area: the emitter collections (emitters) with their
/// weights and the minimum and maximum time between two emitters; read by Sk8::Audio::EmitterSystem
/// (ChangeEmitters, ChooseTimeForNextRandomEmitter).
class aud_wp_emitters : private Attrib::Instance
{
    typedef Attrib::RefSpec TypeOf_emitters;
    typedef float TypeOf_max_time;
    typedef float TypeOf_min_time;
    typedef int TypeOf_weight;

public:
    // 0x828C7030
    static unsigned __int64 ClassKey()
    {
        return 0x39A2DE0232912CE5ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x828D16D0
    aud_wp_emitters(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_wp_emitters(const Attrib::RefSpec &, unsigned int);

    aud_wp_emitters(const Attrib::Instance &);

    aud_wp_emitters(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x828C7028
    ~aud_wp_emitters()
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

    const aud_wp_emitters &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_wp_emitters &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_wp_emitters &) const;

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

    // 0x828C7050
    const Attrib::RefSpec &emitters(unsigned int index) const
    {
        const TypeOf_emitters *value = static_cast<const TypeOf_emitters *>(GetAttributePointer(0x5CA06CA086D8F953ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_emitters *>(Attrib::DefaultDataArea(sizeof(TypeOf_emitters)));
    }

    bool emitters(Attrib::RefSpec &, unsigned int) const;

    bool emitters(Attrib::TAttrib<Attrib::RefSpec> &) const;

    // 0x828C70B0
    unsigned int Num_emitters() const
    {
        return Get(0x5CA06CA086D8F953ull).GetLength();
    }

    bool Set_emitters(const Attrib::RefSpec &, unsigned int);

    // 0x828C7120
    const float &max_time() const
    {
        const TypeOf_max_time *value = static_cast<const TypeOf_max_time *>(GetAttributePointer(0xA306BD1F4023A642ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_max_time *>(Attrib::DefaultDataArea(sizeof(TypeOf_max_time)));
    }

    bool max_time(float &) const;

    bool max_time(Attrib::TAttrib<float> &) const;

    bool Set_max_time(const float &);

    // 0x828C7180
    const float &min_time() const
    {
        const TypeOf_min_time *value = static_cast<const TypeOf_min_time *>(GetAttributePointer(0xB1E6821F7F31E517ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_min_time *>(Attrib::DefaultDataArea(sizeof(TypeOf_min_time)));
    }

    bool min_time(float &) const;

    bool min_time(Attrib::TAttrib<float> &) const;

    bool Set_min_time(const float &);

    // 0x828C71E0
    const int &weight(unsigned int index) const
    {
        const TypeOf_weight *value = static_cast<const TypeOf_weight *>(GetAttributePointer(0x07DDABF96E5F2731ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_weight *>(Attrib::DefaultDataArea(sizeof(TypeOf_weight)));
    }

    bool weight(int &, unsigned int) const;

    bool weight(Attrib::TAttrib<int> &) const;

    // 0x828C7240
    unsigned int Num_weight() const
    {
        return Get(0x07DDABF96E5F2731ull).GetLength();
    }

    bool Set_weight(const int &, unsigned int);

private:
    static unsigned int GetLayoutSize();

    static const aud_wp_emitters &ConvertFromInstance(const Attrib::Instance &);

    static aud_wp_emitters &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_WP_EMITTERS_H

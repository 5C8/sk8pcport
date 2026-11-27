// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_flange: generated accessors for the "aud_flange" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_FLANGE_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_FLANGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Audio flange effect parameters: the delay line's time, feedback and LFO depth and frequency, and
/// the notch filter's frequency, gain, Q and LFO depth and frequency.
class aud_flange : private Attrib::Instance
{
    typedef float TypeOf_delay_feedback;
    typedef float TypeOf_delay_lfo_depth;
    typedef float TypeOf_delay_lfo_freq;
    typedef float TypeOf_delay_time;
    typedef float TypeOf_notch_frequency;
    typedef float TypeOf_notch_gain;
    typedef float TypeOf_notch_lfo_depth;
    typedef float TypeOf_notch_lfo_freq;
    typedef float TypeOf_notch_q;

public:
    // 0x82915850
    static unsigned __int64 ClassKey()
    {
        return 0x4CDD7CDC1A955D5Cull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82925D90
    aud_flange(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_flange(const Attrib::RefSpec &, unsigned int);

    aud_flange(const Attrib::Instance &);

    // 0x829157B0
    aud_flange(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x829157F0
    ~aud_flange()
    {
    }

    unsigned __int64 GetClass() const;

    // 0x82915800
    const Attrib::Instance &GetBase() const
    {
        return *this;
    }

    // 0x829157F8
    Attrib::Instance &GetBase()
    {
        return *this;
    }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x82925E08
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x82915808
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    // 0x82915810
    const aud_flange &operator=(const Attrib::Instance &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    // 0x82925E68
    const aud_flange &operator=(const aud_flange &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_flange &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_flange &) const;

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

    // 0x82915870
    const float &delay_feedback() const
    {
        const TypeOf_delay_feedback *value = static_cast<const TypeOf_delay_feedback *>(GetAttributePointer(0x9024FC56E2314F9Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_delay_feedback *>(Attrib::DefaultDataArea(sizeof(TypeOf_delay_feedback)));
    }

    bool delay_feedback(float &) const;

    bool delay_feedback(Attrib::TAttrib<float> &) const;

    bool Set_delay_feedback(const float &);

    // 0x829158D0
    const float &delay_lfo_depth() const
    {
        const TypeOf_delay_lfo_depth *value = static_cast<const TypeOf_delay_lfo_depth *>(GetAttributePointer(0xD10D7F661896AC30ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_delay_lfo_depth *>(Attrib::DefaultDataArea(sizeof(TypeOf_delay_lfo_depth)));
    }

    bool delay_lfo_depth(float &) const;

    bool delay_lfo_depth(Attrib::TAttrib<float> &) const;

    bool Set_delay_lfo_depth(const float &);

    // 0x82915930
    const float &delay_lfo_freq() const
    {
        const TypeOf_delay_lfo_freq *value = static_cast<const TypeOf_delay_lfo_freq *>(GetAttributePointer(0x9C890EC62D3BC5C6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_delay_lfo_freq *>(Attrib::DefaultDataArea(sizeof(TypeOf_delay_lfo_freq)));
    }

    bool delay_lfo_freq(float &) const;

    bool delay_lfo_freq(Attrib::TAttrib<float> &) const;

    bool Set_delay_lfo_freq(const float &);

    // 0x82915990
    const float &delay_time() const
    {
        const TypeOf_delay_time *value = static_cast<const TypeOf_delay_time *>(GetAttributePointer(0xEDEE41D561FA8CE5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_delay_time *>(Attrib::DefaultDataArea(sizeof(TypeOf_delay_time)));
    }

    bool delay_time(float &) const;

    bool delay_time(Attrib::TAttrib<float> &) const;

    bool Set_delay_time(const float &);

    // 0x829159F0
    const float &notch_frequency() const
    {
        const TypeOf_notch_frequency *value = static_cast<const TypeOf_notch_frequency *>(GetAttributePointer(0xCD44B25FAD9E48D9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_notch_frequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_notch_frequency)));
    }

    bool notch_frequency(float &) const;

    bool notch_frequency(Attrib::TAttrib<float> &) const;

    bool Set_notch_frequency(const float &);

    // 0x82915A50
    const float &notch_gain() const
    {
        const TypeOf_notch_gain *value = static_cast<const TypeOf_notch_gain *>(GetAttributePointer(0x7D3294EC1C443CBDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_notch_gain *>(Attrib::DefaultDataArea(sizeof(TypeOf_notch_gain)));
    }

    bool notch_gain(float &) const;

    bool notch_gain(Attrib::TAttrib<float> &) const;

    bool Set_notch_gain(const float &);

    // 0x82915AB0
    const float &notch_lfo_depth() const
    {
        const TypeOf_notch_lfo_depth *value = static_cast<const TypeOf_notch_lfo_depth *>(GetAttributePointer(0x3C0376079AD9A56Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_notch_lfo_depth *>(Attrib::DefaultDataArea(sizeof(TypeOf_notch_lfo_depth)));
    }

    bool notch_lfo_depth(float &) const;

    bool notch_lfo_depth(Attrib::TAttrib<float> &) const;

    bool Set_notch_lfo_depth(const float &);

    // 0x82915B10
    const float &notch_lfo_freq() const
    {
        const TypeOf_notch_lfo_freq *value = static_cast<const TypeOf_notch_lfo_freq *>(GetAttributePointer(0x113F78E17495296Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_notch_lfo_freq *>(Attrib::DefaultDataArea(sizeof(TypeOf_notch_lfo_freq)));
    }

    bool notch_lfo_freq(float &) const;

    bool notch_lfo_freq(Attrib::TAttrib<float> &) const;

    bool Set_notch_lfo_freq(const float &);

    // 0x82915B70
    const float &notch_q() const
    {
        const TypeOf_notch_q *value = static_cast<const TypeOf_notch_q *>(GetAttributePointer(0xDE9BF5C10AB2C866ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_notch_q *>(Attrib::DefaultDataArea(sizeof(TypeOf_notch_q)));
    }

    bool notch_q(float &) const;

    bool notch_q(Attrib::TAttrib<float> &) const;

    bool Set_notch_q(const float &);

private:
    static unsigned int GetLayoutSize();

    static const aud_flange &ConvertFromInstance(const Attrib::Instance &);

    static aud_flange &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_FLANGE_H

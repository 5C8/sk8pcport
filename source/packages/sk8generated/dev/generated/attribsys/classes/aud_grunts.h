// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_grunts: generated accessors for the "aud_grunts" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_GRUNTS_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_GRUNTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Tuning of the skater's grunts: the minimum time in the air before one and the number of grunts
/// of each level (num_L1 to num_L3); held by Sk8::GlobalAttributeCollection (aud_grunts_default).
class aud_grunts : private Attrib::Instance
{
    typedef float TypeOf_MinTimeInAir;
    typedef int TypeOf_num_L1;
    typedef int TypeOf_num_L2;
    typedef int TypeOf_num_L3;

public:
    // 0x830A2448
    static unsigned __int64 ClassKey()
    {
        return 0xAB4229EB96B2D7F6ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AC4E8
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_grunts");
    }

    static void operator delete(void *, void *);

    // 0x830AC560
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_grunts");
    }

    // 0x830AC5E0
    aud_grunts(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_grunts(const Attrib::RefSpec &, unsigned int);

    aud_grunts(const Attrib::Instance &);

    aud_grunts(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2440
    ~aud_grunts()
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

    const aud_grunts &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_grunts &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_grunts &) const;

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

    const float &MinTimeInAir() const;

    bool MinTimeInAir(float &) const;

    bool MinTimeInAir(Attrib::TAttrib<float> &) const;

    bool Set_MinTimeInAir(const float &);

    const int &num_L1() const;

    bool num_L1(int &) const;

    bool num_L1(Attrib::TAttrib<int> &) const;

    bool Set_num_L1(const int &);

    const int &num_L2() const;

    bool num_L2(int &) const;

    bool num_L2(Attrib::TAttrib<int> &) const;

    bool Set_num_L2(const int &);

    const int &num_L3() const;

    bool num_L3(int &) const;

    bool num_L3(Attrib::TAttrib<int> &) const;

    bool Set_num_L3(const int &);

private:
    static unsigned int GetLayoutSize();

    static const aud_grunts &ConvertFromInstance(const Attrib::Instance &);

    static aud_grunts &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_GRUNTS_H

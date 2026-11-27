// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_wp_ambience_test: generated accessors for the "aud_wp_ambience_test" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_WP_AMBIENCE_TEST_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_WP_AMBIENCE_TEST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Test override of the world-painted ambience: the ambience to play (test_ambience); held by
/// Sk8::GlobalAttributeCollection (aud_wp_ambience_test_default) and read by
/// Sk8::Audio::SFXObj_Ambience::GetAmbienceKey.
class aud_wp_ambience_test : private Attrib::Instance
{
    typedef int TypeOf_test_ambience;

public:
    // 0x830A2470
    static unsigned __int64 ClassKey()
    {
        return 0xD1807A173C8721CFull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AC658
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_wp_ambience_test");
    }

    static void operator delete(void *, void *);

    // 0x830AC6D0
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_wp_ambience_test");
    }

    // 0x830AC750
    aud_wp_ambience_test(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_wp_ambience_test(const Attrib::RefSpec &, unsigned int);

    aud_wp_ambience_test(const Attrib::Instance &);

    aud_wp_ambience_test(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2468
    ~aud_wp_ambience_test()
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

    const aud_wp_ambience_test &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_wp_ambience_test &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_wp_ambience_test &) const;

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

    // 0x8291B130
    const int &test_ambience() const
    {
        const TypeOf_test_ambience *value = static_cast<const TypeOf_test_ambience *>(GetAttributePointer(0xA7BCD60FF7ECDE26ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_test_ambience *>(Attrib::DefaultDataArea(sizeof(TypeOf_test_ambience)));
    }

    bool test_ambience(int &) const;

    bool test_ambience(Attrib::TAttrib<int> &) const;

    bool Set_test_ambience(const int &);

private:
    static unsigned int GetLayoutSize();

    static const aud_wp_ambience_test &ConvertFromInstance(const Attrib::Instance &);

    static aud_wp_ambience_test &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_WP_AMBIENCE_TEST_H

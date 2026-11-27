// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_reverb_test: generated accessors for the "aud_reverb_test" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_REVERB_TEST_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_REVERB_TEST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/classes/aud_flange_hash.h"
namespace Attrib {
namespace Gen {

/// Test override of the reverb: whether the test is used (UseTest) and the reverb type to test
/// (ReverbType); class key built by Sk8::Audio::SFXObj_Reverb (GetReverbKey reads UseTest,
/// TestVerbs reads ReverbType).
class aud_reverb_test : private Attrib::Instance
{
    typedef int TypeOf_ReverbType;
    typedef bool TypeOf_UseTest;

public:
    // 0x829212D0
    static unsigned __int64 ClassKey()
    {
        return 0x162E63D92BED80A8ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x829285B0
    aud_reverb_test(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_reverb_test(const Attrib::RefSpec &, unsigned int);

    aud_reverb_test(const Attrib::Instance &);

    aud_reverb_test(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x829212C8
    ~aud_reverb_test()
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

    const aud_reverb_test &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_reverb_test &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_reverb_test &) const;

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

    // 0x829212F0
    const int &ReverbType() const
    {
        const TypeOf_ReverbType *value = static_cast<const TypeOf_ReverbType *>(GetAttributePointer(0x947AF67B0C893CABull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ReverbType *>(Attrib::DefaultDataArea(sizeof(TypeOf_ReverbType)));
    }

    bool ReverbType(int &) const;

    bool ReverbType(Attrib::TAttrib<int> &) const;

    bool Set_ReverbType(const int &);

    // 0x82921350
    const bool &UseTest() const
    {
        const TypeOf_UseTest *value = static_cast<const TypeOf_UseTest *>(GetAttributePointer(0x5E52B338ACDB170Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_UseTest *>(Attrib::DefaultDataArea(sizeof(TypeOf_UseTest)));
    }

    bool UseTest(bool &) const;

    bool UseTest(Attrib::TAttrib<bool> &) const;

    bool Set_UseTest(const bool &);

private:
    static unsigned int GetLayoutSize();

    static const aud_reverb_test &ConvertFromInstance(const Attrib::Instance &);

    static aud_reverb_test &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_REVERB_TEST_H

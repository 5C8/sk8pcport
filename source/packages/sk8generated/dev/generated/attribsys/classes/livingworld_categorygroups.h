// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::livingworld_categorygroups: generated accessors for the "livingworld_categorygroups" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_CATEGORYGROUPS_H
#define GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_CATEGORYGROUPS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "livingworld/livingworldreflecttypes.h"
#include "generated/attribsys/classes/livingworld.h"
namespace Attrib {
namespace Gen {

/// A living world category group: the entity categories it is made of with their spawn
/// probabilities (Members), read by Sk8::LivingWorld::CensusMan::GetCensusTargetInfo.
class livingworld_categorygroups : private Attrib::Instance
{
    typedef Sk8::LivingWorld::tLWGroupEntry TypeOf_Members;

public:
    // 0x82AC7838
    static unsigned __int64 ClassKey()
    {
        return 0xD4DD1D82B9981BC5ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82AD4620
    livingworld_categorygroups(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    // 0x82AC77A0
    livingworld_categorygroups(const Attrib::RefSpec &refSpec, unsigned int msgPort)
        : Attrib::Instance(refSpec, msgPort)
    {
    }

    livingworld_categorygroups(const Attrib::Instance &);

    // 0x82AC7760
    livingworld_categorygroups(const livingworld_categorygroups &src)
        : Attrib::Instance(src)
    {
    }

    livingworld_categorygroups(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82AC77E0
    ~livingworld_categorygroups()
    {
    }

    unsigned __int64 GetClass() const;

    // 0x82AC77F0
    const Attrib::Instance &GetBase() const
    {
        return *this;
    }

    // 0x82AC77E8
    Attrib::Instance &GetBase()
    {
        return *this;
    }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    void Change(unsigned __int64);

    void Change(const Attrib::RefSpec &);

    void Change(const Attrib::Collection *);

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    // 0x82AC77F8
    const livingworld_categorygroups &operator=(const Attrib::Instance &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    // 0x82AD4698
    const livingworld_categorygroups &operator=(const livingworld_categorygroups &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const livingworld_categorygroups &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const livingworld_categorygroups &) const;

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

    // 0x82AC7858
    const Sk8::LivingWorld::tLWGroupEntry &Members(unsigned int index) const
    {
        const TypeOf_Members *value = static_cast<const TypeOf_Members *>(GetAttributePointer(0xD5E1267E2D715124ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Members *>(Attrib::DefaultDataArea(sizeof(TypeOf_Members)));
    }

    // 0x82AD46D8
    bool Members(Sk8::LivingWorld::tLWGroupEntry &result, unsigned int index) const
    {
        const void *value = GetAttributePointer(0xD5E1267E2D715124ull, index);
        if (value == NULL)
            return false;
        // tLWGroupEntry's implicit assignment: RefSpec::operator= for Category, then the float.
        result = *static_cast<const TypeOf_Members *>(value);
        return true;
    }

    bool Members(Attrib::TAttrib<Sk8::LivingWorld::tLWGroupEntry> &) const;

    // 0x82AC7910
    unsigned int Num_Members() const
    {
        return Get(0xD5E1267E2D715124ull).GetLength();
    }

    bool Set_Members(const Sk8::LivingWorld::tLWGroupEntry &, unsigned int);

private:
    static unsigned int GetLayoutSize();

    static const livingworld_categorygroups &ConvertFromInstance(const Attrib::Instance &);

    static livingworld_categorygroups &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_CATEGORYGROUPS_H

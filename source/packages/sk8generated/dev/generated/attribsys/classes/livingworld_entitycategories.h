// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::livingworld_entitycategories: generated accessors for the "livingworld_entitycategories" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_ENTITYCATEGORIES_H
#define GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_ENTITYCATEGORIES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/classes/livingworld_entities.h"
namespace Attrib {
namespace Gen {

/// One living-world entity category: the member collections it groups (Members); class key built by
/// Sk8::LivingWorld::CensusMan::GetCensusTargetInfo and
/// Sk8::Pedestrian::DoReverseAttribCategoryLookup, which read Members.
class livingworld_entitycategories : private Attrib::Instance
{
    typedef Attrib::RefSpec TypeOf_Members;

public:
    // 0x82AC79C8
    static unsigned __int64 ClassKey()
    {
        return 0xADCB4D6BD3B4F85Eull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82AD4770
    livingworld_entitycategories(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    // 0x82AC7980
    livingworld_entitycategories(const Attrib::RefSpec &refSpec, unsigned int msgPort)
        : Attrib::Instance(refSpec, msgPort)
    {
    }

    livingworld_entitycategories(const Attrib::Instance &);

    livingworld_entitycategories(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82AC79C0
    ~livingworld_entitycategories()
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

    const livingworld_entitycategories &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const livingworld_entitycategories &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const livingworld_entitycategories &) const;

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

    // 0x82AC79E8
    const Attrib::RefSpec &Members(unsigned int index) const
    {
        const TypeOf_Members *value = static_cast<const TypeOf_Members *>(GetAttributePointer(0xD5E1267E2D715124ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Members *>(Attrib::DefaultDataArea(sizeof(TypeOf_Members)));
    }

    // 0x82AC7A48
    bool Members(Attrib::RefSpec &result, unsigned int index) const
    {
        const void *value = GetAttributePointer(0xD5E1267E2D715124ull, index);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_Members *>(value);
            return true;
        }
        return false;
    }

    bool Members(Attrib::TAttrib<Attrib::RefSpec> &) const;

    // 0x82AC7AD8
    unsigned int Num_Members() const
    {
        return Get(0xD5E1267E2D715124ull).GetLength();
    }

    bool Set_Members(const Attrib::RefSpec &, unsigned int);

private:
    static unsigned int GetLayoutSize();

    static const livingworld_entitycategories &ConvertFromInstance(const Attrib::Instance &);

    static livingworld_entitycategories &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_ENTITYCATEGORIES_H

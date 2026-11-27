// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::ai_character_groups: generated accessors for the "ai_character_groups" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AI_CHARACTER_GROUPS_H
#define GENERATED_ATTRIBSYS_CLASSES_AI_CHARACTER_GROUPS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/classes/ai_skater_profiles.h"
#include "generated/attribsys/classes/aud_camera_hash.h"
#include "generated/attribsys/classes/aud_crowds_hash.h"
#include "generated/attribsys/classes/aud_materials_hash.h"
namespace Attrib {
namespace Gen {

/// A group of AI characters a challenge can pick from: its characters (Characters) and whether it
/// is the default group (defaultGroup); class key built by Sk8::Challenge::ChallengeAIManager
/// (GetAllCharacterGroups, GetCharactersFromDefaultGroup, GetCharactersFromGroup,
/// SelectCharacters).
class ai_character_groups : private Attrib::Instance
{
    typedef Attrib::RefSpec TypeOf_Characters;
    typedef bool TypeOf_defaultGroup;
    typedef const char *TypeOf_name;

public:
    // 0x829E6A50
    static unsigned __int64 ClassKey()
    {
        return 0x3C7C801BF770C11Aull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x829EAA40
    ai_character_groups(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    ai_character_groups(const Attrib::RefSpec &, unsigned int);

    ai_character_groups(const Attrib::Instance &);

    // 0x829E69B8
    ai_character_groups(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x829E69F8
    ~ai_character_groups()
    {
    }

    unsigned __int64 GetClass() const;

    // 0x829E6A08
    const Attrib::Instance &GetBase() const
    {
        return *this;
    }

    // 0x829E6A00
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

    // 0x829E6A10
    const ai_character_groups &operator=(const Attrib::Instance &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    // 0x829EAAB8
    const ai_character_groups &operator=(const ai_character_groups &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const ai_character_groups &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const ai_character_groups &) const;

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

    // 0x829E6A70
    const Attrib::RefSpec &Characters(unsigned int index) const
    {
        const TypeOf_Characters *value = static_cast<const TypeOf_Characters *>(GetAttributePointer(0x36F94F678BDA08A3ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Characters *>(Attrib::DefaultDataArea(sizeof(TypeOf_Characters)));
    }

    bool Characters(Attrib::RefSpec &, unsigned int) const;

    bool Characters(Attrib::TAttrib<Attrib::RefSpec> &) const;

    // 0x829E6AD0
    unsigned int Num_Characters() const
    {
        return Get(0x36F94F678BDA08A3ull).GetLength();
    }

    bool Set_Characters(const Attrib::RefSpec &, unsigned int);

    const bool &defaultGroup() const;

    // 0x829E6B40
    bool defaultGroup(bool &result) const
    {
        const void *value = GetAttributePointer(0x346BAFBA902F3A3Eull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_defaultGroup *>(value);
            return true;
        }
        return false;
    }

    bool defaultGroup(Attrib::TAttrib<bool> &) const;

    bool Set_defaultGroup(const bool &);

    const char *const &name() const;

    // 0x829E6BD0
    bool name(const char *&result) const
    {
        const void *value = GetAttributePointer(0x9762E24B44E4FF5Aull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_name *>(value);
            return true;
        }
        return false;
    }

    bool name(Attrib::TAttrib<char const *> &) const;

    bool Set_name(const char *const &);

private:
    static unsigned int GetLayoutSize();

    static const ai_character_groups &ConvertFromInstance(const Attrib::Instance &);

    static ai_character_groups &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AI_CHARACTER_GROUPS_H

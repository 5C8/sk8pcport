// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::challenge_states: generated accessors for the "challenge_states" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_CHALLENGE_STATES_H
#define GENERATED_ATTRIBSYS_CLASSES_CHALLENGE_STATES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/classes/challenge_messagehandlers.h"
namespace Attrib {
namespace Gen {

/// One state of a challenge activity: the message handler collections active in it
/// (MessageHandlers); class key built by the ChallengeRuntime::cState constructor and
/// Sk8::Challenge::Sk8ChallengeSystem's, MessageHandlers read by
/// ChallengeRuntime::cActivity::GatherStatesAndHandlers.
class challenge_states : private Attrib::Instance
{
    typedef Attrib::RefSpec TypeOf_MessageHandlers;
    typedef const char *TypeOf_Name;

public:
    // 0x837780E0
    static unsigned __int64 ClassKey()
    {
        return 0x2DEE2B54D25C86C4ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x83778048
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::challenge_states");
    }

    static void operator delete(void *, void *);

    // 0x8377A1B8
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::challenge_states");
    }

    // 0x8377BA58
    challenge_states(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    // 0x837780A8
    challenge_states(const Attrib::RefSpec &refSpec, unsigned int msgPort)
        : Attrib::Instance(refSpec, msgPort)
    {
    }

    challenge_states(const Attrib::Instance &);

    challenge_states(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x837780D8
    ~challenge_states()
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

    const challenge_states &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const challenge_states &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const challenge_states &) const;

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

    // 0x837780F8
    const Attrib::RefSpec &MessageHandlers(unsigned int index) const
    {
        const TypeOf_MessageHandlers *value = static_cast<const TypeOf_MessageHandlers *>(GetAttributePointer(0x810394ECEFE7E48Bull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MessageHandlers *>(Attrib::DefaultDataArea(sizeof(TypeOf_MessageHandlers)));
    }

    bool MessageHandlers(Attrib::RefSpec &, unsigned int) const;

    bool MessageHandlers(Attrib::TAttrib<Attrib::RefSpec> &) const;

    // 0x83778140
    unsigned int Num_MessageHandlers() const
    {
        return Get(0x810394ECEFE7E48Bull).GetLength();
    }

    bool Set_MessageHandlers(const Attrib::RefSpec &, unsigned int);

    // 0x83778198
    const char *const &Name() const
    {
        const TypeOf_Name *value = static_cast<const TypeOf_Name *>(GetAttributePointer(0x942AB8AEE4B414EDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Name *>(Attrib::DefaultDataArea(sizeof(TypeOf_Name)));
    }

    bool Name(const char *&) const;

    bool Name(Attrib::TAttrib<char const *> &) const;

    bool Set_Name(const char *const &);

private:
    static unsigned int GetLayoutSize();

    static const challenge_states &ConvertFromInstance(const Attrib::Instance &);

    static challenge_states &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_CHALLENGE_STATES_H

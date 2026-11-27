// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::challenge_messagehandlers: generated accessors for the "challenge_messagehandlers" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_CHALLENGE_MESSAGEHANDLERS_H
#define GENERATED_ATTRIBSYS_CLASSES_CHALLENGE_MESSAGEHANDLERS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

/// Lua scripting VM types.
struct tLuaScript
{
    const char *Script;
};

namespace Attrib {
namespace Gen {

/// One Lua message handler of a challenge: the message it handles (MessageID), its Lua script
/// (LuaScript) and the compiled byte code (ByteCode); class key built by the
/// ChallengeRuntime::cMessageHandler constructor and Sk8::Challenge::Sk8ChallengeSystem's, ByteCode
/// read by cMessageHandler::Attach, MessageID by ChallengeRuntime::cActivity (HandleMessage,
/// RegisterMessageHandlers, UnregisterMessageHandlers).
class challenge_messagehandlers : private Attrib::Instance
{
    typedef Attrib::Blob TypeOf_ByteCode;
    typedef const char *TypeOf_HandlerDescription;
    typedef tLuaScript TypeOf_LuaScript;
    typedef unsigned int TypeOf_MessageID;
    typedef const char *TypeOf_Name;

public:
    // 0x83777F58
    static unsigned __int64 ClassKey()
    {
        return 0x038FA43A118377A5ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x83777EC0
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::challenge_messagehandlers");
    }

    static void operator delete(void *, void *);

    // 0x8377A3D0
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::challenge_messagehandlers");
    }

    // 0x8377B9F8
    challenge_messagehandlers(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    // 0x83777F20
    challenge_messagehandlers(const Attrib::RefSpec &refSpec, unsigned int msgPort)
        : Attrib::Instance(refSpec, msgPort)
    {
    }

    challenge_messagehandlers(const Attrib::Instance &);

    challenge_messagehandlers(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x83777F50
    ~challenge_messagehandlers()
    {
    }

    unsigned __int64 GetClass() const;

    // not in the binary (inlined; body as in challenges.h)
    const Attrib::Instance &GetBase() const
    {
        return *this;
    }

    // not in the binary (inlined; body as in challenges.h)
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

    const challenge_messagehandlers &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const challenge_messagehandlers &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const challenge_messagehandlers &) const;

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

    // 0x83777F70
    const Attrib::Blob &ByteCode() const
    {
        const TypeOf_ByteCode *value = static_cast<const TypeOf_ByteCode *>(GetAttributePointer(0xC3CD4B4183274819ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ByteCode *>(Attrib::DefaultDataArea(sizeof(TypeOf_ByteCode)));
    }

    bool ByteCode(Attrib::Blob &) const;

    bool ByteCode(Attrib::TAttrib<Attrib::Blob> &) const;

    bool Set_ByteCode(const Attrib::Blob &);

    const char *const &HandlerDescription() const;

    bool HandlerDescription(const char *&) const;

    bool HandlerDescription(Attrib::TAttrib<char const *> &) const;

    bool Set_HandlerDescription(const char *const &);

    const tLuaScript &LuaScript() const;

    bool LuaScript(tLuaScript &) const;

    bool LuaScript(Attrib::TAttrib<tLuaScript> &) const;

    bool Set_LuaScript(const tLuaScript &);

    // 0x83777FB8
    const unsigned int &MessageID() const
    {
        const TypeOf_MessageID *value = static_cast<const TypeOf_MessageID *>(GetAttributePointer(0x6931057318D2132Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MessageID *>(Attrib::DefaultDataArea(sizeof(TypeOf_MessageID)));
    }

    bool MessageID(unsigned int &) const;

    bool MessageID(Attrib::TAttrib<unsigned int> &) const;

    bool Set_MessageID(const unsigned int &);

    // 0x83778000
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

    static const challenge_messagehandlers &ConvertFromInstance(const Attrib::Instance &);

    static challenge_messagehandlers &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_CHALLENGE_MESSAGEHANDLERS_H

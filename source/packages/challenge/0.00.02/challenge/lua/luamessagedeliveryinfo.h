// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ChallengeRuntime::cLuaMessageDeliveryInfo: context of one Hermes message delivered to the challenge Lua handlers,
/// and the small types shared by the challenge Lua bindings.

#ifndef CHALLENGE_LUA_LUAMESSAGEDELIVERYINFO_H
#define CHALLENGE_LUA_LUAMESSAGEDELIVERYINFO_H

#if defined _MSC_VER
    #pragma once
#endif

struct lua_State;

namespace Attrib {
class Attribute;
class Instance;
}

namespace Hermes {
class Message;
}

namespace ChallengeRuntime {

class cActivity;
class cMessageHandler;
struct tLuaAttribAccessInfo;

/// Told when a message delivery to the Lua activities begins and ends (cLuaMessageDeliveryInfo calls BeginDelivery from
/// its constructor and EndDelivery from its destructor); cLuaStateManager implements it to defer heap resets during delivery.
class IMessageDeliveryUpdater
{
public:
    IMessageDeliveryUpdater()
    {
    }

    virtual ~IMessageDeliveryUpdater()
    {
    }

    virtual void BeginDelivery() = 0;

    virtual void EndDelivery() = 0;
};

/// One Hermes message on its way to the Lua message handlers (32 bytes): builds the message's Lua table on first use
/// (BuildLuaTableFunction, or nil without one) and pops it again when destroyed; records the activity and handler being run.
class cLuaMessageDeliveryInfo
{
    const Hermes::Message &Message;
    void (*BuildLuaTableFunction)(lua_State *, const Hermes::Message &);
    bool LuaTableBuilt;
    lua_State *LuaState;
    cActivity *ActivityContext;
    cMessageHandler *HandlerContext;
    IMessageDeliveryUpdater &Updater;

public:
    cLuaMessageDeliveryInfo(const Hermes::Message &message, void (*buildTableFunc)(lua_State *, const Hermes::Message &), IMessageDeliveryUpdater &updater);

    virtual ~cLuaMessageDeliveryInfo();

    void BuildMessageTable();

    lua_State *GetLuaState() const
    {
        return LuaState;
    }

    void SetLuaState(lua_State *luaState)
    {
        LuaState = luaState;
    }

    cActivity *GetActivity() const
    {
        return ActivityContext;
    }

    void SetActivityContext(cActivity *activity)
    {
        ActivityContext = activity;
    }

    cMessageHandler *GetHandler() const;

    void SetHandlerContext(cMessageHandler *handler)
    {
        HandlerContext = handler;
    }

    const Hermes::Message &GetMessage() const
    {
        return Message;
    }
};

/// How much a message handler prints in the challenge debug output.
enum eHandlerVerbosityLevel
{
    eHandlerVerbosityLevel_None = 0,
    eHandlerVerbosityLevel_Minor = 1,
    eHandlerVerbosityLevel_Full = 2,
    eHandlerVerbosityLevel_TooMuch = 3,
    eHandlerVerbosityLevel_Count = 4,
};

/// Header of an activity's saved state block in the activity state manager (activity key, block size).
struct tActivityStateBlockHeader
{
    unsigned __int64 Key;
    unsigned int Size;
};

/// The two functions that move an attribute value between attribsys and Lua (push to the Lua stack, set from it), per attribute type.
struct tLuaAttribAccessors
{
    void (*PushAttrib)(const tLuaAttribAccessInfo &);
    void (*SetAttrib)(const tLuaAttribAccessInfo &);
};

/// One entry of a game's accessor table (ILuaStateUtility::GetLuaAccessorBindingTable): attribute type name and its accessors.
struct tLuaAccessorBinding
{
    const char *Name;
    tLuaAttribAccessors Accessors;
};

/// Arguments of a tLuaAttribAccessors call: Lua state, field key, attribute instance and attribute, element index and the
/// Lua stack index of the value to store.
struct tLuaAttribAccessInfo
{
    lua_State *LuaState;
    unsigned __int64 FieldKey;
    Attrib::Instance *AttribInstance;
    Attrib::Attribute *Attribute;
    int AttributeIndex;
    int SourcercStackIndex;
};

/// Lua userdata (metatable "tLuaAttribArrayInfo") standing for an array attribute: its instance and attribute key.
struct tLuaAttribArrayInfo
{
    Attrib::Instance *AttribInstance;
    unsigned __int64 AttributeKey;
};

} // namespace ChallengeRuntime

#endif // CHALLENGE_LUA_LUAMESSAGEDELIVERYINFO_H

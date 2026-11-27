// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ChallengeRuntime::cMessageHandler: a scripted (Lua) message handler of the challenge state graph.

#ifndef CHALLENGE_STATEGRAPH_MESSAGEHANDLER_H
#define CHALLENGE_STATEGRAPH_MESSAGEHANDLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/string.h"
#include "generated/attribsys/classes/challenge_messagehandlers.h"

struct lua_State;

#if defined(SK8_PC)
// PC: challenge script errors caught by cMessageHandler (messagehandler.cpp); Sk8ChallengeSystem::Update abandons the
// challenge when the count changes.
extern int gSk8PcChallengeScriptErrors;
#endif

namespace ChallengeRuntime {

class ILuaStateHolder;
class cLuaMessageDeliveryInfo;

/// Scripted message handler (32 bytes; the script is in its challenge_messagehandlers attributes). Attach loads the script into
/// a Lua state as the function h_<collection key> (GenerateAttachedBuffer wraps it as "function %s( self, message, vars )
/// ... end", GenerateFunctionName builds the name) and Detach removes it; HandleMessage runs ExecuteScriptedHandler;
/// NotifyCodeFlushed drops the attached buffer so that the script is attached again.
class cMessageHandler : public Attrib::Gen::challenge_messagehandlers
{
    bool Attached;
    bool IgnoreExecuteDump;
    char *AttachedBuffer;
    ILuaStateHolder &LuaStateHolder;

public:
    cMessageHandler(const Attrib::RefSpec &refSpec, ILuaStateHolder &stateHolder, bool ignoreExecuteDump);

    cMessageHandler(const unsigned __int64 &handlerKey, ILuaStateHolder &stateHolder, bool ignoreExecuteDump);

    virtual ~cMessageHandler();

    void HandleMessage(cLuaMessageDeliveryInfo &deliveryInfo);

    void ExecuteScriptedHandler(cLuaMessageDeliveryInfo &deliveryInfo);

    void NotifyCodeFlushed();

private:
    void Detach(lua_State *luaState);

    void Attach(lua_State *luaState);

    static void GenerateFunctionName(eastl::basic_string<char,eastl::allocator> &functionName, const cMessageHandler &handler);

    static char *GenerateAttachedBuffer(const char *script, const cMessageHandler &handler);
};

} // namespace ChallengeRuntime

#endif // CHALLENGE_STATEGRAPH_MESSAGEHANDLER_H

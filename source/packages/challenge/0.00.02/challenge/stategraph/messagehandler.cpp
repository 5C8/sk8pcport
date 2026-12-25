// (c) Electronic Arts. All Rights Reserved.
/// \file
/// ChallengeRuntime::cMessageHandler: a scripted message handler of a challenge state and its Lua function.
#include "messagehandler.h"

#include "challenge/lua/luabindutil.h"
#include "challenge/lua/luamessagedeliveryinfo.h"
#include "challenge/lua/luastateholder.h"
#include "challenge/stategraph/activity.h"
#include "generated/attribsys/classes/challenges.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"
#include "EASTL/string.h"
#include <stdio.h>
#include <string.h>
extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

#if defined(SK8_PC)
#include "sk8pc/log.h"
int gSk8PcChallengeScriptErrors = 0;
#endif

namespace ChallengeRuntime {

// How much ExecuteScriptedHandler prints (eHandlerVerbosityLevel).
static cVarEnumRef kHandlerVerbosityLevel("Challenge_ChallengeRuntime_MessageHandler", "kHandlerVerbosityLevel", "Verbose", eHandlerVerbosityLevel_Minor, "None,Minor,Full,TooMuch,", NULL);

// The #line directives put the __LINE__ of the asserts and prints (and each function) on the original lines.

/**
  \brief Binds the handler to its collection (class challenge_messagehandlers).
  \param handlerKey         Collection key of the handler.
  \param stateHolder        Holder of the Lua state the script runs in.
  \param ignoreExecuteDump  Print nothing when the handler runs (the activity's IgnoreHandlerExecuteDump).
*/
// 0x8377C6D8
cMessageHandler::cMessageHandler(const unsigned __int64 &handlerKey, ILuaStateHolder &stateHolder, bool ignoreExecuteDump)
: Attrib::Gen::challenge_messagehandlers(handlerKey, 0)
, Attached(false)
, IgnoreExecuteDump(ignoreExecuteDump)
, AttachedBuffer(NULL)
, LuaStateHolder(stateHolder)
#line 38
{

    XCORE_ASSERT(this->LuaStateHolder.GetLuaState() != 0);
}

/**
  \brief Binds the handler to the collection a state's MessageHandlers entry names.
  \param refSpec            The handler's collection.
  \param stateHolder        Holder of the Lua state the script runs in.
  \param ignoreExecuteDump  Print nothing when the handler runs (the activity's IgnoreHandlerExecuteDump).
*/
// 0x8377A348
cMessageHandler::cMessageHandler(const Attrib::RefSpec &refSpec, ILuaStateHolder &stateHolder, bool ignoreExecuteDump)
: Attrib::Gen::challenge_messagehandlers(refSpec, 0)
, Attached(false)
, IgnoreExecuteDump(ignoreExecuteDump)
, AttachedBuffer(NULL)
, LuaStateHolder(stateHolder)
#line 50
{

    XCORE_ASSERT(this->LuaStateHolder.GetLuaState() != 0);
}

/**
  \brief Removes the handler's function from the Lua state.
*/
// 0x83781BE0
cMessageHandler::~cMessageHandler()
#line 56
{
    Detach(LuaStateHolder.GetLuaState());
}

/**
  \brief Runs the handler's script for a message.
  \param deliveryInfo  The message being delivered.
*/
// 0x83783218
void cMessageHandler::HandleMessage(cLuaMessageDeliveryInfo &deliveryInfo)


{
    ExecuteScriptedHandler(deliveryInfo);
}

/**
  \brief Calls the handler's Lua function h_<collection key>( self, message, vars ) with the activity userdata, the
         message table and the activity's variable table, which the caller has pushed in that order; attaches the
         function first. Prints the call when kHandlerVerbosityLevel asks for it.
  \param deliveryInfo  The message being delivered (its Lua state and activity).
*/
// 0x83781C40
void cMessageHandler::ExecuteScriptedHandler(cLuaMessageDeliveryInfo &deliveryInfo)
{
    lua_State *luaState = deliveryInfo.GetLuaState();

    // Stack on entry: message table (-3), activity userdata (-2), variable table (-1).
#if defined(SK8_PC)
    // PC: SK8_TRACE_SCRIPTS logs each handler run (the state graphs' flow; the handlers' chunks are named h_<key>).
    if (sk8pc::ScriptTrace())
    {
        eastl::string functionName;
        GenerateFunctionName(functionName, *this);
        sk8pc::Logf("[script] %s: %s (%s)\n", deliveryInfo.GetActivity()->Name(), Name(), functionName.c_str());
    }
#endif
    if (!IgnoreExecuteDump)
    {
        switch (kHandlerVerbosityLevel)
        {
            case eHandlerVerbosityLevel_Full:
            case eHandlerVerbosityLevel_TooMuch:
            {



                XCORE_PRINT("Challenge", "%s:\n", Name());

                XCORE_PRINT("Challenge", "  self        : %s\n", deliveryInfo.GetActivity()->Name());

                XCORE_PRINT("Challenge", "  message     : ");
                if (lua_type(luaState, -3) == LUA_TTABLE)
                {
                    lua_pushvalue(luaState, -3);
                    LuaBindUtil::DebugPrintTable(luaState, "\n");
                    lua_pop(luaState, 1);
                }
                else
                {
                    XCORE_PRINT("Challenge", "nil\n");
                }

                XCORE_PRINT("Challenge", "  vars before : ");
                lua_pushvalue(luaState, -1);
                LuaBindUtil::DebugPrintTable(luaState, "\n");
                lua_pop(luaState, 1);
                break;
            }

            case eHandlerVerbosityLevel_Minor:
            {
                XCORE_PRINT("Challenge", "%s:\n", Name());

                XCORE_PRINT("Challenge", "  self        : %s\n", deliveryInfo.GetActivity()->Name());

                XCORE_PRINT("Challenge", "  message     : ");
                if (lua_type(luaState, -3) == LUA_TTABLE)
                {
                    lua_pushvalue(luaState, -3);
                    LuaBindUtil::DebugPrintTable(luaState, "\n");
                    lua_pop(luaState, 1);
                }
                else
                {
                    XCORE_PRINT("Challenge", "nil\n");
                }
                break;
            }
        }
    }










#line 146
    eastl::string functionName;
    GenerateFunctionName(functionName, *this);


    Attach(luaState);

    // The handler's function is a global named after its collection key.
    lua_pushstring(luaState, functionName.c_str());
    lua_gettable(luaState, LUA_GLOBALSINDEX);
    XCORE_ASSERT_MSG(lua_type(luaState, -1) != LUA_TNIL, Name());

    // Arguments: self (the activity userdata), message, vars; the function is now at -1 and the three tables below it.





#line 162
    lua_pushvalue(luaState, -3);
    lua_pushvalue(luaState, -5);
    lua_pushvalue(luaState, -4);



#if defined(SK8_PC)
    // PC: a script error no longer reaches Lua's panic (which ends the process; the PC build then crashed in the
    // exit handlers). Seen from the debug menu: a party play challenge (mp_*) started with one player stops in
    // assert( nil, "Can't be in party play with only one player" ). The error is logged and counted; the game's
    // challenge system abandons the challenge on its next update (Sk8ChallengeSystem::Update).
    SK8_ONLINE(Sk8Online::ScriptHandlerRuns(deliveryInfo.GetActivity(), true);)
    const int status = lua_pcall(luaState, 3, 0, 0);
    SK8_ONLINE(Sk8Online::ScriptHandlerRuns(deliveryInfo.GetActivity(), false);)
    if (status != 0)
    {
        sk8pc::Logf("[challenge] script error in %s: %s\n", Name(),
                    lua_isstring(luaState, -1) ? lua_tostring(luaState, -1) : "(no message)");
        lua_pop(luaState, 1);
        ++gSk8PcChallengeScriptErrors;
    }
#else
    lua_call(luaState, 3, 0);
#endif




    if (kHandlerVerbosityLevel == eHandlerVerbosityLevel_Full)
    {


        XCORE_PRINT("Challenge", "  vars after  : ");
        lua_pushvalue(luaState, -1);
        LuaBindUtil::DebugPrintTable(luaState, "\n");
        lua_pop(luaState, 1);
    }
}

/**
  \brief The Lua heap is being reset: the function is gone, so the handler is no longer attached; frees its script
         buffer.
*/
// 0x8377A438
void cMessageHandler::NotifyCodeFlushed()
#line 200
{


    Attached = false;
    if (AttachedBuffer != NULL)
    {

#line 206
        delete[] AttachedBuffer;
        AttachedBuffer = NULL;
    }
}

/**
  \brief Builds the name of a handler's Lua function: h_ and the collection key in hex.
  \param functionName  Receives the name.
  \param handler       The handler.
*/
// 0x83780C80
void cMessageHandler::GenerateFunctionName(eastl::basic_string<char,eastl::allocator> &functionName, const cMessageHandler &handler)
#line 217
{
    unsigned __int64 collectionKey = handler.GetBase().GetCollection();
    functionName.sprintf("h_%016I64X", collectionKey);
}

/**
  \brief Wraps a handler's script in the Lua function definition GenerateFunctionName names.
  \param script   The script (function body).
  \param handler  The handler.
  \return         The source text, allocated with new[] (memory category cMessageHandler::AttachedBuffer).
*/
// 0x83780CC8
char *cMessageHandler::GenerateAttachedBuffer(const char *script, const cMessageHandler &handler)
#line 229
{


    eastl::string functionName;
    GenerateFunctionName(functionName, handler);


    const char *scriptFormat = "function %s( self, message, vars ) \n%s\n end";

    unsigned int scriptSize = strlen(script) + strlen(scriptFormat) + functionName.length() + 1;
    char *buffer = new ("cMessageHandler::AttachedBuffer", EA::Allocator::MEM_PERM) char[scriptSize];

#line 240
    sprintf(buffer, scriptFormat, functionName.c_str(), script);

    XCORE_ASSERT(strlen( buffer ) < scriptSize);

    return buffer;
}

/**
  \brief Loads and runs the handler's compiled script (its ByteCode attribute), which defines its Lua function; once.
  \param luaState  The Lua state.
*/
// 0x8377A488
void cMessageHandler::Attach(lua_State *luaState)
#line 252
{

    if (!Attached)
    {
        const Attrib::Blob &byteCode = ByteCode();
        if (byteCode.GetSize() != 0)
        {
            if (luaL_loadbuffer(luaState, static_cast<const char *>(byteCode.GetData()), byteCode.GetSize(), Name()) != 0 && lua_isstring(luaState, -1))
            {
#line 268
                XCORE_ASSERT_MSG(false, "LUA PANIC: %s\n", lua_tostring(luaState, -1));
            }

            // Running the chunk defines the function.
            lua_pcall(luaState, 0, 0, 0);

            Attached = true;
        }
        else
        {
#line 331
            XCORE_PRINT("Challenge", "WARNING: no code for \"%s\"\n", Name());
        }
    }
}

/**
  \brief Removes the handler's function from the Lua state and frees its script buffer.
  \param luaState  The Lua state.
*/
// 0x83780E10
void cMessageHandler::Detach(lua_State *luaState)
{
    if (Attached)
    {



#line 347
        eastl::string functionName;
        GenerateFunctionName(functionName, *this);

        lua_pushstring(luaState, functionName.c_str());
        lua_pushnil(luaState);
        lua_settable(luaState, LUA_GLOBALSINDEX);


        if (AttachedBuffer != NULL)
        {
            delete[] AttachedBuffer;
            AttachedBuffer = NULL;
        }



#line 362
        Attached = false;
    }
}

} // namespace ChallengeRuntime

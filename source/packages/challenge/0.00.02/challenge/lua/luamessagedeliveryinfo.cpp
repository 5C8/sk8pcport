// (c) Electronic Arts. All Rights Reserved.
/// \file
/// ChallengeRuntime::cLuaMessageDeliveryInfo: one Hermes message delivered to the challenge Lua handlers.
#include "luamessagedeliveryinfo.h"

#include "eventsys/runtime/hermes.h"

extern "C" {
#include "lua.h"
}

namespace ChallengeRuntime {

/**
  \brief Starts a delivery: records the message and its table builder and tells the updater the delivery has begun.
  \param message         The message being delivered.
  \param buildTableFunc  Pushes the message's Lua table (NULL: handlers get nil).
  \param updater         Told when the delivery begins and ends.
*/
// 0x837785F0
cLuaMessageDeliveryInfo::cLuaMessageDeliveryInfo(const Hermes::Message &message, void (*buildTableFunc)(lua_State *, const Hermes::Message &), IMessageDeliveryUpdater &updater)
: Message(message),
  BuildLuaTableFunction(buildTableFunc),
  LuaTableBuilt(false),
  LuaState(NULL),
  ActivityContext(NULL),
  HandlerContext(NULL),
  Updater(updater)
{
    Updater.BeginDelivery();
}

/**
  \brief Ends the delivery: pops the message table if it was built and tells the updater.
*/
// 0x83778660
cLuaMessageDeliveryInfo::~cLuaMessageDeliveryInfo()
{
    if (LuaTableBuilt)
        lua_pop(LuaState, 1);
    Updater.EndDelivery();
}

/**
  \brief Pushes the message's Lua table onto the Lua stack, once per delivery (nil without a table builder).
*/
// 0x837786C0
void cLuaMessageDeliveryInfo::BuildMessageTable()
{
    if (!LuaTableBuilt)
    {
        if (BuildLuaTableFunction != NULL)
            BuildLuaTableFunction(LuaState, Message);
        else
            lua_pushnil(LuaState);
        LuaTableBuilt = true;
    }
}

} // namespace ChallengeRuntime

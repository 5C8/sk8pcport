// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgDebugKill: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGDEBUGKILL_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGDEBUGKILL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "challenge/challengesystemtypes.h"
/// Built by ChallengeRuntime::cActivity::DebugKillActivity, which hands it to the activity's own
/// handlers (cActivity::HandleLocalMessage with cMsgDebugKill_BuildMessageTable) instead of posting
/// it, and posted by Lua (the cMsgDebugKill_PostMessage binding); it has no fields. Handled only in
/// Lua (cMsgDebugKill_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua creates).
class cMsgDebugKill : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 7,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827A7768
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x1A64D6DF);    // EventSys::Hash32("cMsgDebugKill")
    }

    // 0x827A7780
    cMsgDebugKill()
        : Hermes::Message(_GetKind(), sizeof(cMsgDebugKill), 0)
    {
    }

    // 0x827A77B0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

struct lua_State;

/// Pushes the message as a Lua table of its fields (defined in messagedefs.cpp with the other
/// Lua bindings; cActivity::HandleLocalMessage takes it).
void cMsgDebugKill_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGDEBUGKILL_H

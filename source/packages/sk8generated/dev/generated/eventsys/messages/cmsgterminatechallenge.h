// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgTerminateChallenge: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGTERMINATECHALLENGE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGTERMINATECHALLENGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Built by ChallengeRuntime::cActivity::TerminateMission and handed to the activity's own handlers
/// (cActivity::HandleLocalMessage with cMsgTerminateChallenge_BuildMessageTable) instead of being
/// posted, and posted by Lua (the cMsgTerminateChallenge_PostMessage binding); no fields. Handled
/// only in Lua (cMsgTerminateChallenge_HandleMessage_LuaBinding, the handler
/// BindAllMessageHandlersToLua creates).
class cMsgTerminateChallenge : public Hermes::Message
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

    // 0x827A75A0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x112AD959);    // EventSys::Hash32("cMsgTerminateChallenge")
    }

    // 0x827A75B8
    cMsgTerminateChallenge()
        : Hermes::Message(_GetKind(), sizeof(cMsgTerminateChallenge), 0)
    {
    }

    // 0x827A75E8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

struct lua_State;

/// Pushes the message as a Lua table of its fields (defined in messagedefs.cpp with the other
/// Lua bindings; cActivity::HandleLocalMessage takes it).
void cMsgTerminateChallenge_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGTERMINATECHALLENGE_H

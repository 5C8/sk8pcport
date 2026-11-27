// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgStateExit: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSTATEEXIT_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSTATEEXIT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Built by ChallengeRuntime::cActivity::EnterState for the state the activity leaves (fStateName:
/// that state's Name attribute), before its message handlers are unregistered, and handed to the
/// activity's own handlers (cActivity::HandleLocalMessage with cMsgStateExit_BuildMessageTable)
/// instead of being posted; also posted by Lua (the cMsgStateExit_PostMessage binding). Handled
/// only in Lua (cMsgStateExit_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates).
class cMsgStateExit : public Hermes::Message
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
        const char *fStateName;

        StaticData(EventSys::Hash32, const char *);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    const char *fStateName;

public:
    static unsigned int _GetSize();

    // 0x827A7460
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x67D6355C);    // EventSys::Hash32("cMsgStateExit")
    }

    // 0x827A7478
    cMsgStateExit(const char *StateName)
        : Hermes::Message(_GetKind(), sizeof(cMsgStateExit), 0)
        , fStateName(StateName)
    {
    }

    // 0x827A74B0
    const char *GetStateName() const
    {
        return fStateName;
    }

    void SetStateName(const char *);

    // 0x827A74C0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

struct lua_State;

/// Pushes the message as a Lua table of its fields (defined in messagedefs.cpp with the other
/// Lua bindings; cActivity::HandleLocalMessage takes it).
void cMsgStateExit_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSTATEEXIT_H

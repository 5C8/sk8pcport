// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgStateEnter: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSTATEENTER_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSTATEENTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Built by ChallengeRuntime::cActivity::EnterState once the activity has entered a new state and
/// registered the state's message handlers (fStateName: the state's Name attribute), which hands it
/// to the activity's own handlers (cActivity::HandleLocalMessage with
/// cMsgStateEnter_BuildMessageTable) instead of posting it, and posted by Lua (the
/// cMsgStateEnter_PostMessage binding). Handled only in Lua
/// (cMsgStateEnter_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua creates).
class cMsgStateEnter : public Hermes::Message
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

    // 0x827A73C0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xF0D714B1);    // EventSys::Hash32("cMsgStateEnter")
    }

    // 0x827A73D8
    cMsgStateEnter(const char *StateName)
        : Hermes::Message(_GetKind(), sizeof(cMsgStateEnter), 0)
        , fStateName(StateName)
    {
    }

    // 0x827A7410
    const char *GetStateName() const
    {
        return fStateName;
    }

    void SetStateName(const char *);

    // 0x827A7420
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

struct lua_State;

/// Pushes the message as a Lua table of its fields (defined in messagedefs.cpp with the other
/// Lua bindings; cActivity::HandleLocalMessage takes it).
void cMsgStateEnter_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSTATEENTER_H

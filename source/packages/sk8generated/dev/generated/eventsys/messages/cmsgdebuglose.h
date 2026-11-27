// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgDebugLose: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGDEBUGLOSE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGDEBUGLOSE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "generated/eventsys/messages/cmsgdebugkill.h"
/// Built by ChallengeRuntime::cActivity::DebugLoseAcitivity (fPlayerID: the player that loses),
/// which hands it to the activity's own handlers (cActivity::HandleLocalMessage with
/// cMsgDebugLose_BuildMessageTable) instead of posting it, and posted by Lua (the
/// cMsgDebugLose_PostMessage binding). Handled only in Lua (cMsgDebugLose_HandleMessage_LuaBinding,
/// the handler BindAllMessageHandlersToLua creates).
class cMsgDebugLose : public Hermes::Message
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
        int fPlayerID;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fPlayerID;

public:
    static unsigned int _GetSize();

    // 0x827A7628
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x26475EEB);    // EventSys::Hash32("cMsgDebugLose")
    }

    // 0x827A7640
    cMsgDebugLose(int PlayerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgDebugLose), 0)
        , fPlayerID(PlayerID)
    {
    }

    // 0x827A7678
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827A7688
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

struct lua_State;

/// Pushes the message as a Lua table of its fields (defined in messagedefs.cpp with the other
/// Lua bindings; cActivity::HandleLocalMessage takes it).
void cMsgDebugLose_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGDEBUGLOSE_H

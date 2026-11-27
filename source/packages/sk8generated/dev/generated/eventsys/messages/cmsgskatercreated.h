// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSkaterCreated: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSKATERCREATED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSKATERCREATED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Challenge::ChallengeAIManager::OnSkaterCreated when a skater actor is created, and
/// by Lua (the cMsgSkaterCreated_PostMessage binding), through the challenge event broadcaster:
/// fPlayerID is the new skater's player ID. Handled only in Lua
/// (cMsgSkaterCreated_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua creates).
class cMsgSkaterCreated : public Hermes::Message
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

    // 0x827AF710
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xEBBB2403);    // EventSys::Hash32("cMsgSkaterCreated")
    }

    // 0x827AF728
    cMsgSkaterCreated(int PlayerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgSkaterCreated), 0)
        , fPlayerID(PlayerID)
    {
    }

    // 0x827AF760
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827AF770
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSKATERCREATED_H

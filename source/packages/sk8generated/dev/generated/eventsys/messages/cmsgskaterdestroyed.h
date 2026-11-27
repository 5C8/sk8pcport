// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSkaterDestroyed: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSKATERDESTROYED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSKATERDESTROYED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Challenge::ChallengeAIManager::OnSkaterDestroyed when a skater actor is destroyed,
/// and by Lua (the cMsgSkaterDestroyed_PostMessage binding), through the challenge event
/// broadcaster: fPlayerID is the skater's player ID. Handled only in Lua
/// (cMsgSkaterDestroyed_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua creates).
class cMsgSkaterDestroyed : public Hermes::Message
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

    // 0x827AF7B0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xE43ED4D9);    // EventSys::Hash32("cMsgSkaterDestroyed")
    }

    // 0x827AF7C8
    cMsgSkaterDestroyed(int PlayerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgSkaterDestroyed), 0)
        , fPlayerID(PlayerID)
    {
    }

    // 0x827AF800
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827AF810
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSKATERDESTROYED_H

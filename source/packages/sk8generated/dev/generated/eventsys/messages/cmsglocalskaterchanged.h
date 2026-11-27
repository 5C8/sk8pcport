// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgLocalSkaterChanged: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGLOCALSKATERCHANGED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGLOCALSKATERCHANGED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Challenge::ChallengeAIManager::OnLocalSkaterChanged with the player ID of the new
/// local skater (-1 when there is none) and by Lua (the cMsgLocalSkaterChanged_PostMessage
/// binding), through the challenge event broadcaster. Handled only in Lua
/// (cMsgLocalSkaterChanged_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates).
class cMsgLocalSkaterChanged : public Hermes::Message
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

    // 0x827AB1A8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x7D7699B8);    // EventSys::Hash32("cMsgLocalSkaterChanged")
    }

    // 0x827AB1C0
    cMsgLocalSkaterChanged(int PlayerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgLocalSkaterChanged), 0)
        , fPlayerID(PlayerID)
    {
    }

    // 0x827AB1F8
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827AB208
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGLOCALSKATERCHANGED_H

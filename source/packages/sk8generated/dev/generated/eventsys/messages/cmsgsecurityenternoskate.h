// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSecurityEnterNoSkate: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYENTERNOSKATE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYENTERNOSKATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Challenge::cFilmManager::WorldPainterKeyChangeMessageHandler when the key of the
/// security guard areas layer (WorldPainter::eSecurityGuardAreas) becomes non-zero while the film
/// manager was outside a no-skate zone (cFilmManager::IsInNoSkateZone, which it then sets), and by
/// Lua (the cMsgSecurityEnterNoSkate_PostMessage binding), through the challenge event broadcaster:
/// fPlayerID is the local skater's player ID. Handled only in Lua
/// (cMsgSecurityEnterNoSkate_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates).
class cMsgSecurityEnterNoSkate : public Hermes::Message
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

    // 0x827AE4F0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xBEBF72F8);    // EventSys::Hash32("cMsgSecurityEnterNoSkate")
    }

    // 0x827AE508
    cMsgSecurityEnterNoSkate(int PlayerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgSecurityEnterNoSkate), 0)
        , fPlayerID(PlayerID)
    {
    }

    // 0x827AE540
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827AE550
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYENTERNOSKATE_H

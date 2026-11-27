// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSecurityExitNoSkate: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYEXITNOSKATE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYEXITNOSKATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Challenge::cFilmManager::WorldPainterKeyChangeMessageHandler when the key of the
/// security guard areas layer (WorldPainter::eSecurityGuardAreas) becomes 0 while the film manager
/// was inside a no-skate zone (cFilmManager::IsInNoSkateZone, which it then clears), and by Lua
/// (the cMsgSecurityExitNoSkate_PostMessage binding), through the challenge event broadcaster:
/// fPlayerID is the local skater's player ID. Handled only in Lua
/// (cMsgSecurityExitNoSkate_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates).
class cMsgSecurityExitNoSkate : public Hermes::Message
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

    // 0x827AE590
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x3B6D3FD6);    // EventSys::Hash32("cMsgSecurityExitNoSkate")
    }

    // 0x827AE5A8
    cMsgSecurityExitNoSkate(int PlayerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgSecurityExitNoSkate), 0)
        , fPlayerID(PlayerID)
    {
    }

    // 0x827AE5E0
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827AE5F0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYEXITNOSKATE_H

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSkaterTeleportComplete: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSKATERTELEPORTCOMPLETE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSKATERTELEPORTCOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted only by Lua (the cMsgSkaterTeleportComplete_PostMessage binding) when skater fPlayerID
/// has been teleported; the challenge broadcaster's send template for it
/// (Sk8::Challenge::cChallengeEventBroadcaster::SendMsg<cMsgSkaterTeleportComplete>) exists but is
/// never called. Handled only in Lua (cMsgSkaterTeleportComplete_HandleMessage_LuaBinding, the
/// handler BindAllMessageHandlersToLua creates).
class cMsgSkaterTeleportComplete : public Hermes::Message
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

    // 0x827AF900
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x1900A023);    // EventSys::Hash32("cMsgSkaterTeleportComplete")
    }

    // 0x827AF918
    cMsgSkaterTeleportComplete(int PlayerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgSkaterTeleportComplete), 0)
        , fPlayerID(PlayerID)
    {
    }

    // 0x827AF950
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827AF960
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSKATERTELEPORTCOMPLETE_H

// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgUseMarker: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGUSEMARKER_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGUSEMARKER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::PlayerUI::UpdateSessionMarker and Lua (the cMsgUseMarker_PostMessage binding) to
/// Sk8::Challenge::Sk8ChallengeSystem::ReceiveUseMarkerMessage, which resolves the marker teleport
/// of player fPlayerID (ResolveOTSMarkerTeleport).
class cMsgUseMarker : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 4,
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

    // 0x827B0830
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x2FA1E82C);    // EventSys::Hash32("cMsgUseMarker")
    }

    // 0x827B0848
    cMsgUseMarker(int PlayerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgUseMarker), 0)
        , fPlayerID(PlayerID)
    {
    }

    // 0x827B0880
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827B0890
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGUSEMARKER_H

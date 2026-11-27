// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgWaypointGroupAdded: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGWAYPOINTGROUPADDED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGWAYPOINTGROUPADDED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Built by no code in the binary (only the handlers are created); handled by
/// Sk8::Challenge::cChallengeCharacterManager::ReceiveWaypointGroupAddedMessage, which has the
/// pending character spawns updated next frame (UpdatePendingSpawnsNextFrame); fGuid (the waypoint
/// group) is not read.
class cMsgWaypointGroupAdded : public Hermes::Message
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
        unsigned __int64 fGuid;

        StaticData(EventSys::Hash32, unsigned __int64);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    unsigned __int64 fGuid;

public:
    static unsigned int _GetSize();

    // 0x827B08D0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x1CA938EC);    // EventSys::Hash32("cMsgWaypointGroupAdded")
    }

    // 0x827B08E8
    cMsgWaypointGroupAdded(unsigned __int64 _Guid)
        : Hermes::Message(_GetKind(), sizeof(cMsgWaypointGroupAdded), 0)
        , fGuid(_Guid)
    {
    }

    unsigned __int64 GetGuid() const;

    void SetGuid(unsigned __int64);

    // 0x827B0920
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGWAYPOINTGROUPADDED_H

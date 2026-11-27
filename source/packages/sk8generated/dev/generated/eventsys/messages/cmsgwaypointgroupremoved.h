// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgWaypointGroupRemoved: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGWAYPOINTGROUPREMOVED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGWAYPOINTGROUPREMOVED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Built by no code in the binary (only the handlers are created); handled by
/// Sk8::Challenge::cChallengeCharacterManager::ReceiveWaypointGroupRemovedMessage (handler added by
/// the cChallengeCharacterManager constructor), which looks up waypoint group fGuid in
/// WaypointGUIDMap and, when it is there, releases the living-world spawn data of the group, moves
/// it back to LivingWorldSpawnPendingLocation and removes it from LivingWorldSpawnTree, and in Lua
/// (cMsgWaypointGroupRemoved_HandleMessage_LuaBinding).
class cMsgWaypointGroupRemoved : public Hermes::Message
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

    // 0x827B0960
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x56914792);    // EventSys::Hash32("cMsgWaypointGroupRemoved")
    }

    // 0x827B0978
    cMsgWaypointGroupRemoved(unsigned __int64 _Guid)
        : Hermes::Message(_GetKind(), sizeof(cMsgWaypointGroupRemoved), 0)
        , fGuid(_Guid)
    {
    }

    // 0x829B3528
    unsigned __int64 GetGuid() const
    {
        return fGuid;
    }

    void SetGuid(unsigned __int64);

    // 0x827B09B0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGWAYPOINTGROUPREMOVED_H

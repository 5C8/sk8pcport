// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgTriggerEnterCollision: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGTRIGGERENTERCOLLISION_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGTRIGGERENTERCOLLISION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Player fPlayerID entered trigger volume fVolumeID (of pathed volume fPathedVolumeID).
/// cTriggerVolumeMessageGroup::Update enqueues it for each skater entering one of the group's
/// volumes, twice: fVolumeID the volume's full path GUID, then its local GUID (fPathedVolumeID the
/// full path GUID both times). Lua posts it too (the cMsgTriggerEnterCollision_PostMessage
/// binding). Handled in Lua
/// (cMsgTriggerEnterCollision_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates) and by cChallengeBoundaryManager (TriggerEnterCollisionMessageHandler, registered by
/// Init, marks the boundary data dirty).
class cMsgTriggerEnterCollision : public Hermes::Message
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
        unsigned __int64 fVolumeID;
        unsigned __int64 fPathedVolumeID;
        int fPlayerID;

        StaticData(EventSys::Hash32, unsigned __int64, unsigned __int64, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    unsigned __int64 fVolumeID;
    unsigned __int64 fPathedVolumeID;
    int fPlayerID;

public:
    static unsigned int _GetSize();

    // 0x827B0438
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x5EAD1B62);    // EventSys::Hash32("cMsgTriggerEnterCollision")
    }

    // 0x827B0450
    cMsgTriggerEnterCollision(unsigned __int64 _VolumeID, unsigned __int64 _PathedVolumeID, int _PlayerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgTriggerEnterCollision), 0)
        , fVolumeID(_VolumeID)
        , fPathedVolumeID(_PathedVolumeID)
        , fPlayerID(_PlayerID)
    {
    }

    // 0x827B0490
    unsigned __int64 GetVolumeID() const
    {
        return fVolumeID;
    }

    void SetVolumeID(unsigned __int64);

    // 0x827B04A0
    unsigned __int64 GetPathedVolumeID() const
    {
        return fPathedVolumeID;
    }

    void SetPathedVolumeID(unsigned __int64);

    // 0x827B04B0
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827B04C0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGTRIGGERENTERCOLLISION_H

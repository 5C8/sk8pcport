// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAreaExit: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGAREAEXIT_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGAREAEXIT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "eventsys/runtime/eventdef.h"

/// Posted only by Lua (the cMsgAreaExit_PostMessage binding): player fPlayerID left an area.
/// Handled only in Lua (cMsgAreaExit_HandleMessage_LuaBinding, the handler
/// BindAllMessageHandlersToLua creates).
class cMsgAreaExit : public Hermes::Message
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
        const char *fAreaName;
        int fPlayerID;

        StaticData(EventSys::Hash32, const char *, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[2];
private:
    const char *fAreaName;
    int fPlayerID;

public:
    static unsigned int _GetSize();

    // 0x827A7FC0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x9FAC59F7);    // EventSys::Hash32("cMsgAreaExit")
    }

    // 0x827A7FD8
    cMsgAreaExit(const char *AreaName, int PlayerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgAreaExit), 0)
        , fAreaName(AreaName)
        , fPlayerID(PlayerID)
    {
    }

    // 0x827A8010
    const char *GetAreaName() const
    {
        return fAreaName;
    }

    void SetAreaName(const char *);

    // 0x827A8020
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827A8030
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGAREAEXIT_H

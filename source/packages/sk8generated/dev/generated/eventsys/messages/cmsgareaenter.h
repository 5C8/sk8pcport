// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAreaEnter: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGAREAENTER_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGAREAENTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "eventsys/runtime/eventdef.h"

/// Posted only by Lua (the cMsgAreaEnter_PostMessage binding): player fPlayerID entered an area.
/// Handled only in Lua (cMsgAreaEnter_HandleMessage_LuaBinding, the handler
/// BindAllMessageHandlersToLua creates).
class cMsgAreaEnter : public Hermes::Message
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

    // 0x827A7F10
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x24E2E0D5);    // EventSys::Hash32("cMsgAreaEnter")
    }

    // 0x827A7F28
    cMsgAreaEnter(const char *AreaName, int PlayerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgAreaEnter), 0)
        , fAreaName(AreaName)
        , fPlayerID(PlayerID)
    {
    }

    // 0x827A7F60
    const char *GetAreaName() const
    {
        return fAreaName;
    }

    void SetAreaName(const char *);

    // 0x827A7F70
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827A7F80
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGAREAENTER_H

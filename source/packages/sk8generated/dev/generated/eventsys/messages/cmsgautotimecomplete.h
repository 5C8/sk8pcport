// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAutoTimeComplete: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGAUTOTIMECOMPLETE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGAUTOTIMECOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "eventsys/runtime/eventdef.h"

/// Posted only by Lua (the cMsgAutoTimeComplete_PostMessage binding): auto timer fAutoTimerID
/// completed. Handled only in Lua (cMsgAutoTimeComplete_HandleMessage_LuaBinding, the handler
/// BindAllMessageHandlersToLua creates).
class cMsgAutoTimeComplete : public Hermes::Message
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
        int fAutoTimerID;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[1];
private:
    int fAutoTimerID;

public:
    static unsigned int _GetSize();

    // 0x827A8E10
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x8F8368AB);    // EventSys::Hash32("cMsgAutoTimeComplete")
    }

    // 0x827A8E28
    cMsgAutoTimeComplete(int AutoTimerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgAutoTimeComplete), 0)
        , fAutoTimerID(AutoTimerID)
    {
    }

    // 0x827A8E60
    int GetAutoTimerID() const
    {
        return fAutoTimerID;
    }

    void SetAutoTimerID(int);

    // 0x827A8E70
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGAUTOTIMECOMPLETE_H

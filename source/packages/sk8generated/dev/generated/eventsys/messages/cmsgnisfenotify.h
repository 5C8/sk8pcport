// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISFENotify: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISFENOTIFY_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISFENOTIFY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "eventsys/runtime/eventdef.h"

/// Posted only by Lua (the cMsgNISFENotify_PostMessage binding): a notification fNotificationID
/// from an NIS (non-interactive sequence) for the front end. Handled only in Lua
/// (cMsgNISFENotify_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua creates).
class cMsgNISFENotify : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 8,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        int fNotificationID;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[1];
private:
    int fNotificationID;

public:
    static unsigned int _GetSize();

    // 0x827ABE18
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xF233ECF8);    // EventSys::Hash32("cMsgNISFENotify")
    }

    // 0x827ABE30
    cMsgNISFENotify(int NotificationID)
        : Hermes::Message(_GetKind(), sizeof(cMsgNISFENotify), 0)
        , fNotificationID(NotificationID)
    {
    }

    // 0x827ABE68
    int GetNotificationID() const
    {
        return fNotificationID;
    }

    void SetNotificationID(int);

    // 0x827ABE78
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISFENOTIFY_H

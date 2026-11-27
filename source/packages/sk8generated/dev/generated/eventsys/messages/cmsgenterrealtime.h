// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgEnterRealTime: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGENTERREALTIME_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGENTERREALTIME_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted from Lua (the cMsgEnterRealTime_PostMessage binding) to Sk8::PresThreadMsgMan, which
/// gives the presentation data system a new Sk8::RealTimeController and a new game streamer
/// controller.
class cMsgEnterRealTime : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 3,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827A9B70
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x7A98F6D1);    // EventSys::Hash32("cMsgEnterRealTime")
    }

    // 0x827A9B88
    cMsgEnterRealTime()
        : Hermes::Message(_GetKind(), sizeof(cMsgEnterRealTime), 0)
    {
    }

    // 0x827A9BB8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGENTERREALTIME_H

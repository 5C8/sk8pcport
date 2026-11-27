// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgHUDComplete: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGHUDCOMPLETE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGHUDCOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// HUD event posted from Lua script (cMsgHUDComplete_PostMessage_LuaBinding); no fields.
class cMsgHUDComplete : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 7,
    };

    /// The message as data (kind, port): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827AA2B8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x3AFB7BB6);    // EventSys::Hash32("cMsgHUDComplete")
    }

    // 0x827AA2D0
    cMsgHUDComplete()
        : Hermes::Message(_GetKind(), sizeof(cMsgHUDComplete), 0)
    {
    }

    // 0x827AA300
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGHUDCOMPLETE_H

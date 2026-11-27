// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgHUDRetry: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGHUDRETRY_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGHUDRETRY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted from Lua (the cMsgHUDRetry_PostMessage binding) when the player picks retry on a HUD
/// prompt; only Lua handles it (no C++ handler in the binary).
class cMsgHUDRetry : public Hermes::Message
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
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827AA670
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xB17FDD0C);    // EventSys::Hash32("cMsgHUDRetry")
    }

    // 0x827AA688
    cMsgHUDRetry()
        : Hermes::Message(_GetKind(), sizeof(cMsgHUDRetry), 0)
    {
    }

    // 0x827AA6B8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGHUDRETRY_H

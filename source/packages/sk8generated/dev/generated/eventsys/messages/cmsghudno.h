// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgHUDNo: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGHUDNO_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGHUDNO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted from Lua (the cMsgHUDNo_PostMessage binding) when the player answers no on a HUD prompt;
/// Sk8::Challenge::cChallengeSignUpManager takes it as a no to the challenge poster
/// (ReceivePosterMessage(false)).
class cMsgHUDNo : public Hermes::Message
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

    // 0x827AA450
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x4EDC56C2);    // EventSys::Hash32("cMsgHUDNo")
    }

    // 0x827AA468
    cMsgHUDNo()
        : Hermes::Message(_GetKind(), sizeof(cMsgHUDNo), 0)
    {
    }

    // 0x827AA498
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGHUDNO_H

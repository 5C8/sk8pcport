// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgLoadingComplete: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGLOADINGCOMPLETE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGLOADINGCOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Challenge::cChallengeStatus::ActorObserver once every AI challenge skater of the
/// challenge (players of type PT_AI_Challenge) has spawned, after the status stops observing the
/// skater manager, and by Lua (the cMsgLoadingComplete_PostMessage binding), through the challenge
/// event broadcaster. Handled only in Lua (cMsgLoadingComplete_HandleMessage_LuaBinding, the
/// handler BindAllMessageHandlersToLua creates).
class cMsgLoadingComplete : public Hermes::Message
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

    // 0x827AB120
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xA677C499);    // EventSys::Hash32("cMsgLoadingComplete")
    }

    // 0x827AB138
    cMsgLoadingComplete()
        : Hermes::Message(_GetKind(), sizeof(cMsgLoadingComplete), 0)
    {
    }

    // 0x827AB168
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGLOADINGCOMPLETE_H

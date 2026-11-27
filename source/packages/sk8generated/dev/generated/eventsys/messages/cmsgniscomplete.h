// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISComplete: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISCOMPLETE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISCOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::NISManager::ReceiveNISMgrCompleteMsg when an NIS (non-interactive sequence) has
/// finished, after the front end has popped it and cMsgNISChallengeNotify has gone out, and by Lua
/// (the cMsgNISComplete_PostMessage binding), through the challenge event broadcaster; no fields.
/// Handled only in Lua (cMsgNISComplete_HandleMessage_LuaBinding, the handler
/// BindAllMessageHandlersToLua creates).
class cMsgNISComplete : public Hermes::Message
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

    // 0x827ABAD8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xC2D14440);    // EventSys::Hash32("cMsgNISComplete")
    }

    // 0x827ABAF0
    cMsgNISComplete()
        : Hermes::Message(_GetKind(), sizeof(cMsgNISComplete), 0)
    {
    }

    // 0x827ABB20
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISCOMPLETE_H
